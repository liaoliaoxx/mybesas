/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/


/**
 * @file include/feedas_defines.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 14:22:32
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_DEFINES_H
#define  APP_ECOM_FEED_FEEDAS_DEFINES_H

#include "remix_pub.h"
#include "budget_inc.h"

namespace feed {
namespace feedas {

class ThreadData;

/*  本文件只定义全局使用的常量、宏；
 *  只在个别module使用的常量和宏，请定义在各自的cpp中，防止污染全局
 */

// =========   全局使用的常量定义区域   =========
const int OPENSCREEN_PIC_TYPE = 1; // 开屏图片类型标志
const int OPENSCREEN_VIDEO_TYPE = 2; // 开屏视频类型标志

const int MAX_INTENT_QUERY_NUM = 32; // 和feedcs_interface.idl保持一致
const static int IPV6_BYTE_NUM = 16; // asp_if.idl中定义
const static int RCV_URL_HEAD_LEN = 1024; //计费串head的最大长度

// product id defination
// 如果增加PRODUCT_ID，必须同时为src/feedas_utils.cpp中的product_id_to_string(uint64_t)添加对应描述
const uint64_t PRODUCT_ID_DEFAULT = 0;

const uint64_t PRODUCT_ID_FEED_ALL = 100;
const uint64_t PRODUCT_ID_FEED_SHOUBAI = 101;
const uint64_t PRODUCT_ID_FEED_WAP = 102;
const uint64_t PRODUCT_ID_FEED_SHOUBAI_PB = 103;
const uint64_t PRODUCT_ID_APP_TIEBA_FRS = 104; //贴吧app列表页
const uint64_t PRODUCT_ID_APP_TIEBA_PB = 105; //贴吧app内容页
const uint64_t PRODUCT_ID_WAP_TIEBA_FRS = 106; //贴吧wap列表页
const uint64_t PRODUCT_ID_WAP_TIEBA_PB = 107; //贴吧wap内容页
const uint64_t PRODUCT_ID_FEED_BROWSER = 108; //百度浏览器
const uint64_t PRODUCT_ID_PC_TIEBA_FRS = 109; //贴吧pc列表页
const uint64_t PRODUCT_ID_PC_TIEBA_PB = 110; //贴吧pc内容页
const uint64_t PRODUCT_ID_FEED_SHOUBAI_SHIPIN_PB = 111; //手百app视频详情页
const uint64_t PRODUCT_ID_APP_TIEBA_HOME = 112; //贴吧app首页
const uint64_t PRODUCT_ID_FEED_WAP_TUJI = 113; //手百wise图集
const uint64_t PRODUCT_ID_APP_HUICHUAN = 114; //汇川中间页app
const uint64_t PRODUCT_ID_WAP_HUICHUAN = 115; //汇川中间页wap

const uint64_t PRODUCT_ID_PA_ALL = 200;
const uint64_t PRODUCT_ID_PA_SHOUBAI = 201;
const uint64_t PRODUCT_ID_PA_WAP = 202;
const uint64_t PRODUCT_ID_PA_SHOUBAI_PB = 203;
const uint64_t PRODUCT_ID_PA_SHOUBAI_SHIPIN_PB = 204;

const uint64_t PRODUCT_ID_GD_ALL = 400;
const uint64_t PRODUCT_ID_GD_SHOUBAI = 401;
const uint64_t PRODUCT_ID_GD_WAP = 402;
const uint64_t PRODUCT_ID_GD_SHOUBAI_PB = 403;
const uint64_t PRODUCT_ID_GD_APP_TIEBA_FRS = 404; //贴吧app列表页
const uint64_t PRODUCT_ID_GD_APP_TIEBA_PB = 405; //贴吧app内容页
const uint64_t PRODUCT_ID_GD_WAP_TIEBA_FRS = 406; //贴吧wap列表页
const uint64_t PRODUCT_ID_GD_WAP_TIEBA_PB = 407; //贴吧wap内容页
const uint64_t PRODUCT_ID_GD_BROWSER = 408; //百度浏览器
const uint64_t PRODUCT_ID_GD_PC_TIEBA_FRS = 409; //贴吧pc列表页
const uint64_t PRODUCT_ID_GD_PC_TIEBA_PB = 410; //贴吧pc内容页
const uint64_t PRODUCT_ID_GD_SHOUBAI_SHIPIN_PB = 411; //手百app视频详情页
const uint64_t PRODUCT_ID_GD_APP_TIEBA_HOME = 412; //贴吧app首页

const uint64_t PRODUCT_DIV_BASE = 100;

const uint32_t MD5_SIZE = 33;

// bs超投覆盖标志
const uint32_t BS_CHAOTOU_NOT_COVER_FLAG = 0;

const uint32_t SHOW_NUM_OF_ONE_CPM = 1000;

//程序化竖版视频封面帧替换类型
static const uint64_t VERTICAL_VIDEO_FRAME_TO_SQUARE_PROG_TITLE_ID = 2;

static const uint32_t BASE_BUCKET_ID = 0;
static const uint32_t EXP_BUCKET_ID = 1;
static const uint32_t DZ_BUCKET_ID = 2;

static const uint64_t MIN_EPLAY_CALLBACK_TIME_INTERVAL = 600; //播放归因请求去重最小时间间隔

static const uint32_t ELASTIC_STRATEGY_OFF = 0; //不走动态超时, 设置为0

enum AndroidDeviceBrandId {
    ANDROID_DEVICE_BRAND_ID_OPPO = 1,
    ANDROID_DEVICE_BRAND_ID_VIVO = 2,
    ANDROID_DEVICE_BRAND_ID_HUAWEI = 3,
    ANDROID_DEVICE_BRAND_ID_XIAOMI = 4,
    ANDROID_DEVICE_BRAND_ID_HONOR = 5,
    ANDROID_DEVICE_BRAND_ID_SAMSUNG = 6,
    ANDROID_DEVICE_BRAND_ID_GIONEE = 7,
    ANDROID_DEVICE_BRAND_ID_MEIZU = 8,
    ANDROID_DEVICE_BRAND_ID_LE = 9,
    ANDROID_DEVICE_BRAND_ID_DEFAULT = 10,
};

enum AppStoreId {
    APP_STORE_ID_360 = 1,
    APP_STORE_ID_BAIDU = 2,
    APP_STORE_ID_TENCENT = 3,
    APP_STORE_ID_XIAOMI = 4,
    APP_STORE_ID_WANDOUJIA = 5,
    APP_STORE_ID_HUAWEI = 6,
    APP_STORE_ID_MEIZU = 7,
    APP_STORE_ID_VIVO = 8,
    APP_STORE_ID_OPPO = 9,
    APP_STORE_ID_APPLE = 10,
};

static const std::unordered_map<uint32_t, uint32_t> BRAND_TO_STORE_MAP = {
    {ANDROID_DEVICE_BRAND_ID_OPPO, APP_STORE_ID_OPPO},
    {ANDROID_DEVICE_BRAND_ID_VIVO, APP_STORE_ID_VIVO},
    {ANDROID_DEVICE_BRAND_ID_HUAWEI, APP_STORE_ID_HUAWEI},
    {ANDROID_DEVICE_BRAND_ID_XIAOMI, APP_STORE_ID_XIAOMI},
    {ANDROID_DEVICE_BRAND_ID_HONOR, APP_STORE_ID_BAIDU},
    {ANDROID_DEVICE_BRAND_ID_SAMSUNG, APP_STORE_ID_BAIDU},
    {ANDROID_DEVICE_BRAND_ID_GIONEE, APP_STORE_ID_BAIDU},
    {ANDROID_DEVICE_BRAND_ID_MEIZU, APP_STORE_ID_MEIZU},
    {ANDROID_DEVICE_BRAND_ID_LE, APP_STORE_ID_BAIDU},
    {ANDROID_DEVICE_BRAND_ID_DEFAULT, APP_STORE_ID_BAIDU},
};

enum IdDimension {
    ENTITY_DIM = 1,
    USER_DIM = 2,
    PLAN_DIM = 3,
    UNIT_DIM = 4,
    IDEA_DIM = 5,
};

enum AdDimensionNew {
    UNITID_DIM_NEW = 1,
    PLANID_DIM_NEW = 2,
    USERID_DIM_NEW = 3,
    IDEAID_DIM_NEW = 4,
    TRADEID_DIM_NEW = 5,
    TRANS_TYPE_DIM_NEW = 6,
    DEEP_TRADEID_DIM_NEW = 7,
    BRAND_DIM_NEW = 8,
    ENTITY_DIM_NEW = 9,
    UNITID_TU_DIM_NEW = 10,
    USERID_TU_DIM_NEW = 11,
    BRAND_TU_DIM_NEW = 12,
    ENTITY_TU_DIM_NEW = 13,
    UNITID_CMATCH_DIM_NEW = 14,
    USERID_CMATCH_DIM_NEW = 15,
    BRAND_CMATCH_DIM_NEW = 16,
    ENTITY_CMATCH_DIM_NEW = 17,
    CMATCH_DIM_NEW = 18,
    MININGTYPE_UNITID_DIM_NEW = 19,
    ENTITY_CMATCH_OCPX_DEEP_NEW = 20,
    USERID_OCPX_DEEP_NEW = 21,
    USERID_CMATCH_OCPX_DEEP_NEW = 22,
    ENTITY_OCPX_DEEP_NEW = 23,
    SUBJECT_STYPE_DTYPE_DIM_NEW = 24,
    SUBJECT_DIM_NEW = 25,
};

enum AntouMediaAdvType {
    ANTOU_CMATCH_TRANS_TYPE_DIM = 1,
    ANTOU_CMATCH_ENTITY_DIM = 2,
    ANTOU_CMATCH_USERID_DIM = 3,
    ANTOU_APPSID_TRANS_TYPE_DIM = 4,
    ANTOU_APPSID_ENTITY_DIM = 5,
    ANTOU_APPSID_USERID_DIM = 6,
};

enum WinqMediaAdvType {
    WINQ_TU_USERID_DIM = 1,
    WINQ_APPSID_USERID_DIM = 2,
    WINQ_CMATCH_USERID_DIM = 3,
    WINQ_TU_DIM = 4,
    WINQ_APPSID_DIM = 5,
    WINQ_CMATCH_DIM = 6,
};

enum WinqProfitMediaAdvType {
    PROFIT_TU_USERID_MINING_DIM = 1,
    PROFIT_TU_USERID_DIM = 2,
    PROFIT_TU_DIM = 3,
    PROFIT_CMATCH_USERID_MINING_DIM = 4,
    PROFIT_CMATCH_USERID_DIM = 5,
    PROFIT_CMATCH_DIM = 6,
};


enum MtCompDictType {
    MT_COMP_UID_MING_TU_DIM = 1,                   // 端智能userid_miningtype_tu维度
    MT_COMP_UID_TU_DIM = 2,                        // 端智能userid_tu维度
    MT_COMP_UID_MING_DIM = 3,                      // 端智能userid_miningtype维度
    MT_COMP_UID_DIM = 9,                           // 端智能userid维度, 默认9
};

// strategy_type
enum AssistqStrategyType {
    BID_RATIO_BY_ASSISTQ = 0x01,
    Q_BAGGING_BY_ASSISTQ = 0x02,
    FILTER_BY_ASSISTQ = 0x04,
    BES_BOOST_TRANSFER = 0x08,
    FEED_BID_RATIO_BY_ASSISTQ = 0x10,
    LIVE_CTRQ_BY_ASSISTQ = 0x20,
};

enum TradeSupportPluginTags {
    TU_PRICE_SUPPORT_STRA = 1 << 0,                       // 常规报价扶持策略
    BOOST_CPM_SUPPORT_STRA = 1 << 1,                      // boost cpm扶持
    MVP_TOP1_SUPPORT_STRA = 1 << 2,                       // mvp top1扶持
    NEW_TRADE_SUPPORT_STRA = 1 << 3,                      // 新行业扶持
};


const uint32_t IS_COLD_BOOT_PV = 1;
// 最大文件名的长度
const int MAX_FILE_NAME_LEN = 50;
const int MAX_MODEL_PATH_LEN = 128;

// 最大tag数
static const uint32_t MAX_TAG_LENS = 3;

// 开屏资源最大长度
static const int MAX_OPENSCREEN_UKEY_LEN = 512;
static const int32_t OPENSCREEN_CONSTANT_DURATION = 5;
static const int32_t OPENSCREEN_CONSTANT_VIDEOID = 1;

// query最大长度
const int FEED_MAX_QUERY_LEN = 128;

const int FEED_MAX_TITLE_LEN = 128;

const int FEED_MAX_TARGET_URL_LEN = 16 * 1024;

const int FEED_MAX_DESC_LEN = 128;

const int FEED_MAX_DESC2_LEN = 128;

const int FEED_MAX_BIDWORD_LEN = 32;

//asq embedding number
const int FEED_ASQ_EMBEDDING_NUM = 512;

//besnovelannq embedding len
const int BESNOVELANNQ_EMBEDDING_LEN = 16 * 200;

// 通用字符串最大长度
const int NORMAL_BUFFER_LEN = 512;
const int NORMAL_BUFFER_LEN_MOBADS = 1024; // 下载链路最长字符串长度
const int NORMAL_BUFFER_LEN_DXD = 2048; //jian kang shang cheng luo di ye url bei jie duan
const int NORMAL_BUFFER_LEN_QUERY = 1024; // 商店query字段长度 

// deeplink url 字符串最大长度
const int DEEPLINK_URL_LEN = 2 * 1024;

//beid
const int NORMAL_BEID_LEN = 7;

//location_type
const int NORMAL_LOCATION_TYPE_LEN = 7;

//词包
const int NORMAL_SENSITIVE_PACKAGE_LEN = 128;

//mr 机房信息  
const int NORMAL_ADX_JIFANG_LEN = 4;

// baiduid最大长度
const int FEED_BAIDU_ID_LEN = 36;

// cuid最大长度
const int CUID_LEN = 128;

//chargelog最大长度
const int MAX_CHARGELOG_FIELD_LEN = 512;

// 单次请求最多携带src数量
const int MAX_SRC_NUM = 32;

// USER_AGENT信息长度
const int USER_AGENT_SIZE = 4096;

// REFER长度
const int REFERER_SIZE = 1024;

// 数据源范围
const int MAX_SRCID_RANGE = 8192;

//
const int FEEDAS_LINE_SIZE = 4096;

// ASP的req_print字段最大长度
const int MAX_REQ_PRINT_LEN = 4096;

// router_tag的长度
const int MAX_ROUTER_TAG_LEN = 4096;

// eid的长度
const int MAX_EXPID_LEN = 4096;

// 拍卖词最大
const int MAX_BIDWORD_LEN = 128;

// url的长度
const int MAX_ADV_URL_LEN = 16 * 1024;

const int MAX_UI_URL = 1024;

const int MAX_XST_LEN = 256 * 1024;

// 兴趣interest_q默认值
const uint32_t DEFAULT_INTEREST_Q = 1;

// 新样式的长度
const int MAX_ADV_JSON_LEN = 32 * 1024;
const uint32_t MAX_QUERY_TRANSFORM_NUM = 128;

// mt_group max length
const int MAX_MT_GROUP_LEN = 16 * 1024;

// media_attribute max length
const int MAX_MEDIA_ATTRIBUTE_LEN = 4096;

// richq_v5
const int MIN_PIC_SIGN_LEN = 64;

//autobid redis prefix
const char AUTOBID_CACHE_PREFIX[] = "auto";

//极速版任务系统付费用户 & 付费调起用户
const int LITE_PAY_USER = 1;
const char EXTERNAL_INVOKE_USER[] = "1";

//personalized_ctr_thr
const uint32_t DFT_VALUE_ACCESS_DICT = 0;

//视频播放距播放完成1.5秒时记作一次有效播放
const float MIN_VIDEO_DURATION_BUFFER = 1.5;
const double Q_T_DFT_VALUE = 1.0;

const float EPS = 1e-6;

const uint32_t FEED_MINBID_MIN_VAL = 0;

// NOTICE日志的buffer大小 (推动策略下线无关日志字段后，长度重新更改到1024)
const size_t MAX_NOTICE_LOG_BUFFER = 2048;

const int MAX_TRADE3_NUM = 8;

const size_t OVLEXP_ID_BUF_SIZE = 2048;

const int MAX_OVL_EXPID_NUM = 1024;

const int MAX_BC_DIRECTIONAL_INFO_LEN = 1024;

const int FEEDAS_JSON_PACK_VERSION = 1;

const int DEFAULT_ORI_WMATCH = 31;

const int MAX_SHOWN_INFO_LEN = 1024 * 8;

const int MAX_SHOWN_INFO_LEN_NEW = 1024 * 256;

const int MAX_USER_DISLIKE_AD_LEN = 1024 * 256;
const int MAX_CLIENT_IDFA_LEN = 1024;
const int MAX_DEVICE_MAC_LEN = 1024; 

const int SESS_TIMEBUF_SIZE = 1024 * 2;

const int MAX_DEVICE_SCROLL_TRACE_LEN = 1024;

// feedbs ovlexp实验参数最大长度
const int ADREST_OVLEXP_MAX_LEN = 1024 * 256;

// feedproxy ovlexp 实验参数最大长度
const int FEEDPROXY_OVLEXP_MAX_LEN = 1024 * 256;

// usercenter ovlexp 实验参数最大长度
const int USERCENTER_OVLEXP_MAX_LEN = 1024 * 256;
// customercenter ovlexp 实验参数最大长度
const int CUSTOMERCENTER_OVLEXP_MAX_LEN = 1024 * 256;
const int INTENTSERVICE_OVLEXP_MAX_LEN = 1024 * 256;
// rtaserver ovlexp max_len
const int RTASERVER_OVLEXP_MAX_LEN = 1024 * 256;

// predictor itp header 实验参数最大长度
const int PREDICTOR_OVLEXP_MAX_LEN = 1024 * 256;

const int MAX_PREDICTOR_BUFFER_LEN = 1024 * 64;
const int SIMULATION_SAMPLE_MAX_NUM = 100;
const int AUTOBID_CACHE_SAMPLE_MAX_NUM = 100;
const int FUNNEL_INFO_SAMPLE_MAX_NUM = 100;
const int SIMULATIONLOG_RANDOM_ADD_CUID_WHITELIST_NUM = 100000;
const uint32_t WIN_FILITER_ID = 0;
const uint32_t AUTOBID_BIDCHARGE_CACHE_KEY_TYPES = 2;
const int MRI_SECOND_SAMPLE_MAX_NUM = 100;

const int FEEDAS_MAX_LINE_SIZE = 2 * 1024;

const int MAX_ADV_MONITOR_NUM = 32;

const uint64_t DFT_BUDGET_VALUE = 18446744073709551615ULL;
const uint32_t DFT_VALUE = 4294967295U;

const uint32_t DEFAULT_PACING_SRCID = 1092;

const int WEEK_DAY_NUM = 7;
const uint32_t DAY_HOUR_NUM = 24;

const uint32_t DEFAULT_IMAGE_WEIGHT = 100;

const uint32_t DEFAULT_MATERIAL_POSITION_MASK = 0xFFFFFFFF;

const uint64_t OPEN_FLAG_COMP_DEGRADE = 1;
const uint64_t ONLY_DEEPLINK_FLAG = 8;
const uint64_t REC_REASON_DISCARD_FLAG = 64;

const uint32_t USER_SOURCE_MAX_LEN = 16;

const uint64_t PROG_DEFAULT_ELE_ID = 888888;

const float PROG_DEFAULT_MT_Q = 10;

const uint64_t SECOND_ONE_DAY = 86400;
const uint64_t SECOND_ONE_DAY_MS = 86400000;
const uint64_t FREQ_NOW_BDA = 172000;
const uint64_t SECOND_ONE_HOUR = 3600;

static constexpr uint32_t ONE_HOUR_SECONDS = 3600;
static constexpr uint32_t ONE_DAY_SECONDS = ONE_HOUR_SECONDS * 24;
static constexpr uint32_t UTC_BJ_FIX = ONE_HOUR_SECONDS * 8;

const uint32_t BES_USER_PLAN_FREQ = 1;
const uint32_t BES_USER_WINFO_FREQ = 2;

const uint32_t LIVE_SCREEN_VERTICAL = 0;
const uint32_t LIVE_SCREEN_HORIZONTAL = 1;

// app安装标志
const uint32_t APPBEHAVIORTYPE_APP_INSTALL = 2;

// haokan原始cuid_tag计算掩码，高16位是原始cuid_tag
const uint32_t HAOKAN_CUID_TAG_ORI_MASK = 0xFFFF0000;

const char NEGATIVEONE_TO_UINT64[] = "18446744073709551615";

// 719 历史广告曝光信息最大长度
const int MAX_HISTORY_AD_INFOS_LEN = 1024 * 16;

// 719 两次pv之间视频资讯信息最大长度
const int MAX_VIDEO_CONTEXT_LEN = 1024 * 16;

// 719 短视频和小视频入口的区分字段最大长度
const int MAX_ENTRY_VIDEO_TYPE_LEN = 1024;

// 发送给下游的realtime_ad的最大个数
const uint32_t MAX_REALTIME_AD_NUM = 20;

// us转换为分钟
const uint64_t US_TRANS_MINUTES = 60000000;
const uint64_t US_TRANS_SECONDS = 1000000;

const static float DEFAULT_GLOBAL_BID_RATIO = 1.0;

// bes人到场景最长占位数
const uint32_t UNIFY_RANK_TYPE_MAX = 8;

// 曝光扶持频控最长占位数
const uint32_t ESHOW_FREQ_CONTROL_EXIT_MAX = 8;

// bes多广告报价最长请求数
const uint32_t MULTI_ADCPM_RATIO_MAX = 16;

// bes_boost_type 最长的占位数
const uint32_t BES_BOOST_TYPE_MAX = 32;

// bt 长度
const uint32_t BT_STR_LEN = 10;
// ut 长度
const uint32_t UT_STR_LEN = 17;
const uint32_t UT_STR_FRONT_LEN = 10;
const uint32_t FBT_STR_FRONT_LEN = 10;

// 微信小程序叠加样式 id
const uint32_t NEWSTYLE_ID_WECHAT_MINIAPP = 16596;

// 电商通投
const static uint32_t ESHOP_AD_SOURCE = 3;
const static bsl::string ESHOP_AD_FLOWTAG = "2";

enum AndersenImageSource {
    // 动态创意优选物料标志：挖掘图
    ANDERSEN_IMAGE_SOURCE_MINING = 1,
    // 动态创意优选物料标志：自提图
    ANDERSEN_IMAGE_SOURCE_SELF = 1 << 1,
    // 动态创意优选物料标志：编辑图
    ANDERSEN_IMAGE_SOURCE_EDIT = 1 << 2,
    // 动态创意优选物料标志：内容投放
    ANDERSEN_IMAGE_SOURCE_CONTENT = 1 << 3,
    // 动态创意优选物料标志：视频帧
    ANDERSEN_IMAGE_SOURCE_FRAME = 1 << 4,
};

enum HuaweiRelevance {
    HUAWEI_DEFAULT_RELEVANCE = 0,
    HUAWEI_INDIRECT_RELEVANCE = 1,
    HUAWEI_DIRECT_RELEVANCE = 2,
};

enum HuaweiKwType {
    HUAWEI_KW_TYPE_APP_NAME = 1,
    HUAWEI_KW_TYPE_APP_TYPE = 2,
    HUAWEI_KW_TYPE_APK_NAME = 3,
};

enum HuaweiSearchInfoType {
    HUAWEI_STORE_PKG_WHITELIST = 3,
};

enum AdvAttribution {
    OFFICIAL_PACKAGE = 1,
    CHANNEL_PACKAGE = 2,
};

const float HUAWEI_DEFAULT_APP_INFO_SCORE = 2.0;

const int DEFAULT_BES_TRADE_ID = 100000;

enum ModelStageEnum {
    UNSET_STAGE = 0,
    USER_EMBEDDING_STAGE = 1,
};

enum AssistqPredictorType {
    // data_prepare阶段请求在线观星
    ASSISTQ_DATA_PREPARE_ONLINE_PREDICTOR = 0,
    // xbox_center通过CUID、modelid获取Q值
    ASSISTQ_XBOX_CUID_MODELID_QVALUE = 1,
    // user_embedding阶段请求在线观星
    ASSISTQ_USER_EMBEDDING_ONLINE_PREDICTOR = 2,
};

enum FeedRtaUserRes {
    FEED_RTA_ALL = 0,
    FEED_RTA_REJECT = 1,
    FEED_RTA_PART = 2,
};

enum FcAppReqTypeEnum {
    // 换包
    FC_APP_REPLACE = 1,
    // 推荐
    FC_APP_RECOM = 2,
};

enum AdvTypeLevel {
    ENTITY_ID  = 1,
    USER_ID     = 2,
    PLAN_ID     = 3,
    UNIT_ID     = 4,
    IDEA_ID     = 5,
};

enum ExpAdTypeLevel {
    EXP_UNIT_ID = 1,
    EXP_PLAN_ID = 2,
    EXP_USER_ID = 3,
    EXP_ENTITY_ID = 4,
    EXP_TRADE_ID = 5,
};

enum CrowdRuleType {
    CROWD_RULE_RATIO = 0,
    CROWD_RULE_NUM = 1
};

enum UserExpLevel {
    SUPER_SENSI = 1,
    KA_ALL      = 2,
    SENSE       = 3,
    DANGER      = 4,
    KA_WHITE    = 5,
};

// 闪投 程序化创意类型(商品/自提)
enum PaProgramPictureType {
    // 商品图片程序化创意
    PA_PROD_PROGRAM_IDEA = 0,
    // 自提图片程序化创意
    PA_ZITI_PROGRAM_IDEA = 1,
};

enum ProgramElementType {
    TITLE = 1,
    SMALL_PIC = 2,
    BIG_PIC = 3,
    PIC_SET = 4,
    VIDEO_NORMAL = 5,
    VIDEO_ERECT = 6,
    MULTI_PIC = 7,
    ANIMATION_PIC1 = 8,
    ANIMATION_PIC2 = 9,
    ANIMATION_PIC3 = 10,
    DISPLAY_WINDOW = 11,
};

enum ProgramStage {
    EXIT_STAGE = 0,
    FIRST_STAGE,
    SECOND_STAGE
};

enum ElementqEleType {
    TITLE_ETYPE = 1,
    PIC_ETYPE,
    VIDEO_ETYPE,
};

enum ProgramStageEleType {
    TITLE_TYPE = 1,
    PIC_TYPE,
    VIDEO_TYPE,
    COMB_TYPE,
};

enum RandomTag {
    EE_RANDOM = 0,
    FIR_STAGE_RANDOM,
    SEC_STAGE_RANDOM,
};

enum ProgramArchitectureType {
    SELF = 0,
    ARCHI_SMALL_2_MULTI = 1,
    ARCHI_PIC_SET_2_SMALL = 2,
    ARCHI_PIC_SET_2_BIG = 3,
    ARCHI_SMALL_2_BIG = 4,
    ARCHI_BIG_2_SMALL = 5,
    ARCHI_VIDEO_2_BIG = 6,
    ARCHI_BIG_2_VIDEO_NORMAL = 7,
    ARCHI_ANIMATION_2_BIG = 8,
    ARCHI_COMBINE = 9,
    ARCHI_ADAPT_TO_2_1 = 10,//建筑大师标准物料转换适配2：1
    ARCHI_DISPLAY_WINDOW = 11,//建筑大师接入橱窗
    ARCHI_SMART_TITLE = 12,//动态标题
};

enum MediaSupportAbility { 
    WECHAT_EMPTY = 0x0, // 空
    WECHAT_RESPONSE = 0x1,  // 接收微信物料
    WECHAT_FILTER_1 = 0x2, // 未安装微信
    WECHAT_FILTER_2 = 0x4, // 媒体不支持
    WECHAT_FILTER_3 = 0x8, // 无物料返回
    WECHAT_PARSE = 0x10, // 解析微信物料
    WECHAT_PARSE_SUCCESS = 0x20, // 物料包含微信信息
    WECHAT_ESHOW = 0x40, // 返回微信物料
    WECHAT_SDK_MSA = 0x800, // 是否支持微信小程序/小游戏opensdk调起
    WECHAT_APPID = 0x1000, //是否包含appid
};

enum DpType {
    DP_TYPE_WECHAT_MINI_APP = 1,
    DP_TYPE_QUICK_APP = 2,
};

enum RefreshStateCountBlkIdType {
    RSCB_TRADE = 1,
    RSCB_ENTITY,
    RSCB_USERID,
    RSCB_IDEAID,
    RSCB_MEG_TRADE2,
    RSCB_ASYNC_AD,
    RSCB_ALL_VALUE,
    RSCB_NEWSTYLE_MT,
    RSCB_PROG_ELEMENT,
    RSCB_PROG_COMB_ID,
    RSCB_ELE_SIGN,
    RSCB_MEG_TRADE2_NEW,
};

enum PositionControlBlkIdType {
    POSITION_CB_TRADE = 1,
    POSITION_CB_ENTITY,
    POSITION_CB_USERID,
    POSITION_CB_IDEAID,
    POSITION_CB_MEG_TRADE2,
    POSITION_CB_ASYNC_AD,
    POSITION_CB_ALL_VALUE,
    POSITION_CB_NEWSTYLE_MT,
    POSITION_CB_PROG_ELEMENT,
    POSITION_CB_PROG_COMB_ID,
    POSITION_CB_ELE_SIGN,
    POSITION_CB_MEG_TRADE2_NEW,
};

enum PositioRatioAdjustUserType {
    LITE_TASKUSER_NEWUSER = 1,
    USER_GROWTH_DRAW,
};

enum FeedGrAdsFlagType {
    FEED_GR_CT_NO_ADV = 0,
    FEED_GR_CT_ADMIT_ADV = 1,
};

enum CITY_ID_LEVEL {
    CITY_LEVEL1    = 1,
    CITY_LEVEL2    = 2,
    CITY_LEVEL3    = 3,
};

enum FeedGrAdsControlType {
    FEED_CONTROL_ADS_FILTER_ADV = 1,
    FEED_CONTROL_ADS_STOP_POS_PRO = 2,
    FEED_CONTROL_ADS_BY_USER_TYPE_STOP = 98001,
};

// 混排进4 active_level词表的control type
enum PositionControlActiveLevelDictType {
    PCALD_ACTIVE = 1,
    PCALD_SENSITIVE = 2,
};

enum bes_search_level {
    BES_TU_IDEAID_SEARCH_LEVEL = 1, // tu_ideaid
    BES_TU_USERID_SEARCH_LEVEL = 2, // tu_userid
    BES_TU_SEARCH_LEVEL = 3, // tu
    BES_IDEAID_SEARCH_LEVEL = 4, // ideaid
    BES_UNITID_SEARCH_LEVEL = 5, // unitid
    BES_PLANID_SEARCH_LEVEL = 6, // planid
    BES_USERID_SEARCH_LEVEL = 7, // userid
};

enum floor_limit_level {
    NOT_CONTROL = -1, // 不控制
    SHIELD_ALL_FLOOR = 0, // 屏蔽所有楼层
    FIRST_THREE_FLOOR = 1, // 不进前21楼，rank > 3
    FIRST_TWO_FLOOR = 2, // 不进前14楼, rank > 2
    FIRST_ONE_FLOOR = 3, // 不进前7楼，rank > 1
};

enum keypriority {
    DEVICEID_CUID_BAIDUID = 1, //优先级deviceid->cuid->baiduid
    CUID_BAIDUID_DEVICEID = 2, //优先级cuid->baiduid->deviceid
};

enum BoostType {
    BOOST_EXPAND = 1,
    BOOST_COLD_BOOT = 2,
};

enum BesCallToActionButtonType {
    BES_CALL_TO_ACTION_COMMON = 0,
    BES_CALL_TO_ACTION_APP_DOWNLOAD = 1,
};

enum MediaAccessType {
    ACCESS_BY_ANDROID_SDK = 1,
    ACCESS_BY_IOS_SDK = 2,
    ACCESS_BY_API = 4,
};

enum class BoostPvTypeDeterminer {
    XBOX = 1,
    CHARGE_LEVEL = 2,
    ESHOW_LEVEL = 3,
};

// 营销组件样式
enum MarketComponentId {
    MARKET_COMPONENT_RANDOM = 1, // 随机样式
    MARKET_COMPONENT_RED_PACKET = 2, // 组件样式
    MARKET_COMPONENT_COUPON = 3, // 优惠券样式

    MARKET_COMPONENT_MAX,
};

enum MarketComponentTextId {
    MARKET_COMPONENT_INDEX_FRONT = 0, // 前卡
    MARKET_COMPONENT_INDEX_RED_PACKET = 1, // 红包
    MARKET_COMPONENT_INDEX_COUPON = 2, // 优惠券
};

// 应用直投模式
enum ZhitouDictMode {
    ZHITOU_ALL = 0, // 全部屏蔽
    ZHITOU_BLACKLIST = 1, // 仅屏蔽黑名单
    ZHITOU_WHITELIST = 2, // 仅不屏蔽白名单
};

// 买变高报模式
enum EnumAppsidCrowdAdcpmMode {
    ADCPM_MODE_CHECK_MAX = 1 << 0,          // 只要满足报价要求就不进行高报
    ADCPM_MODE_LIMIT_MAX = 1 << 1,          // 限制最高报价
    ADCPM_MODE_ENABLE_BOOST = 1 << 2,       // 允许高报
    ADCPM_MODE_MODIFY_PRICE = 1 << 3,       // 修正price
    ADCPM_MODE_MODIFY_MAX_ADCPM = 1 << 4,   // 修改adcpm上界
    ADCPM_MODE_MODIFY_PRICE_NEW = 1 << 5,   // 拆分t_adcpm和t_max_adcpm
};

// q分桶跳bid
enum EnumRoiqBukMode {
    ROIQ_BUK_REPLACE = 1 << 0, // 直接替换
    ROIQ_BUK_MAX = 1 << 1,     // 取较大值
};

// 竞败扶持
enum WinLossBoostMode {
    WIN_LOSS_BOOST_IF_LOSS = 1, // 竞败
    WIN_LOSS_BOOST_IF_WIN = 2, // 竞胜
};

enum {
    FC_EE_RAISE = 1,        // 上抬
    FC_EE_REDUCE = 2,       // 下压
    FC_EE_NEW_TRADE = 3,    // 新行业
    FC_EE_NEW_IAA = 4,      // 买量人群

    FC_EE_LABEL_CNT,
};

// 买变各门槛
constexpr uint32_t CROWD_TAG_THR = 1000;
constexpr uint32_t USER_TAG_THR = 1000;
constexpr uint32_t DEEP_CONVERT_THR = 2000;
constexpr uint32_t SHALLOW_CONVERT_THR = 1000;
constexpr uint32_t FIRST_TAG = 1020;
constexpr uint32_t ESHOW_FLT_TAG = 201;

constexpr uint32_t BLACKLIST_DEVICE_TAG = 1;

// 买变请求redis前缀
constexpr uint32_t iaa_buy_redis_index = 0; // 投放侧预估
constexpr uint32_t iaa_freq_redis_index = 1; // 变现侧频控
constexpr uint32_t iaa_install_redis_index = 2; // 变现侧已安装屏蔽

// budget_id
// 目前只使用 3014 的返回来做消费控制
// 暗投比例 = consume(BES_BUDGET_ID) / consume(FEED_BUDGET_ID)
constexpr uint32_t FEED_BUDGET_ID = 987123456; // feed 整体消费
constexpr uint32_t BES_BUDGET_ID = 3014; // bes 消费

// 助攻Q数量上限
const uint32_t ASSISTQ_VALUE_SIZE = 20;
// 作弊Q数量上限
const uint32_t ANTIQ_VALUE_SIZE = 20;
// 质量分Q数量上限
const uint32_t VVQ_VALUE_SIZE = 20;

const uint32_t ASSISTQ_REQ_TAG_ASSISTQ = 1; // 助攻Q标志
const uint32_t ASSISTQ_REQ_TAG_ANTIQ = 2; // 作弊Q标志
const uint32_t ASSISTQ_REQ_TAG_VVQ = 4; // 质量分Q标志

const uint32_t MAX_CHARGELOG_LEN = 1024;

const int FEEDAS_NEWS_ATTENTION_LEN = 1024;

const int MAX_WORD_TERM_NUM = 32;
const int MAX_WORD_TERM_LEN = 512;

// 扣税来源最大个数
const uint32_t MAX_TAX_SRC_NUM = 3;

const uint32_t MAX_TAX_INFO_LEN = 128;

//otpa source number
const uint32_t MAX_OTPA_SOURCE_TYPE = 16;

const float PIC_SIZE_RATIO_ERR = 0.000001;

//usq请求次数控制
const uint32_t MAX_USQ_REQ_NUM = 3;

//model成功率监控状态
const int MODEL_REQUEST_INIT = 0;
const int MODEL_REQUEST_FAILED = 1;
const int MODEL_REQUEST_SUCCESS = 2;

const int error_res_or_cntl_null = -1;
const int error_cntl_fail = -2;

const uint32_t SESSION_EMBEDDING_SIZE = 128;

const int FEED_UPLOAD_LIST_MAX_LEN = 256 * 1024;

const int FEED_ASYNC_LAYOUT_MAX_LEN = 16 * 1024;

//图片尺寸大小比例，大图1.78 单图1.5
const float IMAGE_SCALE_BIG_PIC = 1.78;
const float IMAGE_SCALE_SINGLE_PIC = 1.5;

static const uint32_t RTA_BSTYPE = 32767;
static const uint32_t NOT_RTA_BSTYPE = 32766;
static const uint32_t ONLINE_MINING_TYPE = 32766;
static const uint32_t OFFLINE_MINING_TYPE = 32767;
static const uint32_t YUANSHENG_BS_TYPE = 1;    // 原生广告
static const uint32_t PA_CAMPAIGN_BS_TYPE = 2;  // 闪投活动广告(如jdrt)
static const uint32_t PA_PRODUCT_BS_TYPE = 3;   // 闪投商品广告
static const uint32_t RTA_BS_TYPE = 7;          // RTA广告

// winq
const uint32_t WINQ_CPM_FEATURE_BUCKET_NUMS = 269;
const float WINQ_CPM_TAC = 0.58;
const uint32_t WINQ_ADCPM_BIN_INTERVAL1 = 10;
const uint32_t WINQ_ADCPM_BIN_INTERVAL2 = 50;
const uint32_t WINQ_ADCPM_LOW_BOUND = 2000000;
const uint32_t WINQ_ADCPM_MID_BOUND = 15000000;
const uint32_t WINQ_ADCPM_HIGH_BOUND = 22700000;

enum class AgileCardLogType {
    AGILECARD_DEFAULT = 0,
    AGILECARD_EXPOSE = 103,
    AGILECARD_CLK = 808,
    AGILECARD_ABANDON = 809,
};

enum class AgileCardFeedbackType {
    AGILE_DEFAULT = 0,
    AGILE_GOOD = 1,
    AGILE_DISLIKE = 2,
    AGILE_LESS = 3,
    AGILE_NONEED = 4,
};

// 曝光归因
static const uint32_t ESHOW_Q_FACTOR = 10000000;
enum AttributeList {
    CLICK_ATTRIBUTION = 1,
    ESHOW_ATTRIBUTION = 2,
    EPLAY_ATTRIBUTION = 4,
};

enum AttributionEshowScore{
    LOW_FLOW_CLASS = 0,
    HIGH_FLOW_CLASS = 1,
};

//出价框架
enum IdTypeLevel{
    BID_FRAM_UNITID_LEVEL = 1,
    BID_FRAM_USERID_LEVEL = 2,
    BID_FRAM_ENTITYID_LEVEL = 3,
};

enum EcomMonitorType{
    ECOM_ORDER = 0,
    ECOM_PAY = 1,
    ECOM_MONITOR_TYPE_COUNT,
};
// 与EcomMonitorType对应
static const char* ECOM_MONITOR_TYPE_NAME [ECOM_MONITOR_TYPE_COUNT] = {
    "ecom_order",
    "ecom_pay",
};

enum LiveAdsSupportAdvType {
    ALL_ADV_TYPE = 0,
    LIVE_ADS_ADV_TYPE = 1,
    DUXIAODIAN_ADS_ADV_TYPE = 2,
};

static std::unordered_map<uint32_t, std::string> ecom_filterid_name_map = {
    {0, "ORI_NUM"},
    {11, "USER_BL_FLT_NUM"},
    {15, "MINBID_FLT_NUM"},
    {16, "CTR_FLT_NUM"},
    {17, "CPM_FLT_NUM"},
    {18, "USER_DEDUP_NUM"},
    {21, "AS_TRUNCATE_NUM"},
    {22, "ADV_REAMIN_NUM"},
    {27, "USER_ROI_FLT_NUM"},
};

// 流控业务类型
enum FlowControlType {
    // ===== 流控业务类型begin =====
    PREDICTOR_BUSINESS_INDEX = 0,   // 观星 GPU 流控
    // ===== 流控业务类型end =====
    FLOW_CONTROL_TYPE_COUNT,    // 流控业务类型总数
};

// =========   全局使用的宏定义区域     =========

const float DEFAULT_CPM_COEFFICIENT = 1.0f;
extern __thread const char* _g_feedas_search_id;
extern __thread uint64_t _g_feedas_search_id_uint64;
extern __thread bool thread_init_succ;
extern __thread ThreadData* thread_data_ptr;
extern __thread im::remix::QueryContext* g_thrd_data;

#define FEEDAS_WRITE_LOG(_loglevel, _fmt_, args...) \
    do\
    {\
        if ((_loglevel) <= _el_log_level)\
        {\
            if (feed::feedas::_g_feedas_search_id == NULL) {\
                ul_writelog(_loglevel,\
                        "[%s][%d][%s] " _fmt_,\
                        __FILE__, __LINE__, __FUNCTION__, ##args);\
            } else {\
                ul_writelog(_loglevel,\
                        "[s=%s][%s][%d][%s] " _fmt_, feed::feedas::_g_feedas_search_id, \
                        __FILE__, __LINE__, __FUNCTION__, ##args);\
            }\
        }\
    } while (0)

#ifdef CDEBUG_LOG
#undef CDEBUG_LOG
#define CDEBUG_LOG(_fmt_, args...) \
    do {\
        FEEDAS_WRITE_LOG(UL_LOG_DEBUG, _fmt_, ##args);\
    } while (0)
#endif

#ifdef CWARNING_LOG
#undef CWARNING_LOG
#define CWARNING_LOG(_fmt_, args...) \
    do {\
        FEEDAS_WRITE_LOG(UL_LOG_WARNING, _fmt_, ##args);\
    } while (0)
#endif

#ifdef CFATAL_LOG
#undef CFATAL_LOG
#define CFATAL_LOG(_fmt_, args...) \
    do {\
        _el_last_fatal_tm = ::time(NULL);\
        FEEDAS_WRITE_LOG(UL_LOG_FATAL, _fmt_, ##args);\
    } while (0)
#endif

#define IS_ZERO(num)  ((num >(-10e-6)) && (num < 10e-6))
#define g_index_name(xxx) ProcessData::instance()->index_name_conf.xxx()
#define GET_MODULE(module_name) \
    dynamic_cast<module_name*>(im::remix::Environment::get_instance()->_module_mgr->get_module_by_id(#module_name));
#define INDEX_LOG(td, index_name, index_val) \
do {\
     std::stringstream val_buff; \
     val_buff << index_val; \
     td.index_log_buffer.push_back(std::pair<string, string>(index_name, val_buff.str()));\
} while (0)

// 注册配置文件
#define FEEDAS_REG_CONF(confptr, filepath, filename) \
do { \
    if (confptr.set_conf_file_info(filepath, filename) < 0) { \
        CFATAL_LOG("set conf file info[%s %s %s] failed.",\
            #confptr, filepath, filename); \
        return im::remix::REMIX_ERROR; \
    } \
    im::remix::Environment* env = im::remix::Environment::get_instance();\
    if (!env) {\
        CFATAL_LOG("env is null"); \
        return im::remix::REMIX_ERROR; \
    }\
    if (env->get_yacl_manager().regist_conf(&confptr) < 0) { \
        CFATAL_LOG("regist conf [%s %s %s] failed.", \
            #confptr, filepath, filename); \
        return im::remix::REMIX_ERROR; \
    } \
} while (0)

// 代namespace
#define FEEDAS_REG_CONF_NAMESPACE(confptr, filepath, filename, name_space) \
do { \
    if (confptr.set_conf_file_info(filepath, filename) < 0) { \
        CFATAL_LOG("set conf file info[%s %s %s] failed.",\
            #confptr, filepath, filename); \
        return im::remix::REMIX_ERROR; \
    } \
    im::remix::Environment* env = im::remix::Environment::get_instance();\
    if (!env) {\
        CFATAL_LOG("env is null"); \
        return im::remix::REMIX_ERROR; \
    }\
    if (env->get_yacl_manager().regist_conf((&confptr), name_space) < 0) { \
        CFATAL_LOG("regist conf [%s %s %s] failed.", #confptr, filepath, filename); \
        return im::remix::REMIX_ERROR; \
    } \
} while (0)

// 全局开关是否打开
#define g_switches_on(xxx) ((ProcessData::instance()->switches_conf->dync_##xxx()) == 1)

// 获取TD字段
#ifdef _SIMULATION
#define TD(q_ctx) td_simulation
#else
#define TD(q_ctx) ((nullptr != thread_data_ptr) ? (*thread_data_ptr) : \
        ((dynamic_cast<DataManagerQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, DataManagerModule)))->_thread_data))
#endif

// 并行场景下使用CD来获取ThreadData数据
#define CTD(q_ctx) ((dynamic_cast<DataManagerQueryCtx*>(\
        GET_MODULE_CONTEXT(q_ctx, DataManagerModule)))->_thread_data)

#define UPIN_DT(q_ctx) ((dynamic_cast<UpinProcessQueryCtx*>(\
             GET_MODULE_CONTEXT(q_ctx, UpinProcessModule)))->get_wise_dt_attr_info())
#define REQ_RP(q_ctx) ((dynamic_cast<ReqProcessQueryCtx*>(\
             GET_MODULE_CONTEXT(q_ctx, ReqProcessModule)))->get_p_resource_pool())

// 获取PD字段
#define PD() (ProcessData::instance())

#define CHECK_WARNING_RETURN_REMIX(cond) \
    do { \
        if (!(cond)) { \
            CWARNING_LOG(#cond" check failed"); \
            return im::remix::REMIX_ERROR; \
        } \
    } while (0)

#define CHECK_WARNING_RETURN(cond) \
    do { \
        if (!(cond)) { \
            CWARNING_LOG(#cond" check failed"); \
            return -1; \
        } \
    } while (0)

#define CHECK_WARNING(cond) \
    do { \
        if (!(cond)) { \
            CWARNING_LOG(#cond" check failed"); \
        } \
    } while (0)

#define CHECK_FATAL_RETURN(cond) \
    do { \
        if (!(cond)) { \
            CFATAL_LOG(#cond" check failed"); \
            return -1; \
        } \
    } while (0)
#define CHECK_FATAL_RETURN_REMIX(cond) \
    do { \
        if (!(cond)) { \
            CFATAL_LOG(#cond" check failed"); \
            return im::remix::REMIX_ERROR; \
        } \
    } while (0)

#define CHECK_WARNING_CONTINUE(cond) \
    do { \
        if (!(cond)) { \
            CWARNING_LOG(#cond " check failed"); \
            continue; \
        } \
    } while (0)

#define CHECK_NULL_VOID(cond) \
    do { \
        if (!(cond)) { \
            CWARNING_LOG(#cond" check failed"); \
            return; \
        } \
    } while (0)

// 执行fun，失败返回-1
#define CHECK_FUNC(call_procedure, ret_val, fmt, args...) \
    if ((call_procedure) < 0) {\
        CWARNING_LOG(fmt, ##args);\
        return ret_val;\
    }\

// 执行fun，失败返回-1, 打FATAL
#define CHECK_FUNC_FATAL(call_procedure, ret_val, fmt, args...) \
    if ((call_procedure) < 0) {\
        CFATAL_LOG(fmt, ##args);\
        return ret_val;\
    }\

// 检查STATAMENT
#define CHECK_STAT(statement, ret_val, fmt, args...) \
    if (!(statement)) {\
        CWARNING_LOG(fmt, ##args);\
        return ret_val;\
    }\

// 检查STATAMENT, 打FATAL
#define CHECK_STAT_FATAL(statement, ret_val, fmt, args...) \
    if (!(statement)) {\
        CFATAL_LOG(fmt, ##args);\
        return ret_val;\
    }\

// 执行fun，失败continue
#define CHECK_FUNC_CONTINUE(call_procedure, fmt, args...) \
    if ((call_procedure) < 0) {\
        CWARNING_LOG(fmt, ##args);\
        continue;\
    }\

// FEEDAS打日志用的宏
// WARNING_LOG
#define FEEDAS_FATAL(q_ctx, _fmt_, args...) \
    do\
    {\
        _el_last_fatal_tm = ::time(NULL);\
        ul_writelog(UL_LOG_FATAL,\
                "[%02X][s=%08x%08x[%s][%d][%s] " _fmt_,\
                (UL_LOG_FATAL), TD(q_ctx).aspreq_data.qid[0], TD(q_ctx).aspreq_data.qid[1], \
                __FILE__, __LINE__, __FUNCTION__, ##args);\
    } while (0)

#define FEEDAS_WARNING(q_ctx, _fmt_, args...) \
    do\
    {\
        if ((UL_LOG_WARNING) <= _el_log_level)\
        {\
            ul_writelog(UL_LOG_WARNING,\
                    "[%02X][s=%08x%08x][%s][%d][%s] " _fmt_,\
                    (UL_LOG_WARNING), TD(q_ctx).aspreq_data.qid[0], TD(q_ctx).aspreq_data.qid[1], \
                    __FILE__, __LINE__, __FUNCTION__, ##args);\
        }\
    } while (0)

#define FEEDAS_DEBUG(q_ctx, _fmt_, args...) \
    do\
    {\
        if ((UL_LOG_DEBUG) <= _el_log_level)\
        {\
            ul_writelog(UL_LOG_DEBUG,\
                    "[%02X][s=%08x%08x][%s][%d][%s] " _fmt_,\
                    (UL_LOG_DEBUG), TD(q_ctx).aspreq_data.qid[0], TD(q_ctx).aspreq_data.qid[1], \
                    __FILE__, __LINE__, __FUNCTION__, ##args);\
        }\
    } while (0)

#define AS_EXCEPT_CATCH(_ret_val_)    \
    catch (const bsl::Exception &cre) {    \
        CFATAL_LOG("bsl except msg:%s", cre.what());    \
        CFATAL_LOG("bsl except stack:%s", cre.stack());    \
        return _ret_val_;    \
    } catch (const std::exception &cre) {    \
        CFATAL_LOG("std except msg:%s", cre.what());    \
        return _ret_val_;    \
    } catch (...) {    \
        CFATAL_LOG("other except");    \
        return _ret_val_;    \
    }


#define STR_DEFAULT(str, default) \
    ((NULL == str || '\0' == str[0]) ? default : str)

#define FEATURE_DIFF_LOG(fmt, args...) \
    do \
    {\
        if (FLAGS_qa_feature_diff_test) {\
            com_writelog("FEATURE_DIFF", "[s=%s][%s][%d][%s] " fmt,\
                    feed::feedas::_g_feedas_search_id, __FILE__, __LINE__, __FUNCTION__, ##args);\
        } else {\
            CDEBUG_LOG(fmt, ##args);\
        }\
    } while (0)

//添加相应监控项值到指定监控路径下，注意：path需带相应的命名空间
#define FEEDAS_ADD_MONITOR(path, value)\
{\
    if (FLAGS_ub_monitor) {\
        ADD_VALUE_TO_PATH(path, value);\
    }\
}\

// 添加相应监控项值到指定监控路径下，注意：path需带相应的命名空间；会将value乘以UB_MONITOR_FACTOR
#define FEEDAS_ADD_MONITOR_FLOAT(path, value)\
{\
    if (FLAGS_ub_monitor) {\
        ADD_VALUE_TO_PATH_FLOAT(path, value);\
    }\
}\

// 添加相应监控项值到指定监控路径下，注意：path需带相应的命名空间
// 该统计不会过滤任何流量
#define FEEDAS_ADD_MONITOR_ORI(path, value)\
{\
    if (FLAGS_ub_monitor) {\
        ADD_VALUE_TO_PATH_ORI(path, value);\
    }\
}\

// 添加相应监控项值到指定监控路径下，注意：path需带相应的命名空间；会将value乘以UB_MONITOR_FACTOR
// 该统计不会过滤任何流量
#define FEEDAS_ADD_MONITOR_FLOAT_ORI(path, value)\
{\
    if (FLAGS_ub_monitor) {\
        ADD_VALUE_TO_PATH_FLOAT_ORI(path, value);\
    }\
}\

// protobuf clear with release buff
#define PROTOBUF_CLEAR(type, name) \
    do { \
        if (!FLAGS_protobuf_clear) { \
            name.Clear(); \
            break; \
        } \
        type tmp; \
        name.Swap(&tmp); \
    } while (0)

// protobuf clear ptr
#define PROTOBUF_CLEAR_PTR(type, name) \
    do { \
        if (nullptr == name) { \
            break; \
        } \
        if (!FLAGS_protobuf_clear) { \
            name->Clear(); \
            break; \
        } \
        type tmp; \
        name->Swap(&tmp); \
    } while (0)

#ifdef _SIMULATION
#define DEBUG_RECORD_DELETED_ADV(adv, reason_fmt, args...)
#else
#define DEBUG_RECORD_DELETED_ADV(adv, reason_fmt, args...) \
    debug_record_deleted_adv(adv, reason_fmt, ##args);
#endif

#ifdef _SIMULATION
#define RECORD_ADV_MONITOR(q_ctx, adv, FILTER_NAME, num)
#else
#define RECORD_ADV_MONITOR(q_ctx, adv, FILTER_NAME, num)\
    ubmonitor::record_adv_monitor(q_ctx, adv, FILTER_NAME, num);
#endif

#define GET_CHARGELOG_FIELD(name, field)\
{\
    if (pair.key().compare(name) == 0) {\
        snprintf(aspreq_data.chargelog[src_idx].field,\
                sizeof(aspreq_data.chargelog[src_idx].field), "%s", pair.value().c_str()); \
        continue; \
    }\
}\

#ifndef CARRAY_SIZE
#define CARRAY_SIZE(a)                                   \
    ((sizeof(a) / sizeof(*(a))) /                        \
     static_cast<size_t>(!(sizeof(a) % sizeof(*(a)))))
#endif

#ifndef GET_TU_MODULE_TIMEOUT
#define GET_TU_MODULE_TIMEOUT(module_name) \
    TD(q_ctx).aspreq_data.bes_stra.find_module_timeout(module_name) 
#endif

#ifndef BINARY_SEARCH_PROTOBUF
#define BINARY_SEARCH_PROTOBUF(left, max_size, pb_vec, pb_vec_len, pb_item, compare_value) \
    do { \
        uint32_t right = min(max_size, pb_vec_len); \
        while (left < right) {  \
            uint32_t mid = (left + right) / 2; \
            if (pb_vec(mid).pb_item() <= compare_value) { \
                left = mid + 1; \
            } else { \
                right = mid; \
            } \
        } \
    } while(0)
#endif

#define EXPAND_ASN_DELETE(iter, advlist, filter_id) \
    do { \
        if (g_switches_on(enable_asn_expand) && enable_filter_adv_backward(*iter, td, filter_id)) { \
            iter++; \
        } else { \
            iter = advlist->delete_adv(iter, filter_id); \
        } \
    } while(0)


#define EXPAND_ASN_DELETE_NEW(iter, advlist, filter_id) \
    do { \
        if (g_switches_on(enable_asn_expand) && enable_filter_adv_backward(*iter, td, filter_id)) { \
            ; \
        } else { \
            advlist->delete_adv_new(iter, filter_id); \
        } \
    } while(0)

#define TRAIT_ADX_CROWD_TAGS(name, bit) \
    do { \
        auto it = aspreq_data.adx_crowd_tags_info.find(bit); \
        if (it != aspreq_data.adx_crowd_tags_info.end()) { \
            name = it->second; \
        } \
    } while(0)


enum MonitorExposureUrlValueType {
    MONITOR_USER_ID       = 0,
    MONITOR_ENTITY_ID     = 1,
    MONITOR_TRANS_FROM    = 2,
    MONITOR_TRANS_TYPE    = 3,
    MONITOR_WILDCARD      = 4,
};

static const uint32_t MONITOR_EXPOSURE_URL_VALUE_DEFAULT = 0;

static const char* PARAM_BID_TRACE_TRUNCATE = "bid_trace_truncate";
static const char* PARAM_PRICE_TRACE_TRUNCATE = "price_trace_truncate";
static const char* PARAM_ADCPM_RATIO_TRACE_TRUNCATE = "adcpm_ratio_trace_truncate";

}
}

#endif  //APP_ECOM_FEED_FEEDAS_DEFINES_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
