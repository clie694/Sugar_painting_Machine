# 图片绘创专项联调 Checklist

这份清单只用于“图片绘创”任务联调。

目标是确认下面这条链路真实打通：

```text
小程序上传原图 -> 创建设备任务 -> 上位机取到任务 -> 下载原图 -> 可选生成线稿 -> 回传 completed -> 小程序打印记录更新为已完成
```

## 1. 联调参数

```text
BASE_URL = http://121.40.221.29:8000
DEVICE_ID = SM-001
DEVICE_SECRET = sm001-test-secret
```

设备接口：

```text
POST /api/device/v1/heartbeat
POST /api/device/v1/tasks/next
POST /api/device/v1/tasks/status
```

## 2. 本次联调要重点确认的字段

上位机取任务后，重点看这些字段：

- `task.type` 必须是 `图片绘创`
- `task.payload.assetUrl` 必须是真实可下载的原图地址
- `task.payload.assetType` 一般是 `image/png` 或 `image/jpeg`
- `task.payload.renderMode` 当前固定为 `image-to-line`

上位机回传完成后，最少带上这些字段：

- `taskId`
- `status = completed`

如果后续要把线稿归档能力补回来，可选再带上：

- `lineArtUrl`
- `lineArtType`

如果失败，至少带上：

- `taskId`
- `status = failed`
- `failReason`

## 3. 联调前检查

开始前先确认：

1. 设备已经能正常调用 `heartbeat`
2. 设备空闲时可以正常调用 `tasks/next`
3. 上位机已经具备下载 `payload.assetUrl` 的能力
4. 小程序当前登录态正常，可以真机进入“图片绘创”页面下单

如果暂时还没接“线稿生成 / 上传”，也可以先做当前推荐的最小闭环验证：

- 先只回 `status = completed`
- 先验证回传后小程序订单和打印记录能否同步完成

## 4. 最短联调步骤

### 第一步：设备先发空闲心跳

请求：

```bash
curl -X POST "{BASE_URL}/api/device/v1/heartbeat" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"hb_image_idle_0001\",\"timestamp\":1770000100000,\"status\":\"idle\",\"currentTaskId\":\"\",\"queueCount\":0}"
```

### 第二步：小程序真机走一单图片绘创

操作路径：

```text
图片绘创 -> 选择 jpg/png 图片 -> 开始绘创 -> 开始制作
```

这一步小程序会自动：

- 上传原图
- 创建订单
- 创建打印记录
- 把图片绘创任务推到设备服务

### 第三步：上位机取任务

请求：

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/next" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"fetch_image_0001\",\"timestamp\":1770000103000}"
```

成功标准：

- `data.task` 不为 `null`
- `data.task.type = 图片绘创`
- `data.task.payload.assetUrl` 存在

任务示例：

```json
{
  "taskId": "5a4fe6bb0f92474fa8e3bdc3",
  "title": "照片入糖画",
  "type": "图片绘创",
  "payload": {
    "assetUrl": "https://xxx/source.png",
    "assetType": "image/png",
    "renderMode": "image-to-line"
  }
}
```

### 第四步：下载原图，按需要决定是否生成线稿

当前推荐最小动作：

1. 下载 `payload.assetUrl`
2. 完成你们本地制作流程
3. 调 `tasks/status` 回 `completed`

如果后续要补完整线稿归档，再追加：

- 小程序当前页面里展示的只是原图预览，不是最终线稿
- 设备侧可自行生成真实线稿图
- 设备侧可把线稿上传到公网地址，并在回传时附带 `lineArtUrl`

### 第五步：处理期间继续发忙碌心跳

请求：

```bash
curl -X POST "{BASE_URL}/api/device/v1/heartbeat" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"hb_image_busy_0001\",\"timestamp\":1770000106000,\"status\":\"busy\",\"currentTaskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"queueCount\":1}"
```

### 第六步：回传完成结果

请求：

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_image_ok_0001\",\"timestamp\":1770000115000,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"completed\"}"
```

如果后续要补线稿归档，也可以继续这样回：

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_image_ok_0002\",\"timestamp\":1770000115001,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"completed\",\"lineArtUrl\":\"https://xxx.example.com/line-art/demo-line.png\",\"lineArtType\":\"image/png\"}"
```

### 第七步：小程序侧验收

到小程序“打印记录”页确认：

1. 这条记录状态变成 `已完成`
2. 记录里不再展示真实线稿图
3. 如任务失败，仍可显示 `failReason`

如需再看订单侧，也可确认订单状态是否同步成完成。

## 5. 通过标准

以下 4 条全部满足，才算图片绘创当前阶段闭环通过：

1. 小程序图片绘创下单成功
2. 上位机成功取到 `type = 图片绘创` 的任务
3. 上位机成功回传 `completed`
4. 小程序打印记录成功更新为 `已完成`

## 6. 失败回传示例

如果原图下载失败、线稿生成失败、线稿上传失败，都请明确回传失败，不要让任务停在中间状态。

请求：

```bash
curl -X POST "{BASE_URL}/api/device/v1/tasks/status" \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"{DEVICE_ID}\",\"deviceSecret\":\"{DEVICE_SECRET}\",\"requestId\":\"status_image_fail_0001\",\"timestamp\":1770000118000,\"taskId\":\"5a4fe6bb0f92474fa8e3bdc3\",\"status\":\"failed\",\"failReason\":\"线稿上传失败\"}"
```

建议 `failReason` 尽量写清楚真实原因，便于联调排查。

## 7. 常见排查点

- `tasks/next` 一直拿不到任务：先确认设备刚发过 `heartbeat`，且小程序这一单已经成功创建
- `assetUrl` 下载失败：先确认地址是否可外网访问，是否已过期
- 回传 `completed` 后小程序没更新：先确认 `taskId` 正确，再确认设备服务的 `UNICLOUD_SYNC_URL` / `UNICLOUD_SYNC_TOKEN` 已正确配置
- 如果后续补了 `lineArtUrl`，当前小程序也不会展示它，这是预期行为
- 任务处理中断：保留 `taskId`，不要直接丢任务，优先重试 `tasks/status`

## 8. 建议一起发给上位机的文件

- `device_api_demo.py`
- `device_api_worker_skeleton.py`
- `device-api-demo.md`
- `device-image-art-checklist.md`
