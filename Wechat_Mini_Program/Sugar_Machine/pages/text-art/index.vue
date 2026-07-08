<template>
	<scroll-view class="text-page" scroll-y>
		<view class="intro-card">
			<text class="intro-title">文字入画</text>
			<text class="intro-subtitle">一句话，一笔糖。把此刻想说的，慢慢化成看得见的甜。</text>
		</view>

		<scroll-view class="sample-scroll" scroll-x>
			<view class="sample-row">
					<view v-for="item in samples" :key="item.id" class="sample-card">
						<view class="sample-art" :style="getPreviewStyle(item)">
							<view class="sample-art__glow" :style="getGlowStyle(item)"></view>
							<text class="sample-art__label" :style="getLabelStyle(item)">{{ item.previewLabel }}</text>
						</view>
						<text class="sample-text">{{ item.text }}</text>
						<text v-if="item.title" class="sample-title">{{ item.title }}</text>
					</view>
			</view>
		</scroll-view>

		<view class="input-card">
			<text class="input-label">写下你此刻所想…</text>
			<view class="input-shell">
				<input
					class="idea-input"
					:value="inputText"
					maxlength="30"
					placeholder="例如：长翅膀的小猫、圆滚滚的兔子"
					placeholder-class="idea-input__placeholder"
					@input="handleInput"
				/>
			</view>
			<text class="count-text">{{ inputCount }}/10</text>

			<view v-if="generating" class="progress-shell">
				<view class="progress-track">
					<view class="progress-fill" :style="{ width: progress + '%' }"></view>
				</view>
				<text class="progress-copy">{{ progressText }}</text>
			</view>

			<button v-else class="generate-button" @click="generateArtwork">生成糖画</button>
		</view>

		<view v-if="generatedArtwork.id" class="result-card">
			<text class="result-title">为你生成的糖画</text>
			<view class="result-art" :style="getPreviewStyle(generatedArtwork)">
				<view class="sample-art__glow" :style="getGlowStyle(generatedArtwork)"></view>
				<text class="sample-art__label" :style="getLabelStyle(generatedArtwork)">{{ generatedArtwork.previewLabel }}</text>
			</view>
			<text class="result-name">{{ generatedArtwork.title }}</text>
			<text class="result-desc">当前暂不支持查看真实糖画效果，请以最终制作结果为准。</text>
			<text class="result-price">¥{{ generatedArtwork.price }}</text>
			<button class="make-button" @click="createArtworkOrder">开始制作</button>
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
		getTextSamples,
		buildGeneratedArtwork,
		createPurchase,
		checkServiceAvailability
	} from '@/utils/store.js'

	const MAX_TEXT_UNITS = 10

	function getCharUnits(char) {
		return /^[\x00-\xff]$/.test(char) ? 0.5 : 1
	}

	function clampTextByUnits(text, maxUnits) {
		let units = 0
		let value = ''

		for (const char of Array.from(text || '')) {
			const nextUnits = units + getCharUnits(char)
			if (nextUnits > maxUnits) {
				break
			}

			value += char
			units = nextUnits
		}

		return {
			value,
			units
		}
	}

	export default {
		computed: {
			inputCount() {
				return clampTextByUnits(this.inputText, MAX_TEXT_UNITS).units
			}
		},
		data() {
			return {
				samples: [],
				inputText: '',
				generating: false,
				progress: 0,
				progressText: '',
				generatedArtwork: {},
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

			this.samples = getTextSamples()
		},
		onUnload() {
			this.clearTimer()
		},
		methods: {
			handleInput(event) {
				const { value } = clampTextByUnits(event.detail.value, MAX_TEXT_UNITS)
				this.inputText = value
			},
			getPreviewStyle(item) {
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
			generateArtwork() {
				const value = this.inputText.trim()
				if (!value) {
					uni.showToast({
						title: '先写下一点心意吧',
						icon: 'none'
					})
					return
				}

				this.generatedArtwork = {}
				this.generating = true
				this.progress = 12
				const messages = ['正在为你调糖色…', '正在勾勒轮廓…', '正在细细收线…', '糖画即将成型…']
				let step = 0
				this.progressText = messages[step]

				this.clearTimer()
				this.progressTimer = setInterval(() => {
					step += 1
					this.progress = Math.min(100, this.progress + 28)
					this.progressText = messages[Math.min(step, messages.length - 1)]

					if (this.progress >= 100) {
						this.clearTimer()
						this.generating = false
						this.generatedArtwork = buildGeneratedArtwork(value)
					}
				}, 700)
			},
			createArtworkOrder() {
				this.ensureDeviceAvailable('文字入画')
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
					content: '确认后会为你创建制作订单，并加入糖画队列。',
					confirmText: '开始',
					success: async ({ confirm }) => {
						if (!confirm) {
							return
						}

						const purchasePayload = {
							title: this.generatedArtwork.title,
							price: this.generatedArtwork.price,
							type: '文字入画',
							note: this.generatedArtwork.text,
							taskPayload: {
								text: this.generatedArtwork.text || '',
								previewLabel: this.generatedArtwork.previewLabel || '',
								renderMode: 'text-to-line'
							}
						}

						try {
							await createPurchase(purchasePayload)
							uni.navigateTo({
								url: '/pages/records/index'
							})
						} catch (error) {
							uni.showToast({
								title: error.message || '队列暂时没有接住这份甜意',
								icon: 'none'
							})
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
	.text-page {
		height: 100vh;
	}

	.intro-card,
	.input-card,
	.result-card {
		margin: 28rpx;
		padding: 32rpx 28rpx;
		border-radius: 32rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 48rpx rgba(105, 77, 45, 0.08);
	}

	.intro-card {
		background: linear-gradient(160deg, #fffdf9, #f6ecdf);
	}

	.intro-title {
		display: block;
		font-size: 42rpx;
		color: #352a20;
	}

	.intro-subtitle {
		display: block;
		margin-top: 16rpx;
		font-size: 26rpx;
		line-height: 1.8;
		color: #7e6c5b;
	}

	.sample-scroll {
		white-space: nowrap;
	}

	.sample-row {
		display: inline-flex;
		padding: 0 28rpx;
	}

	.sample-card {
		width: 248rpx;
		margin-right: 20rpx;
		padding: 18rpx;
		border-radius: 28rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 42rpx rgba(107, 75, 40, 0.08);
	}

	.sample-art,
	.result-art {
		position: relative;
		border-radius: 22rpx;
		overflow: hidden;
		display: flex;
		align-items: center;
		justify-content: center;
	}

	.sample-art {
		height: 210rpx;
	}

	.result-art {
		height: 360rpx;
		margin-top: 24rpx;
	}

	.sample-art__glow {
		position: absolute;
		width: 150rpx;
		height: 150rpx;
		border-radius: 50%;
		opacity: 0.18;
	}

	.sample-art__label {
		position: relative;
		font-size: 84rpx;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
	}

	.sample-text,
	.sample-title {
		display: block;
	}

	.sample-text {
		margin-top: 14rpx;
		font-size: 28rpx;
		color: #3b2f24;
	}

	.sample-title {
		margin-top: 8rpx;
		font-size: 22rpx;
		color: #9c8976;
	}

	.input-label {
		display: block;
		font-size: 28rpx;
		color: #49392b;
	}

	.input-shell {
		margin-top: 22rpx;
		padding: 0 24rpx;
		height: 96rpx;
		border-radius: 999rpx;
		background: #f7f0e7;
		display: flex;
		align-items: center;
	}

	.idea-input {
		width: 100%;
		height: 96rpx;
		font-size: 28rpx;
		color: #352a20;
	}

	.idea-input__placeholder {
		color: #b4a593;
	}

	.count-text {
		display: block;
		margin-top: 12rpx;
		font-size: 22rpx;
		text-align: right;
		color: #a69686;
	}

	.generate-button,
	.make-button {
		margin-top: 28rpx;
		border: none;
		border-radius: 999rpx;
		background: #d49a5a;
		color: #ffffff;
		font-size: 30rpx;
		line-height: 92rpx;
		box-shadow: 0 16rpx 36rpx rgba(212, 154, 90, 0.24);
	}

	.generate-button::after,
	.make-button::after {
		border: none;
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
		display: block;
		margin-top: 16rpx;
		font-size: 24rpx;
		color: #8b745d;
	}

	.result-title,
	.result-name,
	.result-desc,
	.result-price {
		display: block;
	}

	.result-title {
		font-size: 30rpx;
		color: #3f3125;
	}

	.result-name {
		margin-top: 20rpx;
		font-size: 34rpx;
		color: #352a20;
	}

	.result-desc {
		margin-top: 12rpx;
		font-size: 24rpx;
		line-height: 1.8;
		color: #897460;
	}

	.result-price {
		margin-top: 18rpx;
		font-size: 40rpx;
		color: #b17642;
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
