<template>
	<scroll-view class="image-page" scroll-y>
		<view class="guide-wrap">
			<text class="guide-copy">选一张好图，让糖线好好说话</text>
		</view>

		<view class="sample-list">
			<view v-for="item in samples" :key="item.id" class="sample-card">
				<view class="sample-compare">
					<view class="sample-photo" :style="getPhotoStyle(item)">
						<text class="sample-photo__label">{{ item.photoLabel }}</text>
					</view>
					<view class="sample-bridge">
						<view class="sample-bridge__dot"></view>
						<view class="sample-bridge__line"></view>
						<view class="sample-bridge__dot sample-bridge__dot--end"></view>
					</view>
					<view class="sample-result" :style="getResultStyle(item)">
						<view class="sample-result__glow" :style="getGlowStyle(item)"></view>
						<text class="sample-result__label" :style="getLabelStyle(item)">{{ item.resultLabel }}</text>
					</view>
				</view>
			</view>
		</view>

		<view class="upload-card">
			<view v-if="!selectedImagePath">
				<view class="upload-tip-box">
					<text class="upload-tip">1. 请上传高清图片</text>
					<text class="upload-tip">2. 请确保图片背景为纯色</text>
					<text class="upload-tip">3. 图片主体居中</text>
				</view>
				<button class="upload-button" @click="chooseImage">选择图片</button>
			</view>

			<view v-else>
				<image class="selected-image" :src="selectedImagePath" mode="aspectFill"></image>

				<view v-if="generating" class="progress-shell">
					<view class="progress-track">
						<view class="progress-fill" :style="{ width: progress + '%' }"></view>
					</view>
					<text class="progress-copy">{{ progressText }}</text>
				</view>

				<button v-else-if="!generatedArtwork.id" class="create-button" @click="startCreate">开始绘创</button>
				<button v-else class="secondary-button" @click="chooseImage">换一张图，再试试看</button>
			</view>
		</view>

		<view v-if="generatedArtwork.id" class="result-card">
			<text class="result-title">为你生成的糖画</text>
			<view class="result-art" :style="getResultStyle(generatedArtwork)">
				<view class="result-art__glow" :style="getGlowStyle(generatedArtwork)"></view>
				<text class="result-art__mark" :style="getLabelStyle(generatedArtwork)">{{ generatedArtwork.previewLabel }}</text>
			</view>
			<text class="result-name">{{ generatedArtwork.title }}</text>
			<text class="result-note">当前暂不支持查看真实糖画效果，请以最终制作结果为准。</text>
			<text class="result-price">¥{{ generatedArtwork.price }}</text>
			<button class="make-button" :loading="submitting" @click="createArtworkOrder">开始制作</button>
		</view>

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
		getImageSamples,
		buildImageArtwork,
		createPurchase,
		checkServiceAvailability,
		uploadImageArtwork
	} from '@/utils/store.js'

	export default {
		data() {
			return {
				samples: [],
				selectedImagePath: '',
				generatedArtwork: {},
				generating: false,
				submitting: false,
				progress: 0,
				progressText: '',
				progressTimer: null
			}
		},
		onShow() {
			if (!getUser()) {
				uni.reLaunch({
					url: '/pages/login/index'
				})
				return
			}

			this.samples = getImageSamples().slice(0, 2)
		},
		onUnload() {
			this.clearTimer()
		},
		methods: {
			getPhotoStyle(item) {
				return {
					background: `linear-gradient(145deg, #ffffff, ${item.secondary})`
				}
			},
			getResultStyle(item) {
				return {
					background: `linear-gradient(145deg, ${item.secondary}, #ffffff 72%)`
				}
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
			chooseImage() {
				uni.chooseImage({
					count: 1,
					sizeType: ['compressed'],
					sourceType: ['album', 'camera'],
					success: ({ tempFilePaths, tempFiles }) => {
						const filePath = tempFilePaths[0] || ''
						const file = tempFiles && tempFiles[0] ? tempFiles[0] : null
						const fileType = file && typeof file.type === 'string' ? file.type.toLowerCase() : ''
						const isSupported = /\.(jpg|jpeg|png)(?:\?|$)/i.test(filePath) || /^image\/(jpeg|png)$/.test(fileType)

						if (!isSupported) {
							uni.showToast({
								title: '仅接受 jpg / png',
								icon: 'none'
							})
							return
						}

						if (file && file.size > 5 * 1024 * 1024) {
							uni.showToast({
								title: '图片轻一点，更容易看清心意',
								icon: 'none'
							})
							return
						}

						this.clearTimer()
						this.selectedImagePath = filePath
						this.generatedArtwork = {}
						this.generating = false
						this.submitting = false
						this.progress = 0
						this.progressText = ''
					},
					fail: (error) => {
						if (error && error.errMsg && error.errMsg.indexOf('cancel') !== -1) {
							return
						}

						uni.showToast({
							title: '信号打了个盹，下拉试试',
							icon: 'none'
						})
					}
				})
			},
			startCreate() {
				if (!this.selectedImagePath) {
					uni.showToast({
						title: '先选一张图片吧',
						icon: 'none'
					})
					return
				}

				this.generatedArtwork = {}
				this.generating = true
				this.progress = 10
				const messages = ['正在捕捉轮廓…', '为你调出糖的线条…', '正在把轻重缓缓收匀…', '糖画快要成型了…']
				let step = 0
				this.progressText = messages[step]

				this.clearTimer()
				this.progressTimer = setInterval(() => {
					step += 1
					this.progress = Math.min(100, this.progress + 30)
					this.progressText = messages[Math.min(step, messages.length - 1)]

					if (this.progress >= 100) {
						this.clearTimer()
						this.generating = false
						this.generatedArtwork = buildImageArtwork(this.selectedImagePath)
					}
				}, 800)
			},
			createArtworkOrder() {
				if (this.submitting) {
					return
				}

				this.ensureDeviceAvailable('图片绘创')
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
					title: '开始制作',
					content: '确认后会先上传原图，再为你创建制作订单并加入糖画队列。',
					confirmText: '开始',
					success: async ({ confirm }) => {
						if (!confirm) {
							return
						}

						this.submitting = true
						try {
							const uploadedImage = await uploadImageArtwork(this.selectedImagePath)
							const purchasePayload = {
								title: this.generatedArtwork.title,
								price: this.generatedArtwork.price,
								type: '图片绘创',
								note: this.generatedArtwork.description,
								taskPayload: {
									assetUrl: uploadedImage.assetUrl,
									assetType: uploadedImage.assetType,
									fileID: uploadedImage.fileID,
									previewLabel: this.generatedArtwork.previewLabel || '',
									renderMode: 'image-to-line'
								}
							}

							await createPurchase(purchasePayload)
							this.submitting = false
							uni.navigateTo({
								url: '/pages/records/index'
							})
						} catch (error) {
							this.submitting = false
							uni.showToast({
								title: error.message || '队列暂时没有接住这份甜意',
								icon: 'none'
							})
							return
						}
					}
				})
			},
			clearTimer() {
				if (this.progressTimer) {
					clearInterval(this.progressTimer)
					this.progressTimer = null
				}
			}
		}
	}
</script>

<style>
	.image-page {
		height: 100vh;
	}

	.guide-wrap {
		padding: 26rpx 28rpx 0;
	}

	.guide-copy {
		display: block;
		font-size: 22rpx;
		text-align: center;
		color: #b4a493;
		margin-bottom: 22rpx;
	}

	.sample-list {
		padding: 20rpx 28rpx 0;
	}

	.sample-card,
	.upload-card,
	.result-card {
		padding: 30rpx 28rpx;
		border-radius: 32rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 48rpx rgba(105, 77, 45, 0.08);
	}

	.sample-card {
		width: 100%;
		margin: 0 0 20rpx;
		padding: 24rpx;
	}

	.upload-card,
	.result-card {
		margin: 0 28rpx 28rpx;
	}

	.sample-compare {
		display: flex;
		align-items: center;
		justify-content: space-between;
	}

	.sample-photo,
	.sample-result {
		width: 230rpx;
		height: 230rpx;
		border-radius: 24rpx;
		position: relative;
		overflow: hidden;
		display: flex;
		align-items: center;
		justify-content: center;
	}

	.sample-photo {
		border: 2rpx solid #f2e7d8;
	}

	.sample-photo__label,
	.sample-result__label {
		position: relative;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
	}

	.sample-photo__label {
		font-size: 42rpx;
		color: #7e6d5c;
	}

	.sample-bridge {
		width: 68rpx;
		display: flex;
		flex-direction: column;
		align-items: center;
		justify-content: center;
	}

	.sample-bridge__dot {
		width: 12rpx;
		height: 12rpx;
		border-radius: 50%;
		background: rgba(212, 154, 90, 0.55);
	}

	.sample-bridge__dot--end {
		background: rgba(212, 154, 90, 0.82);
	}

	.sample-bridge__line {
		width: 2rpx;
		height: 64rpx;
		margin: 10rpx 0;
		background: linear-gradient(180deg, rgba(212, 154, 90, 0.2), rgba(212, 154, 90, 0.75));
	}

	.sample-result__glow {
		position: absolute;
		width: 108rpx;
		height: 108rpx;
		border-radius: 50%;
		opacity: 0.18;
	}

	.sample-result__label {
		font-size: 78rpx;
	}

	.upload-button,
	.create-button,
	.secondary-button,
	.make-button {
		border: none;
		border-radius: 999rpx;
		font-size: 30rpx;
		line-height: 92rpx;
	}

	.upload-button,
	.create-button,
	.make-button {
		background: #d49a5a;
		color: #ffffff;
		box-shadow: 0 16rpx 36rpx rgba(212, 154, 90, 0.24);
	}

	.secondary-button {
		margin-top: 28rpx;
		background: #f7efe5;
		color: #9f7850;
		border: 2rpx solid rgba(212, 154, 90, 0.24);
	}

	.upload-button::after,
	.create-button::after,
	.secondary-button::after,
	.make-button::after {
		border: none;
	}

	.upload-tip,
	.progress-copy,
	.result-title,
	.result-name,
	.result-note,
	.result-price,
	.footer-copy {
		display: block;
	}

	.upload-tip {
		margin-bottom: 14rpx;
		font-size: 22rpx;
		text-align: center;
		color: #b0a290;
	}

	.upload-tip-box {
		padding: 22rpx 20rpx 8rpx;
		border-radius: 24rpx;
		background: #f8f1e8;
		border: 1rpx solid rgba(212, 154, 90, 0.16);
	}

	.upload-tip-box .upload-tip:last-child {
		margin-bottom: 0;
	}

	.upload-button {
		margin-top: 18rpx;
	}

	.selected-image {
		width: 100%;
		height: 360rpx;
		border-radius: 28rpx;
		background: #f4ece2;
	}

	.create-button {
		margin-top: 28rpx;
	}

	.progress-shell {
		margin-top: 28rpx;
	}

	.progress-track {
		height: 20rpx;
		border-radius: 999rpx;
		background: #efe2d0;
		overflow: hidden;
	}

	.progress-fill {
		height: 100%;
		border-radius: 999rpx;
		background: linear-gradient(90deg, #c9884f, #e0b37d);
		transition: width 0.4s ease;
	}

	.progress-copy {
		margin-top: 16rpx;
		font-size: 24rpx;
		color: #8b745d;
	}

	.result-card {
		margin-top: 0;
	}

	.result-title {
		font-size: 30rpx;
		color: #3f3125;
	}

	.result-art {
		position: relative;
		height: 420rpx;
		margin-top: 24rpx;
		border-radius: 28rpx;
		overflow: hidden;
		display: flex;
		align-items: center;
		justify-content: center;
		border: 4rpx solid rgba(255, 255, 255, 0.75);
	}

	.result-art__glow {
		position: absolute;
		width: 148rpx;
		height: 148rpx;
		border-radius: 50%;
		opacity: 0.18;
	}

	.result-art__mark {
		position: relative;
		font-size: 120rpx;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
	}

	.result-name {
		margin-top: 20rpx;
		font-size: 34rpx;
		color: #352a20;
	}

	.result-note {
		margin-top: 14rpx;
		font-size: 24rpx;
		line-height: 1.8;
		color: #8f7c69;
	}

	.result-price {
		margin-top: 14rpx;
		font-size: 40rpx;
		color: #b17642;
	}

	.make-button {
		margin-top: 28rpx;
	}

	.footer-copy-shell {
		display: flex;
		align-items: center;
		justify-content: center;
		padding: 4rpx 0 40rpx;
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
