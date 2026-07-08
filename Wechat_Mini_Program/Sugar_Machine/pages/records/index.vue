<template>
	<scroll-view class="list-page" scroll-y>
		<view v-if="records.length">
			<view v-for="item in records" :key="item.id" class="list-card">
				<view class="list-head">
					<text class="list-title">{{ item.title }}</text>
					<text :class="['status-tag', getStatusClass(item.status)]">{{ item.status }}</text>
				</view>
				<text class="list-meta">送往糖画机时间 · {{ item.createdAt }}</text>
				<view v-if="item.status === '已完成'" class="line-art-placeholder">
					<text class="line-art-placeholder-title">糖画已经制作完成</text>
					<text class="line-art-placeholder-copy">这次的制作已经顺利收糖，可以安心在订单里查看状态。</text>
				</view>
				<view v-else-if="item.status === '制作失败' && item.failReason" class="line-art-placeholder line-art-placeholder--warn">
					<text class="line-art-placeholder-title">这次没能顺利收糖</text>
					<text class="line-art-placeholder-copy">{{ item.failReason }}</text>
				</view>
			</view>
		</view>
		<view v-else class="empty-card">
			<text class="empty-title">还没有打印记录</text>
			<text class="empty-copy">当你完成绘糖后，这里会安静记录每一次制作进度。</text>
		</view>

		<view class="footer-copy-shell">
			<view class="footer-line"></view>
			<text class="footer-copy">方寸糖艺，即刻成型</text>
			<view class="footer-line"></view>
		</view>
	</scroll-view>
</template>

<script>
	import { getUser, getPrintRecords } from '@/utils/store.js'

	export default {
		data() {
			return {
				records: []
			}
		},
		onShow() {
			if (!getUser()) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			this.loadRecords()
		},
		methods: {
			getStatusClass(status) {
				if (status === '制作中') {
					return 'status-tag--active'
				}

				if (status === '已完成') {
					return 'status-tag--done'
				}

				if (status === '制作失败') {
					return 'status-tag--warn'
				}

				return ''
			},

			async loadRecords() {
				try {
					this.records = await getPrintRecords()
				} catch (error) {
					this.records = []
					uni.showToast({
						title: error.message || '记录暂时没有取到',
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
		background: #f0ebe3;
		font-size: 22rpx;
		color: #8f7a66;
	}

	.status-tag--active {
		background: #f7ecde;
		color: #b27b45;
	}

	.status-tag--done {
		background: #e8f3ea;
		color: #5f8567;
	}

	.status-tag--warn {
		background: #f7e7e4;
		color: #b86a57;
	}

	.list-meta,
	.empty-copy {
		margin-top: 16rpx;
		font-size: 24rpx;
		line-height: 1.8;
		color: #8a7561;
	}

	.line-art-placeholder {
		margin-top: 22rpx;
		padding: 22rpx;
		border-radius: 24rpx;
		background: linear-gradient(145deg, rgba(249, 243, 233, 0.96), rgba(255, 255, 255, 0.98));
		border: 1rpx solid rgba(208, 189, 164, 0.28);
	}

	.line-art-placeholder--warn {
		background: linear-gradient(145deg, rgba(251, 239, 234, 0.96), rgba(255, 250, 248, 0.98));
		border-color: rgba(212, 161, 147, 0.34);
	}

	.line-art-placeholder-copy {
		display: block;
		margin-top: 14rpx;
		font-size: 24rpx;
		line-height: 1.8;
		color: #8a7561;
	}

	.line-art-placeholder-title {
		display: block;
		font-size: 28rpx;
		color: #4c3b2d;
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
