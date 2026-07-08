<template>
	<scroll-view class="profile-page" scroll-y>
		<view class="profile-card">
			<image class="avatar" :src="user.avatarUrl || '/static/logo.png'" mode="aspectFill"></image>
			<view class="profile-copy">
				<text class="profile-name">{{ user.nickName || '甜意来宾' }}</text>
				<text class="profile-note">欢迎回来，今天也适合留下一点甜。</text>
			</view>
		</view>

		<view class="menu-card">
			<view class="menu-item" @click="openPage('/pages/orders/index')">
				<text>我的订单</text>
				<text class="menu-meta">{{ orderCount }} 条</text>
			</view>
			<view class="menu-item" @click="openPage('/pages/records/index')">
				<text>打印记录</text>
				<text class="menu-meta">{{ recordCount }} 条</text>
			</view>
			<view class="menu-item" @click="openPage('/pages/coupons/index')">
				<text>我的优惠券</text>
				<text class="menu-meta">{{ couponCount }} 张</text>
			</view>
		</view>

		<view class="logout-card" @click="logout">退出登录</view>

		<view class="footer-copy-shell">
			<view class="footer-line"></view>
			<text class="footer-copy">方寸糖艺，即刻成型</text>
			<view class="footer-line"></view>
		</view>
	</scroll-view>
</template>

<script>
	import {
		getUser,
		clearUser,
		getAssetSummary
	} from '@/utils/store.js'

	export default {
		data() {
			return {
				user: {},
				orderCount: 0,
				recordCount: 0,
				couponCount: 0
			}
		},
		onShow() {
			const user = getUser()
			if (!user) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			this.user = user
			this.loadSummary()
		},
		methods: {
			async loadSummary() {
				try {
					const summary = await getAssetSummary()
					this.orderCount = summary.orderCount || 0
					this.recordCount = summary.recordCount || 0
					this.couponCount = summary.couponCount || 0
				} catch (error) {
					this.orderCount = 0
					this.recordCount = 0
					this.couponCount = 0
					uni.showToast({
						title: error.message || '个人数据暂时没有取到',
						icon: 'none'
					})
				}
			},
			openPage(url) {
				uni.navigateTo({
					url
				})
			},
			logout() {
				uni.showModal({
					title: '退出登录',
					content: '退出后会回到登录页。',
					confirmColor: '#d54e47',
					success: ({ confirm }) => {
						if (!confirm) {
							return
						}

						clearUser()
						uni.reLaunch({
							url: '/pages/login/index'
						})
					}
				})
			}
		}
	}
</script>

<style>
	.profile-page {
		height: 100vh;
	}

	.profile-card,
	.menu-card,
	.logout-card {
		margin: 28rpx;
		border-radius: 32rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 48rpx rgba(105, 77, 45, 0.08);
	}

	.profile-card {
		padding: 34rpx 30rpx;
		display: flex;
		align-items: center;
	}

	.avatar {
		width: 110rpx;
		height: 110rpx;
		border-radius: 50%;
		background: #f3e7d9;
	}

	.profile-copy {
		margin-left: 24rpx;
	}

	.profile-name {
		display: block;
		font-size: 34rpx;
		color: #392d22;
	}

	.profile-note {
		display: block;
		margin-top: 12rpx;
		font-size: 24rpx;
		line-height: 1.7;
		color: #8a7561;
	}

	.menu-card {
		padding: 0 28rpx;
	}

	.menu-item {
		display: flex;
		justify-content: space-between;
		align-items: center;
		padding: 30rpx 0;
		font-size: 28rpx;
		color: #3a2f25;
		border-bottom: 1rpx solid #f1e7db;
	}

	.menu-item:last-child {
		border-bottom: none;
	}

	.menu-meta {
		font-size: 22rpx;
		color: #af9a86;
	}

	.logout-card {
		padding: 30rpx;
		font-size: 28rpx;
		text-align: center;
		color: #d0544d;
	}

	.footer-copy-shell {
		display: flex;
		align-items: center;
		justify-content: center;
		padding: 10rpx 0 40rpx;
	}

	.footer-line {
		width: 112rpx;
		height: 1rpx;
		background: rgba(184, 174, 163, 0.55);
	}

	.footer-copy {
		font-size: 22rpx;
		margin: 0 18rpx;
		color: #b8aea3;
	}
</style>
