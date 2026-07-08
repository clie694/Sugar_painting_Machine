<script>
	import { ensureSeedData } from '@/utils/store.js'

	const TITLE_FONT_FAMILY = 'SugarSerif'
	const TITLE_FONT_SOURCE = 'https://sugar-machine.oss-cn-beijing.aliyuncs.com/noto-serif-sc-chinese-simplified-400.woff'

	function loadTitleFont() {
		// #ifdef MP-WEIXIN
		uni.loadFontFace({
			global: true,
			family: TITLE_FONT_FAMILY,
			source: TITLE_FONT_SOURCE,
			fail(error) {
				console.warn('标题字体加载失败，已回退到系统字体', error)
			}
		})
		// #endif
	}

	export default {
		onLaunch() {
			ensureSeedData()
			loadTitleFont()
		}
	}
</script>

<style>
	page {
		background-color: #fcfaf6;
		background-image: radial-gradient(circle at 18% 12%, rgba(212, 154, 90, 0.08) 0, rgba(212, 154, 90, 0.08) 10%, transparent 11%), radial-gradient(circle at 82% 8%, rgba(255, 255, 255, 0.86) 0, rgba(255, 255, 255, 0.86) 16%, transparent 17%), linear-gradient(135deg, rgba(255, 255, 255, 0.34), rgba(255, 255, 255, 0) 58%), linear-gradient(0deg, rgba(212, 154, 90, 0.028) 1rpx, transparent 1rpx), linear-gradient(90deg, rgba(212, 154, 90, 0.02) 1rpx, transparent 1rpx);
		background-size: auto, auto, auto, 36rpx 36rpx, 36rpx 36rpx;
		color: #3d342b;
		font-family: 'PingFang SC', 'Hiragino Sans GB', 'Microsoft YaHei', sans-serif;
	}

	.page,
	.text-page,
	.image-page,
	.profile-page,
	.list-page,
	.detail-page {
		background-image: radial-gradient(circle at 100% 0, rgba(255, 255, 255, 0.28), transparent 26%), radial-gradient(circle at 0 12%, rgba(212, 154, 90, 0.045), transparent 18%);
		background-repeat: no-repeat;
		background-size: 100% 100%;
	}

	view,
	text,
	button {
		box-sizing: border-box;
	}
</style>
