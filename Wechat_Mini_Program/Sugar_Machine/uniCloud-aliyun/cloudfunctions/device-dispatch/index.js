'use strict'

const { handleAction } = require('device-dispatch-core')

exports.main = async (event) => {
	const action = event.action || ''

	try {
		return {
			ok: true,
			data: await handleAction(action, event)
		}
	} catch (error) {
		return {
			ok: false,
			errCode: error.code || 'DEVICE_DISPATCH_FAILED',
			errMsg: error.message || '设备任务调度暂时没有成功'
		}
	}
}
