'use strict'

const deviceServiceConfig = require('device-service-config')

const db = uniCloud.database()
const dbCmd = db.command
const usersCollection = db.collection('sugar_machine_users')
const ordersCollection = db.collection('sugar_machine_orders')
const printRecordsCollection = db.collection('sugar_machine_print_records')
const couponsCollection = db.collection('sugar_machine_coupons')
const printTasksCollection = db.collection('sugar_machine_print_tasks')
const devicesCollection = db.collection('sugar_machine_devices')

const AVG_PRINT_MINUTES = 3
const HEARTBEAT_EXPIRE_MS = 2 * 60 * 1000
const DEVICE_SERVICE_BASE_URL = String(deviceServiceConfig.deviceServiceBaseUrl || '').replace(/\/$/, '')
const DEVICE_SERVICE_INTERNAL_TOKEN = String(deviceServiceConfig.deviceServiceInternalToken || '')
const DEVICE_SERVICE_TIMEOUT_MS = 8000

const DEFAULT_COUPONS = [
	{
		title: '初见礼遇',
		desc: '满 20 元可用',
		amount: 5,
		expireAt: '2026-12-31',
		status: '可用'
	},
	{
		title: '周末甜意',
		desc: '文字入画专享',
		amount: 8,
		expireAt: '2026-10-31',
		status: '可用'
	}
]

function pad(value) {
	return value < 10 ? `0${value}` : `${value}`
}

function formatTime(timestamp) {
	const date = new Date(timestamp)
	return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())} ${pad(date.getHours())}:${pad(date.getMinutes())}`
}

function createError(code, message) {
	const error = new Error(message)
	error.code = code
	return error
}

function shouldUseRemoteTaskService() {
	return !!(DEVICE_SERVICE_BASE_URL && DEVICE_SERVICE_INTERNAL_TOKEN)
}

function isNonEmptyString(value) {
	return typeof value === 'string' && value.trim() !== ''
}

function getRawTaskPayload(payload = {}) {
	return payload.taskPayload && typeof payload.taskPayload === 'object' && !Array.isArray(payload.taskPayload)
		? payload.taskPayload
		: {}
}

function validatePurchasePayload(payload = {}) {
	if (!isNonEmptyString(payload.title) || !isNonEmptyString(payload.type)) {
		throw createError('INVALID_PAYLOAD', '订单信息不完整，暂时无法创建')
	}

	const taskPayload = getRawTaskPayload(payload)

	switch (payload.type) {
		case '图案商城':
			if (!isNonEmptyString(taskPayload.patternId) || !isNonEmptyString(taskPayload.previewLabel) || !isNonEmptyString(taskPayload.categoryId)) {
				throw createError('INVALID_PAYLOAD', '图案商城任务缺少必要字段，暂时无法创建')
			}
			break
		case '文字入画':
			if (!isNonEmptyString(taskPayload.text) || !isNonEmptyString(taskPayload.previewLabel)) {
				throw createError('INVALID_PAYLOAD', '文字入画任务缺少必要字段，暂时无法创建')
			}
			break
		case '图片绘创':
			if (!isNonEmptyString(taskPayload.assetUrl) || !isNonEmptyString(taskPayload.assetType)) {
				throw createError('INVALID_PAYLOAD', '图片绘创任务缺少原图地址，暂时无法创建')
			}
			break
		default:
			throw createError('UNSUPPORTED_ORDER_TYPE', '当前任务类型暂不支持联调')
	}
}

function mapOrder(item) {
	return {
		id: item._id,
		title: item.title,
		price: item.price,
		type: item.type,
		status: item.status,
		createdAt: formatTime(item.createdAt),
		note: item.note || ''
	}
}

function mapPrintRecord(item) {
	return {
		id: item._id,
		title: item.title,
		status: item.status,
		createdAt: formatTime(item.createdAt),
		lineArtUrl: item.lineArtUrl || '',
		lineArtType: item.lineArtType || '',
		failReason: item.failReason || ''
	}
}

function mapCoupon(item) {
	return {
		id: item._id,
		title: item.title,
		desc: item.desc,
		amount: item.amount,
		expireAt: item.expireAt,
		status: item.status
	}
}

function matchesOrderType(device, orderType) {
	if (!orderType) {
		return true
	}

	if (!Array.isArray(device.supportedTypes) || !device.supportedTypes.length) {
		return true
	}

	return device.supportedTypes.includes(orderType)
}

function isDeviceHeartbeatFresh(device) {
	if (!device.lastHeartbeatAt) {
		return true
	}

	return device.lastHeartbeatAt >= Date.now() - HEARTBEAT_EXPIRE_MS
}

function isDeviceAvailable(device) {
	return !!(device && device.isOnline && !device.isMaintenance && isDeviceHeartbeatFresh(device))
}

function normalizeTaskPayload(payload = {}) {
	const taskPayload = getRawTaskPayload(payload)
	const normalizedPayload = {
		...taskPayload,
		title: payload.title || '',
		type: payload.type || '',
		price: Number(payload.price || 0),
		note: payload.note || ''
	}

	if (payload.type === '文字入画' && !isNonEmptyString(normalizedPayload.renderMode)) {
		normalizedPayload.renderMode = 'text-to-line'
	}

	if (payload.type === '图片绘创' && !isNonEmptyString(normalizedPayload.renderMode)) {
		normalizedPayload.renderMode = 'image-to-line'
	}

	return normalizedPayload
}

async function createRemotePrintTask(taskData = {}) {
	if (!shouldUseRemoteTaskService()) {
		throw createError('DEVICE_TASK_SERVICE_NOT_CONFIGURED', '设备任务服务暂未配置完成')
	}

	const requestUrl = `${DEVICE_SERVICE_BASE_URL}/internal/tasks/create`
	let response = null

	try {
		response = await uniCloud.httpclient.request(requestUrl, {
			method: 'POST',
			contentType: 'json',
			dataType: 'json',
			timeout: DEVICE_SERVICE_TIMEOUT_MS,
			headers: {
				'X-Internal-Token': DEVICE_SERVICE_INTERNAL_TOKEN
			},
			data: {
				title: taskData.title,
				type: taskData.type,
				orderId: taskData.orderId,
				recordId: taskData.recordId,
				payload: taskData.payload || {}
			}
		})
	} catch (error) {
		console.error('[createRemotePrintTask] request failed', {
			requestUrl,
			message: error.message || '',
			code: error.code || ''
		})
		throw createError('DEVICE_TASK_SERVICE_FAILED', '糖画机任务服务暂时没有响应，请稍后再试')
	}

	const body = response && response.data ? response.data : {}
	if (!response || response.status !== 201 || !body.ok || !body.data || !body.data.task) {
		console.error('[createRemotePrintTask] invalid response', {
			requestUrl,
			status: response ? response.status : 0,
			body
		})
		throw createError('DEVICE_TASK_SERVICE_FAILED', '糖画机任务服务返回异常，请稍后再试')
	}

	return body.data.task
}

async function requestRemoteDeviceService(path, payload = {}, expectedStatus = 200, errorCode = 'DEVICE_TASK_SERVICE_FAILED', errorMessage = '糖画机任务服务暂时没有响应，请稍后再试') {
	if (!shouldUseRemoteTaskService()) {
		throw createError('DEVICE_TASK_SERVICE_NOT_CONFIGURED', '设备任务服务暂未配置完成')
	}

	const requestUrl = `${DEVICE_SERVICE_BASE_URL}${path}`
	let response = null

	try {
		response = await uniCloud.httpclient.request(requestUrl, {
			method: 'POST',
			contentType: 'json',
			dataType: 'json',
			timeout: DEVICE_SERVICE_TIMEOUT_MS,
			headers: {
				'X-Internal-Token': DEVICE_SERVICE_INTERNAL_TOKEN
			},
			data: payload
		})
	} catch (error) {
		console.error('[requestRemoteDeviceService] request failed', {
			requestUrl,
			message: error.message || '',
			code: error.code || ''
		})
		throw createError(errorCode, errorMessage)
	}

	const body = response && response.data ? response.data : {}
	if (!response || response.status !== expectedStatus || !body.ok || !body.data) {
		console.error('[requestRemoteDeviceService] invalid response', {
			requestUrl,
			status: response ? response.status : 0,
			body,
			expectedStatus
		})
		throw createError(errorCode, errorMessage)
	}

	return body.data
}

async function getRemoteQueueInfo() {
	const data = await requestRemoteDeviceService(
		'/internal/queue-info',
		{},
		200,
		'DEVICE_QUEUE_SERVICE_FAILED',
		'排队信息暂时没有取到，请稍后再试'
	)

	return data.queueInfo || {
		count: 0,
		minutes: 0
	}
}

async function getLocalQueueInfo() {
	const queryResult = await printTasksCollection.where({
		status: dbCmd.in(['queued', 'printing'])
	}).get()

	const count = (queryResult.data || []).length
	return {
		count,
		minutes: count * AVG_PRINT_MINUTES
	}
}

async function getRemoteServiceAvailability(orderType) {
	const data = await requestRemoteDeviceService(
		'/internal/service-availability',
		{
			orderType
		},
		200,
		'DEVICE_AVAILABILITY_SERVICE_FAILED',
		'设备状态暂时没有取到，请稍后再试'
	)

	return data.availability || {
		available: false,
		message: '糖画机正在小憩，稍后再来看看',
		deviceCount: 0,
		queueInfo: {
			count: 0,
			minutes: 0
		}
	}
}

async function createLocalPrintTask(taskData = {}) {
	await printTasksCollection.add({
		userId: taskData.userId,
		openid: taskData.openid,
		orderId: taskData.orderId,
		recordId: taskData.recordId,
		title: taskData.title,
		type: taskData.type,
		status: 'queued',
		deviceId: '',
		payload: taskData.payload,
		createdAt: taskData.createdAt,
		updatedAt: taskData.updatedAt
	})
}

async function enqueuePrintTask(taskData = {}) {
	if (shouldUseRemoteTaskService()) {
		return await createRemotePrintTask(taskData)
	}

	await createLocalPrintTask(taskData)
	return null
}

async function rollbackPurchaseArtifacts(orderId, recordId) {
	const rollbackTasks = []

	if (recordId) {
		rollbackTasks.push(printRecordsCollection.doc(recordId).remove())
	}

	if (orderId) {
		rollbackTasks.push(ordersCollection.doc(orderId).remove())
	}

	const rollbackResults = await Promise.allSettled(rollbackTasks)
	const rollbackFailed = rollbackResults.some((item) => item.status === 'rejected')
	if (rollbackFailed) {
		console.error('[rollbackPurchaseArtifacts] rollback failed', {
			orderId,
			recordId,
			rollbackResults
		})
	}
}

async function authorize(userId, sessionToken) {
	if (!userId || !sessionToken) {
		throw createError('UNAUTHORIZED', '登录状态已失效，请重新登录')
	}

	const queryResult = await usersCollection.where({
		_id: userId,
		sessionToken
	}).limit(1).get()

	const user = queryResult.data && queryResult.data.length ? queryResult.data[0] : null
	if (!user) {
		throw createError('UNAUTHORIZED', '没有找到当前登录用户，请重新登录')
	}

	if (!user.sessionExpireAt || user.sessionExpireAt < Date.now()) {
		throw createError('SESSION_EXPIRED', '登录已过期，请重新登录')
	}

	return user
}

async function ensureCoupons(user) {
	const queryResult = await couponsCollection.where({
		userId: user._id
	}).limit(1).get()

	if (queryResult.data && queryResult.data.length) {
		return
	}

	const now = Date.now()
	for (const item of DEFAULT_COUPONS) {
		await couponsCollection.add({
			userId: user._id,
			openid: user.openid,
			...item,
			createdAt: now,
			updatedAt: now
		})
	}
}

async function listOrders(user) {
	const queryResult = await ordersCollection.where({
		userId: user._id
	}).orderBy('createdAt', 'desc').get()

	return (queryResult.data || []).map(mapOrder)
}

async function listPrintRecords(user) {
	const queryResult = await printRecordsCollection.where({
		userId: user._id
	}).orderBy('createdAt', 'desc').get()

	return (queryResult.data || []).map(mapPrintRecord)
}

async function listCoupons(user) {
	await ensureCoupons(user)

	const queryResult = await couponsCollection.where({
		userId: user._id
	}).orderBy('createdAt', 'desc').get()

	return (queryResult.data || []).map(mapCoupon)
}

async function getSummary(user) {
	const [orders, records, coupons] = await Promise.all([
		listOrders(user),
		listPrintRecords(user),
		listCoupons(user)
	])

	return {
		orderCount: orders.length,
		recordCount: records.length,
		couponCount: coupons.length
	}
}

async function getAvailableDevices(orderType) {
	const queryResult = await devicesCollection.get()
	return (queryResult.data || []).filter((item) => matchesOrderType(item, orderType) && isDeviceAvailable(item))
}

async function getDevicesByOrderType(orderType) {
	const queryResult = await devicesCollection.where({
	}).get()

	return (queryResult.data || []).filter((item) => matchesOrderType(item, orderType))
}

async function checkServiceAvailability(orderType) {
	if (shouldUseRemoteTaskService()) {
		return await getRemoteServiceAvailability(orderType)
	}

	const matchedDevices = await getDevicesByOrderType(orderType)
	const devices = matchedDevices.filter((item) => isDeviceAvailable(item))
	const queueInfo = await getLocalQueueInfo()

	if (!devices.length) {
		let reasonCode = 'DEVICE_HEARTBEAT_LOST'
		let detailMessage = '糖画机心跳已断开，请稍后再试'

		if (!matchedDevices.length) {
			reasonCode = 'DEVICE_NOT_CONFIGURED'
			detailMessage = `当前还没有配置支持${orderType}的糖画机`
		} else if (matchedDevices.every((item) => item.isMaintenance)) {
			reasonCode = 'DEVICE_MAINTENANCE'
			detailMessage = '糖画机正在维护中，请稍后再试'
		} else if (matchedDevices.every((item) => !item.isOnline)) {
			reasonCode = 'DEVICE_OFFLINE'
			detailMessage = '糖画机还没有连上线，请稍后再试'
		}

		console.warn('[checkServiceAvailability] device unavailable', {
			orderType,
			reasonCode,
			detailMessage,
			matchedDeviceCount: matchedDevices.length,
			availableDeviceCount: devices.length,
			queueInfo
		})

		return {
			available: false,
			message: '糖画机正在小憩，稍后再来看看',
			reasonCode,
			detailMessage,
			deviceCount: 0,
			queueInfo
		}
	}

	return {
		available: true,
		message: '',
		deviceCount: devices.length,
		queueInfo
	}
}

async function getQueueInfo() {
	if (shouldUseRemoteTaskService()) {
		return await getRemoteQueueInfo()
	}

	return await getLocalQueueInfo()
}

async function createPurchase(user, payload = {}) {
	validatePurchasePayload(payload)
	const taskPayload = normalizeTaskPayload(payload)
	const availability = await checkServiceAvailability(payload.type)
	if (!availability.available) {
		throw createError('DEVICE_OFFLINE', availability.message)
	}

	const now = Date.now()
	const orderData = {
		userId: user._id,
		openid: user.openid,
		title: payload.title,
		price: Number(payload.price || 0),
		type: payload.type,
		status: '待制作',
		note: payload.note || '',
		taskPayload,
		createdAt: now,
		updatedAt: now
	}
	let orderResult = null
	let recordResult = null

	try {
		orderResult = await ordersCollection.add(orderData)
		const order = {
			...orderData,
			_id: orderResult.id
		}

		const recordData = {
			userId: user._id,
			openid: user.openid,
			orderId: orderResult.id,
			title: payload.title,
			status: '制作中',
			lineArtUrl: '',
			lineArtType: '',
			failReason: '',
			createdAt: now,
			updatedAt: now
		}

		recordResult = await printRecordsCollection.add(recordData)
		const record = {
			...recordData,
			_id: recordResult.id
		}

		await enqueuePrintTask({
			userId: user._id,
			openid: user.openid,
			orderId: orderResult.id,
			recordId: recordResult.id,
			title: payload.title,
			type: payload.type,
			status: 'queued',
			deviceId: '',
			payload: taskPayload,
			createdAt: now,
			updatedAt: now
		})

		return {
			order: mapOrder(order),
			record: mapPrintRecord(record)
		}
	} catch (error) {
		await rollbackPurchaseArtifacts(orderResult && orderResult.id, recordResult && recordResult.id)
		throw error
	}
}

exports.main = async (event) => {
	const action = event.action || ''

	try {
		const user = await authorize(event.userId, event.sessionToken)

		switch (action) {
			case 'checkServiceAvailability':
				return {
					ok: true,
					data: {
						availability: await checkServiceAvailability(event.orderType)
					}
				}
			case 'getQueueInfo':
				return {
					ok: true,
					data: {
						queueInfo: await getQueueInfo()
					}
				}
			case 'listOrders':
				return {
					ok: true,
					data: {
						orders: await listOrders(user)
					}
				}
			case 'listPrintRecords':
				return {
					ok: true,
					data: {
						records: await listPrintRecords(user)
					}
				}
			case 'listCoupons':
				return {
					ok: true,
					data: {
						coupons: await listCoupons(user)
					}
				}
			case 'getSummary':
				return {
					ok: true,
					data: {
						summary: await getSummary(user)
					}
				}
			case 'createPurchase':
				return {
					ok: true,
					data: await createPurchase(user, event.payload)
				}
			default:
				return {
					ok: false,
					errCode: 'UNSUPPORTED_ACTION',
					errMsg: '当前操作暂不支持'
				}
		}
	} catch (error) {
		return {
			ok: false,
			errCode: error.code || 'USER_ASSETS_FAILED',
			errMsg: error.message || '数据暂时没有取到，请稍后再试'
		}
	}
}
