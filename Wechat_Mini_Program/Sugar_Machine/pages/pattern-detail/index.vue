<template>
	<view class="detail-page" v-if="pattern.id">
		<view class="detail-art" :style="getPreviewStyle(pattern)">
			<image
				v-if="shouldShowPatternImage(pattern)"
				class="detail-art__image"
				:src="pattern.imageUrl"
				mode="aspectFill"
				@error.stop="handlePatternImageError"
			></image>
			<view v-if="shouldShowPatternImage(pattern)" class="detail-art__veil"></view>
			<template v-else>
				<view class="detail-art__glow" :style="getGlowStyle(pattern)"></view>
				<text class="detail-art__label" :style="getLabelStyle(pattern)">{{ pattern.previewLabel }}</text>
			</template>
		</view>

		<view class="detail-panel">
			<text class="detail-name">{{ pattern.name }}</text>
			<text v-if="pattern.description" class="detail-desc">{{ pattern.description }}</text>
			<view class="price-row">
				<text class="price-label">绘糖价格</text>
				<text class="detail-price">¥{{ pattern.price }}</text>
			</view>
			<text class="detail-tip">确认后会为你生成待制作订单，并加入糖画队列。</text>
		</view>

		<view class="action-bar">
			<button class="pay-button" @click="createPatternOrder">开始绘糖</button>
		</view>
	</view>
</template>

<script>
	import { getUser, getPatternById, createPurchase, checkServiceAvailability } from '@/utils/store.js'

	export default {
		data() {
			return {
				pattern: {},
				patternImageFailed: false
			}
		},
		onLoad(options) {
			if (options.id) {
				this.pattern = getPatternById(options.id) || {}
				this.patternImageFailed = false
			}
		},
		onShow() {
			if (!getUser()) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			if (!this.pattern.id) {
				uni.showToast({
					title: '这幅糖画还没准备好',
					icon: 'none'
				})
				setTimeout(() => {
					uni.navigateBack({
						delta: 1
					})
				}, 600)
			}
		},
		methods: {
			getPreviewStyle(item) {
				return {
					background: `linear-gradient(145deg, ${item.secondary}, #ffffff 70%)`
				}
			},
			shouldShowPatternImage(item) {
				return !!(item && item.imageUrl && !this.patternImageFailed)
			},
			handlePatternImageError() {
				this.patternImageFailed = true
			},
			getGlowStyle(item) {
				return {
					background: item.accent
				}
			},
			getLabelStyle(item) {
				return {
					color: item.accent
				}
			},
			createPatternOrder() {
				this.ensureDeviceAvailable('图案商城')
			},
			async ensureDeviceAvailable(orderType) {
				let availability = null
				try {
					availability = await checkServiceAvailability(orderType)
				} catch (error) {
					uni.showToast({
						title: error.message || '设备状态暂时没有取到',
						icon: 'none'
					})
					return
				}

				if (!availability.available) {
					uni.showToast({
						title: availability.message || '糖画机正在小憩，稍后再来看看',
						icon: 'none'
					})
					return
				}

				uni.showModal({
					title: '开始绘糖',
					content: `确认后会为你创建 ${this.pattern.name} 的制作订单，并加入糖画队列。`,
					confirmText: '开始',
					success: async ({ confirm }) => {
						if (!confirm) {
							return
						}

						const purchasePayload = {
							title: this.pattern.name,
							price: this.pattern.price,
							type: '图案商城',
							note: this.pattern.description,
							taskPayload: {
								patternId: this.pattern.id,
								previewLabel: this.pattern.previewLabel || '',
								categoryId: this.pattern.categoryId || ''
							}
						}

						try {
							await createPurchase(purchasePayload)
							uni.showModal({
								title: '已为你排入绘糖队列',
								content: '可以去打印记录里看看当前进度。',
								confirmText: '去看看',
								cancelText: '稍后再说',
								success: ({ confirm: goRecord }) => {
									if (goRecord) {
										uni.navigateTo({
											url: '/pages/records/index'
										})
										return
									}

									uni.navigateBack({
										delta: 1
									})
								}
							})
						} catch (error) {
							uni.showToast({
								title: error.message || '队列暂时没有接住这份甜意',
								icon: 'none'
							})
						}
					}
				})
			}
		}
	}
</script>

<style>
	.detail-page {
		min-height: 100vh;
		padding: 28rpx 28rpx 220rpx;
	}

	.detail-art {
		position: relative;
		height: 760rpx;
		border-radius: 40rpx;
		overflow: hidden;
		display: flex;
		align-items: center;
		justify-content: center;
		box-shadow: 0 24rpx 60rpx rgba(104, 75, 42, 0.12);
	}

	.detail-art__image,
	.detail-art__veil {
		position: absolute;
		inset: 0;
	}

	.detail-art__image {
		width: 100%;
		height: 100%;
	}

	.detail-art__veil {
		background: linear-gradient(180deg, rgba(255, 253, 249, 0.04), rgba(255, 253, 249, 0.24) 100%);
	}

	.detail-art__glow {
		position: absolute;
		width: 420rpx;
		height: 420rpx;
		border-radius: 50%;
		opacity: 0.2;
	}

	.detail-art__label {
		position: relative;
		font-size: 190rpx;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
	}

	.detail-panel {
		margin-top: -80rpx;
		padding: 34rpx 30rpx;
		border-radius: 32rpx;
		background: rgba(255, 255, 255, 0.94);
		box-shadow: 0 22rpx 50rpx rgba(94, 67, 38, 0.1);
		position: relative;
	}

	.detail-name {
		display: block;
		font-size: 40rpx;
		color: #34291f;
	}

	.detail-desc {
		display: block;
		margin-top: 18rpx;
		font-size: 26rpx;
		line-height: 1.8;
		color: #7f6e5e;
	}

	.price-row {
		margin-top: 28rpx;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}

	.price-label {
		font-size: 24rpx;
		color: #9e8871;
	}

	.detail-price {
		font-size: 46rpx;
		color: #b17642;
	}

	.detail-tip {
		display: block;
		margin-top: 14rpx;
		font-size: 22rpx;
		line-height: 1.7;
		color: #b29d89;
	}

	.action-bar {
		position: fixed;
		left: 0;
		right: 0;
		bottom: 0;
		padding: 24rpx 28rpx 36rpx;
		background: rgba(252, 250, 246, 0.96);
	}

	.pay-button {
		border: none;
		border-radius: 999rpx;
		background: #d49a5a;
		color: #ffffff;
		font-size: 30rpx;
		line-height: 94rpx;
		box-shadow: 0 18rpx 36rpx rgba(212, 154, 90, 0.28);
	}

	.pay-button::after {
		border: none;
	}
</style>
