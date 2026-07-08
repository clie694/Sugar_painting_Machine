# 糖画机设备接口调用 Demo

这份文档是给上位机同事的最新版联调说明，已经按当前真实架构更新：

- 设备只对接独立设备服务
- 小程序下单后，任务会直接进入当前设备服务
- 设备完成回传后，小程序订单与打印记录会自动同步更新

## 1. 当前联调参数

```text
BASE_URL = http://121.40.221.29:8000
DEVICE_ID = SM-001
DEVICE_SECRET = sm001-test-secret
```

完整接口地址：

```text
POST {BASE_URL}/api/device/v1/heartbeat
POST {BASE_URL}/api/device/v1/tasks/next
POST {BASE_URL}/api/device/v1/tasks/status
```

说明：

- 设备侧不再调用旧的 `uniCloud URL 化设备接口`
- 设备只需要对接上面这 3 个接口
- 小程序下单成功后，任务会自动进入当前设备服务

## 2. 最短联调顺序

```text
1. 开机先调 heartbeat，上报 idle
2. 空闲时循环调 tasks/next
3. 取到 task 后开始执行
4. 执行期间继续 heartbeat，上报 busy + currentTaskId
5. 完成后调 tasks/status，status = completed
6. 失败后调 tasks/status，status = failed
```

## 3. 设备侧只要理解这两个数据来源

### 小程序给设备的原始任务数据

- 图案商城：给图案标识和预览信息
- 文字入画：给文字内容和预览信息
- 图片绘创：给 `payload.assetUrl` 原图地址

### 设备回给小程序的结果数据

- 完成后回传 `status = completed`
- `lineArtUrl` / `lineArtType` 接口字段继续保留，但当前阶段不是必填
- 失败时回 `status = failed` 和 `failReason`

## 4. curl 示例

### 4.1 心跳：空闲

```bash
curl -X POST "{BASE_URL}/api/device/v1/heartbeat" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"hb_idle_0001\",\"timestamp\":1770000000000,\"status\":\"idle\",\"currentTaskId\":\"\",\"queueCount\":0}"
```

### 4.2 取下一单

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/next" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"fetch_0001\",\"timestamp\":1770000003000}"
```

如果没有任务，返回里会是：

```json
{
  "ok": true,
  "data": {
    "task": null,
    "device": {
      "deviceId": "SM-001",
      "status": "idle"
    }
  }
}
```

如果成功取到任务，`data.task` 会包含：

```json
{
  "taskId": "5a4fe6bb0f92474fa8e3bdc3",
  "orderId": "order_xxx",
  "recordId": "record_xxx",
  "title": "照片入糖画",
  "type": "图片绘创",
  "status": "printing",
  "deviceId": "SM-001",
  "payload": {
    "assetUrl": "https://xxx/source.png",
    "assetType": "image/png",
    "renderMode": "image-to-line"
  }
}
```

说明：

- `type = 图片绘创` 时，设备下载 `payload.assetUrl` 原图
- 真正线稿由设备侧生成，不是小程序生成
- 当前阶段只要回传 `completed` 就能闭环
- 后续如果设备侧要补归档能力，仍可在 `tasks/status` 里继续带 `lineArtUrl` / `lineArtType`

### 4.3 心跳：忙碌中

```bash
curl -X POST "{BASE_URL}/api/device/v1/heartbeat" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"hb_busy_0001\",\"timestamp\":1770000006000,\"status\":\"busy\",\"currentTaskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"queueCount\":1}"
```

### 4.4 完成回传

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_ok_0001\",\"timestamp\":1770000015000,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"completed\"}"
```

回传成功后：

- 当前设备任务状态会结束
- 小程序订单会同步成 `已完成`
- 小程序打印记录会同步成 `已完成`
- 小程序当前不会展示真实线稿图

如果后续设备侧已经生成了线稿图，也可以继续使用保留字段：

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_ok_0002\",\"timestamp\":1770000015001,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"completed\",\"lineArtUrl\":\"https://xxx.bspapp.com/line-art/2026/05/demo-line.png\",\"lineArtType\":\"image/png\"}"
```

### 4.5 失败回传

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_fail_0001\",\"timestamp\":1770000018000,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"failed\",\"failReason\":\"糖液温度异常\"}"
```

## 5. Python 通路测试版

文件：`device_api_demo.py`

用途：

- 快速确认设备鉴权是否正常
- 快速确认心跳、取单、回传是否打通
- 默认按“最小闭环”示例执行，`completed` 不依赖 `lineArtUrl`
- 不适合直接作为正式生产脚本

依赖：

```bash
pip install requests
```

运行：

```bash
python device_api_demo.py
```

## 6. Python 正式骨架版

文件：`device_api_worker_skeleton.py`

用途：

- 作为上位机正式对接骨架
- 已包含轮询、忙碌心跳、原图下载、完成回传、失败回传
- 这个骨架仍按完整图片处理流程组织，适合后续正式接入，不是当前最小联调必需

上位机同事只需要补这两个函数：

- `generate_line_art(source_path, task)`
- `upload_line_art(line_art_path, task)`

默认安全开关：

```python
IMPLEMENTATION_READY = False
```

接好后再改成：

```python
IMPLEMENTATION_READY = True
```

主流程：

```text
heartbeat idle
-> fetch next task
-> download payload.assetUrl
-> generate line art
-> upload line art
-> report completed(lineArtUrl)
```

当前如果只做最小闭环，可以简化成：

```text
heartbeat idle
-> fetch next task
-> 执行本地制作流程
-> report completed
```

如果处理中抛异常，会自动：

```text
report failed(failReason)
```

## 7. 设备侧联调注意事项

- 所有接口只支持 `POST`
- `Content-Type` 必须是 `application/json`
- 空闲时再拉单，忙碌时不要拉下一单
- 任务完成前要持续心跳，避免被判 `DEVICE_HEARTBEAT_LOST`
- 当前阶段回传 `completed` 即可；如果已经生成线稿，可选带上 `lineArtUrl`
- 如果 `tasks/status` 超时或失败，不要丢任务，保留 `taskId` 重试
- `device_api_worker_skeleton.py` 默认不会自动领任务，先补完两个占位函数再打开开关
- 如果要单独验证“图片绘创”，请同时参考 `device-image-art-checklist.md`

## 8. 常见报错

- `401 UNAUTHORIZED_DEVICE`：`deviceId` 或 `deviceSecret` 不对
- `404 TASK_NOT_FOUND`：`taskId` 不存在，或不属于当前设备
- `409 INVALID_TASK_STATE`：任务已经不是 `printing`，通常是重复结束或状态串了
- `409 TASK_UPDATE_CONFLICT`：并发更新冲突，建议重试一次
- `DEVICE_HEARTBEAT_LOST`：长时间没发 `heartbeat`，设备被判离线

## 9. 可以直接发给上位机同事的话

```text
你现在只需要对接这台独立设备服务：
http://121.40.221.29:8000

设备只调 3 个接口：
1. /api/device/v1/heartbeat
2. /api/device/v1/tasks/next
3. /api/device/v1/tasks/status

小程序下单后，任务会自动进入这台服务。
设备取到任务后，当前阶段只要按最小闭环回传完成状态即可；如果是图片绘创，`payload.assetUrl` 也已经准备好，后面可以再补真实线稿生成与上传。

我们这边已经打通：
小程序下单 -> 任务进入设备服务 -> 设备取单 -> 回传完成 -> 小程序订单/打印记录同步更新。

你可以先用 device_api_demo.py 验证接口，再按需要用 device_api_worker_skeleton.py 接正式逻辑。
```
