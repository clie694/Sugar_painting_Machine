'use strict'

// uniCloud 侧统一配置：
// 1. 小程序下单时推任务到独立设备服务
// 2. 独立设备服务完成回传后，调用 uniCloud 内部同步接口
module.exports = {
	deviceServiceBaseUrl: 'http://121.40.221.29:8000',
	deviceServiceInternalToken: 'sugar_machine_internal_2026_05_prod_9f2k',
	deviceResultSyncToken: 'sugar_machine_sync_2026_05_prod_3xr8'
}
