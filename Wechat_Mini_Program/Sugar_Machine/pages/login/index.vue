<template>
	<view class="login-page">
		<view class="orb orb-left"></view>
		<view class="orb orb-right"></view>

		<view class="login-card">
			<image class="brand-logo" src="/static/logo.png" mode="aspectFit"></image>
			<text class="brand-name">糖画绘语</text>
			<text class="login-title">初见识甜</text>
			<text class="login-subtitle">授权登录，开启你的糖画故事</text>

			<!-- #ifdef MP-WEIXIN -->
			<view class="profile-form">
				<view class="profile-form__panel">
					<button class="avatar-picker" open-type="chooseAvatar" @chooseavatar="handleChooseAvatar">
						<text class="avatar-picker__text">选择头像</text>
						<view class="avatar-picker__ring">
							<image class="avatar-preview" :src="profileForm.avatarUrl || '/static/logo.png'" mode="aspectFill"></image>
						</view>
					</button>

					<view class="nickname-group">
						<text class="nickname-label">你的称呼</text>
						<view class="nickname-shell">
							<input
								class="nickname-input"
								type="nickname"
								:value="profileForm.nickName"
								maxlength="12"
								placeholder="写下你想被怎样称呼"
								placeholder-class="nickname-input__placeholder"
								@input="handleNicknameInput"
							/>
						</view>
					</view>
				</view>
			</view>
			<!-- #endif -->

			<button class="login-button" :loading="loading" @click="handleLogin">去登录</button>
			<text class="soft-note">让图案与心意，在这一刻慢慢成型。</text>
		</view>
	</view>
</template>

<script>
	import { getUser, setUser, ensureSeedData } from '@/utils/store.js'

	export default {
		data() {
			return {
				loading: false,
				profileForm: {
					nickName: '',
					avatarUrl: ''
				}
			}
		},
		onShow() {
			const user = getUser()
			if (user && user.loginSource !== 'guest') {
				uni.reLaunch({
					url: '/pages/index/index'
				})
			}
		},
		methods: {
			getLoginErrorMessage(error) {
				const rawMessage = error && (error.errMsg || error.message) ? (error.errMsg || error.message) : ''
				if (!rawMessage) {
					return '云端登录暂时不可用，可先用体验身份进入页面。'
				}

				if (rawMessage.indexOf('无法连接uniCloud本地调试服务') !== -1 || rawMessage.indexOf('本地调试服务') !== -1) {
					return '当前体验版还在尝试连接电脑本地的 uniCloud 调试服务，请重新发行为体验版后再试。'
				}

				if (rawMessage.indexOf('url not in domain list') !== -1) {
					return '当前微信后台请求域名还没有生效，请确认已添加并等待配置同步。'
				}

				if (rawMessage.indexOf('WX_CONFIG_MISSING') !== -1 || rawMessage.indexOf('AppSecret') !== -1 || rawMessage.indexOf('微信配置') !== -1) {
					return '当前正式登录还缺少微信配置，请检查云函数中的小程序 AppID / AppSecret。'
				}

				return rawMessage
			},
			async handleLogin() {
				if (this.loading) {
					return
				}

				this.loading = true

				// #ifdef MP-WEIXIN
				try {
					const profile = this.getFilledProfile()
					if (!profile) {
						this.loading = false
						uni.showToast({
							title: '先选头像并写下称呼',
							icon: 'none'
						})
						return
					}

					const loginRes = await this.getWechatCode()
					const cloudRes = await uniCloud.callFunction({
						name: 'wx-login',
						data: {
							code: loginRes.code,
							profile: {
								nickName: profile.nickName,
								avatarUrl: profile.avatarUrl
							}
						}
					})

					const result = cloudRes.result || {}
					if (!result.ok) {
						throw result
					}

					this.finishLogin({
						id: result.user.id,
						openid: result.user.openid,
						nickName: profile.nickName,
						avatarUrl: profile.avatarUrl,
						sessionToken: result.token,
						sessionExpireAt: result.expireAt,
						loginSource: 'unicloud'
					})
				} catch (error) {
					const content = this.getLoginErrorMessage(error)
					this.handleDevLoginFallback(content)
				}
				// #endif

				// #ifndef MP-WEIXIN
				this.finishLogin({
					nickName: '甜意来宾',
					avatarUrl: '/static/logo.png'
				})
				// #endif
			},
			finishLogin(user) {
				setUser(user)
				ensureSeedData()
				this.loading = false
				uni.reLaunch({
					url: '/pages/index/index'
				})
			},
			handleChooseAvatar(event) {
				this.profileForm.avatarUrl = event.detail && event.detail.avatarUrl ? event.detail.avatarUrl : ''
			},
			handleNicknameInput(event) {
				this.profileForm.nickName = event.detail.value
			},
			getFilledProfile() {
				const nickName = this.profileForm.nickName.trim()
				const avatarUrl = this.profileForm.avatarUrl
				if (!nickName || !avatarUrl) {
					return null
				}

				return {
					nickName,
					avatarUrl
				}
			},
			getWechatCode() {
				return new Promise((resolve, reject) => {
					uni.login({
						provider: 'weixin',
						success: resolve,
						fail: reject
					})
				})
			},
			handleDevLoginFallback(message) {
				this.loading = false
				uni.showModal({
					title: '授权暂不可用',
					content: message || '当前是开发者工具游客模式或未配置 AppID，可先用体验身份进入调试页面。',
					confirmText: '体验进入',
					cancelText: '再试一次',
					success: ({ confirm }) => {
						if (!confirm) {
							return
						}

						this.finishLogin({
							nickName: '甜意来宾',
							avatarUrl: '/static/logo.png',
							loginSource: 'guest'
						})
					}
				})
			}
		}
	}
</script>

<style>
	.login-page {
		position: relative;
		min-height: 100vh;
		padding: 48rpx;
		background-color: #fcfaf6;
		background-image: radial-gradient(circle at 20% 18%, rgba(212, 154, 90, 0.12) 0, rgba(212, 154, 90, 0.12) 12%, transparent 13%), radial-gradient(circle at 82% 78%, rgba(255, 255, 255, 0.8) 0, rgba(255, 255, 255, 0.8) 18%, transparent 19%), linear-gradient(180deg, rgba(255, 253, 250, 0.96), rgba(247, 239, 227, 0.94) 72%, rgba(252, 250, 246, 0.98)), linear-gradient(0deg, rgba(212, 154, 90, 0.03) 1rpx, transparent 1rpx), linear-gradient(90deg, rgba(212, 154, 90, 0.022) 1rpx, transparent 1rpx);
		background-size: auto, auto, auto, 38rpx 38rpx, 38rpx 38rpx;
		display: flex;
		align-items: center;
		justify-content: center;
		overflow: hidden;
	}

	.orb {
		position: absolute;
		border-radius: 50%;
		background: rgba(212, 154, 90, 0.12);
	}

	.orb-left {
		width: 280rpx;
		height: 280rpx;
		left: -60rpx;
		top: 180rpx;
	}

	.orb-right {
		width: 360rpx;
		height: 360rpx;
		right: -120rpx;
		bottom: 140rpx;
	}

	.login-card {
		position: relative;
		width: 100%;
		padding: 72rpx 44rpx;
		border-radius: 40rpx;
		background: rgba(255, 255, 255, 0.86);
		box-shadow: 0 30rpx 80rpx rgba(142, 100, 49, 0.12);
		display: flex;
		flex-direction: column;
		align-items: center;
	}

	.brand-logo {
		width: 144rpx;
		height: 144rpx;
		border-radius: 36rpx;
	}

	.brand-name {
		margin-top: 22rpx;
		font-size: 24rpx;
		letter-spacing: 8rpx;
		color: #b88b61;
	}

	.login-title {
		margin-top: 26rpx;
		font-size: 56rpx;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
		color: #352a20;
	}

	.login-subtitle {
		margin-top: 18rpx;
		font-size: 28rpx;
		line-height: 1.7;
		text-align: center;
		color: #7c6d5d;
	}

	.login-button {
		width: 100%;
		margin-top: 54rpx;
		border: none;
		border-radius: 999rpx;
		background: #d49a5a;
		color: #ffffff;
		font-size: 30rpx;
		line-height: 96rpx;
		box-shadow: 0 20rpx 40rpx rgba(212, 154, 90, 0.26);
	}

	.login-button::after {
		border: none;
	}

	.profile-form {
		width: 100%;
		margin-top: 40rpx;
	}

	.profile-form__panel {
		padding: 32rpx 28rpx 28rpx;
		border-radius: 32rpx;
		background: linear-gradient(180deg, rgba(255, 253, 249, 0.96), rgba(247, 239, 229, 0.92));
		border: 1rpx solid rgba(212, 154, 90, 0.14);
		box-shadow: inset 0 1rpx 0 rgba(255, 255, 255, 0.8);
	}

	.avatar-picker {
		padding: 0;
		border: none;
		background: transparent;
		display: flex;
		flex-direction: column;
		align-items: center;
	}

	.avatar-picker::after {
		border: none;
	}

	.avatar-picker__ring {
		padding: 8rpx;
		border-radius: 50%;
		background: linear-gradient(145deg, rgba(212, 154, 90, 0.22), rgba(255, 255, 255, 0.86));
	}

	.avatar-preview {
		width: 116rpx;
		height: 116rpx;
		border-radius: 50%;
		background: #f3e7d9;
		border: 2rpx solid rgba(212, 154, 90, 0.24);
		box-shadow: 0 12rpx 26rpx rgba(186, 132, 78, 0.14);
	}

	.avatar-picker__text {
		margin-bottom: 16rpx;
		font-size: 22rpx;
		color: #b08863;
	}

	.nickname-group {
		margin-top: 30rpx;
	}

	.nickname-label {
		display: block;
		margin-bottom: 14rpx;
		font-size: 22rpx;
		text-align: center;
		color: #9a8269;
	}

	.nickname-shell {
		padding: 0 28rpx;
		height: 96rpx;
		border-radius: 999rpx;
		background: #f7f0e7;
		border: 1rpx solid rgba(212, 154, 90, 0.12);
		display: flex;
		align-items: center;
	}

	.nickname-input {
		width: 100%;
		height: 96rpx;
		font-size: 28rpx;
		color: #352a20;
		text-align: center;
	}

	.nickname-input__placeholder {
		color: #b4a593;
	}

	.soft-note {
		margin-top: 28rpx;
		font-size: 22rpx;
		color: #b0a292;
	}
</style>
