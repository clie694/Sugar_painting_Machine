import mimetypes
import threading
import time
import traceback
from pathlib import Path
from urllib.parse import urlparse

import requests


# 当前正式联调地址：设备只对接独立设备服务，不再调用 uniCloud URL 化设备接口。
BASE_URL = 'http://121.40.221.29:8000'
DEVICE_ID = 'SM-001'
DEVICE_SECRET = 'sm001-test-secret'

POLL_INTERVAL_SECONDS = 5
HEARTBEAT_INTERVAL_SECONDS = 15
REQUEST_TIMEOUT_SECONDS = 20
IMPLEMENTATION_READY = False

WORK_DIR = Path(__file__).resolve().parent / 'device_workdir'
SOURCE_DIR = WORK_DIR / 'source'
LINE_ART_DIR = WORK_DIR / 'line_art'


def ensure_dirs() -> None:
    SOURCE_DIR.mkdir(parents=True, exist_ok=True)
    LINE_ART_DIR.mkdir(parents=True, exist_ok=True)


def now_ms() -> int:
    return int(time.time() * 1000)


def create_request_id(prefix: str) -> str:
    return f'{prefix}_{now_ms()}'


def create_base_body(request_id: str) -> dict:
    return {
        'deviceId': DEVICE_ID,
        'deviceSecret': DEVICE_SECRET,
        'requestId': request_id,
        'timestamp': now_ms(),
    }


def post(path: str, body: dict) -> dict:
    response = requests.post(
        f'{BASE_URL}{path}',
        json=body,
        headers={'Content-Type': 'application/json'},
        timeout=REQUEST_TIMEOUT_SECONDS,
    )
    response.raise_for_status()
    result = response.json()
    if not result.get('ok'):
        raise RuntimeError(result.get('errMsg') or 'request failed')
    return result.get('data') or {}


def heartbeat(status: str, current_task_id: str = '', queue_count: int = 0) -> dict:
    return post('/api/device/v1/heartbeat', {
        **create_base_body(create_request_id(f'hb_{status}')),
        'status': status,
        'currentTaskId': current_task_id,
        'queueCount': queue_count,
    })


def fetch_next_task() -> dict:
    return post('/api/device/v1/tasks/next', create_base_body(create_request_id('fetch')))


def report_completed(task_id: str, line_art_url: str = '', line_art_type: str = '') -> dict:
    body = {
        **create_base_body(create_request_id('done')),
        'taskId': task_id,
        'status': 'completed',
    }

    if line_art_url:
        body['lineArtUrl'] = line_art_url
    if line_art_type:
        body['lineArtType'] = line_art_type

    return post('/api/device/v1/tasks/status', body)


def report_failed(task_id: str, fail_reason: str) -> dict:
    return post('/api/device/v1/tasks/status', {
        **create_base_body(create_request_id('fail')),
        'taskId': task_id,
        'status': 'failed',
        'failReason': fail_reason,
    })


def get_file_suffix_from_url(url: str) -> str:
    path = urlparse(url).path or ''
    suffix = Path(path).suffix.lower()
    return suffix if suffix else '.png'


def detect_mime_type(file_path: Path) -> str:
    mime_type, _ = mimetypes.guess_type(str(file_path))
    return mime_type or 'image/png'


def download_source_image(asset_url: str, task_id: str) -> Path:
    suffix = get_file_suffix_from_url(asset_url)
    target_path = SOURCE_DIR / f'{task_id}{suffix}'

    with requests.get(asset_url, stream=True, timeout=REQUEST_TIMEOUT_SECONDS) as response:
        response.raise_for_status()
        with target_path.open('wb') as file_obj:
            for chunk in response.iter_content(chunk_size=8192):
                if chunk:
                    file_obj.write(chunk)

    return target_path


def generate_line_art(source_path: Path, task: dict) -> Path:
    raise NotImplementedError(
        '请在 generate_line_art() 中接入你们本地的图片转线稿逻辑，并返回线稿文件路径'
    )


def upload_line_art(line_art_path: Path, task: dict) -> str:
    raise NotImplementedError(
        '请在 upload_line_art() 中把线稿文件上传到可公网访问的地址，并返回 lineArtUrl'
    )


class BusyHeartbeat:
    def __init__(self, task_id: str):
        self.task_id = task_id
        self._stop_event = threading.Event()
        self._thread = threading.Thread(target=self._run, daemon=True)

    def start(self) -> None:
        heartbeat('busy', self.task_id, 1)
        self._thread.start()

    def stop(self) -> None:
        self._stop_event.set()
        self._thread.join(timeout=1)

    def _run(self) -> None:
        while not self._stop_event.wait(HEARTBEAT_INTERVAL_SECONDS):
            try:
                heartbeat('busy', self.task_id, 1)
            except Exception as exc:
                print(f'[warn] busy heartbeat failed: {exc}')


def normalize_fail_reason(error: Exception) -> str:
    message = str(error).strip() or error.__class__.__name__
    return message[:120]


def process_task(task: dict) -> None:
    task_id = task['taskId']
    payload = task.get('payload') or {}
    asset_url = payload.get('assetUrl', '')

    if task.get('type') == '图片绘创' and not asset_url:
        raise RuntimeError('图片绘创任务缺少 assetUrl')

    busy_heartbeat = BusyHeartbeat(task_id)
    busy_heartbeat.start()

    try:
        # 当前骨架仍按完整图片处理流程组织，适合后续正式接入。
        source_path = download_source_image(asset_url, task_id) if asset_url else None
        line_art_path = generate_line_art(source_path, task)
        line_art_url = upload_line_art(line_art_path, task)
        line_art_type = detect_mime_type(line_art_path)
        report_completed(task_id, line_art_url, line_art_type)
        print(f'[done] task completed: {task_id}')
    except Exception as exc:
        traceback.print_exc()
        fail_reason = normalize_fail_reason(exc)
        report_failed(task_id, fail_reason)
        print(f'[fail] task failed: {task_id} -> {fail_reason}')
    finally:
        busy_heartbeat.stop()


def run_forever() -> None:
    ensure_dirs()

    if not IMPLEMENTATION_READY:
        print('IMPLEMENTATION_READY = False，当前仅提供骨架，不会自动领任务。')
        print('请先补完 generate_line_art() 和 upload_line_art()，再改为 True。')
        return

    print(f'[start] device worker started: {BASE_URL}')

    while True:
        try:
            heartbeat('idle', '', 0)
            next_result = fetch_next_task()
            task = next_result.get('task')
            if not task:
                print('[idle] no task, keep polling')
                time.sleep(POLL_INTERVAL_SECONDS)
                continue

            print(f"[task] claimed: {task['taskId']} | type={task.get('type', '')} | title={task.get('title', '')}")
            process_task(task)
        except KeyboardInterrupt:
            print('\n[stop] device worker stopped by user')
            break
        except Exception as exc:
            print(f'[error] loop failed: {exc}')
            time.sleep(POLL_INTERVAL_SECONDS)


if __name__ == '__main__':
    run_forever()
