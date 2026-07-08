'use strict'

const db = uniCloud.database()
const dbCmd = db.command
const devicesCollection = db.collection('sugar_machine_devices')
const printTasksCollection = db.collection('sugar_machine_print_tasks')
const ordersCollection = db.collection('sugar_machine_orders')
const printRecordsCollection = db.collection('sugar_machine_print_records')

const HEARTBEAT_STATUSES = ['idle', 'busy', 'maintenance']

function createError(code, message) {
	const error = new Error(message)
	error.code = code
	return error
}

function getUpdatedCount(result = {}) {
	return Number(result.updated || result.affectedDocs || 0)
}

function normalizeQueueCount(value, fallback = 0) {
	const queueCount = Number(value)
	if (!Number.isFinite(queueCount)) {
		return fallback
	}

	return Math.max(0, Math.floor(queueCount))
}

function mapDevice(device) {
	return {
		deviceId: device.deviceId,
		deviceName: device.deviceName,
		status: device.status,
		isOnline: !!device.isOnline,
		isMaintenance: !!device.isMaintenance,
		currentTaskId: device.currentTaskId || '',
		queueCount: Number(device.queueCount || 0),
		supportedTypes: Array.isArray(device.supportedTypes) ? device.supportedTypes : [],
		lastHeartbeatAt: device.lastHeartbeatAt || 0,
		lastFetchAt: device.lastFetchAt || 0
	}
}

function mapTask(task) {
	return {
		taskId: task._id,
		orderId: task.orderId,
		recordId: task.recordId,
		title: task.title,
		type: task.type,
		status: task.status,
		deviceId: task.deviceId || '',
		payload: task.payload || {},
		lineArtUrl: task.lineArtUrl || '',
		lineArtType: task.lineArtType || '',
		createdAt: task.createdAt || 0,
		assignedAt: task.assignedAt || 0,
		finishedAt: task.finishedAt || 0,
		failReason: task.failReason || ''
	}
}

function buildLineArtPatch(event = {}) {
	const patch = {}
	if (typeof event.lineArtUrl === 'string' && event.lineArtUrl.trim()) {
		patch.lineArtUrl = event.lineArtUrl.trim()
	}

	if (typeof event.lineArtType === 'string' && event.lineArtType.trim()) {
		patch.lineArtType = event.lineArtType.trim()
	}

	return patch
}

async function authorizeDevice(deviceId, deviceSecret) {
	if (!deviceId || !deviceSecret) {
		throw createError('UNAUTHORIZED_DEVICE', '设备身份信息不完整')
	}

	const queryResult = await devicesCollection.where({
		deviceId,
		deviceSecret
	}).limit(1).get()

	const device = queryResult.data && queryResult.data.length ? queryResult.data[0] : null
	if (!device) {
		throw createError('UNAUTHORIZED_DEVICE', '设备校验没有通过')
	}

	return device
}

async function updateDeviceState(deviceDocId, patch) {
	await devicesCollection.doc(deviceDocId).update(patch)
}

async function getTaskById(taskId) {
	if (!taskId) {
		return null
	}

	const queryResult = await printTasksCollection.where({
		_id: taskId
	}).limit(1).get()

	return queryResult.data && queryResult.data.length ? queryResult.data[0] : null
}

async function getPrintingTaskForDevice(device) {
	if (device.currentTaskId) {
		const currentTask = await getTaskById(device.currentTaskId)
		if (currentTask && currentTask.deviceId === device.deviceId && currentTask.status === 'printing') {
			return currentTask
		}
	}

	const queryResult = await printTasksCollection.where({
		deviceId: device.deviceId,
		status: 'printing'
	}).orderBy('updatedAt', 'desc').limit(1).get()

	return queryResult.data && queryResult.data.length ? queryResult.data[0] : null
}

async function syncTaskLifecycle(task, taskStatus, now) {
	if (!task || !task.orderId || !task.recordId) {
		return
	}

	let orderStatus = '待制作'
	let recordStatus = '制作中'

	switch (taskStatus) {
		case 'printing':
			orderStatus = '制作中'
			recordStatus = '制作中'
			break
		case 'completed':
			orderStatus = '已完成'
			recordStatus = '已完成'
			break
		case 'failed':
			orderStatus = '制作失败'
			recordStatus = '制作失败'
			break
		default:
			return
	}

	const recordPatch = {
		status: recordStatus,
		failReason: taskStatus === 'failed' ? (task.failReason || '制作失败，请稍后再试') : '',
		updatedAt: now
	}

	if (task.lineArtUrl) {
		recordPatch.lineArtUrl = task.lineArtUrl
	}

	if (task.lineArtType) {
		recordPatch.lineArtType = task.lineArtType
	}

	await Promise.all([
		ordersCollection.doc(task.orderId).update({
			status: orderStatus,
			updatedAt: now
		}),
		printRecordsCollection.doc(task.recordId).update(recordPatch)
	])
}

async function buildIdleResponse(device, now) {
	const nextStatus = device.isMaintenance ? 'maintenance' : 'idle'
	const nextPatch = {
		status: nextStatus,
		isOnline: true,
		currentTaskId: '',
		queueCount: 0,
		lastFetchAt: now,
		lastHeartbeatAt: now,
		updatedAt: now
	}

	await updateDeviceState(device._id, nextPatch)

	return {
		task: null,
		device: mapDevice({
			...device,
			...nextPatch
		})
	}
}

async function claimNextQueuedTask(device, now) {
	for (let attempt = 0; attempt < 3; attempt += 1) {
		const query = {
			status: 'queued',
			deviceId: ''
		}

		if (Array.isArray(device.supportedTypes) && device.supportedTypes.length) {
			query.type = dbCmd.in(device.supportedTypes)
		}

		const taskResult = await printTasksCollection.where(query).orderBy('createdAt', 'asc').limit(1).get()
		const task = taskResult.data && taskResult.data.length ? taskResult.data[0] : null
		if (!task) {
			return null
		}

		const updateResult = await printTasksCollection.where({
			_id: task._id,
			status: 'queued',
			deviceId: ''
		}).update({
			status: 'printing',
			deviceId: device.deviceId,
			assignedAt: now,
			updatedAt: now
		})

		if (!getUpdatedCount(updateResult)) {
			continue
		}

		const nextDevicePatch = {
			status: 'busy',
			isOnline: true,
			isMaintenance: false,
			currentTaskId: task._id,
			queueCount: 1,
			lastFetchAt: now,
			lastHeartbeatAt: now,
			updatedAt: now
		}

		await updateDeviceState(device._id, nextDevicePatch)
		const claimedTask = {
			...task,
			status: 'printing',
			deviceId: device.deviceId,
			assignedAt: now,
			updatedAt: now
		}
		await syncTaskLifecycle(claimedTask, 'printing', now)

		return {
			task: mapTask(claimedTask),
			device: mapDevice({
				...device,
				...nextDevicePatch
			})
		}
	}

	return null
}

async function heartbeat(event) {
	const device = await authorizeDevice(event.deviceId, event.deviceSecret)
	const now = Date.now()
	const currentTaskId = typeof event.currentTaskId === 'string' ? event.currentTaskId : (device.currentTaskId || '')
	let status = HEARTBEAT_STATUSES.includes(event.status) ? event.status : ''

	if (!status) {
		status = currentTaskId ? 'busy' : 'idle'
	}

	const nextPatch = {
		status,
		isOnline: true,
		isMaintenance: status === 'maintenance',
		currentTaskId,
		queueCount: normalizeQueueCount(event.queueCount, currentTaskId ? 1 : 0),
		lastHeartbeatAt: now,
		updatedAt: now
	}

	await updateDeviceState(device._id, nextPatch)

	return {
		serverTime: now,
		device: mapDevice({
			...device,
			...nextPatch
		})
	}
}

async function fetchNextTask(event) {
	const device = await authorizeDevice(event.deviceId, event.deviceSecret)
	const now = Date.now()

	if (device.isMaintenance || device.status === 'maintenance') {
		await updateDeviceState(device._id, {
			status: 'maintenance',
			isOnline: true,
			isMaintenance: true,
			lastFetchAt: now,
			lastHeartbeatAt: now,
			updatedAt: now
		})

		return {
			task: null,
			message: '设备处于维护中，暂不派单',
			device: mapDevice({
				...device,
				status: 'maintenance',
				isOnline: true,
				isMaintenance: true,
				lastFetchAt: now,
				lastHeartbeatAt: now,
				updatedAt: now
			})
		}
	}

	const currentTask = await getPrintingTaskForDevice(device)
	if (currentTask) {
		const nextDevicePatch = {
			status: 'busy',
			isOnline: true,
			isMaintenance: false,
			currentTaskId: currentTask._id,
			queueCount: 1,
			lastFetchAt: now,
			lastHeartbeatAt: now,
			updatedAt: now
		}

		await updateDeviceState(device._id, nextDevicePatch)
		await syncTaskLifecycle(currentTask, 'printing', now)

		return {
			task: mapTask(currentTask),
			device: mapDevice({
				...device,
				...nextDevicePatch
			})
		}
	}

	if (device.currentTaskId) {
		await updateDeviceState(device._id, {
			currentTaskId: '',
			queueCount: 0,
			status: 'idle',
			isOnline: true,
			updatedAt: now
		})
	}

	const claimedResult = await claimNextQueuedTask(device, now)
	if (claimedResult) {
		return claimedResult
	}

	return buildIdleResponse(device, now)
}

async function updateTaskStatus(event) {
	const device = await authorizeDevice(event.deviceId, event.deviceSecret)
	const nextStatus = event.status
	if (!['completed', 'failed'].includes(nextStatus)) {
		throw createError('INVALID_TASK_STATUS', '任务状态仅支持 completed 或 failed')
	}

	if (!event.taskId) {
		throw createError('INVALID_TASK_ID', '缺少任务标识，暂时无法回传状态')
	}

	const task = await getTaskById(event.taskId)
	if (!task || task.deviceId !== device.deviceId) {
		throw createError('TASK_NOT_FOUND', '没有找到当前设备对应的任务')
	}

	const now = Date.now()

	if (task.status === 'completed' || task.status === 'failed') {
		await syncTaskLifecycle(task, task.status, now)
		await updateDeviceState(device._id, {
			currentTaskId: '',
			queueCount: 0,
			status: device.isMaintenance ? 'maintenance' : 'idle',
			isOnline: true,
			lastHeartbeatAt: now,
			updatedAt: now
		})

		return {
			taskId: task._id,
			status: task.status,
			idempotent: true
		}
	}

	if (task.status !== 'printing') {
		throw createError('INVALID_TASK_STATE', '当前任务不在制作中，暂时不能回传完成状态')
	}

	const taskPatch = {
		status: nextStatus,
		finishedAt: now,
		updatedAt: now
	}
	const lineArtPatch = buildLineArtPatch(event)
	Object.assign(taskPatch, lineArtPatch)

	if (nextStatus === 'failed') {
		taskPatch.failReason = event.failReason || '设备回传制作失败'
	}

	const updateResult = await printTasksCollection.where({
		_id: task._id,
		deviceId: device.deviceId,
		status: 'printing'
	}).update(taskPatch)

	if (!getUpdatedCount(updateResult)) {
		const latestTask = await getTaskById(task._id)
		if (latestTask && (latestTask.status === 'completed' || latestTask.status === 'failed')) {
			await syncTaskLifecycle(latestTask, latestTask.status, now)
			return {
				taskId: latestTask._id,
				status: latestTask.status,
				lineArtUrl: latestTask.lineArtUrl || '',
				lineArtType: latestTask.lineArtType || '',
				idempotent: true
			}
		}

		throw createError('TASK_UPDATE_CONFLICT', '任务状态更新冲突，请稍后重试')
	}

	await syncTaskLifecycle({
		...task,
		...taskPatch
	}, nextStatus, now)
	await updateDeviceState(device._id, {
		currentTaskId: '',
		queueCount: 0,
		status: device.isMaintenance ? 'maintenance' : 'idle',
		isOnline: true,
		lastHeartbeatAt: now,
		updatedAt: now
	})

	return {
		taskId: task._id,
		status: nextStatus,
		lineArtUrl: taskPatch.lineArtUrl || '',
		lineArtType: taskPatch.lineArtType || ''
	}
}

async function handleAction(action, event) {
	switch (action) {
		case 'heartbeat':
			return await heartbeat(event)
		case 'fetchNextTask':
			return await fetchNextTask(event)
		case 'updateTaskStatus':
			return await updateTaskStatus(event)
		default:
			throw createError('UNSUPPORTED_ACTION', '当前设备操作暂不支持')
	}
}

function parseEventBody(event = {}) {
	if (event && typeof event === 'object' && event.httpMethod) {
		const headers = event.headers || {}
		const contentType = String(headers['content-type'] || headers['Content-Type'] || '').toLowerCase()
		let body = {}

		if (typeof event.body === 'string' && event.body) {
			const rawBody = event.isBase64Encoded ? Buffer.from(event.body, 'base64').toString('utf8') : event.body
			if (contentType.indexOf('application/json') !== -1) {
				try {
					body = JSON.parse(rawBody)
				} catch (error) {
					throw createError('INVALID_HTTP_BODY', 'HTTP 请求体不是合法 JSON')
				}
			} else {
				body = {
					rawBody
				}
			}
		}

		return {
			...(event.queryStringParameters || {}),
			...body,
			headers,
			httpMethod: event.httpMethod,
			path: event.path || '/'
		}
	}

	return event || {}
}

function getHttpStatusCode(errCode) {
	switch (errCode) {
		case 'UNAUTHORIZED_DEVICE':
			return 401
		case 'TASK_NOT_FOUND':
			return 404
		case 'INVALID_TASK_STATE':
		case 'TASK_UPDATE_CONFLICT':
			return 409
		case 'INVALID_TASK_STATUS':
		case 'INVALID_TASK_ID':
		case 'INVALID_HTTP_BODY':
		case 'UNSUPPORTED_ACTION':
			return 400
		default:
			return 500
	}
}

function buildHttpResponse(statusCode, body) {
	return {
		mpserverlessComposedResponse: true,
		statusCode,
		headers: {
			'content-type': 'application/json; charset=utf-8',
			'access-control-allow-origin': '*',
			'access-control-allow-methods': 'POST, OPTIONS',
			'access-control-allow-headers': 'content-type'
		},
		body: JSON.stringify(body)
	}
}

async function handleHttpAction(action, event = {}) {
	if ((event.httpMethod || '').toUpperCase() === 'OPTIONS') {
		return buildHttpResponse(204, {})
	}

	const payload = parseEventBody(event)
	const requestId = payload.requestId || ''
	const serverTime = Date.now()

	if ((payload.httpMethod || '').toUpperCase() && (payload.httpMethod || '').toUpperCase() !== 'POST') {
		return buildHttpResponse(405, {
			ok: false,
			requestId,
			serverTime,
			errCode: 'METHOD_NOT_ALLOWED',
			errMsg: '当前接口仅支持 POST 请求'
		})
	}

	try {
		const data = await handleAction(action, payload)
		return buildHttpResponse(200, {
			ok: true,
			requestId,
			serverTime,
			data
		})
	} catch (error) {
		return buildHttpResponse(getHttpStatusCode(error.code), {
			ok: false,
			requestId,
			serverTime,
			errCode: error.code || 'DEVICE_DISPATCH_FAILED',
			errMsg: error.message || '设备任务调度暂时没有成功'
		})
	}
}

module.exports = {
	createError,
	handleAction,
	handleHttpAction
}
