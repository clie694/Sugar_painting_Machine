'use strict'

const deviceServiceConfig = require('device-service-config')

const db = uniCloud.database()
const ordersCollection = db.collection('sugar_machine_orders')
const printRecordsCollection = db.collection('sugar_machine_print_records')

const INTERNAL_TOKEN = String(deviceServiceConfig.deviceResultSyncToken || '')

function createError(code, message) {
	const error = new Error(message)
	error.code = code
	return error
}

function buildHttpResponse(statusCode, body) {
	return {
		mpserverlessComposedResponse: true,
		statusCode,
		headers: {
			'content-type': 'application/json; charset=utf-8',
			'access-control-allow-origin': '*',
			'access-control-allow-methods': 'POST, OPTIONS',
			'access-control-allow-headers': 'content-type,x-internal-token'
		},
		body: JSON.stringify(body)
	}
}

function getHttpStatusCode(errCode) {
	switch (errCode) {
		case 'UNAUTHORIZED_INTERNAL':
			return 401
		case 'INVALID_HTTP_BODY':
		case 'INVALID_PAYLOAD':
			return 400
		default:
			return 500
	}
}

function parseEventBody(event = {}) {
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
		}
	}

	return {
		...body,
		headers,
		httpMethod: event.httpMethod || 'POST'
	}
}

function normalizeStatuses(status) {
	switch (status) {
		case 'completed':
			return {
				orderStatus: '已完成',
				recordStatus: '已完成'
			}
		case 'failed':
			return {
				orderStatus: '制作失败',
				recordStatus: '制作失败'
			}
		case 'printing':
			return {
				orderStatus: '制作中',
				recordStatus: '制作中'
			}
		default:
			throw createError('INVALID_PAYLOAD', '当前状态暂不支持回写')
	}
}

async function syncTaskResult(payload = {}) {
	const headers = payload.headers || {}
	const internalToken = headers['x-internal-token'] || headers['X-Internal-Token'] || ''
	if (internalToken !== INTERNAL_TOKEN) {
		throw createError('UNAUTHORIZED_INTERNAL', '内部接口校验没有通过')
	}

	if (!payload.orderId || !payload.recordId || !payload.status) {
		throw createError('INVALID_PAYLOAD', '缺少必要回写参数')
	}

	const now = Date.now()
	const nextStatuses = normalizeStatuses(payload.status)
	const recordPatch = {
		status: nextStatuses.recordStatus,
		updatedAt: now,
		failReason: payload.status === 'failed' ? (payload.failReason || '制作失败，请稍后再试') : ''
	}

	if (typeof payload.lineArtUrl === 'string' && payload.lineArtUrl.trim()) {
		recordPatch.lineArtUrl = payload.lineArtUrl.trim()
	}

	if (typeof payload.lineArtType === 'string' && payload.lineArtType.trim()) {
		recordPatch.lineArtType = payload.lineArtType.trim()
	}

	await Promise.all([
		ordersCollection.doc(payload.orderId).update({
			status: nextStatuses.orderStatus,
			updatedAt: now
		}),
		printRecordsCollection.doc(payload.recordId).update(recordPatch)
	])

	return {
		taskId: payload.taskId || '',
		orderId: payload.orderId,
		recordId: payload.recordId,
		status: payload.status
	}
}

exports.main = async (event) => {
	const serverTime = Date.now()
	const requestId = (event.queryStringParameters && event.queryStringParameters.requestId) || ''

	if ((event.httpMethod || '').toUpperCase() === 'OPTIONS') {
		return buildHttpResponse(204, {})
	}

	if ((event.httpMethod || '').toUpperCase() && (event.httpMethod || '').toUpperCase() !== 'POST') {
		return buildHttpResponse(405, {
			ok: false,
			requestId,
			serverTime,
			errCode: 'METHOD_NOT_ALLOWED',
			errMsg: '当前接口仅支持 POST 请求'
		})
	}

	try {
		const payload = parseEventBody(event)
		const data = await syncTaskResult(payload)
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
			errCode: error.code || 'INTERNAL_SYNC_FAILED',
			errMsg: error.message || '任务结果回写暂时没有成功'
		})
	}
}
