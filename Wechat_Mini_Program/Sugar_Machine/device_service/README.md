# 设备服务骨架

这是从 `uniCloud URL 化云函数` 拆出来的第一版设备服务骨架。

当前目标不是直接替换生产，而是先把服务职责和接口边界固定下来：

- 对设备暴露稳定的 3 个接口
- 把高频轮询从 `uniCloud` 挪到常驻服务
- 默认用内存仓储跑通流程，配置后可切换到 MongoDB

## 当前包含的接口

- `POST /api/device/v1/heartbeat`
- `POST /api/device/v1/tasks/next`
- `POST /api/device/v1/tasks/status`
- `POST /internal/tasks/create`
- `GET /health`

## 当前实现特点

- 设备侧请求体和响应体，尽量保持与你现有协议一致
- 内置一台测试设备：`SM-001 / sm001-test-secret`
- 默认仓储是内存版，服务重启后数据会清空
- 现在已经支持 `memory / mongo` 两种仓储后端切换
- `internal/tasks/create` 用于后续让 `uniCloud user-assets` 在下单时主动推任务过来

## 本地启动

```bash
cd device_service
pip install -r requirements.txt
uvicorn main:app --host 0.0.0.0 --port 8000 --reload
```

健康检查：

```text
GET http://127.0.0.1:8000/health
```

默认返回会包含当前仓储类型：

```json
{
  "status": "ok",
  "storeBackend": "memory",
  "mongoEnabled": false,
  "unicloudSyncConfigured": false
}
```

## 切到 MongoDB

如果你已经准备好服务器自己的 MongoDB，可以在启动前配置这些环境变量：

```text
DEVICE_SERVICE_STORE=mongo
DEVICE_SERVICE_MONGO_URI=mongodb://127.0.0.1:27017
DEVICE_SERVICE_MONGO_DB=sugar_machine_device_service
DEVICE_SERVICE_MONGO_DEVICE_COLLECTION=sugar_machine_devices
DEVICE_SERVICE_MONGO_TASK_COLLECTION=sugar_machine_print_tasks
DEVICE_SERVICE_INTERNAL_TOKEN=your-secret-token
```

示例启动：

```bash
set DEVICE_SERVICE_STORE=mongo
set DEVICE_SERVICE_MONGO_URI=mongodb://127.0.0.1:27017
set DEVICE_SERVICE_MONGO_DB=sugar_machine_device_service
set DEVICE_SERVICE_INTERNAL_TOKEN=your-secret-token
uvicorn main:app --host 0.0.0.0 --port 8000
```

Linux 环境可改成：

```bash
export DEVICE_SERVICE_STORE=mongo
export DEVICE_SERVICE_MONGO_URI=mongodb://127.0.0.1:27017
export DEVICE_SERVICE_MONGO_DB=sugar_machine_device_service
export DEVICE_SERVICE_INTERNAL_TOKEN=your-secret-token
uvicorn main:app --host 0.0.0.0 --port 8000
```

## 配置 uniCloud 回写

设备完成回传后，如果你希望小程序订单和打印记录自动同步更新，需要在设备服务启动前配置：

```text
UNICLOUD_SYNC_URL=https://fc-mp-d0829dfd-5585-4d23-abfb-0d0df5f5644a.next.bspapp.com/api/internal/v1/task-result-sync
UNICLOUD_SYNC_TOKEN=sugar_machine_sync_2026_05_prod_3xr8
```

Linux 示例：

```bash
export UNICLOUD_SYNC_URL="https://fc-mp-d0829dfd-5585-4d23-abfb-0d0df5f5644a.next.bspapp.com/api/internal/v1/task-result-sync"
export UNICLOUD_SYNC_TOKEN="sugar_machine_sync_2026_05_prod_3xr8"
```

只有当 `/health` 返回：

```json
"unicloudSyncConfigured": true
```

时，设备回传完成后才会自动同步更新小程序订单与打印记录。

## uniCloud 侧设备服务配置

当前 `uniCloud` 侧统一配置在：

```text
uniCloud-aliyun/cloudfunctions/common/device-service-config/index.js
```

这里统一管理：

- 设备服务地址
- 设备服务内部 token
- uniCloud 回写 token

后面如果换服务器地址或换 token，只需要改这一处并重新部署相关云函数。

说明：

- 设备表和任务表默认沿用现在的名字，便于你后续理解迁移关系
- 当前服务已经支持在 `tasks/status` 成功后回写 `uniCloud` 的订单和打印记录
- 如果没有配置 `UNICLOUD_SYNC_URL` / `UNICLOUD_SYNC_TOKEN`，则设备回传会直接报配置缺失错误

## 内部建任务接口

请求头：

```text
X-Internal-Token: change-me
```

可以通过环境变量覆盖：

```text
DEVICE_SERVICE_INTERNAL_TOKEN=your-secret-token
```

请求示例：

```json
{
  "title": "照片入糖画",
  "type": "图片绘创",
  "orderId": "order_001",
  "recordId": "record_001",
  "payload": {
    "assetUrl": "https://example.com/source.png",
    "assetType": "image/png",
    "renderMode": "image-to-line"
  }
}
```

## 下一步该怎么接

第一阶段：先让服务跑起来

- 用 `device_api_demo.py` 把 `BASE_URL` 指到这台服务器
- 先验证心跳、取单、回传能否走通
- 如果只是看服务结构，先用默认 `memory` 模式最快

第二阶段：替换仓储层

- 现在这一步已经可直接使用，只需要真正提供 MongoDB 并配置环境变量
- 设备表建议独立落到新服务自己的数据库
- 任务表建议也先独立到新服务自己的数据库

第三阶段：对接正式环境配置

- 设备服务可直接参考 `device_service/.env.example` 准备环境变量
- `uniCloud` 侧统一改 `common/device-service-config/index.js`
- 每次改完配置后，记得重新部署相关云函数并重启设备服务

第四阶段：改 `uniCloud` 下单逻辑

- `user-assets.createPurchase` 里不再直接写 `sugar_machine_print_tasks`
- 改为调用新服务的 `POST /internal/tasks/create`
- 订单和打印记录仍然保留在 `uniCloud`

第五阶段：补结果回写校验

- 现在新服务已经会在 `tasks/status` 成功后调用 `uniCloud` 内部接口
- 联调时重点确认 `status`、`lineArtUrl`、`lineArtType`、`failReason` 是否都按预期写回

## 现在不要直接做的事

- 不要先把设备直接连 `uniCloud` 云数据库
- 不要先把小程序页面大改
- 不要先引入复杂消息队列

先把设备接口独立出来，后面再做数据库和同步策略收口。
