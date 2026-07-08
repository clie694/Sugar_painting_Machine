'use strict'

const crypto = require('crypto')

const db = uniCloud.database()
const usersCollection = db.collection('sugar_machine_users')

const WECHAT_APP_ID = 'wx3764af4e1f513ddd'
const WECHAT_APP_SECRET = 'cdd212c50a7514ea4341f27ea13b82d8'

function isConfigReady(value) {
	return value && value.indexOf('请填写') === -1
}

function createToken() {
	return crypto.randomBytes(24).toString('hex')
}

async function fetchWechatSession(code) {
	const response = await uniCloud.httpclient.request('https://api.weixin.qq.com/sns/jscode2session', {
		method: 'GET',
		dataType: 'json',
		data: {
			appid: WECHAT_APP_ID,
			secret: WECHAT_APP_SECRET,
			js_code: code,
			grant_type: 'authorization_code'
		}
	})

	const result = response.data || {}
	if (result.errcode) {
		throw new Error(result.errmsg || '微信登录信息获取失败')
	}

	if (!result.openid) {
		throw new Error('未能获取用户标识')
	}

	return result
}

async function upsertUser(sessionInfo, profile) {
	const now = Date.now()
	const token = createToken()
	const expireAt = now + 7 * 24 * 60 * 60 * 1000
	const userData = {
		openid: sessionInfo.openid,
		unionid: sessionInfo.unionid || '',
		nickName: profile.nickName || '糖画来宾',
		avatarUrl: profile.avatarUrl || '',
		sessionToken: token,
		sessionExpireAt: expireAt,
		lastLoginAt: now,
		updatedAt: now
	}

	const queryResult = await usersCollection.where({
		openid: sessionInfo.openid
	}).limit(1).get()

	let userId = ''
	if (queryResult.data && queryResult.data.length) {
		userId = queryResult.data[0]._id
		await usersCollection.doc(userId).update(userData)
	} else {
		const createResult = await usersCollection.add({
			...userData,
			createdAt: now
		})
		userId = createResult.id
	}

	return {
		token,
		expireAt,
		user: {
			id: userId,
			openid: sessionInfo.openid,
			nickName: userData.nickName,
			avatarUrl: userData.avatarUrl
		}
	}
}

exports.main = async (event) => {
	const code = event.code || ''
	const profile = event.profile || {}

	if (!isConfigReady(WECHAT_APP_ID) || !isConfigReady(WECHAT_APP_SECRET)) {
		return {
			ok: false,
			errCode: 'WX_CONFIG_MISSING',
			errMsg: '请先在 uniCloud-aliyun/cloudfunctions/wx-login/index.js 中填写小程序 AppID 和 AppSecret'
		}
	}

	if (!code) {
		return {
			ok: false,
			errCode: 'LOGIN_CODE_MISSING',
			errMsg: '缺少微信登录凭证'
		}
	}

	try {
		const sessionInfo = await fetchWechatSession(code)
		const result = await upsertUser(sessionInfo, profile)
		return {
			ok: true,
			...result
		}
	} catch (error) {
		return {
			ok: false,
			errCode: 'WX_LOGIN_FAILED',
			errMsg: error.message || '登录暂时没有成功，请稍后再试'
		}
	}
}
