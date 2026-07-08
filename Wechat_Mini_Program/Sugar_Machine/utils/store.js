import {
	patternCatalog,
	categories,
	textSamples,
	imageSamples,
	queueInfo,
	defaultCoupons,
	seedOrders,
	seedPrintRecords
} from './mock.js'

const CLOUD_FUNCTION_NAME = 'user-assets'

const STORAGE_KEYS = {
	user: 'sugar-machine-user',
	orders: 'sugar-machine-orders',
	printRecords: 'sugar-machine-print-records',
	coupons: 'sugar-machine-coupons'
}

function clone(data) {
	return JSON.parse(JSON.stringify(data))
}

function pad(value) {
	return value < 10 ? `0${value}` : `${value}`
}

function formatTime(date = new Date()) {
	return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())} ${pad(date.getHours())}:${pad(date.getMinutes())}`
}

function createId(prefix) {
	return `${prefix}-${Date.now()}`
}

function getFileExtension(filePath = '') {
	if (filePath && typeof File !== 'undefined' && filePath instanceof File) {
		const matched = String(filePath.name || '').match(/\.([a-zA-Z0-9]+)(?:\?|$)/)
		return matched ? matched[1].toLowerCase() : 'png'
	}

	const matched = String(filePath).match(/\.([a-zA-Z0-9]+)(?:\?|$)/)
	return matched ? matched[1].toLowerCase() : 'png'
}

function getImageMimeType(filePath = '') {
	if (filePath && typeof File !== 'undefined' && filePath instanceof File && filePath.type) {
		return filePath.type
	}

	const extension = getFileExtension(filePath)
	if (extension === 'jpg' || extension === 'jpeg') {
		return 'image/jpeg'
	}

	return 'image/png'
}

function createCloudImagePath(filePath = '') {
	const now = new Date()
	const extension = getFileExtension(filePath)
	const randomSuffix = Math.random().toString(36).slice(2, 8)
	return `sugar-machine/image-art/${now.getFullYear()}/${pad(now.getMonth() + 1)}/${Date.now()}-${randomSuffix}.${extension}`
}

function isCloudUser(user = getUser()) {
	return !!(user && user.loginSource === 'unicloud' && user.id && user.sessionToken)
}

async function callUserAssets(action, extraData = {}) {
	const user = getUser()
	if (!isCloudUser(user)) {
		throw new Error('当前还没有连接到云端登录态')
	}

	const cloudRes = await uniCloud.callFunction({
		name: CLOUD_FUNCTION_NAME,
		data: {
			action,
			userId: user.id,
			sessionToken: user.sessionToken,
			...extraData
		}
	})

	const result = cloudRes.result || {}
	if (!result.ok) {
		const error = new Error(result.errMsg || '云端数据暂时没有取到')
		error.code = result.errCode || 'USER_ASSETS_FAILED'
		throw error
	}

	return result.data || {}
}

function getLocalOrders() {
	ensureSeedData()
	return clone(uni.getStorageSync(STORAGE_KEYS.orders) || [])
}

function getLocalPrintRecords() {
	ensureSeedData()
	return clone(uni.getStorageSync(STORAGE_KEYS.printRecords) || [])
}

function getLocalCoupons() {
	ensureSeedData()
	return clone(uni.getStorageSync(STORAGE_KEYS.coupons) || [])
}

function createLocalPurchase(payload) {
	ensureSeedData()
	const order = {
		id: createId('order'),
		title: payload.title,
		price: payload.price,
		type: payload.type,
		status: '待制作',
		createdAt: formatTime(),
		note: payload.note || ''
	}
	const orders = [order].concat(getLocalOrders())
	uni.setStorageSync(STORAGE_KEYS.orders, orders)

	const record = {
		id: createId('record'),
		title: payload.title,
		status: '制作中',
		createdAt: order.createdAt
	}
	const records = [record].concat(getLocalPrintRecords())
	uni.setStorageSync(STORAGE_KEYS.printRecords, records)

	return order
}

export function ensureSeedData() {
	if (!uni.getStorageSync(STORAGE_KEYS.orders)) {
		uni.setStorageSync(STORAGE_KEYS.orders, clone(seedOrders))
	}

	if (!uni.getStorageSync(STORAGE_KEYS.printRecords)) {
		uni.setStorageSync(STORAGE_KEYS.printRecords, clone(seedPrintRecords))
	}

	if (!uni.getStorageSync(STORAGE_KEYS.coupons)) {
		uni.setStorageSync(STORAGE_KEYS.coupons, clone(defaultCoupons))
	}
}

export function getUser() {
	return uni.getStorageSync(STORAGE_KEYS.user) || null
}

export function setUser(user) {
	uni.setStorageSync(STORAGE_KEYS.user, user)
	return user
}

export function clearUser() {
	uni.removeStorageSync(STORAGE_KEYS.user)
}

export function getCategories() {
	return clone(categories)
}

export function getPatternsByCategory(categoryId) {
	const list = categoryId ? patternCatalog.filter((item) => item.categoryId === categoryId) : patternCatalog
	return clone(list)
}

export function getPatternById(id) {
	const target = patternCatalog.find((item) => item.id === id)
	return target ? clone(target) : null
}

export function getTextSamples() {
	return clone(textSamples)
}

export async function getQueueInfo() {
	if (!isCloudUser()) {
		return clone(queueInfo)
	}

	const data = await callUserAssets('getQueueInfo')
	return clone(data.queueInfo || {
		count: 0,
		minutes: 0
	})
}

export async function checkServiceAvailability(orderType) {
	if (!isCloudUser()) {
		return {
			available: true,
			message: '',
			deviceCount: 0,
			queueInfo: clone(queueInfo)
		}
	}

	const data = await callUserAssets('checkServiceAvailability', {
		orderType
	})
	const availability = clone(data.availability || {
		available: false,
		message: '糖画机正在小憩，稍后再来看看',
		deviceCount: 0,
		queueInfo: {
			count: 0,
			minutes: 0
		}
	})

	if (!availability.available && availability.reasonCode) {
		console.warn('[device-availability]', {
			orderType,
			reasonCode: availability.reasonCode,
			detailMessage: availability.detailMessage || '',
			queueInfo: availability.queueInfo || { count: 0, minutes: 0 }
		})
	}

	return availability
}

export function getImageSamples() {
	return clone(imageSamples)
}

export async function getOrders() {
	if (!isCloudUser()) {
		return getLocalOrders()
	}

	const data = await callUserAssets('listOrders')
	return clone(data.orders || [])
}

export async function getPrintRecords() {
	if (!isCloudUser()) {
		return getLocalPrintRecords()
	}

	const data = await callUserAssets('listPrintRecords')
	return clone(data.records || [])
}

export async function getCoupons() {
	if (!isCloudUser()) {
		return getLocalCoupons()
	}

	const data = await callUserAssets('listCoupons')
	return clone(data.coupons || [])
}

export async function getAssetSummary() {
	if (!isCloudUser()) {
		return {
			orderCount: getLocalOrders().length,
			recordCount: getLocalPrintRecords().length,
			couponCount: getLocalCoupons().length
		}
	}

	const data = await callUserAssets('getSummary')
	return clone(data.summary || {
		orderCount: 0,
		recordCount: 0,
		couponCount: 0
	})
}

export async function createPurchase(payload) {
	if (!isCloudUser()) {
		return createLocalPurchase(payload)
	}

	const data = await callUserAssets('createPurchase', {
		payload
	})
	return clone(data.order || null)
}

export async function uploadImageArtwork(filePath) {
	if (!filePath) {
		throw new Error('图片还没有准备好，暂时不能上传')
	}

	const assetType = getImageMimeType(filePath)
	if (!isCloudUser()) {
		return {
			assetUrl: filePath,
			assetType,
			fileID: ''
		}
	}

	const uploadRes = await uniCloud.uploadFile({
		cloudPath: createCloudImagePath(filePath),
		filePath,
		fileType: 'image'
	})

	const fileID = uploadRes.fileID || uploadRes.fileId || ''
	if (!fileID) {
		throw new Error('图片上传暂时没有成功，请稍后再试')
	}

	const urlRes = await uniCloud.getTempFileURL({
		fileList: [fileID],
		maxAge: 7 * 24 * 60 * 60
	})
	const fileInfo = urlRes.fileList && urlRes.fileList.length ? urlRes.fileList[0] : null
	const assetUrl = fileInfo ? (fileInfo.tempFileURL || fileInfo.download_url || fileInfo.url || '') : ''

	if (!assetUrl) {
		throw new Error('图片地址暂时没有取到，请稍后再试')
	}

	return {
		assetUrl,
		assetType,
		fileID
	}
}

export function buildGeneratedArtwork(text) {
	const colors = [
		['#d49a5a', '#f8ecdd'],
		['#c98658', '#f6e0cb'],
		['#b9774e', '#f3e7db']
	]
	const index = text.length % colors.length
	const palette = colors[index]
	return {
		id: createId('generated'),
		title: `${text} · 糖画`,
		text,
		price: 19,
		accent: palette[0],
		secondary: palette[1],
		previewLabel: text.slice(0, 1)
	}
}

export function buildImageArtwork(tempFilePath) {
	const palettes = [
		['#d49a5a', '#f8ecdd'],
		['#c68456', '#f6e4d3'],
		['#b8794c', '#f3e8dc']
	]
	const index = tempFilePath.length % palettes.length
	const palette = palettes[index]
	return {
		id: createId('image-artwork'),
		title: '照片入糖画',
		price: 24,
		accent: palette[0],
		secondary: palette[1],
		previewLabel: '糖',
		sourceImage: tempFilePath,
		description: '把一张照片，慢慢收成适合落糖的线稿轮廓。'
	}
}
