<template>
	<scroll-view class="list-page" scroll-y>
		<view v-if="orders.length">
			<view v-for="item in orders" :key="item.id" class="list-card">
				<view class="list-head">
					<text class="list-title">{{ item.title }}</text>
					<text class="status-tag">{{ item.status }}</text>
				</view>
				<text class="list-meta">{{ item.type }} · {{ item.createdAt }}</text>
				<text class="list-note">{{ item.note || '已为你妥帖记录这份甜意。' }}</text>
				<text class="list-price">¥{{ item.price }}</text>
			</view>
		</view>
		<view v-else class="empty-card">
			<text class="empty-title">还没有订单</text>
			<text class="empty-copy">先去挑一幅喜欢的糖画，甜意很快就会来到这里。</text>
		</view>

		<view class="footer-copy-shell">
			<view class="footer-line"></view>
			<text class="footer-copy">方寸糖艺，即刻成型</text>
			<view class="footer-line"></view>
		</view>
	</scroll-view>
</template>

<script>
	import { getUser, getOrders } from '@/utils/store.js'

	export default {
		data() {
			return {
				orders: []
			}
		},
		onShow() {
			if (!getUser()) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			this.loadOrders()
		},
		methods: {
			async loadOrders() {
				try {
					this.orders = await getOrders()
				} catch (error) {
					this.orders = []
					uni.showToast({
						title: error.message || '订单暂时没有取到',
						icon: 'none'
					})
				}
			}
		}
	}
</script>

<style>
	.list-page {
		height: 100vh;
	}

	.list-card,
	.empty-card {
		margin: 28rpx;
		padding: 30rpx 28rpx;
		border-radius: 30rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 48rpx rgba(105, 77, 45, 0.08);
	}

	.list-head {
		display: flex;
		justify-content: space-between;
		align-items: center;
	}

	.list-title,
	.list-meta,
	.list-note,
	.list-price,
	.empty-title,
	.empty-copy {
		display: block;
	}

	.list-title,
	.empty-title {
		font-size: 32rpx;
		color: #3b2f24;
	}

	.status-tag {
		padding: 10rpx 20rpx;
		border-radius: 999rpx;
		background: #f7ecde;
		font-size: 22rpx;
		color: #b27b45;
	}

	.list-meta {
		margin-top: 14rpx;
		font-size: 22rpx;
		color: #ac9783;
	}

	.list-note,
	.empty-copy {
		margin-top: 18rpx;
		font-size: 24rpx;
		line-height: 1.8;
		color: #866f59;
	}

	.list-price {
		margin-top: 18rpx;
		font-size: 38rpx;
		color: #b17642;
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
