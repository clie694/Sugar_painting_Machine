# device-service-config

这是 `uniCloud` 侧的统一设备服务配置模块。

当前集中管理：

- `deviceServiceBaseUrl`
- `deviceServiceInternalToken`
- `deviceResultSyncToken`

## 修改方式

直接编辑：

```text
uniCloud-aliyun/cloudfunctions/common/device-service-config/index.js
```

修改完成后，重新部署至少这两个云函数：

- `uniCloud-aliyun/cloudfunctions/user-assets`
- `uniCloud-aliyun/cloudfunctions/internal-sync-task-result`

## 作用说明

- `deviceServiceBaseUrl`：小程序下单、查询设备可用性、查询排队信息时，`uniCloud` 调用的独立设备服务地址
- `deviceServiceInternalToken`：`uniCloud` 调用独立设备服务内部接口时使用的 token
- `deviceResultSyncToken`：独立设备服务回写 `uniCloud` 订单和打印记录时使用的 token
