# 糖画机上位机极简联调版 v1.1

## 1. 适用范围

- 给上位机开发和联调同事
- 只保留设备真正需要对接的内容
- 当前模型：单设备、一机一任务、云端统一排队

## 2. 当前真实入口

当前设备侧已经改成独立 HTTP 路径。

基础域名：

```text
https://<云函数Url化域名>
```

完整接口：

- `POST /api/device/v1/heartbeat`
- `POST /api/device/v1/tasks/next`
- `POST /api/device/v1/tasks/status`

完整地址示例：

```text
https://<云函数Url化域名>/api/device/v1/heartbeat
https://<云函数Url化域名>/api/device/v1/tasks/next
https://<云函数Url化域名>/api/device/v1/tasks/status
```

说明：

- `<云函数Url化域名>` 由 `uniCloud` 服务空间提供
- 需要在云函数部署并启用 url 化后才能拿到真实域名

## 3. 设备只做三件事

1. 发心跳
2. 空闲时取下一单
3. 做完后回传结果

## 4. 固定值怎么填

联调阶段建议固定使用：

```text
deviceId = SM-001
deviceSecret = sm001-test-secret
```

每次请求动态生成：

```text
requestId = 自己生成
timestamp = Date.now()
```

## 5. 三个接口的调用顺序

```text
设备启动
-> POST /heartbeat
-> 空闲时 POST /tasks/next
-> 有任务则开始执行
-> 执行期间继续 POST /heartbeat
-> 完成后 POST /tasks/status
-> 切回 idle
-> 继续 POST /tasks/next
```

## 6. 通用约定

- 请求方法：`POST`
- 请求头：`Content-Type: application/json`
- 传输协议：建议 `HTTPS`

### 通用请求体字段

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "req_0001",
  "timestamp": 1770000000000
}
```

### 通用成功响应体

```json
{
  "ok": true,
  "requestId": "req_0001",
  "serverTime": 1770000000000,
  "data": {}
}
```

### 通用失败响应体

```json
{
  "ok": false,
  "requestId": "req_0001",
  "serverTime": 1770000000000,
  "errCode": "UNAUTHORIZED_DEVICE",
  "errMsg": "设备校验没有通过"
}
```

## 7. HTTP 状态码

- `200`：业务成功
- `400`：请求参数错误
- `401`：设备鉴权失败
- `404`：任务不存在或不属于当前设备
- `405`：请求方法错误，仅支持 `POST`
- `409`：任务状态冲突
- `500`：服务端异常

## 8. 心跳接口

### 地址

```text
POST /api/device/v1/heartbeat
```

### 什么时候调

- 设备启动后立即调一次
- 之后建议每 `15s` 调一次
- 空闲和忙碌时都要继续调

### 请求示例

空闲：

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "hb_0001",
  "timestamp": 1770000000000,
  "status": "idle",
  "currentTaskId": "",
  "queueCount": 0
}
```

忙碌：

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "hb_0002",
  "timestamp": 1770000010000,
  "status": "busy",
  "currentTaskId": "6829b2d9f03c123456789abc",
  "queueCount": 1
}
```

### 成功响应示例

```json
{
  "ok": true,
  "requestId": "hb_0001",
  "serverTime": 1770000000020,
  "data": {
    "serverTime": 1770000000020,
    "device": {
      "deviceId": "SM-001",
      "deviceName": "一号糖画机",
      "status": "idle",
      "isOnline": true,
      "isMaintenance": false,
      "currentTaskId": "",
      "queueCount": 0,
      "supportedTypes": ["图案商城", "文字入画"],
      "lastHeartbeatAt": 1770000000020,
      "lastFetchAt": 0
    }
  }
}
```

### 设备侧处理

- 没任务：`status = idle`，`currentTaskId = ""`
- 有任务：`status = busy`，`currentTaskId = 当前任务 ID`
- 维护中：`status = maintenance`

## 9. 取下一单接口

### 地址

```text
POST /api/device/v1/tasks/next
```

### 什么时候调

- 仅在设备空闲时调
- 建议每 `3~5s` 调一次
- 忙碌中不要调

### 请求示例

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "fetch_0001",
  "timestamp": 1770000005000
}
```

### 有任务响应示例

```json
{
  "ok": true,
  "requestId": "fetch_0001",
  "serverTime": 1770000005012,
  "data": {
    "task": {
      "taskId": "6829b2d9f03c123456789abc",
      "orderId": "6829b2d9f03c123456789001",
      "recordId": "6829b2d9f03c123456789002",
      "title": "一朵云 · 糖画",
      "type": "文字入画",
      "status": "printing",
      "deviceId": "SM-001",
      "payload": {
        "title": "一朵云 · 糖画",
        "type": "文字入画",
        "price": 26,
        "note": "一朵云",
        "text": "一朵云",
        "previewLabel": "云",
        "renderMode": "text-to-line"
      },
      "createdAt": 1770000003000,
      "assignedAt": 1770000005012,
      "finishedAt": 0,
      "failReason": ""
    },
    "device": {
      "deviceId": "SM-001",
      "deviceName": "一号糖画机",
      "status": "busy",
      "isOnline": true,
      "isMaintenance": false,
      "currentTaskId": "6829b2d9f03c123456789abc",
      "queueCount": 1,
      "supportedTypes": ["图案商城", "文字入画", "图片绘创"],
      "lastHeartbeatAt": 1770000005012,
      "lastFetchAt": 1770000005012
    }
  }
}
```

### 图片绘创任务响应示例

```json
{
  "ok": true,
  "requestId": "fetch_0004",
  "serverTime": 1770000020000,
  "data": {
    "task": {
      "taskId": "6829b2d9f03c123456789def",
      "orderId": "6829b2d9f03c123456789010",
      "recordId": "6829b2d9f03c123456789011",
      "title": "照片入糖画",
      "type": "图片绘创",
      "status": "printing",
      "deviceId": "SM-001",
      "payload": {
        "title": "照片入糖画",
        "type": "图片绘创",
        "price": 32,
        "note": "把一张照片，慢慢收成适合落糖的线稿轮廓。",
        "assetUrl": "https://xxx.bspapp.com/sugar-machine/image-art/2026/05/demo.png",
        "assetType": "image/png",
        "fileID": "cloud://space-id.xxx/demo.png",
        "previewLabel": "糖",
        "renderMode": "image-to-line"
      },
      "createdAt": 1770000018000,
      "assignedAt": 1770000020000,
      "finishedAt": 0,
      "failReason": ""
    },
    "device": {
      "deviceId": "SM-001",
      "deviceName": "一号糖画机",
      "status": "busy",
      "isOnline": true,
      "isMaintenance": false,
      "currentTaskId": "6829b2d9f03c123456789def",
      "queueCount": 1,
      "supportedTypes": ["图案商城", "文字入画", "图片绘创"],
      "lastHeartbeatAt": 1770000020000,
      "lastFetchAt": 1770000020000
    }
  }
}
```

### 无任务响应示例

```json
{
  "ok": true,
  "requestId": "fetch_0002",
  "serverTime": 1770000009000,
  "data": {
    "task": null,
    "device": {
      "deviceId": "SM-001",
      "deviceName": "一号糖画机",
      "status": "idle",
      "isOnline": true,
      "isMaintenance": false,
      "currentTaskId": "",
      "queueCount": 0,
      "supportedTypes": ["图案商城", "文字入画", "图片绘创"],
      "lastHeartbeatAt": 1770000009000,
      "lastFetchAt": 1770000009000
    }
  }
}
```

### 设备侧处理

- `task = null`：保持 `idle`，稍后继续轮询
- `task != null`：
  - 保存 `taskId`
  - 切到 `busy`
  - 开始执行
  - 后续心跳带上 `currentTaskId`

### 重要说明

- 如果设备已经有进行中任务，服务端重复返回同一条任务是正常的
- 设备侧必须按幂等处理，不能重复初始化同一任务

## 10. 回传结果接口

### 地址

```text
POST /api/device/v1/tasks/status
```

### 什么时候调

- 当前任务执行完成后立即调
- 当前任务执行失败后立即调
- 在未确认回传成功前，不要拉下一单

### 完成请求示例

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "status_0001",
  "timestamp": 1770000015000,
  "taskId": "6829b2d9f03c123456789abc",
	"status": "completed",
	"lineArtUrl": "https://xxx.bspapp.com/line-art/2026/05/demo-line.png",
	"lineArtType": "image/png"
}
```

### 失败请求示例

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "status_0002",
  "timestamp": 1770000018000,
  "taskId": "6829b2d9f03c123456789abc",
  "status": "failed",
  "failReason": "糖液温度异常"
}
```

### 成功响应示例

```json
{
  "ok": true,
  "requestId": "status_0001",
  "serverTime": 1770000015010,
  "data": {
    "taskId": "6829b2d9f03c123456789abc",
		"status": "completed",
		"lineArtUrl": "https://xxx.bspapp.com/line-art/2026/05/demo-line.png",
		"lineArtType": "image/png"
  }
}
```

### 重复回传成功响应示例

```json
{
  "ok": true,
  "requestId": "status_0001",
  "serverTime": 1770000015010,
  "data": {
    "taskId": "6829b2d9f03c123456789abc",
    "status": "completed",
		"lineArtUrl": "https://xxx.bspapp.com/line-art/2026/05/demo-line.png",
		"lineArtType": "image/png",
    "idempotent": true
  }
}
```

### 设备侧处理

- 回传成功后：
  - 清空本地 `currentTaskId`
  - 切回 `idle`
  - 开始下一轮取单
- 如果是图片绘创或文字入画，设备完成后建议同时回传：
  - `lineArtUrl`
  - `lineArtType`
- 云端会把线稿图同步写入：
  - `sugar_machine_print_tasks.lineArtUrl`
  - `sugar_machine_print_records.lineArtUrl`
- 如果超时或失败：
  - 不要丢任务
  - 保留当前 `taskId`
  - 优先重试本接口

## 11. 当前支持的 payload

### 图案商城

```json
{
  "title": "子鼠",
  "type": "图案商城",
  "price": 26,
  "note": "灵巧机敏，纳福迎新",
  "patternId": "zodiac-rat",
  "previewLabel": "鼠",
  "categoryId": "zodiac"
}
```

### 文字入画

```json
{
  "title": "一朵云 · 糖画",
  "type": "文字入画",
  "price": 26,
  "note": "一朵云",
  "text": "一朵云",
  "previewLabel": "云",
  "renderMode": "text-to-line"
}
```

### 图片绘创

```json
{
  "title": "照片入糖画",
  "type": "图片绘创",
  "price": 32,
  "note": "把一张照片，慢慢收成适合落糖的线稿轮廓。",
  "assetUrl": "https://xxx.bspapp.com/image-art/2026/05/demo.png",
  "assetType": "image/png",
  "fileID": "cloud://space-id.xxx/demo.png",
  "previewLabel": "糖",
  "renderMode": "image-to-line"
}
```

说明：

- 设备拿到 `assetUrl` 后，自行下载原图
- 设备侧负责把原图转成适合落糖的线稿
- 当前不需要额外新增设备接口

## 13. 最小测试数据

### `sugar_machine_devices`

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "deviceName": "一号糖画机",
  "status": "idle",
  "isOnline": true,
  "isMaintenance": false,
  "lastHeartbeatAt": 1770000000000,
  "lastFetchAt": 1770000000000,
  "currentTaskId": "",
  "queueCount": 0,
  "supportedTypes": ["图案商城", "文字入画", "图片绘创"],
  "createdAt": 1770000000000,
  "updatedAt": 1770000000000
}
```

### `sugar_machine_print_tasks`

只有要跳过小程序、直接联调取单时，才需要手动插这一条：

```json
{
  "userId": "test-user-001",
  "openid": "test-openid-001",
  "orderId": "test-order-001",
  "recordId": "test-record-001",
  "title": "照片入糖画",
  "type": "图片绘创",
  "status": "queued",
  "deviceId": "",
  "payload": {
    "title": "照片入糖画",
    "type": "图片绘创",
    "price": 32,
    "note": "把一张照片，慢慢收成适合落糖的线稿轮廓。",
    "assetUrl": "https://xxx.bspapp.com/sugar-machine/image-art/2026/05/demo.png",
    "assetType": "image/png",
    "fileID": "cloud://space-id.xxx/demo.png",
    "previewLabel": "糖",
    "renderMode": "image-to-line"
  },
  "assignedAt": 0,
  "finishedAt": 0,
  "failReason": "",
  "createdAt": 1770000018000,
  "updatedAt": 1770000018000
}
```

## 12. 错误速查

- `UNAUTHORIZED_DEVICE`：检查 `deviceId` / `deviceSecret`
- `TASK_NOT_FOUND`：任务不存在或不属于当前设备
- `INVALID_TASK_STATE`：任务当前不在 `printing`
- `TASK_UPDATE_CONFLICT`：任务状态发生并发冲突

## 13. 一句话版

设备侧只做三件事：发心跳、空闲时取一单、做完后回传结果。
