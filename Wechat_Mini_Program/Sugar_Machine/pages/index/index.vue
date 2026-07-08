<template>
	<scroll-view class="page" scroll-y>
		<view class="hero-card">
			<view class="hero-top">
				<view>
					<text class="eyebrow">糖画绘语</text>
					<text class="hero-title hero-title--first">把心意，</text>
					<text class="hero-title">写成一幅糖画</text>
					<text class="hero-subtitle">今天想把哪份甜意，交给糖丝来表达？</text>
				</view>
				<view class="profile-entry" @click="goProfile">
					<image class="profile-entry__avatar" :src="user.avatarUrl || '/static/logo.png'" mode="aspectFill"></image>
					<view class="entry-label-row">
						<text class="profile-entry__label">个人中心</text>
						<text class="entry-arrow entry-arrow--inline">›</text>
					</view>
				</view>
			</view>

			<view class="entry-layout">
				<view class="entry-stack">
					<view class="text-art-banner" @click="openTextArt">
						<view>
							<view class="entry-label-row">
								<text class="banner-title">文字入画</text>
								<text class="entry-arrow entry-arrow--inline">›</text>
							</view>
							<text class="banner-desc">写下此刻所想，让糖线替你勾勒。</text>
						</view>
						<view class="banner-side">
							<view class="text-art-icon">
								<view class="text-art-icon__sheet"></view>
								<view class="text-art-icon__stroke text-art-icon__stroke--top"></view>
								<view class="text-art-icon__stroke text-art-icon__stroke--mid"></view>
								<view class="text-art-icon__stroke text-art-icon__stroke--bottom"></view>
							</view>
						</view>
					</view>

					<view class="image-art-banner" @click="openImageArt">
						<view>
							<view class="entry-label-row">
								<text class="banner-title">图片绘创</text>
								<text class="entry-arrow entry-arrow--inline">›</text>
							</view>
							<text class="banner-desc">一张照片，也能变成糖画。</text>
						</view>
						<view class="banner-side">
							<view class="image-art-icon">
								<view class="image-art-icon__frame"></view>
								<view class="image-art-icon__line"></view>
							</view>
						</view>
					</view>
				</view>

				<view class="queue-banner">
					<text class="queue-banner__label">当前排队</text>
					<view class="queue-box">
						<view class="queue-item">
							<text class="queue-text">前面还有</text>
							<view class="queue-value">
								<text class="queue-number">{{ queueInfo.count }}</text>
								<text class="queue-unit">人</text>
							</view>
						</view>
						<view class="queue-item">
							<text class="queue-text">预计等待</text>
							<view class="queue-value">
								<text class="queue-number">{{ queueInfo.minutes }}</text>
								<text class="queue-unit">分钟</text>
							</view>
						</view>
					</view>
				</view>
			</view>
		</view>

		<scroll-view class="category-scroll" scroll-x>
			<view class="category-row">
				<view
					v-for="item in categories"
					:key="item.id"
					:class="['category-pill', activeCategory === item.id ? 'category-pill--active' : '']"
					@click="selectCategory(item.id)"
				>
					{{ item.name }}
				</view>
			</view>
		</scroll-view>

		<view class="section-head">
			<text class="section-title">今日可选图案</text>
			<text class="section-note">轻触卡片，查看细节与价格</text>
		</view>

		<view class="pattern-grid">
			<view v-for="item in patterns" :key="item.id" class="pattern-card" @click="openPattern(item.id)">
				<view class="pattern-art" :style="getPreviewStyle(item)">
					<image
						v-if="shouldShowPatternImage(item)"
						class="pattern-art__image"
						:src="item.imageUrl"
						mode="aspectFill"
						@error.stop="handlePatternImageError(item.id)"
					></image>
					<view v-if="shouldShowPatternImage(item)" class="pattern-art__veil"></view>
					<template v-else>
						<view class="pattern-art__glow" :style="getGlowStyle(item)"></view>
						<text class="pattern-art__label" :style="getLabelStyle(item)">{{ item.previewLabel }}</text>
					</template>
				</view>
				<text class="pattern-name">{{ item.name }}</text>
				<text class="pattern-price">¥{{ item.price }}</text>
			</view>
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
		getCategories,
		getPatternsByCategory,
		getQueueInfo
	} from '@/utils/store.js'

	export default {
		data() {
			return {
				user: {
					nickName: '',
					avatarUrl: ''
				},
				patternImageFailures: {},
				categories: [],
				activeCategory: '',
				patterns: [],
				queueInfo: {
					count: 0,
					minutes: 0
				}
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

			const categories = getCategories()
			this.user = user
			this.categories = categories
			if (!this.activeCategory && categories.length) {
				this.activeCategory = categories[0].id
			}
			this.patterns = getPatternsByCategory(this.activeCategory)
			this.loadQueueInfo()
		},
		methods: {
			async loadQueueInfo() {
				try {
					this.queueInfo = await getQueueInfo()
				} catch (error) {
					this.queueInfo = {
						count: 0,
						minutes: 0
					}
					uni.showToast({
						title: error.message || '排队信息暂时没有取到',
						icon: 'none'
					})
				}
			},
			selectCategory(categoryId) {
				this.activeCategory = categoryId
				this.patterns = getPatternsByCategory(categoryId)
			},
			shouldShowPatternImage(item) {
				return !!(item && item.imageUrl && !this.patternImageFailures[item.id])
			},
			handlePatternImageError(id) {
				if (!id || this.patternImageFailures[id]) {
					return
				}

				this.patternImageFailures = {
					...this.patternImageFailures,
					[id]: true
				}
			},
			openPattern(id) {
				uni.navigateTo({
					url: `/pages/pattern-detail/index?id=${id}`
				})
			},
			openTextArt() {
				uni.navigateTo({
					url: '/pages/text-art/index'
				})
			},
			openImageArt() {
				uni.navigateTo({
					url: '/pages/image-art/index'
				})
			},
			goProfile() {
				uni.navigateTo({
					url: '/pages/profile/index'
				})
			},
			getPreviewStyle(item) {
				return {
					background: `linear-gradient(145deg, ${item.secondary}, #ffffff 68%)`,
					boxShadow: `0 24rpx 50rpx ${item.secondary}`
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
			}
		}
	}
</script>

<style>
	.page {
		height: 100vh;
	}

	.hero-card {
		margin: 28rpx;
		padding: 36rpx 32rpx;
		border-radius: 32rpx;
		background: linear-gradient(160deg, #fffdf9, #f7ecde);
		box-shadow: 0 24rpx 56rpx rgba(182, 128, 73, 0.12);
	}

	.hero-top {
		display: flex;
		justify-content: space-between;
		align-items: flex-start;
	}

	.eyebrow {
		display: block;
		font-size: 24rpx;
		letter-spacing: 6rpx;
		color: #b3885d;
		margin-bottom: 16rpx;
	}

	.hero-title {
		display: block;
		font-size: 54rpx;
		line-height: 1.2;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
		color: #352a20;
	}

	.hero-title--first {
		margin-bottom: 8rpx;
	}

	.hero-subtitle {
		display: block;
		margin-top: 20rpx;
		font-size: 26rpx;
		line-height: 1.7;
		color: #7a6b5d;
	}

	.profile-entry {
		margin-left: 24rpx;
		padding: 18rpx 20rpx;
		border-radius: 32rpx;
		background: rgba(255, 255, 255, 0.68);
		display: flex;
		flex-direction: column;
		align-items: center;
		justify-content: center;
		min-width: 156rpx;
	}

	.profile-entry__label {
		margin-top: 14rpx;
		font-size: 20rpx;
		line-height: 1.2;
		letter-spacing: 2rpx;
		color: #9b8369;
	}

	.profile-entry__avatar {
		width: 98rpx;
		height: 98rpx;
		border-radius: 50%;
		background: #f3e7d9;
		padding: 4rpx;
		border: 3rpx solid rgba(212, 154, 90, 0.38);
		box-shadow: 0 12rpx 26rpx rgba(186, 132, 78, 0.16);
	}

	.entry-layout {
		margin-top: 40rpx;
		display: flex;
		align-items: stretch;
	}

	.entry-stack {
		flex: 1;
		min-width: 0;
	}

	.text-art-banner {
		padding: 28rpx;
		border-radius: 28rpx;
		background: #fffdf9;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}

	.image-art-banner {
		margin-top: 18rpx;
		padding: 28rpx;
		border-radius: 28rpx;
		background: #fffdf9;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}

	.banner-side {
		display: flex;
		align-items: center;
		margin-left: 18rpx;
	}

	.entry-label-row {
		display: flex;
		align-items: center;
	}

	.queue-banner {
		width: 244rpx;
		margin-left: 18rpx;
		padding: 28rpx 22rpx;
		border-radius: 28rpx;
		background: #f7efe5;
		display: flex;
		flex-direction: column;
		justify-content: flex-start;
	}

	.banner-title {
		display: block;
		font-size: 34rpx;
		color: #412f22;
	}

	.banner-desc {
		display: block;
		margin-top: 12rpx;
		font-size: 24rpx;
		line-height: 1.6;
		color: #8d7b69;
	}

	.queue-banner__label {
		display: block;
		font-size: 34rpx;
		color: #412f22;
		line-height: 1.2;
	}

	.queue-box {
		flex: 1;
		margin-top: 18rpx;
		padding: 18rpx;
		border-radius: 24rpx;
		background: rgba(255, 255, 255, 0.72);
		display: flex;
		flex-direction: column;
		justify-content: center;
		align-items: center;
	}

	.queue-item {
		display: flex;
		flex-direction: column;
		align-items: center;
		justify-content: center;
		width: 100%;
	}

	.queue-item + .queue-item {
		margin-top: 20rpx;
		padding-top: 18rpx;
		border-top: 1rpx solid rgba(212, 154, 90, 0.14);
	}

	.queue-value {
		display: flex;
		align-items: baseline;
		justify-content: center;
		margin-top: 8rpx;
	}

	.queue-text {
		font-size: 22rpx;
		line-height: 1.4;
		color: #97683d;
		text-align: center;
	}

	.queue-number {
		font-size: 46rpx;
		line-height: 1;
		font-weight: 600;
		color: #b17642;
	}

	.queue-unit {
		margin-left: 8rpx;
		font-size: 22rpx;
		color: #97683d;
	}

	.entry-arrow {
		font-size: 28rpx;
		line-height: 1;
		color: #b69572;
	}

	.entry-arrow--inline {
		margin-left: 8rpx;
		margin-top: 1rpx;
	}

	.text-art-icon {
		width: 132rpx;
		height: 100rpx;
		position: relative;
	}

	.text-art-icon__sheet {
		position: absolute;
		inset: 8rpx 8rpx 8rpx 26rpx;
		border-radius: 22rpx;
		background: rgba(255, 255, 255, 0.74);
		border: 2rpx solid rgba(212, 154, 90, 0.28);
	}

	.text-art-icon__stroke {
		position: absolute;
		left: 0;
		height: 10rpx;
		border-radius: 999rpx;
		background: linear-gradient(90deg, rgba(212, 154, 90, 0.18), rgba(212, 154, 90, 0.5));
	}

	.text-art-icon__stroke--top {
		top: 18rpx;
		width: 78rpx;
	}

	.text-art-icon__stroke--mid {
		top: 42rpx;
		left: 18rpx;
		width: 92rpx;
	}

	.text-art-icon__stroke--bottom {
		top: 66rpx;
		width: 62rpx;
	}

	.image-art-icon {
		width: 132rpx;
		height: 100rpx;
		position: relative;
	}

	.image-art-icon__frame,
	.image-art-icon__line {
		position: absolute;
		border-radius: 20rpx;
	}

	.image-art-icon__frame {
		inset: 10rpx 0 0 28rpx;
		background: rgba(255, 255, 255, 0.7);
		border: 2rpx solid rgba(212, 154, 90, 0.45);
	}

	.image-art-icon__line {
		left: 0;
		top: 0;
		width: 86rpx;
		height: 86rpx;
		background: linear-gradient(145deg, #d49a5a, #edc18a);
		opacity: 0.18;
	}

	.category-scroll {
		white-space: nowrap;
	}

	.category-row {
		display: inline-flex;
		padding: 4rpx 28rpx 0;
	}

	.category-pill {
		margin-right: 18rpx;
		padding: 18rpx 28rpx;
		border-radius: 999rpx;
		background: #f4eee7;
		font-size: 24rpx;
		color: #846f5a;
	}

	.category-pill--active {
		background: #d49a5a;
		color: #ffffff;
		box-shadow: 0 12rpx 28rpx rgba(212, 154, 90, 0.28);
	}

	.section-head {
		padding: 32rpx 28rpx 20rpx;
	}

	.section-title {
		display: block;
		font-size: 32rpx;
		color: #352a20;
	}

	.section-note {
		display: block;
		margin-top: 10rpx;
		font-size: 22rpx;
		color: #988574;
	}

	.pattern-grid {
		padding: 0 28rpx 20rpx;
		display: flex;
		flex-wrap: wrap;
		justify-content: space-between;
	}

	.pattern-card {
		width: 332rpx;
		padding: 18rpx;
		margin-bottom: 24rpx;
		border-radius: 28rpx;
		background: #fffdf9;
		box-shadow: 0 20rpx 48rpx rgba(92, 67, 38, 0.08);
	}

	.pattern-art {
		position: relative;
		height: 240rpx;
		border-radius: 22rpx;
		overflow: hidden;
		display: flex;
		align-items: center;
		justify-content: center;
	}

	.pattern-art__image,
	.pattern-art__veil {
		position: absolute;
		inset: 0;
	}

	.pattern-art__image {
		width: 100%;
		height: 100%;
	}

	.pattern-art__veil {
		background: linear-gradient(180deg, rgba(255, 253, 249, 0.02), rgba(255, 253, 249, 0.2) 100%);
	}

	.pattern-art__glow {
		position: absolute;
		width: 180rpx;
		height: 180rpx;
		border-radius: 50%;
		opacity: 0.18;
	}

	.pattern-art__label {
		position: relative;
		font-size: 90rpx;
		font-family: 'SugarSerif', 'Songti SC', 'STSong', 'Noto Serif SC', 'Source Han Serif SC', serif;
	}

	.pattern-name {
		display: block;
		margin-top: 18rpx;
		font-size: 30rpx;
		color: #392d22;
	}

	.pattern-price {
		display: block;
		margin-top: 10rpx;
		font-size: 24rpx;
		color: #b17942;
	}

	.footer-copy-shell {
		display: flex;
		align-items: center;
		justify-content: center;
		padding: 24rpx 0 40rpx;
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
