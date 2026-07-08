# 糖画机联调与排队协议 v1.2

## 1. 适用范围

- 对接角色：上位机开发、后端开发、小程序联调人员
- 当前部署模型：单设备、一机一任务、云端统一排队
- 当前设备联调支持的任务类型：`图案商城`、`文字入画`、`图片绘创`

## 2. 协议目标

- 设备通过 HTTP 独立路径稳定维持在线状态
- 设备空闲时能够从云端队列中领取下一条任务
- 设备完成或失败后能够准确回传结果
- 小程序能够展示全局排队信息，并在下单前完成设备可用性校验
- 重复请求、网络抖动、重试场景下不产生重复派单和状态错乱

## 3. 总体架构

### 3.1 队列原则

- 所有待执行任务统一保存在云端 `sugar_machine_print_tasks`
- 设备侧不维护本地多任务队列
- 单设备模型下，设备同一时刻只处理一条 `printing` 任务
- 小程序里显示的“前面多少单 / 预计多少分钟”均以云端任务队列为准

### 3.2 角色职责

- 小程序：发起下单、检查设备可用性、读取排队信息
- 云端：创建订单/记录/任务、维护设备状态、派发任务、更新结果
- 上位机：发送心跳、拉取下一任务、回传完成或失败结果

## 4. 当前真实入口

### 4.1 设备侧真实 HTTP 入口

设备侧当前已经改成独立 HTTP 路径，基础域名为：

```text
https://<云函数Url化域名>
```

当前设备侧接口：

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

- `<云函数Url化域名>` 由当前 `uniCloud` 服务空间提供
- 需在 3 个设备云函数部署并启用 url 化后，才能拿到真实可访问地址

### 4.2 设备侧内部实现映射

当前 3 条 HTTP 路径分别映射到 3 个独立云函数：

- `device-heartbeat` -> `/api/device/v1/heartbeat`
- `device-fetch-next-task` -> `/api/device/v1/tasks/next`
- `device-update-task-status` -> `/api/device/v1/tasks/status`

设备调度核心逻辑沉淀在公共模块 `device-dispatch-core` 中。

另外保留一个内部云函数入口：

- `device-dispatch`

用途：

- 便于项目内部继续以 `uniCloud.callFunction` 的方式调试
- 不作为上位机首选对接入口

### 4.3 小程序业务侧入口

小程序侧仍使用 `uniCloud.callFunction` 调用：

- 云函数：`user-assets`
- 用于设备可用性检查、创建订单、读取排队信息

## 5. 端到端流程

### 5.1 小程序下单与入队流程

```text
1. 用户在小程序选择图案商城或文字入画
2. 小程序调用 user-assets.checkServiceAvailability 检查设备可用性
3. 如果设备可用，小程序调用 user-assets.createPurchase 创建订单
4. 云端写入：order、print_record、print_task
5. print_task 初始状态为 queued
6. 首页排队数据通过 queued + printing 统计展示
```

### 5.2 设备上线与待机流程

```text
1. 设备启动
2. 调用 POST /api/device/v1/heartbeat，上报 idle
3. 设备空闲时轮询 POST /api/device/v1/tasks/next
4. 若无任务，保持 idle 并继续轮询
```

### 5.3 设备取单与执行流程

```text
1. 设备空闲时调用 POST /api/device/v1/tasks/next
2. 云端返回最早的一条 queued 任务，并原子改为 printing
3. 云端同步更新订单、打印记录、设备状态
4. 设备开始执行任务
5. 执行期间继续发送 POST /api/device/v1/heartbeat，状态为 busy
```

### 5.4 任务完成或失败流程

```text
1. 设备完成后调用 POST /api/device/v1/tasks/status，status = completed
2. 或设备失败后调用 POST /api/device/v1/tasks/status，status = failed
3. 云端更新 print_task、order、print_record 状态
4. 云端清空设备 currentTaskId，设备回到 idle
5. 设备恢复下一轮 POST /api/device/v1/tasks/next 轮询
```

## 6. 状态定义

### 6.1 设备状态

- `idle`：空闲，可接新任务
- `busy`：正在制作
- `maintenance`：维护中，不派单
- `offline`：离线，由服务端根据心跳超时推断

### 6.2 任务状态

- `queued`：排队中
- `printing`：设备已领取，正在制作
- `completed`：制作完成
- `failed`：制作失败

### 6.3 小程序展示状态

- `待制作`
- `制作中`
- `已完成`
- `制作失败`

### 6.4 状态联动关系

- `print_task = queued` 时，订单初始状态为 `待制作`
- `print_task = printing` 时，订单和打印记录状态同步为 `制作中`
- `print_task = completed` 时，订单和打印记录状态同步为 `已完成`
- `print_task = failed` 时，订单和打印记录状态同步为 `制作失败`

## 7. 设备侧公共约定

### 7.1 请求方式

- 请求方法：`POST`
- `Content-Type`：`application/json`
- 传输协议：建议 `HTTPS`

### 7.2 设备侧通用请求体字段

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "req_0001",
  "timestamp": 1770000000000
}
```

说明：

- `deviceId`：设备唯一标识
- `deviceSecret`：设备明文密钥，当前阶段用于联调
- `requestId`：建议设备侧自生成唯一请求编号
- `timestamp`：建议传当前毫秒时间戳

### 7.3 设备侧统一响应结构

成功：

```json
{
  "ok": true,
  "requestId": "req_0001",
  "serverTime": 1770000000000,
  "data": {}
}
```

失败：

```json
{
  "ok": false,
  "requestId": "req_0001",
  "serverTime": 1770000000000,
  "errCode": "UNAUTHORIZED_DEVICE",
  "errMsg": "设备校验没有通过"
}
```

### 7.4 设备侧 HTTP 状态码

- `200`：业务成功
- `400`：请求参数错误
- `401`：设备鉴权失败
- `404`：任务不存在或不属于当前设备
- `405`：请求方法错误，仅支持 `POST`
- `409`：任务状态冲突
- `500`：服务端异常

### 7.5 当前设备侧错误码

- `UNAUTHORIZED_DEVICE`：设备身份信息缺失或校验失败
- `INVALID_TASK_STATUS`：回传状态不是 `completed` 或 `failed`
- `INVALID_TASK_ID`：缺少 `taskId`
- `TASK_NOT_FOUND`：当前设备找不到对应任务
- `INVALID_TASK_STATE`：任务当前不在 `printing` 状态
- `TASK_UPDATE_CONFLICT`：任务状态被并发修改
- `INVALID_HTTP_BODY`：HTTP 请求体不是合法 JSON
- `METHOD_NOT_ALLOWED`：当前接口仅支持 `POST`

## 8. 设备侧接口定义

## 8.1 心跳接口

### 地址

```text
POST /api/device/v1/heartbeat
```

### 调用时机

- 设备启动后立即调用一次
- 之后建议每 `15s` 调用一次
- 无论空闲还是忙碌都要继续发送

### 请求参数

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

字段说明：

- `status`：可传 `idle`、`busy`、`maintenance`
- `currentTaskId`：当前执行任务 ID，没有任务时传空字符串
- `queueCount`：当前设备本地排队数；当前单设备单任务场景可传 `0` 或 `1`

### 成功响应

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

### 失败响应

```json
{
  "ok": false,
  "requestId": "hb_0001",
  "serverTime": 1770000000020,
  "errCode": "UNAUTHORIZED_DEVICE",
  "errMsg": "设备校验没有通过"
}
```

### 处理规则

- `status` 不传时，云端会根据 `currentTaskId` 自动推断为 `busy` 或 `idle`
- 云端会更新 `isOnline`、`isMaintenance`、`lastHeartbeatAt`、`currentTaskId`、`queueCount`
- 心跳接口不负责派单

## 8.2 拉取下一任务接口

### 地址

```text
POST /api/device/v1/tasks/next
```

### 调用时机

- 仅在设备空闲时调用
- 建议每 `3~5s` 轮询一次
- 忙碌中不要调用

### 请求参数

```json
{
  "deviceId": "SM-001",
  "deviceSecret": "sm001-test-secret",
  "requestId": "fetch_0001",
  "timestamp": 1770000005000
}
```

### 成功响应：有任务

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
      "title": "子鼠",
      "type": "图案商城",
      "status": "printing",
      "deviceId": "SM-001",
      "payload": {
        "title": "子鼠",
        "type": "图案商城",
        "price": 26,
        "note": "灵巧机敏，纳福迎新",
        "patternId": "zodiac-rat",
        "previewLabel": "鼠",
        "categoryId": "zodiac"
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

### 成功响应：图片绘创任务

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

### 成功响应：无任务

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

### 成功响应：维护中不派单

```json
{
  "ok": true,
  "requestId": "fetch_0003",
  "serverTime": 1770000012000,
  "data": {
    "task": null,
    "message": "设备处于维护中，暂不派单",
    "device": {
      "deviceId": "SM-001",
      "deviceName": "一号糖画机",
      "status": "maintenance",
      "isOnline": true,
      "isMaintenance": true,
      "currentTaskId": "",
      "queueCount": 0,
      "supportedTypes": ["图案商城", "文字入画", "图片绘创"],
      "lastHeartbeatAt": 1770000012000,
      "lastFetchAt": 1770000012000
    }
  }
}
```

### 失败响应

```json
{
  "ok": false,
  "requestId": "fetch_0001",
  "serverTime": 1770000005012,
  "errCode": "UNAUTHORIZED_DEVICE",
  "errMsg": "设备校验没有通过"
}
```

### 处理规则

- 如果设备已有进行中的 `printing` 任务，云端会把同一条任务返回回来，保证幂等
- 如果设备没有进行中任务，云端会从 `queued` 中按 `createdAt ASC` 取最早的一条
- 派单成功时，云端会把任务更新为 `printing`
- 派单成功后，云端同步更新：
  - `print_task.status = printing`
  - `print_task.deviceId = 当前设备`
  - `print_task.assignedAt = now`
  - `device.currentTaskId = taskId`
  - `device.status = busy`
  - `order.status = 制作中`
  - `print_record.status = 制作中`

## 8.3 回传任务结果接口

### 地址

```text
POST /api/device/v1/tasks/status
```

### 调用时机

- 当前任务执行成功后立即回传
- 当前任务执行失败后立即回传
- 在未确认回传成功前，不要领取下一条任务

### 请求参数：成功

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

### 请求参数：失败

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

### 成功响应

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

### 成功响应：幂等重复回传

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

### 失败响应

```json
{
  "ok": false,
  "requestId": "status_0001",
  "serverTime": 1770000015010,
  "errCode": "TASK_UPDATE_CONFLICT",
  "errMsg": "任务状态更新冲突，请稍后重试"
}
```

### 处理规则

- 仅允许：
  - `printing -> completed`
  - `printing -> failed`
- 如果同一结果被重复回传，云端会返回 `idempotent: true`
- 设备完成后如果已经生成线稿，建议同时回传 `lineArtUrl` 和 `lineArtType`
- 回传成功后，云端同步更新：
  - `print_task.status`
  - `print_task.finishedAt`
  - `print_task.failReason`
  - `print_task.lineArtUrl`
  - `print_task.lineArtType`
  - `device.currentTaskId = ''`
  - `device.status = idle` 或 `maintenance`
  - `order.status = 已完成 / 制作失败`
  - `print_record.status = 已完成 / 制作失败`
  - `print_record.lineArtUrl`
  - `print_record.lineArtType`

## 9. 小程序侧接口定义

## 9.1 设备可用性检查

### 接口标识

- 云函数：`user-assets`
- `action`：`checkServiceAvailability`

### 调用用途

- 小程序下单前检查是否存在可用设备
- 当前用户提示统一使用 `message`
- 排查时使用 `reasonCode` 与 `detailMessage`

### 请求参数

```json
{
  "action": "checkServiceAvailability",
  "userId": "user_001",
  "sessionToken": "session_xxx",
  "orderType": "文字入画"
}
```

### 成功响应：可用

```json
{
  "ok": true,
  "data": {
    "availability": {
      "available": true,
      "message": "",
      "deviceCount": 1,
      "queueInfo": {
        "count": 2,
        "minutes": 6
      }
    }
  }
}
```

### 成功响应：不可用

```json
{
  "ok": true,
  "data": {
    "availability": {
      "available": false,
      "message": "糖画机正在小憩，稍后再来看看",
      "reasonCode": "DEVICE_OFFLINE",
      "detailMessage": "糖画机还没有连上线，请稍后再试",
      "deviceCount": 0,
      "queueInfo": {
        "count": 2,
        "minutes": 6
      }
    }
  }
}
```

### `reasonCode` 定义

- `DEVICE_NOT_CONFIGURED`：还没有配置支持该类型的设备
- `DEVICE_MAINTENANCE`：设备处于维护中
- `DEVICE_OFFLINE`：设备未上线
- `DEVICE_HEARTBEAT_LOST`：设备心跳超时

## 9.2 全局排队信息查询

### 接口标识

- 云函数：`user-assets`
- `action`：`getQueueInfo`

### 请求参数

```json
{
  "action": "getQueueInfo",
  "userId": "user_001",
  "sessionToken": "session_xxx"
}
```

### 成功响应

```json
{
  "ok": true,
  "data": {
    "queueInfo": {
      "count": 3,
      "minutes": 9
    }
  }
}
```

### 计算规则

- `count = queued + printing`
- `minutes = count * 3`

## 10. 任务载荷定义

说明：

- `task.payload` 是设备侧最终收到的执行载荷
- 客户端下单时可以通过内部扩展字段传递业务数据
- 云端写入 `print_task.payload` 时，必须整理为可直接供设备消费的结构

## 10.1 图案商城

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

## 10.2 文字入画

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

## 10.3 图片绘创

当前图片绘创采用“原图上传到云存储，再由设备下载原图自行处理线稿”的方案。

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

- `assetUrl`：设备真正下载原图使用的地址
- `assetType`：原图 MIME 类型，如 `image/png`、`image/jpeg`
- `fileID`：云存储文件标识，便于后续排查或重取地址
- `renderMode = image-to-line`：表示设备侧自行完成图片转线稿

## 11. 轮询与重试建议

### 11.1 推荐轮询频率

- `POST /api/device/v1/heartbeat`：每 `15s`
- `POST /api/device/v1/tasks/next`：仅在空闲时每 `3~5s`
- `POST /api/device/v1/tasks/status`：任务结束后立即调用

### 11.2 本地状态机建议

设备本地至少维护以下状态：

- `deviceStatus`
- `currentTaskId`
- `currentTask`
- `lastHeartbeatAt`
- `lastTaskStatusReportAt`

推荐状态流转：

```text
idle -> fetchNextTask -> busy -> updateTaskStatus -> idle
```

### 11.3 重试建议

- 心跳失败：记录日志，下一周期继续发送，不要立刻清空本地任务状态
- 拉任务失败：保持 `idle`，下个轮询周期重试
- 拉任务成功后程序异常：保留 `currentTaskId`，重启后先发心跳，再尝试重新拉取
- 回传结果失败：保留当前 `taskId`，优先重试 `POST /api/device/v1/tasks/status`
- 已确认正在执行同一 `taskId` 时，如果再次拉到同一任务，应视为正常幂等场景

## 12. 联调检查清单

- `deviceId` / `deviceSecret` 已配置正确
- 设备能够连续收到 `heartbeat` 成功响应
- 设备空闲时能够拿到 `task`
- 拿到 `task` 后本地状态能切到 `busy`
- 忙碌期间 `heartbeat.currentTaskId` 正确
- 完成后能成功回传 `completed`
- 失败后能成功回传 `failed`
- 回传成功后设备能重新回到 `idle`
- 不会在忙碌中继续领取新任务
- 重复请求不会造成重复执行

## 13. 最小测试数据配置

下面这组数据适合你先在真机上把一整条链路跑通。

### 13.1 `sugar_machine_devices` 示例数据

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

关键点：

- `isOnline` 必须是 `true`
- `isMaintenance` 必须是 `false`
- `supportedTypes` 必须包含 `图片绘创`
- 首次联调时 `status` 建议直接设成 `idle`

### 13.2 `sugar_machine_print_tasks` 图片绘创示例数据

说明：正常情况下，这条记录应由小程序下单后自动生成。只有在你想跳过小程序、直接联调设备取单时，才需要手动插入。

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

关键点：

- `status` 必须是 `queued`
- `deviceId` 必须是空字符串，设备才能成功领取
- `payload.assetUrl` 必须是真实可下载的图片地址
- `payload.assetType` 建议与原图格式一致，如 `image/png` 或 `image/jpeg`

### 13.3 真机一试就能通的最短顺序

1. 先确认 `sugar_machine_devices` 有一条上面的设备记录
2. 设备表里的 `supportedTypes` 包含 `图片绘创`
3. 重新部署最新 `user-assets`
4. 真机在小程序里走“图片绘创 -> 选择图片 -> 开始制作”
5. 小程序会自动上传图片并创建 `print_task`
6. 上位机调用 `POST /api/device/v1/tasks/next`，应能取到图片绘创任务
7. 上位机按 `payload.assetUrl` 下载原图并自行转线稿
8. 完成后调用 `POST /api/device/v1/tasks/status`

## 14. 当前联调固定值建议

```text
deviceId = SM-001
deviceSecret = sm001-test-secret
```

每次请求动态字段：

```text
requestId = 设备侧自行生成
timestamp = Date.now()
```

状态字段填写规则：

```text
空闲心跳：status = idle, currentTaskId = ""
忙碌心跳：status = busy, currentTaskId = fetchNextTask 返回的 taskId
结果回传：taskId = fetchNextTask 返回的 taskId, status = completed / failed
```

## 15. 一句话总结

- 小程序负责下单和看排队
- 云端负责统一排队、派单和状态联动
- 上位机只做三件事：发心跳、取下一单、回传结果
- 单设备单任务，不做本地多任务队列
