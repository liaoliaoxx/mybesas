/***************************************************************************
 *
 * Copyright (c) 2020 baidu.com All Rights Reserved
 *
 **************************************************************************/
 
/**
 * @file pa_constant.h
 * @author huanghaixin(huanghaixin01@baidu.com)
 * @date 2020/09/08 18:03:03
 * @version $Revision$
 * @brief
 *
 **/
#pragma once

#include <stdint.h>
#include <set>
#include <unordered_set>
#include <unordered_map>
#include <cstddef>
#include <string>

namespace feed {
namespace feedas {

// 月、周、小时的文本映射关系
extern const char* const WEEKDAY_TEXT[];
extern const char* const MONTH_TEXT[];
extern const char* const HOUR_TEXT[];
// 用户设备的文本映射关系
extern const char* const OS_TEXT[];
// 用户行业的文本映射关系
extern std::unordered_map<uint64_t, const char*> TRADE_MAP_TEXT;
// 用户收入的文本映射关系
extern std::unordered_map<uint64_t, const char*> INCOME_MAP_TEXT;

constexpr uint64_t COMP_MT_ID_MINIAPP = 16533;
constexpr uint64_t COMP_MT_ID_PHONE = 16524;
constexpr uint64_t COMP_MT_ID_CLUE = 16548;
constexpr uint64_t COMP_MT_ID_COUPON = 16550;
constexpr uint64_t COMP_MT_ID_NAVIGATOR = 16560;

constexpr size_t MAIN_MT_BASE_BITS = 32;
constexpr uint64_t COMP_MT_MASK_LIST[] = {
    COMP_MT_ID_MINIAPP,
    COMP_MT_ID_PHONE,
    COMP_MT_ID_CLUE,
    COMP_MT_ID_COUPON,
    COMP_MT_ID_NAVIGATOR,
};

constexpr size_t MAX_WINDOW_NAME_LEN = 1024;

constexpr double DISTANCE_1METER = 1.0;

enum {
    // FeedAs传入query匹配到的广告
    PA_MATCH_TYPE_QUERY            = 1,
    // FeedAs传入的package匹配到的广告
    PA_MATCH_TYPE_PACKAGE          = 2,
    // FeedAs传入兴趣点特征匹配到的广告
    PA_MATCH_TYPE_IT               = 3,
    // pamixer从开物获取的KT特征匹配到的广告
    PA_MATCH_TYPE_KAIWU            = 4,
    // pamixer从开物获取的RT特征匹配到的RT TAG广告
    PA_MATCH_TYPE_RT               = 5,
    PA_MATCH_TYPE_RT_PRODUCT       = 5,
    // sku自动提词匹配到的广告
    PA_MATCH_TYPE_SKU              = 6,
    // pamixer从开物获取的RT特征匹配到的RT PRODUCT广告
    PA_MATCH_TYPE_RT_TAG           = 7,
    // multi query 触发
    PA_MATCH_TYPE_MULTI_QUERY      = 8,
    // 通投
    PA_MATCH_TYPE_TONGTOU          = 9,
    // LT LBS 商圈
    PA_MATCH_TYPE_LBS_BIZ_RGN      = 10,
    // LT LBS POI画圈触发
    PA_MATCH_TYPE_LBS_POI_CIRCLE   = 11,
    // intent_keyword匹配到的广告
    PA_MATCH_TYPE_INTENT_KEYWORD   = 12,
    // intent_package匹配到的广告
    PA_MATCH_TYPE_INTENT_PACKAGE   = 13,
    // 用设备号请求jd触发创意匹配到的RT广告
    PA_MATCH_TYPE_JD_RT            = 14,
    // 内容定向（贴吧吧主题触发）
    PA_MATCH_TYPE_CONTENT          = 15,
    // 场所定向
    PA_MATCH_TYPE_LBS_PLACE        = 16,
    // 自定义 场所定向
    PA_MATCH_TYPE_LBS_CUSTOM_PLACE = 17,
    // 历史搜索词匹配到的广告
    PA_MATCH_TYPE_SEARCH_KEYWORD   = 18,
    // 历史人群定向
    PA_MATCH_TYPE_HISTORY_POPULATION = 19,
    // 厄里斯兴趣定向
    PA_MATCH_TYPE_ORIS_IT          = 20,

    PA_ADV_MATCH_TYPE_NUM           = 21
};

enum PaBdrpStatus {
    PA_BDRP_SUCC = 0,
    PA_BDRP_MISS = 1,
    PA_BDRP_TIMEOUT = 2,
};

// 特征类型列表
// KT ORIGINAL 包括了 query multi-query package kaiwu-ei 等统一排序的特征
enum KT_FEA_TYPE {
    KT_ORIGINAL                            = 0,
    KT_INTENT_KEYWORD                      = 1,
    KT_INTENT_PACKAGE                      = 2,
    KT_SEARCH_KEYWORD                      = 3,
    KT_FEA_TYPE_SIZE                       = 4,
};

// 原生MT列表
enum {
    FEED_MT_1_IMAGE                      = 3177,     // 单图
    FEED_MT_3_IMAGE                      = 3176,     // 三图
    FEED_MT_3_IMAGE_DOWNLOAD             = 16511,    // 三图下载
    FEED_MT_1_LARGE_IMAGE                = 16515,    // 单图大图
    FEED_MT_1_IMAGE_DOWNLOAD             = 16512,    // 单图下载
    FEED_MT_1_LARGE_IMAGE_DOWNLOAD       = 16513,    // 单图大图下载
    FEED_MT_SLIDE_LIST                   = 16523,    // 滑屏商品橱窗
    LIVE_ADS_MT                          = 16562     // 直播样式
};

// MT列表
enum {
    // 链接单图3177
    MT_1_1                          = 501,  // 单品单图
    // 链接三图3176
    MT_1_3                          = 502,  // 单品三图
    MT_3_3                          = 503,  // 三品三图
    // 链接大图16515
    MT_1_1_LARGE                    = 508,  // 单品大图
    // 下载三图16511
    MT_1_3_IOS_DOWNLOAD             = 504,  // IOS下载单品三图
    MT_3_3_IOS_DOWNLOAD             = 505,  // IOS下载三品三图
    MT_1_3_ANDROID_DOWNLOAD         = 506,  // ANDROID下载单品三图
    MT_3_3_ANDROID_DOWNLOAD         = 507,  // ANDROID下载三品三图
    // 下载单图16512
    MT_1_1_IOS_DOWNLOAD             = 509,  // IOS下载单品单图
    MT_1_1_ANDROID_DOWNLOAD         = 511,  // ANDROID下载单品单图
    // 下载大图16513
    MT_1_1_LARGE_IOS_DOWNLOAD       = 510,  // IOS下载单品大图
    MT_1_1_LARGE_ANDROID_DOWNLOAD   = 512,  // ANDROID下载单品大图
    MT_SLIDE_LIST                   = 513,  // 滑屏商品橱窗

    MT_VIDEO                        = 518,  // 视频大图
    MT_VIDEO_ANDROID_DOWNLOAD       = 519,  // 视频大图下载
    MT_VERTICAL_VIDEO               = 521,   // 竖版视频
    MT_HORIZONTAL_VIDEO             = 523,  // 横版视频
    MT_PROG_LINK                    = 528,  // 网链程序化创意MT
    MT_PROG_DOWNLOAD                = 529,  // 下载程序化创意MT
    MT_PA_PROD_VV2H                 = 621,  // 竖版横投二期样式
    MT_PA_PROD_VV2H_DOWNLOAD        = 623   // 竖版横投二期下载样式
};

// 程序化创意pa_program_adv_flag设置返回标记,与bs约定:1为商品程序化,2为自提程序化
enum ProgramIdeaRetType {
    PROGRAM_IDEA_USE_PRODUCT_RET = 1,
    PROGRAM_IDEA_NON_PRODUCT_RET = 2,
};

// d 平台相关
enum EXP_ROUTER_PATH {
    LVL_EXP     = 0, // 从lvlexp_info 中提取 router 信息，默认
    OVL_EXP     = 1, // 从ovlexp_info 中提取 router 信息，xexp抽样的流量支持
};

// jdrt设备号类型
enum DID_TYPE {
    DID_TYPE_IDFA_IMEI      = 1, // idfa/imei原始值（idfa大写，imei小写）
    DID_TYPE_MD5            = 2, // md5 16进制值(大写)
    DID_TYPE_BASE64         = 3, // md5 2进制base64编码
};

enum APP_TYPE {
    BAIDU_APP = 0,
    WAP_APP_TYPE = 1,
    TIEBA_APP = 2,
    HAOKAN_APP = 3,
    BES_APP_TYPE = 4
};

// 动态标题替换全流量词典
enum DyncTitleFullFlowDictRet{
    // 命中全流量词典，流量圈中
    DYNC_TITLE_FULL_DICT_HIT_FLOW         = 1,
    // 命中全流量词典，反流量
    DYNC_TITLE_FULL_DICT_HIT_REVERSE_FLOW     = 0,
    // 未命中全流量词典
    DYNC_TITLE_FULL_DICT_NOT_HIT_DICT     = -1,
    // 无用户cookie
    DYNC_TITLE_FULL_DICT_NO_USER_ID       = -2
};

//叠加MTID
enum ATTACH_MT {
    // 小程序
    MINI_APP_MT_ID = 16533
};

enum {
    FROM_PDR = 1,
    FROM_FEEDPAT = 2,
    BOTH_PDR_AND_FEEDPAT = 3
};

enum {
    RTA_ALL = 0,
    RTA_NONE = 1,
    RTA_PART = 2
};

extern const char* OVLEXP_PATH_MODULE_NAME;

// 创意模板起始和终止字符串
// 商品数据的模板变量格式 ${}
extern const char* PRODUCT_TEPL_START_WITH;
extern const char* PRODUCT_TEPL_END_WITH;

// 创意模板起始和终止字符串
// 非商品数据的模板变量格式 {{}}
extern const char* NOT_PRODUCT_TEPL_START_WITH;
extern const char* NOT_PRODUCT_TEPL_END_WITH;
// 非商品数据的模板变量格式 #{},FEEDAS模板模式，兼容之
extern const char* FEEDAS_NOT_PRODUCT_TEPL_START_WITH;
extern const char* FEEDAS_NOT_PRODUCT_TEPL_END_WITH;

// 函数模板，在参数模板渲染之后，进行函数模板渲染
extern const char* FUNCTION_TEPL_START_WITH;
extern const char* FUNCTION_TEPL_END_WITH;

extern const uint64_t RT_LOOKALIKE_FEATURE_WEIGHT;

//static const uint32_t EXRT_CUST_NUM = static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_NUM);
// EXRT_CUST_NUM与dsp-interface解耦，避免影响其他人开发
static const uint32_t EXRT_CUST_NUM = 3;
static const uint32_t MAX_RTA_CUST_NUM = 9;
static const size_t MAX_IDEA_FIELD_CAPACITY = 256;
static const size_t MAX_SLIDE_PIC_CAPACITY = 128;
static const size_t SEC_KILL_INFO_NUM = 32;
static const uint32_t MAX_RTA_CLUSTER_NUM = 5;

// 全局模板参数预定义
#define DECLARE_SIGN(_partten_) \
    extern uint64_t _g_##_partten_##_sign; \
    inline uint64_t _partten_##_sign() { \
        return _g_##_partten_##_sign; \
    }

#define DEFINE_SIGN(_partten_) \
    uint64_t _g_##_partten_##_sign = create_sign64(#_partten_);

DECLARE_SIGN(USER_ID)
DECLARE_SIGN(UNIT_ID)
DECLARE_SIGN(PLAN_ID)
DECLARE_SIGN(IDEA_ID)
DECLARE_SIGN(MT_ID)
DECLARE_SIGN(PRODUCT_SET_ID)
DECLARE_SIGN(PRODUCT_ID)
DECLARE_SIGN(DEVICE_ID)
DECLARE_SIGN(DEVICE_ID_TYPE)
DECLARE_SIGN(EXTERNAL_FLOW_TYPE)
DECLARE_SIGN(CLICK_ID)
DECLARE_SIGN(CLICK_KEY)
DECLARE_SIGN(TRIGGER_ID)
DECLARE_SIGN(U__BIDWORD)
DECLARE_SIGN(U__CITY)
DECLARE_SIGN(U__MB) // 设备品牌
DECLARE_SIGN(UBIDWORD)
DECLARE_SIGN(UCITY)
DECLARE_SIGN(UDISTRICT)
DECLARE_SIGN(UOS)
DECLARE_SIGN(UREGION)
DECLARE_SIGN(BACKAPP)
DECLARE_SIGN(ADV_FLOW_TYPE)
DECLARE_SIGN(IDFA)
DECLARE_SIGN(IMEI)
DECLARE_SIGN(IDFA_MD5)
DECLARE_SIGN(IMEI_MD5)
DECLARE_SIGN(IDFA_MD5_UP)
DECLARE_SIGN(IMEI_MD5_UP)
DECLARE_SIGN(IDFA_MD5_B64)
DECLARE_SIGN(IMEI_MD5_B64)
DECLARE_SIGN(IP)
DECLARE_SIGN(PAIMG_CDN)
DECLARE_SIGN(PAIMG_CDN_HUITU)
DECLARE_SIGN(PA_HUITU_VIDEO)
DECLARE_SIGN(HUITU_ID)
DECLARE_SIGN(PA_VIDEO_PREFIX)
DECLARE_SIGN(HUITU_VERSION)
DECLARE_SIGN(WIDTH)
DECLARE_SIGN(HEIGHT)
DECLARE_SIGN(PAIMG_RZ)
DECLARE_SIGN(E__MONTH) // 一月,...,十二月
DECLARE_SIGN(E__WEEK) // 星期一,...,星期天
DECLARE_SIGN(E__AMPM) // 凌晨（0-5点）、早晨（6-8点）、上午（9-10）、中午（11-12）、下午（13-16）、晚上（17-23）
DECLARE_SIGN(EMONTH) // 一月,...,十二月
DECLARE_SIGN(EWEEK) // 星期一,...,星期天
DECLARE_SIGN(EDATE) // 日期
DECLARE_SIGN(EAMPM) // 凌晨（0-5点）、早晨（6-8点）、上午（9-10）、中午（11-12）、下午（13-16）、晚上（17-23）
DECLARE_SIGN(SLIDE_ITEM_COUNT)
DECLARE_SIGN(naUrl)
DECLARE_SIGN(imgNaUrl)
DECLARE_SIGN(outerID)
DECLARE_SIGN(duration)
DECLARE_SIGN(capacity)
DECLARE_SIGN(INNER_PRODUCT_ID)
DECLARE_SIGN(MORE_PRODUCT_IDS)
DECLARE_SIGN(userPortrait)
DECLARE_SIGN(ulkUrl)
DECLARE_SIGN(ulkScheme)

// 通用匹配符
DECLARE_SIGN(U__AGE)
DECLARE_SIGN(U__GENDER)
DECLARE_SIGN(U__EDU)
DECLARE_SIGN(UAGE)
DECLARE_SIGN(UGENDER)
DECLARE_SIGN(UEDU)
DECLARE_SIGN(UINCOME)
DECLARE_SIGN(UTRADE)
DECLARE_SIGN(DMP_TAG_DEVICE_URL)

DECLARE_SIGN(PIC_ITEM_LIST)

// 下载专用模板签名
DECLARE_SIGN(DOWNLOAD_URL_TYPE)
DECLARE_SIGN(DOWNLOAD_APP_ID)
DECLARE_SIGN(DOWNLOAD_DOC_ID)
DECLARE_SIGN(DOWNLOAD_APP_VERSION)
DECLARE_SIGN(DOWNLOAD_IOS_APP_URL)
DECLARE_SIGN(DOWNLOAD_APP_NAME)
DECLARE_SIGN(DOWNLOAD_APK_NAME)
DECLARE_SIGN(DOWNLOAD_DEVELOPER_NAME)
DECLARE_SIGN(DOWNLOAD_HAS_PERMISSION)
DECLARE_SIGN(DOWNLOAD_PRIVACY_URL)
DECLARE_SIGN(DOWNLOAD_APP_SCORE)
DECLARE_SIGN(DOWNLOAD_PERMISSION_HEX)

DECLARE_SIGN(monitorUrl)
DECLARE_SIGN(exposureUrl)
DECLARE_SIGN(title);
DECLARE_SIGN(videoId)
DECLARE_SIGN(zhitou_url)
DECLARE_SIGN(SESSION_ID)
DECLARE_SIGN(IMP_EXT)
DECLARE_SIGN(CLK_EXT)
DECLARE_SIGN(DP_EXT)
DECLARE_SIGN(SID)
DECLARE_SIGN(tpid)
DECLARE_SIGN(tcid)

DECLARE_SIGN(horizontalCover)
DECLARE_SIGN(bottomPicture)

const int RESERVE_PRODUCT_POOL_SIZE = 50;
const int RESERVE_IDEA_POOL_SIZE = 10;
const size_t MAX_ENV_TEMPLATE_CAPACITY = 256;

// 最终点击url最大长度(landing page)
const int MAX_FINAL_URL_LEN = 2048;
// 最终电话号码长度
const int MAX_FINAL_PHONE_NUMBER_LEN = 128;
// 最终导航距离字符串长度
const int MAX_FINAL_NAVIGATOR_DIST_LEN = 32;
// xbox物料最大长度
const int MAX_XBOX_CONTENT_LEN = 200000;
// 组件MT JSON最大长度
const int MAX_FINAL_MT_COMP_JSON_LEN = 1024 * 8;
// mt物料最大长度，mt物料模板来自配置文件
const int MAX_FINAL_MT_CONTENT_LEN = 20000;
// mt样式要求最大长度，mt样式要求来自配置文件
const int MAX_IDEA_REQUIREMENT_LEN = 4096;
// mt图片最大行数，mt图片配置要求来自配置文件
const int MAX_MT_IMAGE_CONF_LEN = 1024;
// desc和title最大长度
const int MAX_DESC_TITLE_LEN = 1024;
// 常用buf限制
const int MAX_STR_BUFF_LEN = 1024;
const int SMALL_STR_LEN = 256;
// mt_map
const int MT_MAP_LIMIT = 100;
// MT组件key最大长度
const int MAX_MT_COMP_KEY_LEN = 128;
const size_t MAX_FINAL_ATTACHED_STYLE_JSON_LEN = 16 * 1024;

// DEVICE_TYPE的取值
const uint32_t DEVICE_ID_TYPE_IMEI = 64u;
const uint32_t DEVICE_ID_TYPE_IDFA = 128u;
// 京东广告部特有通配符, 由客户确定, 后续会下掉并与原生统一
const uint32_t DEVICE_ID_TYPE_OAID = 131072u;


// ADV_FLOW_TYPE的取值
const uint32_t ADV_FLOW_TYPE_WISE_USIGN_VALUE = 1u;
const uint32_t ADV_FLOW_TYPE_APP_USIGN_VALUE = 6u;

// 优化流 商品类目签名相关 与pds商品类目签名算法保持一致
const uint32_t UINT32_HASH_FUNCTION_SEED = 5381;
const uint32_t IM_HALF_SIGN_WIDTH = 32U;

// NO_RANDOM_TAG_VERSION
const uint32_t NO_RANDOM_TAG_VERSION = 0u;

// 闪投架构融合五种广告类型, 活动广告, 商品广告, 门店, 店铺直投, 店铺引流
const uint32_t PA_ADTYPE_CNT = 5;
const uint32_t PA_CAMPAIGN_IDX = 0;
const uint32_t PA_PRODUCT_IDX = 1;
const uint32_t PA_STORE_IDX = 2;
const uint32_t PA_ESHOP_DIRECT_IDX = 3;
const uint32_t PA_ESHOP_RE_IDX = 4;

extern const char* ADV_FLOW_TYPE_WISE;
extern const char* ADV_FLOW_TYPE_APP;

extern const char* MT_COMP_RENDER_KEY_PREFIX;

extern const char* IDEA_IMAGE_KEY;
extern const char* IDEA_IMAGE_TEXT;
extern const char* IDEA_IMAGE_TERGET_URL;
extern const char* IDEA_FLOAT_TEXT_KEY;
extern const char* IDEA_WATERMARK_MT_KEY;
extern const char* IDEA_IMAGE_REPLACE_KEY;
extern const char* IDEA_IMAGE_TEXT_2;
extern const char* IDEA_IMAGE_PRICE_KEY;

extern const char* KEY_MT_COMP_URL;

extern uint64_t IDEA_IMAGE_KEY_SIGN;
extern uint64_t IDEA_IMAGE_TEXT_SIGN;
extern uint64_t IDEA_IMAGE_TERGET_URL_SIGN;
extern uint64_t IDEA_FLOAT_TEXT_KEY_SIGN;
extern uint64_t IDEA_WATERMARK_MT_KEY_SIGN;
extern uint64_t IDEA_IMAGE_REPLACE_KEY_SIGN;
extern uint64_t IDEA_IMAGE_TEXT_2_SIGN;
extern uint64_t IDEA_IMAGE_PRICE_KEY_SIGN;

extern const char* VIDEO_POSTER_KEY;
extern uint64_t VIDEO_POSTER_KEY_SIGN;
extern const char* IDEA_VIDEO_KEY;
extern uint64_t IDEA_VIDEO_KEY_SIGN;
extern const char* PA_VIDEO_PREFIX_KEY;
extern uint64_t VIDEO_TEXT1_KEY_SIGN;
extern uint64_t VIDEO_TEXT2_KEY_SIGN;

extern const char* CITY_PRICE_KEY;
extern uint64_t CITY_PRICE_KEY_SIGN;
extern const char* CITY_DISCOUNT_KEY;
extern uint64_t CITY_DISCOUNT_KEY_SIGN;

extern const char* SEC_KILL_KEY;
extern uint64_t SEC_KILL_KEY_SIGN;

extern const char* VIDEO_KEY;
extern uint64_t VIDEO_KEY_SIGN;
extern const char* DEFAULT_VIDEO_URL;
extern const char* DEFAULT_VIDEO_URL_BMC;

extern const char* ATTACHED_STYLE_KEY;
extern uint64_t ATTACHED_STYLE_KEY_SIGN;

extern const char * SUBTITLE_KEY;
extern uint64_t SUBTITLE_KEY_SIGN;

extern const char * TARGET_URL_KEY;
extern uint64_t TARGET_URL_KEY_SIGN;

extern const char * TITLE_URL_KEY;
extern uint64_t TITLE_URL_KEY_SIGN;

extern const char * TITLE_KEY;
extern const char * BRAND_KEY;

extern const char * CATEGORY_KEY;
extern const char * SUB_CATEGORY_KEY;
extern const char * THIRD_CATEGORY_KEY;

extern const uint64_t CATEGORY_KEY_SIGN;
extern const uint64_t SUB_CATEGORY_KEY_SIGN;
extern const uint64_t THIRD_CATEGORY_KEY_SIGN;

extern const char * LIVE_START_TIME;
extern const char * LIVE_END_TIME;

extern const char * VIDEO_ID_KEY;
extern uint64_t VIDEO_ID_KEY_SIGN;

extern const char * IMAGEURL_1;
extern uint64_t IMAGEURL_1_KEY_SIGN;

extern const char * DURATION_KEY;
extern uint64_t DURATION_KEY_SIGN;

extern const char* PRODUCT_MAIN_IMAGE_KEY;
extern uint64_t PRODUCT_MAIN_IMAGE_KEY_SIGN;
extern const char* PRODUCT_IMAGE_INDEX_BASE_KEY;

extern const char* OUTER_PRODUCT_ID_KEY;
extern const char* INNER_PRODUCT_ID_KEY;

// 划屏模式返回给feedas一个1x1像素空click_url
extern const char* FAKE_CLICK_URL_KEY;
extern const char* FAKE_CLICK_URL_VALUE;

extern const char* DLINK_URL_KEY;
extern const char* IMG_DLINK_URL_KEY;
extern const char* IMAGE_TARGET_URL_KEY;

extern const char* ULK_URL_KEY;
extern const char* ULK_SCHEME_KEY;
extern const char* ULK_URL_BMC_KEY;
extern const char* ULK_SCHEME_BMC_KEY;

extern const char* MONITOR_URL;
extern const char* EXPOSURE_URL;
extern const char* AKEY_PARAM;

extern const char* EMPTY_STR;
extern const char* VALUE_ZERO_STR;

// 标题替换实验相关
extern const char* NEW_TITLE;

extern const char* PICTURES_KEY;
extern const char* IMAGE_KEY;
extern const char* RESERVED_KEY;
extern const char* SITEID_KEY;
extern const char* SJHAPPID_KEY;
extern const char* PIC_ITEM_LIST;

// 门店名称
extern const char* STORE_NAME_KEY;
extern uint64_t STORE_NAME_KEY_SIGN;
// 门店url
extern const char* STORE_URL_KEY;
extern uint64_t STORE_URL_KEY_SIGN;

// 创意导航组件
extern const char* IDEACOMP_STOREDIST_DIST;
extern const char* IDEACOMP_STOREDIST_URL;
extern uint64_t IDEACOMP_STOREDIST_DIST_SIGN;
extern uint64_t IDEACOMP_STOREDIST_URL_SIGN;
// 创意卡券组件
extern const char* IDEACOMP_STORECOUPON_URL;
extern uint64_t IDEACOMP_STORECOUPON_URL_SIGN;
// 创意电话组件
extern const char* IDEACOMP_STOREPHONE_PHONENUMBER;
extern uint64_t IDEACOMP_STOREPHONE_PHONENUMBER_SIGN;
// 创意咨询组件
extern const char* IDEACOMP_STORECLUE_URL;
extern uint64_t IDEACOMP_STORECLUE_URL_SIGN;

extern const double MT_COMP_NAVIGATOR_100M;
extern const double MT_COMP_NAVIGATOR_1KM;
extern const char* MT_COMP_NAVIGATOR_TEXT_FMT_INNER100M; // <100米
extern const char* MT_COMP_NAVIGATOR_TEXT_FMT_INNER1KM; // <1公里
extern const char* MT_COMP_NAVIGATOR_TEXT_FMT_UPPER1KM; // 大于1公里

// 日期
extern const char* DATE_KEY;
extern uint64_t DATE_KEY_SIGN;

// 动态标题
extern const char* NEW_DYNC_TITLE;
//联盟流量bid的过滤阈值
const float BASE_BES_MINBID = 20;
//bid过滤阈值
const float BASE_MINBID = 30;

extern const char* DEFAULT_IMAGE_FP;

// 文件名最大长度
static const int FULL_PATH_LENGTH = 256;

// 中国国家代码
extern const int CHINA_COUNTRY_CODE;

// default dmp id
const uint64_t DEFAULT_RECALL_DMP_ID = 120000623;
// default rt feature weight
const uint64_t DEFAULT_RT_FEATURE_WEIGHT = 200;
// default lad base_value
const uint64_t DEFAULT_LAD_BASE = 10000000000;
const uint64_t DEFAULT_LAD_IOS_BASE = 11000000000;
const uint64_t DEFAULT_LAD_ANDROID_BASE = 12000000000;
//视频产品化url图片个数
extern const int PROD_VIDEO_IMAGE_INDEX_COUNT;

// ******************* 慧图MT 转置所需 START ****************** 
// 一个商品下, 最多可能的图片数量, 例如, 暂定5
extern const int PRODUCT_MORE_IMAGES_MAX_NUM;

// 一个广告下, 最多可能得商品数量, 例如, 暂定5
extern const int ADV_PRODUCT_MAX_NUM;
// 一个广告下, 本身最多的图片创意数量, 例如: 3
extern const int ADV_IMGURL_MAX_NUM;
// 需要一个/三个商品, 用于判断是 单品MT/三品MT
extern const int NEED_PRODUCT_NUM_IS_ONE;
extern const int NEED_PRODUCT_NUM_IS_THREE;
// BMC 商品图片前缀
extern const char* BMC_IMG_PREFIX;
// MT 转置统一图片素材, 前缀
extern const char* MT_TRANS_MATERIAL_IMAGE_BASE_KEY;
// MT 转置统一图片素材, 最大数量, 例如: 5
extern const int MT_TRANS_MATERIAL_IMAGE_MAX_NUM;

// ******************* 慧图MT 转置所需 END ****************** 

// 动态标题流量配置取模数
const static uint64_t DYNC_TITLE_FLOWRATE_MOD = 100;
// 动态标题默认圈中流量比例
const static uint64_t DYNC_TITLE_DEFAULT_FLOWRATE = 95;

// 视频文件单位转化乘数
const static uint32_t VIDEO_FILE_SIZE_CONVERT_MULTIPLE = 1024;
// 视频文件默认码率  150KB/s
const static uint32_t VIDEO_DEFAULT_FILE_SIZE_RATE = 150;

// ocpc cmatch xor 一下，不透传
const int OCPC_REAL_XOR = 0x666;

// 贴吧flow_type
const static uint32_t TIEBA_FLOW_TYPE = 4;

// 图文详情页商品卡片cmatch
const static uint32_t GRAPHIC_PB_PRODUCT_CARD_CMATCH = 715;

// rt cpm 词表中用于表示中位数的tag，设置为0
const static uint64_t RT_DEFAULT_TAG = 0;

extern const char* PRODUCT_PC_IMAGE_BASE_KEY;

extern const char* PRODUCT_WISE_IMAGE_BASE_KEY;

// 机型相关
extern const char* DFT_SHOU_JI;

// rt tag 给 pds 排序阈值, 大于阈值是商品 id 的可能性较高
const static uint64_t RT_TAG_PRODUCT_ID_LIKE = 1000000000;

// oris 兴趣常量，各级标签的偏移量
static const uint64_t FIRST_CLASS_INTEREST_OFFSET   = 1000000;
static const uint64_t SECOND_CLASS_INTEREST_OFFSET  = 10000;
static const uint64_t THIRD_CLASS_INTEREST_OFFSET   = 100;
// eris 兴趣 weight, source, insterest_q 默认常量
static const uint32_t DEFAULT_ERIS_ATTRIBUTES = 0;

const static uint64_t MULTIPLE = 1000 * 1000;

// 最多 session 长度
const static uint32_t MAX_GS_SESSION_LEN = 4000;

static const int MAX_URL_LEN = 1024;

static const int MAX_IMAGE_FP_LEN = 100;

const static int RTA_CUST_RECORD_OFFSET = 1;

// 新兴趣各级标签偏移量
static const uint32_t FIRST_CLASS_INTEREST_TAGS_OFFSET = 10000;
static const uint32_t SECOND_CLASS_INTEREST_TAGS_OFFSET = 100;
static const uint32_t THIRD_CLASS_INTEREST_TAGS_OFFSET = 1;

// 电商店铺直投eshop_type
static const std::string DIRECT_ESHOP_TYPE = std::string("1");

extern const std::unordered_map<uint32_t, uint32_t> AT_PROD_TRIGGER_CHANNEL_MAP;

class CONSTANT {
private:
    CONSTANT();

    // 图片相关、商品ID等模板都需要支持下标_1,_2,_3
    // 这里预先计算好扩展后模板的签名，提升性能
    static const int _s_PRODUCT_ID_INDEX_NUM = 64; // image个数上线
#define DEFINE_SIGN_LIST(name) \
    private: \
        uint64_t _##name##_sign_list[_s_PRODUCT_ID_INDEX_NUM]; \
    public: \
        static uint64_t name##_sign(int index) { \
            return instance()->_##name##_sign_list[index]; \
        } \
        static const int name##_sign_length() { \
            return _s_PRODUCT_ID_INDEX_NUM; \
        }

    DEFINE_SIGN_LIST(outer_product_id);
    DEFINE_SIGN_LIST(inner_product_id);
    DEFINE_SIGN_LIST(idea_image);
    DEFINE_SIGN_LIST(product_image_index);
    DEFINE_SIGN_LIST(product_pc_image_index);
    DEFINE_SIGN_LIST(product_wise_image_index);

#undef DEFINE_SIGN_LIST

public:
    static bool is_image_related_key(uint64_t key_sign);
    static bool is_image_related_key(const char* key);
    static bool is_image_related_expand_key(const char* key, int& index,
                                     char* base_key, int size);
    static bool is_product_image_key(const char*);
    static bool is_other_image_key(uint64_t);

    static bool is_pc_image_key(const char*);
    static bool is_wise_image_key(const char*);

private:
    // 所有在多品时需要扩展的key都需要在这里进行注册
    // 大多数情况下，需要扩展的key都是都是和图片相关的
    // 1. 图片key
    // 2. 图片浮层、水印、url、naurl等
    std::unordered_set<uint64_t> _image_related_key_set;
    // 其它图片字段，需要用到图片的渲染逻辑，但是并不需要扩展
    std::unordered_set<uint64_t> _other_image_key_set;

private:
    static const CONSTANT* instance() {
        static const CONSTANT cons;
        return &cons;
    }
};

} //namespace feedas
} //namespace feed

/* vim: set et ts=4 sw=4 sts=4 tw=100: */
