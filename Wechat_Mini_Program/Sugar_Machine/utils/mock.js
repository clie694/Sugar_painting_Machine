// 图案商城照片默认按以下规则读取：
// /static/patterns/{categoryId}/{id}.jpg
// 如果某个图案是 png/webp，或你希望自定义路径，可以直接在对应项上补 imageUrl 字段覆盖默认值。
const rawPatternCatalog = [
	{
		id: 'zodiac-rat',
		categoryId: 'zodiac',
		name: '子鼠',
		price: 18,
		description: '灵巧穿花影，机敏报春晖',
		accent: '#bf8050',
		secondary: '#f6e7d9',
		previewLabel: '鼠'
	},
	{
		id: 'zodiac-ox',
		categoryId: 'zodiac',
		name: '丑牛',
		price: 24,
		description: '稳步耕云雨，厚德载岁丰',
		accent: '#b87747',
		secondary: '#f3e0cf',
		previewLabel: '牛'
	},
	{
		id: 'zodiac-tiger',
		categoryId: 'zodiac',
		name: '寅虎',
		price: 26,
		description: '威名震百兽，瑞彩流金辉',
		accent: '#ca8b54',
		secondary: '#f8ead8',
		previewLabel: '虎'
	},
	{
		id: 'zodiac-rabbit',
		categoryId: 'zodiac',
		name: '卯兔',
		price: 18,
		description: '玉兔凌霜降，金丝踏月归',
		accent: '#c78657',
		secondary: '#f8ead8',
		previewLabel: '兔'
	},
	{
		id: 'zodiac-dragon',
		categoryId: 'zodiac',
		name: '辰龙',
		price: 28,
		description: '乘风九万里，走线舞金龙',
		accent: '#d49a5a',
		secondary: '#f3e2cd',
		previewLabel: '龙'
	},
	{
		id: 'zodiac-snake',
		categoryId: 'zodiac',
		name: '巳蛇',
		price: 22,
		description: '身若游龙转，祥云绕岁华',
		accent: '#c18a61',
		secondary: '#f6e9dc',
		previewLabel: '蛇'
	},
	{
		id: 'zodiac-horse',
		categoryId: 'zodiac',
		name: '午马',
		price: 28,
		description: '策马扬鞭疾，春风得意时',
		accent: '#c97f49',
		secondary: '#f6e3d2',
		previewLabel: '马'
	},
	{
		id: 'zodiac-goat',
		categoryId: 'zodiac',
		name: '未羊',
		price: 20,
		description: '三阳开泰日，万缕聚吉祥',
		accent: '#d2a06f',
		secondary: '#fbefe1',
		previewLabel: '羊'
	},
	{
		id: 'zodiac-monkey',
		categoryId: 'zodiac',
		name: '申猴',
		price: 22,
		description: '灵猿攀瑞木，巧手戏金糖',
		accent: '#be7d4f',
		secondary: '#f4e4d5',
		previewLabel: '猴'
	},
	{
		id: 'zodiac-rooster',
		categoryId: 'zodiac',
		name: '酉鸡',
		price: 21,
		description: '金鸡鸣旭日，锦绣焕文章',
		accent: '#d1965b',
		secondary: '#f9ebd8',
		previewLabel: '鸡'
	},
	{
		id: 'zodiac-dog',
		categoryId: 'zodiac',
		name: '戌狗',
		price: 20,
		description: '忠心守平安，溢彩满家园',
		accent: '#bf8359',
		secondary: '#f5e6d9',
		previewLabel: '狗'
	},
	{
		id: 'zodiac-pig',
		categoryId: 'zodiac',
		name: '亥猪',
		price: 19,
		description: '福猪载喜瑞，甜润万年欢',
		accent: '#d4a170',
		secondary: '#faefe4',
		previewLabel: '猪'
	},
	{
		id: 'cartoon-duck',
		categoryId: 'cartoon',
		name: '小黄鸭',
		price: 22,
		description: '',
		accent: '#b97847',
		secondary: '#f5e3d1',
		previewLabel: '鸭'
	},
	{
		id: 'cartoon-panda',
		categoryId: 'cartoon',
		name: '小熊猫',
		price: 16,
		description: '',
		accent: '#d2a46b',
		secondary: '#f9efe2',
		previewLabel: '熊'
	},
	{
		id: 'cartoon-cloud',
		categoryId: 'cartoon',
		name: '水蓝蓝',
		price: 18,
		description: '',
		accent: '#c9895a',
		secondary: '#f7e6d6',
		previewLabel: '蓝'
	},
	{
		id: 'cartoon-minion',
		categoryId: 'cartoon',
		name: '小黄人',
		price: 24,
		description: '',
		accent: '#b67b4c',
		secondary: '#f3e5d8',
		previewLabel: '黄'
	},
	{
		id: 'cartoon-penguin',
		categoryId: 'cartoon',
		name: '小企鹅',
		price: 17,
		description: '',
		accent: '#d5a15f',
		secondary: '#faeedc',
		previewLabel: '企'
	},
	{
		id: 'cartoon-sheep',
		categoryId: 'cartoon',
		name: '小绵羊',
		price: 23,
		description: '',
		accent: '#bf8550',
		secondary: '#f6e7d6',
		previewLabel: '羊'
	},
	{
		id: 'cartoon-seal',
		categoryId: 'cartoon',
		name: '小海豹',
		price: 18,
		description: '',
		accent: '#cc9361',
		secondary: '#f9ecdf',
		previewLabel: '豹'
	},
	{
		id: 'cartoon-dino',
		categoryId: 'cartoon',
		name: '小恐龙',
		price: 25,
		description: '',
		accent: '#ba7847',
		secondary: '#f2e1d2',
		previewLabel: '龙'
	},
	{
		id: 'cartoon-koala',
		categoryId: 'cartoon',
		name: '小考拉',
		price: 21,
		description: '',
		accent: '#c88b57',
		secondary: '#f7e7da',
		previewLabel: '拉'
	},
	{
		id: 'cartoon-whale',
		categoryId: 'cartoon',
		name: '小鲸鱼',
		price: 20,
		description: '',
		accent: '#c07e52',
		secondary: '#f6e6da',
		previewLabel: '鲸'
	},
	{
		id: 'nature-peach-blossom',
		categoryId: 'nature',
		name: '桃花',
		price: 26,
		description: '桃花春色暖，丝丝入画屏',
		accent: '#b88252',
		secondary: '#f3e6da',
		previewLabel: '桃'
	},
	{
		id: 'nature-orchid',
		categoryId: 'nature',
		name: '幽兰',
		price: 20,
		description: '幽兰生空谷，雅意绕金糖',
		accent: '#c48e63',
		secondary: '#f7ebdf',
		previewLabel: '兰'
	},
	{
		id: 'nature-bamboo',
		categoryId: 'nature',
		name: '翠竹',
		price: 24,
		description: '虚心承厚德，节节向云天',
		accent: '#c78658',
		secondary: '#f7e8dc',
		previewLabel: '竹'
	},
	{
		id: 'nature-iris',
		categoryId: 'nature',
		name: '鸢尾',
		price: 22,
		description: '翩翩飞鸢影，紫气入帘栊',
		accent: '#bb7c4e',
		secondary: '#f3e4d8',
		previewLabel: '鸢'
	},
	{
		id: 'nature-chrysanthemum',
		categoryId: 'nature',
		name: '金菊',
		price: 28,
		description: '采菊东篱下，悠然见金黄',
		accent: '#d09466',
		secondary: '#f9ecdf',
		previewLabel: '菊'
	},
	{
		id: 'nature-pine',
		categoryId: 'nature',
		name: '青松',
		price: 20,
		description: '岁寒知劲节，万古色长青',
		accent: '#b97b4c',
		secondary: '#f2e3d5',
		previewLabel: '松'
	},
	{
		id: 'nature-butterfly',
		categoryId: 'nature',
		name: '蝴蝶',
		price: 19,
		description: '蝶舞花间径，丝甜梦亦香',
		accent: '#ce9160',
		secondary: '#f8eadd',
		previewLabel: '蝶'
	},
	{
		id: 'nature-sparrow',
		categoryId: 'nature',
		name: '麻雀',
		price: 21,
		description: '檐下传春语，灵动入凡尘',
		accent: '#bf8152',
		secondary: '#f6e6d8',
		previewLabel: '雀'
	},
	{
		id: 'nature-koi',
		categoryId: 'nature',
		name: '锦鲤',
		price: 23,
		description: '锦鲤跃金浪，余庆满堂红',
		accent: '#c8895d',
		secondary: '#f8ebde',
		previewLabel: '鲤'
	},
	{
		id: 'nature-egret',
		categoryId: 'nature',
		name: '白鹭',
		price: 18,
		description: '一行青天上，白鹭载诗情',
		accent: '#cf8656',
		secondary: '#f7e6d7',
		previewLabel: '鹭'
	},
	{
		id: 'ip-star-hero',
		categoryId: 'ip',
		name: '哆啦A梦',
		price: 32,
		description: '',
		accent: '#c8824d',
		secondary: '#f7e7d6',
		previewLabel: '梦'
	},
	{
		id: 'ip-moon-girl',
		categoryId: 'ip',
		name: '轻松熊',
		price: 30,
		description: '',
		accent: '#bb7447',
		secondary: '#f4e4d5',
		previewLabel: '熊'
	},
	{
		id: 'ip-mecha-fox',
		categoryId: 'ip',
		name: '维尼熊',
		price: 34,
		description: '',
		accent: '#c8814b',
		secondary: '#f5e5d6',
		previewLabel: '维'
	},
	{
		id: 'ip-cloud-rider',
		categoryId: 'ip',
		name: '星之卡比',
		price: 33,
		description: '',
		accent: '#d09763',
		secondary: '#f9ecde',
		previewLabel: '卡'
	},
	{
		id: 'ip-spark-boy',
		categoryId: 'ip',
		name: '红小豆',
		price: 31,
		description: '',
		accent: '#c46f43',
		secondary: '#f4e0d1',
		previewLabel: '豆'
	},
	{
		id: 'ip-wind-sword',
		categoryId: 'ip',
		name: '史迪仔',
		price: 35,
		description: '',
		accent: '#b97546',
		secondary: '#f2e1d3',
		previewLabel: '迪'
	},
	{
		id: 'ip-frost-deer',
		categoryId: 'ip',
		name: '米菲兔',
		price: 32,
		description: '',
		accent: '#c58b5c',
		secondary: '#f7e8db',
		previewLabel: '兔'
	},
	{
		id: 'ip-star-maid',
		categoryId: 'ip',
		name: '水豚噜噜',
		price: 30,
		description: '',
		accent: '#ca8a5d',
		secondary: '#f8eadf',
		previewLabel: '豚'
	},
	{
		id: 'ip-summer-cat',
		categoryId: 'ip',
		name: '史努比',
		price: 29,
		description: '',
		accent: '#bf7e50',
		secondary: '#f5e5d9',
		previewLabel: '努'
	},
	{
		id: 'ip-shadow-knight',
		categoryId: 'ip',
		name: '飞天小女警',
		price: 36,
		description: '',
		accent: '#b66d43',
		secondary: '#f1ddd0',
		previewLabel: '飞'
	}
]

// 正式环境建议把图案图片上传到云存储 / OSS / CDN，避免占用小程序主包体积。
// 如果远程目录结构保持为：{baseUrl}/{categoryId}/{id}.jpg
// 只需要填 PATTERN_IMAGE_BASE_URL 即可，无需逐条配置 imageUrl。
// 例如：
// const PATTERN_IMAGE_BASE_URL = 'https://static.example.com/sugar-machine/patterns'
const PATTERN_IMAGE_BASE_URL = 'https://mp-d0829dfd-5585-4d23-abfb-0d0df5f5644a.cdn.bspapp.com/patterns'

function trimTrailingSlash(url = '') {
	return String(url || '').replace(/\/+$/, '')
}

function createPatternImageUrl(item) {
	if (item.imageUrl) {
		return item.imageUrl
	}

	const baseUrl = trimTrailingSlash(PATTERN_IMAGE_BASE_URL)
	if (!baseUrl) {
		return ''
	}

	return `${baseUrl}/${item.categoryId}/${item.id}.jpg`
}

function lowerPatternPrice(price) {
	return Math.max(12, Number(price || 0) - 4)
}

export const patternCatalog = rawPatternCatalog.map((item, index) => ({
	imageUrl: createPatternImageUrl(item),
	sort: index + 1,
	tag: '',
	status: 'published',
	...item,
	price: lowerPatternPrice(item.price)
}))

export const categories = [
	{
		id: 'zodiac',
		name: '生肖瑞兽'
	},
	{
		id: 'cartoon',
		name: '童趣卡通'
	},
	{
		id: 'nature',
		name: '花鸟植物'
	},
	{
		id: 'ip',
		name: '动漫IP'
	}
]

export const textSamples = [
	{
		id: 'sample-cloud',
		text: '一朵云',
		title: '',
		accent: '#d6a062',
		secondary: '#fbf1e3',
		previewLabel: '云'
	},
	{
		id: 'sample-tiger',
		text: '小老虎',
		title: '',
		accent: '#c27e4b',
		secondary: '#f6e4d0',
		previewLabel: '虎'
	},
	{
		id: 'sample-star',
		text: '星星',
		title: '',
		accent: '#b9754a',
		secondary: '#f7ead8',
		previewLabel: '星'
	}
]

export const imageSamples = [
	{
		id: 'image-sample-bouquet',
		title: '花束留念',
		photoLabel: '花束',
		resultLabel: '花',
		accent: '#d7a167',
		secondary: '#fbf0e2'
	},
	{
		id: 'image-sample-cat',
		title: '小猫侧影',
		photoLabel: '小猫',
		resultLabel: '猫',
		accent: '#c68557',
		secondary: '#f7e5d4'
	},
	{
		id: 'image-sample-smile',
		title: '笑意时刻',
		photoLabel: '笑脸',
		resultLabel: '笑',
		accent: '#bb7a4a',
		secondary: '#f5e9dd'
	}
]

export const queueInfo = {
	count: 3,
	minutes: 9
}

export const defaultCoupons = [
	{
		id: 'coupon-welcome',
		title: '初见礼遇',
		desc: '满 20 元可用',
		amount: 5,
		expireAt: '2026-12-31',
		status: '可用'
	},
	{
		id: 'coupon-weekend',
		title: '周末甜意',
		desc: '文字入画专享',
		amount: 8,
		expireAt: '2026-10-31',
		status: '可用'
	}
]

export const seedOrders = [
	{
		id: 'order-seed-1',
		title: '团团熊',
		price: lowerPatternPrice(22),
		type: '图案商城',
		status: '已完成',
		createdAt: '2026-05-08 19:20',
		note: '甜度刚好，适合分享。'
	}
]

export const seedPrintRecords = [
	{
		id: 'record-seed-1',
		title: '团团熊',
		status: '已完成',
		createdAt: '2026-05-08 19:25'
	}
]
