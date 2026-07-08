import time
import requests


# 当前正式联调地址：设备只对接独立设备服务，不再调用 uniCloud URL 化设备接口。
BASE_URL = 'http://121.40.221.29:8000'
DEVICE_ID = 'SM-001'
DEVICE_SECRET = 'sm001-test-secret'


def create_base_body(request_id: str) -> dict:
    return {
        'deviceId': DEVICE_ID,
        'deviceSecret': DEVICE_SECRET,
        'requestId': request_id,
        'timestamp': int(time.time() * 1000),
    }


def post(path: str, body: dict) -> dict:
    response = requests.post(
        f'{BASE_URL}{path}',
        json=body,
        headers={'Content-Type': 'application/json'},
        timeout=15,
    )
    response.raise_for_status()
    result = response.json()

    if not result.get('ok'):
        raise RuntimeError(result.get('errMsg') or 'request failed')

    return result.get('data') or {}


def heartbeat_idle() -> dict:
    return post('/api/device/v1/heartbeat', {
        **create_base_body(f'hb_idle_{int(time.time() * 1000)}'),
        'status': 'idle',
        'currentTaskId': '',
        'queueCount': 0,
    })


def heartbeat_busy(task_id: str) -> dict:
    return post('/api/device/v1/heartbeat', {
        **create_base_body(f'hb_busy_{int(time.time() * 1000)}'),
        'status': 'busy',
        'currentTaskId': task_id,
        'queueCount': 1,
    })


def fetch_next_task() -> dict:
    return post('/api/device/v1/tasks/next', create_base_body(f'fetch_{int(time.time() * 1000)}'))


def report_completed(task_id: str, line_art_url: str = '', line_art_type: str = '') -> dict:
    body = {
        **create_base_body(f'done_{int(time.time() * 1000)}'),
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
        **create_base_body(f'fail_{int(time.time() * 1000)}'),
        'taskId': task_id,
        'status': 'failed',
        'failReason': fail_reason,
    })


def run_demo() -> None:
    print('device demo base url:', BASE_URL)
    print('1) heartbeat idle')
    idle_res = heartbeat_idle()
    print(idle_res)

    print('2) fetch next task')
    next_res = fetch_next_task()
    print(next_res)

    task = next_res.get('task')
    if not task:
        print('no task now, poll again later')
        return

    task_id = task['taskId']
    print(f'3) task claimed: {task_id}')

    print('4) heartbeat busy')
    busy_res = heartbeat_busy(task_id)
    print(busy_res)

    if task.get('type') == '图片绘创':
        payload = task.get('payload') or {}
        print('download source image from:', payload.get('assetUrl', ''))
        print('真实线稿可以后续再接，当前阶段直接 report_completed() 也能闭环')

    print('5) report completed')
    done_res = report_completed(task_id)
    print(done_res)


if __name__ == '__main__':
    try:
        run_demo()
    except Exception as exc:
        print('request failed:', exc)
