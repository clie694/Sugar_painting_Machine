<template>
	<scroll-view class="list-page" scroll-y>
		<view v-if="coupons.length">
			<view v-for="item in coupons" :key="item.id" class="coupon-card">
				<view class="coupon-amount">
					<text class="coupon-currency">¥</text>
					<text class="coupon-number">{{ item.amount }}</text>
				</view>
				<view class="coupon-copy">
					<text class="coupon-title">{{ item.title }}</text>
					<text class="coupon-desc">{{ item.desc }}</text>
					<text class="coupon-expire">有效期至 {{ item.expireAt }}</text>
				</view>
				<text class="coupon-status">{{ item.status }}</text>
			</view>
		</view>
		<view v-else class="empty-card">
			<text class="empty-title">还没有优惠券</text>
			<text class="empty-copy">下次来时，也许会遇见一张刚刚好的甜意礼遇。</text>
		</view>

		<view class="footer-copy-shell">
			<view class="footer-line"></view>
			<text class="footer-copy">方寸糖艺，即刻成型</text>
			<view class="footer-line"></view>
		</view>
	</scroll-view>
</template>

<script>
	import { getUser, getCoupons } from '@/utils/store.js'

	export default {
		data() {
			return {
				coupons: []
			}
		},
		onShow() {
			if (!getUser()) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			this.loadCoupons()
		},
		methods: {
			async loadCoupons() {
				try {
					this.coupons = await getCoupons()
				} catch (error) {
					this.coupons = []
					uni.showToast({
						title: error.message || '优惠券暂时没有取到',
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

	.coupon-card,
	.empty-card {
		margin: 28rpx;
		padding: 28rpx;
		border-radius: 30rpx;
		background: linear-gradient(145deg, #fffdf9, #f6ebdd);
		box-shadow: 0 20rpx 48rpx rgba(105, 77, 45, 0.08);
		display: flex;
		align-items: center;
	}

	.coupon-amount {
		min-width: 132rpx;
		text-align: center;
		color: #b17642;
	}

	.coupon-currency,
	.coupon-number,
	.coupon-title,
	.coupon-desc,
	.coupon-expire,
	.empty-title,
	.empty-copy {
		display: block;
	}

	.coupon-currency {
		font-size: 24rpx;
	}

	.coupon-number {
		font-size: 58rpx;
	}

	.coupon-copy {
		flex: 1;
		margin-left: 24rpx;
	}

	.coupon-title,
	.empty-title {
		font-size: 30rpx;
		color: #3b2f24;
	}

	.coupon-desc,
	.coupon-expire,
	.empty-copy {
		margin-top: 10rpx;
		font-size: 22rpx;
		line-height: 1.7;
		color: #8f7a66;
	}

	.coupon-status {
		padding: 10rpx 18rpx;
		border-radius: 999rpx;
		background: rgba(255, 255, 255, 0.7);
		font-size: 22rpx;
		color: #a37141;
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
