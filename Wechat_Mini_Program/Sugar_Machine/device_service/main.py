import os
import json
import threading
import time
import uuid
from dataclasses import dataclass, field
from typing import Any, Dict, List, Optional
from urllib import request as urllib_request
from urllib.error import HTTPError, URLError

from fastapi import FastAPI, Header, Request
from fastapi.responses import JSONResponse
from pydantic import BaseModel, Field

try:
    from pymongo import MongoClient, ReturnDocument
except ImportError:  # pragma: no cover - optional dependency during memory-only usage
    MongoClient = None
    ReturnDocument = None


HEARTBEAT_STATUSES = {'idle', 'busy', 'maintenance'}
HEARTBEAT_EXPIRE_MS = 2 * 60 * 1000
AVG_PRINT_MINUTES = 3
INTERNAL_TOKEN = os.getenv('DEVICE_SERVICE_INTERNAL_TOKEN', 'change-me')
STORE_BACKEND = os.getenv('DEVICE_SERVICE_STORE', 'memory').strip().lower() or 'memory'
MONGO_URI = os.getenv('DEVICE_SERVICE_MONGO_URI', '').strip()
MONGO_DB_NAME = os.getenv('DEVICE_SERVICE_MONGO_DB', 'sugar_machine_device_service').strip() or 'sugar_machine_device_service'
MONGO_DEVICE_COLLECTION = os.getenv('DEVICE_SERVICE_MONGO_DEVICE_COLLECTION', 'sugar_machine_devices').strip() or 'sugar_machine_devices'
MONGO_TASK_COLLECTION = os.getenv('DEVICE_SERVICE_MONGO_TASK_COLLECTION', 'sugar_machine_print_tasks').strip() or 'sugar_machine_print_tasks'
UNICLOUD_SYNC_URL = os.getenv('UNICLOUD_SYNC_URL', '').strip()
UNICLOUD_SYNC_TOKEN = os.getenv('UNICLOUD_SYNC_TOKEN', '').strip()
UNICLOUD_SYNC_TIMEOUT_SECONDS = 8


def now_ms() -> int:
    return int(time.time() * 1000)


def create_task_id() -> str:
    return uuid.uuid4().hex[:24]


class DeviceServiceError(Exception):
    def __init__(self, code: str, message: str, status_code: int) -> None:
        super().__init__(message)
        self.code = code
        self.message = message
        self.status_code = status_code


@dataclass
class DeviceRecord:
    device_id: str
    device_secret: str
    device_name: str
    status: str = 'idle'
    is_online: bool = True
    is_maintenance: bool = False
    current_task_id: str = ''
    queue_count: int = 0
    supported_types: List[str] = field(default_factory=lambda: ['图案商城', '文字入画', '图片绘创'])
    last_heartbeat_at: int = 0
    last_fetch_at: int = 0
    updated_at: int = 0


@dataclass
class TaskRecord:
    task_id: str
    order_id: str
    record_id: str
    title: str
    task_type: str
    status: str
    payload: Dict[str, Any]
    created_at: int
    updated_at: int
    device_id: str = ''
    assigned_at: int = 0
    finished_at: int = 0
    fail_reason: str = ''
    line_art_url: str = ''
    line_art_type: str = ''


class BaseDeviceRequest(BaseModel):
    deviceId: str
    deviceSecret: str
    requestId: str = ''
    timestamp: int = 0


class HeartbeatRequest(BaseDeviceRequest):
    status: str = ''
    currentTaskId: str = ''
    queueCount: int = 0


class UpdateTaskStatusRequest(BaseDeviceRequest):
    taskId: str
    status: str
    failReason: str = ''
    lineArtUrl: str = ''
    lineArtType: str = ''


class CreateTaskRequest(BaseModel):
    title: str
    type: str
    payload: Dict[str, Any] = Field(default_factory=dict)
    orderId: str = ''
    recordId: str = ''


class InternalAvailabilityRequest(BaseModel):
    orderType: str = ''


class InternalQueueInfoRequest(BaseModel):
    pass


class StoreBase:
    backend_name = 'base'

    def initialize(self) -> None:
        raise NotImplementedError

    def get_device(self, device_id: str) -> Optional[DeviceRecord]:
        raise NotImplementedError

    def save_device(self, device: DeviceRecord) -> None:
        raise NotImplementedError

    def add_task(self, payload: CreateTaskRequest) -> TaskRecord:
        raise NotImplementedError

    def get_task(self, task_id: str) -> Optional[TaskRecord]:
        raise NotImplementedError

    def save_task(self, task: TaskRecord) -> None:
        raise NotImplementedError

    def get_printing_task_for_device(self, device_id: str) -> Optional[TaskRecord]:
        raise NotImplementedError

    def claim_next_task(self, device: DeviceRecord) -> Optional[TaskRecord]:
        raise NotImplementedError

    def list_devices(self) -> List[DeviceRecord]:
        raise NotImplementedError

    def count_active_tasks(self) -> int:
        raise NotImplementedError


class InMemoryStore(StoreBase):
    backend_name = 'memory'

    def __init__(self) -> None:
        self._lock = threading.Lock()
        self.devices: Dict[str, DeviceRecord] = {}
        self.tasks: Dict[str, TaskRecord] = {}

    def initialize(self) -> None:
        current = now_ms()
        self.devices['SM-001'] = DeviceRecord(
            device_id='SM-001',
            device_secret='sm001-test-secret',
            device_name='一号糖画机',
            last_heartbeat_at=current,
            updated_at=current,
        )

    def get_device(self, device_id: str) -> Optional[DeviceRecord]:
        return self.devices.get(device_id)

    def save_device(self, device: DeviceRecord) -> None:
        with self._lock:
            self.devices[device.device_id] = device

    def add_task(self, payload: CreateTaskRequest) -> TaskRecord:
        with self._lock:
            current = now_ms()
            task = TaskRecord(
                task_id=create_task_id(),
                order_id=payload.orderId,
                record_id=payload.recordId,
                title=payload.title,
                task_type=payload.type,
                status='queued',
                payload=payload.payload,
                created_at=current,
                updated_at=current,
            )
            self.tasks[task.task_id] = task
            return task

    def get_task(self, task_id: str) -> Optional[TaskRecord]:
        return self.tasks.get(task_id)

    def save_task(self, task: TaskRecord) -> None:
        with self._lock:
            self.tasks[task.task_id] = task

    def get_printing_task_for_device(self, device_id: str) -> Optional[TaskRecord]:
        for task in sorted(self.tasks.values(), key=lambda item: item.updated_at, reverse=True):
            if task.device_id == device_id and task.status == 'printing':
                return task
        return None

    def claim_next_task(self, device: DeviceRecord) -> Optional[TaskRecord]:
        with self._lock:
            candidates = [
                task for task in self.tasks.values()
                if task.status == 'queued'
                and not task.device_id
                and (not device.supported_types or task.task_type in device.supported_types)
            ]
            candidates.sort(key=lambda item: item.created_at)
            if not candidates:
                return None

            task = candidates[0]
            current = now_ms()
            task.status = 'printing'
            task.device_id = device.device_id
            task.assigned_at = current
            task.updated_at = current
            self.tasks[task.task_id] = task
            return task

    def list_devices(self) -> List[DeviceRecord]:
        return list(self.devices.values())

    def count_active_tasks(self) -> int:
        return sum(1 for task in self.tasks.values() if task.status in {'queued', 'printing'})


class MongoStore(StoreBase):
    backend_name = 'mongo'

    def __init__(self, mongo_uri: str, db_name: str, device_collection: str, task_collection: str) -> None:
        if MongoClient is None or ReturnDocument is None:
            raise RuntimeError('当前环境缺少 pymongo，请先安装 requirements.txt 中的依赖')
        if not mongo_uri:
            raise RuntimeError('DEVICE_SERVICE_MONGO_URI 未配置，无法启用 MongoDB 仓储')

        self.client = MongoClient(mongo_uri)
        self.db = self.client[db_name]
        self.devices = self.db[device_collection]
        self.tasks = self.db[task_collection]

    def initialize(self) -> None:
        self.devices.create_index('deviceId', unique=True)
        self.tasks.create_index('taskId', unique=True)
        self.tasks.create_index([('status', 1), ('deviceId', 1), ('createdAt', 1)])
        self.tasks.create_index([('deviceId', 1), ('updatedAt', -1)])
        current = now_ms()
        self.devices.update_one(
            {'deviceId': 'SM-001'},
            {
                '$setOnInsert': {
                    'deviceId': 'SM-001',
                    'deviceSecret': 'sm001-test-secret',
                    'deviceName': '一号糖画机',
                    'status': 'idle',
                    'isOnline': True,
                    'isMaintenance': False,
                    'currentTaskId': '',
                    'queueCount': 0,
                    'supportedTypes': ['图案商城', '文字入画', '图片绘创'],
                    'lastHeartbeatAt': current,
                    'lastFetchAt': 0,
                    'updatedAt': current,
                }
            },
            upsert=True,
        )

    def _device_from_doc(self, doc: Optional[Dict[str, Any]]) -> Optional[DeviceRecord]:
        if not doc:
            return None
        return DeviceRecord(
            device_id=doc.get('deviceId', ''),
            device_secret=doc.get('deviceSecret', ''),
            device_name=doc.get('deviceName', ''),
            status=doc.get('status', 'idle'),
            is_online=bool(doc.get('isOnline', True)),
            is_maintenance=bool(doc.get('isMaintenance', False)),
            current_task_id=doc.get('currentTaskId', ''),
            queue_count=int(doc.get('queueCount', 0) or 0),
            supported_types=list(doc.get('supportedTypes', []) or []),
            last_heartbeat_at=int(doc.get('lastHeartbeatAt', 0) or 0),
            last_fetch_at=int(doc.get('lastFetchAt', 0) or 0),
            updated_at=int(doc.get('updatedAt', 0) or 0),
        )

    def _task_from_doc(self, doc: Optional[Dict[str, Any]]) -> Optional[TaskRecord]:
        if not doc:
            return None
        return TaskRecord(
            task_id=doc.get('taskId', ''),
            order_id=doc.get('orderId', ''),
            record_id=doc.get('recordId', ''),
            title=doc.get('title', ''),
            task_type=doc.get('type', ''),
            status=doc.get('status', 'queued'),
            payload=dict(doc.get('payload', {}) or {}),
            created_at=int(doc.get('createdAt', 0) or 0),
            updated_at=int(doc.get('updatedAt', 0) or 0),
            device_id=doc.get('deviceId', ''),
            assigned_at=int(doc.get('assignedAt', 0) or 0),
            finished_at=int(doc.get('finishedAt', 0) or 0),
            fail_reason=doc.get('failReason', ''),
            line_art_url=doc.get('lineArtUrl', ''),
            line_art_type=doc.get('lineArtType', ''),
        )

    def get_device(self, device_id: str) -> Optional[DeviceRecord]:
        return self._device_from_doc(self.devices.find_one({'deviceId': device_id}))

    def save_device(self, device: DeviceRecord) -> None:
        payload = {
            'deviceId': device.device_id,
            'deviceSecret': device.device_secret,
            'deviceName': device.device_name,
            'status': device.status,
            'isOnline': device.is_online,
            'isMaintenance': device.is_maintenance,
            'currentTaskId': device.current_task_id,
            'queueCount': device.queue_count,
            'supportedTypes': list(device.supported_types),
            'lastHeartbeatAt': device.last_heartbeat_at,
            'lastFetchAt': device.last_fetch_at,
            'updatedAt': device.updated_at,
        }
        self.devices.update_one({'deviceId': device.device_id}, {'$set': payload}, upsert=True)

    def add_task(self, payload: CreateTaskRequest) -> TaskRecord:
        current = now_ms()
        task = TaskRecord(
            task_id=create_task_id(),
            order_id=payload.orderId,
            record_id=payload.recordId,
            title=payload.title,
            task_type=payload.type,
            status='queued',
            payload=payload.payload,
            created_at=current,
            updated_at=current,
        )
        self.save_task(task)
        return task

    def get_task(self, task_id: str) -> Optional[TaskRecord]:
        return self._task_from_doc(self.tasks.find_one({'taskId': task_id}))

    def save_task(self, task: TaskRecord) -> None:
        payload = {
            'taskId': task.task_id,
            'orderId': task.order_id,
            'recordId': task.record_id,
            'title': task.title,
            'type': task.task_type,
            'status': task.status,
            'payload': task.payload,
            'createdAt': task.created_at,
            'updatedAt': task.updated_at,
            'deviceId': task.device_id,
            'assignedAt': task.assigned_at,
            'finishedAt': task.finished_at,
            'failReason': task.fail_reason,
            'lineArtUrl': task.line_art_url,
            'lineArtType': task.line_art_type,
        }
        self.tasks.update_one({'taskId': task.task_id}, {'$set': payload}, upsert=True)

    def get_printing_task_for_device(self, device_id: str) -> Optional[TaskRecord]:
        return self._task_from_doc(
            self.tasks.find_one(
                {'deviceId': device_id, 'status': 'printing'},
                sort=[('updatedAt', -1)],
            )
        )

    def claim_next_task(self, device: DeviceRecord) -> Optional[TaskRecord]:
        query: Dict[str, Any] = {
            'status': 'queued',
            'deviceId': '',
        }
        if device.supported_types:
            query['type'] = {'$in': list(device.supported_types)}

        current = now_ms()
        doc = self.tasks.find_one_and_update(
            query,
            {
                '$set': {
                    'status': 'printing',
                    'deviceId': device.device_id,
                    'assignedAt': current,
                    'updatedAt': current,
                }
            },
            sort=[('createdAt', 1)],
            return_document=ReturnDocument.AFTER,
        )
        return self._task_from_doc(doc)

    def list_devices(self) -> List[DeviceRecord]:
        devices: List[DeviceRecord] = []
        for item in self.devices.find():
            device = self._device_from_doc(item)
            if device:
                devices.append(device)
        return devices

    def count_active_tasks(self) -> int:
        return int(self.tasks.count_documents({'status': {'$in': ['queued', 'printing']}}))


def build_store() -> StoreBase:
    if STORE_BACKEND == 'mongo':
        return MongoStore(
            mongo_uri=MONGO_URI,
            db_name=MONGO_DB_NAME,
            device_collection=MONGO_DEVICE_COLLECTION,
            task_collection=MONGO_TASK_COLLECTION,
        )
    return InMemoryStore()


store = build_store()
store.initialize()
app = FastAPI(title='Sugar Machine Device Service')


def map_device(device: DeviceRecord) -> Dict[str, Any]:
    return {
        'deviceId': device.device_id,
        'deviceName': device.device_name,
        'status': device.status,
        'isOnline': bool(device.is_online),
        'isMaintenance': bool(device.is_maintenance),
        'currentTaskId': device.current_task_id,
        'queueCount': int(device.queue_count),
        'supportedTypes': list(device.supported_types),
        'lastHeartbeatAt': int(device.last_heartbeat_at),
        'lastFetchAt': int(device.last_fetch_at),
    }


def map_task(task: TaskRecord) -> Dict[str, Any]:
    return {
        'taskId': task.task_id,
        'orderId': task.order_id,
        'recordId': task.record_id,
        'title': task.title,
        'type': task.task_type,
        'status': task.status,
        'deviceId': task.device_id,
        'payload': task.payload,
        'lineArtUrl': task.line_art_url,
        'lineArtType': task.line_art_type,
        'createdAt': task.created_at,
        'assignedAt': task.assigned_at,
        'finishedAt': task.finished_at,
        'failReason': task.fail_reason,
    }


def success_response(request_id: str, data: Dict[str, Any], status_code: int = 200) -> JSONResponse:
    return JSONResponse(
        status_code=status_code,
        content={
            'ok': True,
            'requestId': request_id,
            'serverTime': now_ms(),
            'data': data,
        },
    )


def error_response(request_id: str, code: str, message: str, status_code: int) -> JSONResponse:
    return JSONResponse(
        status_code=status_code,
        content={
            'ok': False,
            'requestId': request_id,
            'serverTime': now_ms(),
            'errCode': code,
            'errMsg': message,
        },
    )


def authorize_device(payload: BaseDeviceRequest) -> DeviceRecord:
    device = store.get_device(payload.deviceId)
    if not payload.deviceId or not payload.deviceSecret:
        raise DeviceServiceError('UNAUTHORIZED_DEVICE', '设备身份信息不完整', 401)
    if not device or device.device_secret != payload.deviceSecret:
        raise DeviceServiceError('UNAUTHORIZED_DEVICE', '设备校验没有通过', 401)
    return device


def normalize_queue_count(queue_count: int, fallback: int) -> int:
    try:
        return max(0, int(queue_count))
    except (TypeError, ValueError):
        return fallback


def matches_order_type(device: DeviceRecord, order_type: str) -> bool:
    if not order_type:
        return True
    if not device.supported_types:
        return True
    return order_type in device.supported_types


def is_device_heartbeat_fresh(device: DeviceRecord) -> bool:
    if not device.last_heartbeat_at:
        return True
    return device.last_heartbeat_at >= now_ms() - HEARTBEAT_EXPIRE_MS


def is_device_available(device: DeviceRecord) -> bool:
    return bool(device.is_online and not device.is_maintenance and is_device_heartbeat_fresh(device))


def get_queue_info_logic() -> Dict[str, Any]:
    count = store.count_active_tasks()
    return {
        'count': count,
        'minutes': count * AVG_PRINT_MINUTES,
    }


def check_service_availability_logic(order_type: str) -> Dict[str, Any]:
    devices = store.list_devices()
    matched_devices = [item for item in devices if matches_order_type(item, order_type)]
    available_devices = [item for item in matched_devices if is_device_available(item)]
    queue_info = get_queue_info_logic()

    if not available_devices:
        reason_code = 'DEVICE_HEARTBEAT_LOST'
        detail_message = '糖画机心跳已断开，请稍后再试'

        if not matched_devices:
            reason_code = 'DEVICE_NOT_CONFIGURED'
            detail_message = f'当前还没有配置支持{order_type}的糖画机'
        elif matched_devices and all(item.is_maintenance for item in matched_devices):
            reason_code = 'DEVICE_MAINTENANCE'
            detail_message = '糖画机正在维护中，请稍后再试'
        elif matched_devices and all(not item.is_online for item in matched_devices):
            reason_code = 'DEVICE_OFFLINE'
            detail_message = '糖画机还没有连上线，请稍后再试'

        return {
            'available': False,
            'message': '糖画机正在小憩，稍后再来看看',
            'reasonCode': reason_code,
            'detailMessage': detail_message,
            'deviceCount': 0,
            'queueInfo': queue_info,
        }

    return {
        'available': True,
        'message': '',
        'deviceCount': len(available_devices),
        'queueInfo': queue_info,
    }


def authorize_internal_token(x_internal_token: str, request_id: str = '') -> Optional[JSONResponse]:
    if x_internal_token != INTERNAL_TOKEN:
        return error_response(request_id, 'UNAUTHORIZED_INTERNAL', '内部接口校验没有通过', 401)
    return None


def sync_unicloud_task_result(task: TaskRecord) -> None:
    if not UNICLOUD_SYNC_URL or not UNICLOUD_SYNC_TOKEN:
        raise DeviceServiceError('DEVICE_RESULT_SYNC_NOT_CONFIGURED', 'uniCloud 回写地址或 token 未配置', 500)

    payload = {
        'taskId': task.task_id,
        'orderId': task.order_id,
        'recordId': task.record_id,
        'status': task.status,
        'lineArtUrl': task.line_art_url,
        'lineArtType': task.line_art_type,
        'failReason': task.fail_reason,
        'finishedAt': task.finished_at,
    }
    request_body = json.dumps(payload).encode('utf-8')
    req = urllib_request.Request(
        UNICLOUD_SYNC_URL,
        data=request_body,
        method='POST',
        headers={
            'Content-Type': 'application/json',
            'X-Internal-Token': UNICLOUD_SYNC_TOKEN,
        },
    )

    try:
        with urllib_request.urlopen(req, timeout=UNICLOUD_SYNC_TIMEOUT_SECONDS) as response:
            response_body = response.read().decode('utf-8') or '{}'
            parsed = json.loads(response_body)
            if response.status != 200 or not parsed.get('ok'):
                raise RuntimeError(parsed.get('errMsg') or 'uniCloud result sync failed')
    except HTTPError as exc:
        detail = exc.read().decode('utf-8', errors='ignore') if hasattr(exc, 'read') else ''
        raise DeviceServiceError('DEVICE_RESULT_SYNC_FAILED', f'回写 uniCloud 失败: HTTP {exc.code} {detail}'.strip(), 502)
    except URLError as exc:
        raise DeviceServiceError('DEVICE_RESULT_SYNC_FAILED', f'回写 uniCloud 失败: {exc.reason}', 502)
    except Exception as exc:
        raise DeviceServiceError('DEVICE_RESULT_SYNC_FAILED', f'回写 uniCloud 失败: {exc}', 502)


def heartbeat_logic(payload: HeartbeatRequest) -> Dict[str, Any]:
    device = authorize_device(payload)
    current_task_id = payload.currentTaskId or device.current_task_id
    status = payload.status if payload.status in HEARTBEAT_STATUSES else ''
    if not status:
        status = 'busy' if current_task_id else 'idle'

    current = now_ms()
    device.status = status
    device.is_online = True
    device.is_maintenance = status == 'maintenance'
    device.current_task_id = current_task_id
    device.queue_count = normalize_queue_count(payload.queueCount, 1 if current_task_id else 0)
    device.last_heartbeat_at = current
    device.updated_at = current
    store.save_device(device)

    return {
        'serverTime': current,
        'device': map_device(device),
    }


def build_idle_fetch_result(device: DeviceRecord) -> Dict[str, Any]:
    current = now_ms()
    device.status = 'maintenance' if device.is_maintenance else 'idle'
    device.is_online = True
    device.current_task_id = ''
    device.queue_count = 0
    device.last_fetch_at = current
    device.last_heartbeat_at = current
    device.updated_at = current
    store.save_device(device)
    return {
        'task': None,
        'device': map_device(device),
    }


def fetch_next_task_logic(payload: BaseDeviceRequest) -> Dict[str, Any]:
    device = authorize_device(payload)

    if device.is_maintenance or device.status == 'maintenance':
        current = now_ms()
        device.status = 'maintenance'
        device.is_online = True
        device.is_maintenance = True
        device.last_fetch_at = current
        device.last_heartbeat_at = current
        device.updated_at = current
        store.save_device(device)
        return {
            'task': None,
            'message': '设备处于维护中，暂不派单',
            'device': map_device(device),
        }

    current_task = store.get_printing_task_for_device(device.device_id)
    if current_task:
        current = now_ms()
        device.status = 'busy'
        device.is_online = True
        device.is_maintenance = False
        device.current_task_id = current_task.task_id
        device.queue_count = 1
        device.last_fetch_at = current
        device.last_heartbeat_at = current
        device.updated_at = current
        store.save_device(device)
        return {
            'task': map_task(current_task),
            'device': map_device(device),
        }

    claimed_task = store.claim_next_task(device)
    if claimed_task:
        current = now_ms()
        device.status = 'busy'
        device.is_online = True
        device.is_maintenance = False
        device.current_task_id = claimed_task.task_id
        device.queue_count = 1
        device.last_fetch_at = current
        device.last_heartbeat_at = current
        device.updated_at = current
        store.save_device(device)
        return {
            'task': map_task(claimed_task),
            'device': map_device(device),
        }

    return build_idle_fetch_result(device)


def update_task_status_logic(payload: UpdateTaskStatusRequest) -> Dict[str, Any]:
    device = authorize_device(payload)
    if payload.status not in {'completed', 'failed'}:
        raise DeviceServiceError('INVALID_TASK_STATUS', '任务状态仅支持 completed 或 failed', 400)
    if not payload.taskId:
        raise DeviceServiceError('INVALID_TASK_ID', '缺少任务标识，暂时无法回传状态', 400)

    task = store.get_task(payload.taskId)
    if not task or task.device_id != device.device_id:
        raise DeviceServiceError('TASK_NOT_FOUND', '没有找到当前设备对应的任务', 404)

    current = now_ms()
    if task.status in {'completed', 'failed'}:
        device.current_task_id = ''
        device.queue_count = 0
        device.status = 'maintenance' if device.is_maintenance else 'idle'
        device.is_online = True
        device.last_heartbeat_at = current
        device.updated_at = current
        store.save_device(device)
        sync_unicloud_task_result(task)
        return {
            'taskId': task.task_id,
            'status': task.status,
            'lineArtUrl': task.line_art_url,
            'lineArtType': task.line_art_type,
            'idempotent': True,
        }

    if task.status != 'printing':
        raise DeviceServiceError('INVALID_TASK_STATE', '当前任务不在制作中，暂时不能回传完成状态', 409)

    task.status = payload.status
    task.finished_at = current
    task.updated_at = current
    if payload.lineArtUrl.strip():
        task.line_art_url = payload.lineArtUrl.strip()
    if payload.lineArtType.strip():
        task.line_art_type = payload.lineArtType.strip()
    if payload.status == 'failed':
        task.fail_reason = payload.failReason or '设备回传制作失败'
    else:
        task.fail_reason = ''
    store.save_task(task)

    device.current_task_id = ''
    device.queue_count = 0
    device.status = 'maintenance' if device.is_maintenance else 'idle'
    device.is_online = True
    device.last_heartbeat_at = current
    device.updated_at = current
    store.save_device(device)
    sync_unicloud_task_result(task)

    return {
        'taskId': task.task_id,
        'status': task.status,
        'lineArtUrl': task.line_art_url,
        'lineArtType': task.line_art_type,
    }


@app.middleware('http')
async def reject_non_post(request: Request, call_next):
    if request.method == 'OPTIONS':
        return JSONResponse(status_code=204, content={})

    if request.url.path.startswith('/api/device/v1/') and request.method != 'POST':
        return error_response('', 'METHOD_NOT_ALLOWED', '当前接口仅支持 POST 请求', 405)

    return await call_next(request)


@app.get('/health')
def health() -> Dict[str, Any]:
    return {
        'status': 'ok',
        'storeBackend': store.backend_name,
        'mongoEnabled': STORE_BACKEND == 'mongo',
        'unicloudSyncConfigured': bool(UNICLOUD_SYNC_URL and UNICLOUD_SYNC_TOKEN),
    }


@app.get('/internal/debug/state')
def debug_state(x_internal_token: str = Header(default='')):
    unauthorized = authorize_internal_token(x_internal_token)
    if unauthorized:
        return unauthorized

    if not isinstance(store, InMemoryStore):
        return success_response('', {'message': 'MongoDB 模式下请直接查看数据库'}, 200)

    return success_response(
        '',
        {
            'devices': [map_device(item) for item in store.devices.values()],
            'tasks': [map_task(item) for item in store.tasks.values()],
        },
        200,
    )


@app.post('/internal/service-availability')
def internal_service_availability_api(
    payload: InternalAvailabilityRequest,
    x_internal_token: str = Header(default=''),
):
    request_id = create_task_id()
    unauthorized = authorize_internal_token(x_internal_token, request_id)
    if unauthorized:
        return unauthorized

    return success_response(request_id, {'availability': check_service_availability_logic(payload.orderType)}, 200)


@app.post('/internal/queue-info')
def internal_queue_info_api(
    payload: InternalQueueInfoRequest,
    x_internal_token: str = Header(default=''),
):
    request_id = create_task_id()
    unauthorized = authorize_internal_token(x_internal_token, request_id)
    if unauthorized:
        return unauthorized

    return success_response(request_id, {'queueInfo': get_queue_info_logic()}, 200)


@app.post('/api/device/v1/heartbeat')
def heartbeat_api(payload: HeartbeatRequest):
    try:
        return success_response(payload.requestId, heartbeat_logic(payload))
    except DeviceServiceError as exc:
        return error_response(payload.requestId, exc.code, exc.message, exc.status_code)


@app.post('/api/device/v1/tasks/next')
def fetch_next_task_api(payload: BaseDeviceRequest):
    try:
        return success_response(payload.requestId, fetch_next_task_logic(payload))
    except DeviceServiceError as exc:
        return error_response(payload.requestId, exc.code, exc.message, exc.status_code)


@app.post('/api/device/v1/tasks/status')
def update_task_status_api(payload: UpdateTaskStatusRequest):
    try:
        return success_response(payload.requestId, update_task_status_logic(payload))
    except DeviceServiceError as exc:
        return error_response(payload.requestId, exc.code, exc.message, exc.status_code)


@app.post('/internal/tasks/create')
def create_task_api(
    payload: CreateTaskRequest,
    x_internal_token: str = Header(default=''),
):
    request_id = create_task_id()
    unauthorized = authorize_internal_token(x_internal_token, request_id)
    if unauthorized:
        return unauthorized

    task = store.add_task(payload)
    return success_response(request_id, {'task': map_task(task)}, 201)
