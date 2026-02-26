#ifndef APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_ADV_DATA_H
#define APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_ADV_DATA_H

#include <string>
#include <list>
#include <vector>
#include <iterator>
#include <algorithm>
#include "base/string_printf.h"
#include "remix_pub.h"
#include "feedas_defines.h"
#include "feedas_rcv_url.h"
#include "feedas_utils.h"
#include "common_data_struct.h"
#include "predict_schema_extractor.h"
#include "feedadrest.pb.h"
#include "requirement.pb.h"
#include "pa.pb.h"
#include "bs_service.pb.h"
#include "pa_common_types.pb.h"
#include "predictor_interface.pb.h"
#include "nad_liveroom.pb.h"
#include "tiptop_feed_adv.pb.h"
#include "tianlu_interface.pb.h"
#include "whole_log.h"
#include "feedas_dict.h"
#include <adv_data.h>

namespace feed {
namespace feedas {

using comp_info_t = bes::proxy::comp_info_t;
using adrest_newstyle_info_t = bes::proxy::adrest_newstyle_info_t;
using adv_consume_t = bes::proxy::adv_consume_t;
using entity_item = bes::proxy::entity_item;
using interest_item = bes::proxy::interest_item;

enum MtId {
    SB_WAP_MULTI_PIC_STYLENO = 3176,
    SB_WAP_SINGLE_PIC_STYLENO = 3177,
    TB_APP_LARGE_PIC_STYLENO = 4011,
    TB_APP_LARGE_PIC_VIDEO_STYLENO = 16505,
    TB_APP_NEW_LARGE_PIC_STYLENO = 16516,
    SB_WAP_SMALL_PIC_VIDEO_STYLENO = 16510,
    APP_DOWNLOAD_MULTI_PIC_STYLENO = 16511,
    APP_DOWNLOAD_SMALL_PIC_STYLENO = 16512,
    APP_DOWNLOAD_LARGE_PIC_STYLENO = 16513,
    SB_WAP_BIG_PIC_STYLENO = 16515,
    SB_WAP_BIG_PIC_VIDEO_STYLENO = 16518,
    SB_WAP_MULTI_PIC_CHUCHUANG_STYLENO = 16523,
    APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO = 16525,
    SB_ERECT_VIDEO_SYTLENO = 16532,
    SB_ERECT_VIDEO_DOWNLOAD_STYLENO = 16538,
    BES_OPEN_SCREEN = 16540,
    BES_OPEN_SCREEN_DOWNLOAD = 16542,
    BES_BANNER = 16541,
    BES_BANNER_DOWNLOAD = 16543,
    BES_SB_VERTICAL_BIG_STYLENO = 16553,
    BES_DOWNLOAD_VERTICAL_BIG_STYLENO = 16554,
    SB_LIVE_STYLENO = 16562,
    SB_VR_STYLENO = 16563,
    BES_PC_INFORMATION_FLOW_SIGNLE = 16570,
    BES_PC_INFORMATION_FLOW_BIG = 16571,
    BES_PC_INFORMATION_FLOW_GROUP = 16573,
    PROGRAM_IDEA_STYLENO = 18888,
    PROGRAM_IDEA_DOWNLOAD_STYLENO = 19888,
    ANIMATION_PIC_STYLE1 = 16557,
    ANIMATION_PIC_STYLE2 = 16556,
    ANIMATION_PIC_STYLE3 = 16546,
    FORM_COMP_STYLENO = 16545,
    ANIMATION_PIC_STYLE4 = 16566,
    ANIMATION_PIC_STYLE5 = 16567,
    ANIMATION_PIC_STYLE6 = 16564,
    ANIMATION_PIC_STYLE7 = 16574,
    ANIMATION_PIC_STYLE8 = 16575,
    ANIMATION_PIC_STYLE9 = 16576,
    LIKES_SHARES_STYLENO = 16569,
    CALL_TO_ACTION_STYLENO = 16578,
    BES_OPEN_SCREEN_VIDEO_LINK = 16582,
    BES_OPEN_SCREEN_VIDEO_DOWNLOAD = 16583,
    REWARD_BROWSE_DOWNLOAD = 16588,
    ROTATION_MT = 16589,
    SB_LIVE_VERTICAL = 16584,
    SB_LIVE_HORIZONTAL = 16585,
    TB_APP_NEW_SUSPENSION_BALL = 16587,
    ANIMATION_VIDEO_PRESS_ACTION = 16892002,
    ANIMATION_VIDEO_PRESS_ACTION_DOWNLOAD = 16893003,
    ANIMATION_VIDEO_NORMAL = 16894001,
    ANIMATION_VIDEO_NORMAL_DOWNLOAD = 16895001,
    OPENSCREEN_PIC_LINK = 15200,
    OPENSCREEN_PIC_DOWNLOAD = 15201,
    OPENSCREEN_VIDEO_LINK = 15202,
    OPENSCREEN_VIDEO_DOWNLOAD = 15203,
    LIVE_ADS_VIDEO_IN_NEWSTYLE = 16595,
    MINIPROG_GAME_FRONT_CARD = 16596,
};


enum BidType {
    CPC_BID_TYPE = 1,
    CPM_BID_TYPE = 2,
    OCPC_BID_TYPE = 3,
    OCPC_CLICK_BID_TYPE = 5,
    CPV_BID_TYPE = 6,
    GD_CPM_BID_TYPE = 11, //新增GD保量cpm [jianghaohao]
    
    ADV_BID_TYPE_COUNT,
};

enum IntentLvl {
    INTENT_LOW_LEVEL = 10,
    INTENT_MIDDLE_LEVEL = 20,
    INTENT_HIGH_LEVEL = 30,
};

enum CpmUnitidType {
    NORMAL_CPM_UNITID = 0,
    HAOKAN_CPM_UNITID = 1,
};

enum OcpmLevel {
    NO_OCPM_LEVEL = 0,
    FROM_OCPC_SECOND_LEVEL = 1,
};

enum OcpcLevel {
    NO_OCPC_LEVEL = 0,
    OCPC_FIRST_LEVEL = 1,
    OCPC_SECOND_LEVEL = 2,
};

enum PayType {
    DEFAULT_VALUE = 0,
    OCPC_PAY_TYPE = 1,
    OCPM_PAY_TYPE = 2,
};

enum FeedbackType {
    SHALLOW_FEEDBACK_TYPE = 0,
    DEEP_FEEDBACK_TYPE = 1,
    UNION_FEEDBACK_TYPE = 2,
    BAYES_FEEDBACK_TYPE = 3,
};

enum BesFeedbackType {
    NO_FEEDBACK_COEF = 0,
    SHALLOW_SRC_COEF = 1,
    SHALLOW_CUST_COEF = 2,
    SHALLOW_UNIT_COEF = 3,
    SHALLOW_UNIT_TU_COEF = 4,
    SHALLOW_ONE_CLICK_INHERIT_COEF = 5,
    DEEP_ONE_CLICK_INHERIT_COEF = 6,
};

enum AdvDcaSchemaID {
    SHOP_DCA = 4,
    INFO_DCA = 131,
    NOVEL_DCA = 1004,
    SHORT_VIDEO_DCA = 1005,
    LONG_VIDEO_DCA = 1006,
};

enum FeedbackAggTag {
    FEEDBACK_ENTITY_TAG = 1,
    FEEDBACK_USER_TAG = 2,
    FEEDBACK_PLAN_TAG = 3,
    FEEDBACK_UNIT_TAG = 4,
    FEEDBACK_PROJECT_TAG = 5,
};

// cpa_level for auto_bid
enum CpaLevel {
    NO_CPA_LEVEL = 0,
    CPA_HIGH_LEVEL = 1,
    CPA_MIDDLE_LEVEL = 2,
    CPA_LOW_LEVEL = 3,
};

enum OcpcTransForm {
    OCPC_API = 1,  // APP api
    OCPC_YIDONG_YINGXIAO = 2,  // 移动营销页
    OCPC_TONGJI = 3,   // 百度统计
    OCPC_WEB_API = 4,  // 网页api
    OCPC_FENGXI = 5,   // 凤悉
    OCPC_XS_API = 7, //线索 API
};

enum class BankAccontPriceAdjustMode {
    DEFAULT_PRICE_MODE = 0,
    ACCEL_PRICE_MODE = 1,
    SLOW_PRICE_MODE = 2,
    AUTO_PRICE_MODE = 4,
    ACCEL_ADD_DELTA_PRICE = 11,
    ACCEL_MULTIPLY_COE = 12,
    ACCEL_MAXIMUM_TRUNCATE = 13,
    SLOWDOWN_SUB_DELTA_PRICE = 21,
    SLOWDOWN_MULTIPLY_COE = 22,
    SLOWDOWN_MINIMUM_TRUNCATE = 23,
};

enum class BankAccontPriceAdjustModeType {
    TYPE_DEFAULT = 0,
    TYPE_CLOSE_SLOWDOWN = 1,
    TYPE_CLOSE_ACCEL = 2,
};

enum class BankAccontPriceAdjustModeVersion {
    PRIICE_ADJUST_MODE_VERSION_DEFAULT = 0,//默认版本
    PRIICE_ADJUST_MODE_VERSION_2  = 2,  //只离线控制BankAccontPriceAdjustMode 是否策略终止
    PRIICE_ADJUST_MODE_VERSION_3 = 3,  //在线使用budget server consume控制策略策略终止
    PRIICE_ADJUST_MODE_VERSION_4 = 4, //在线使用budget server consume控制,加速超出阈值少计费
};

enum OcpcClickMode {
    OCPC_CLICK_MODE_NONE = 0,
    OCPC_CLICK_MODE_AT = 1, //oCPC点击出价暗投
    OCPC_CLICK_MODE_MT = 2, //oCPC点击出价明投
};

enum OcpcLabStatus {
    OCPC_LAB_BS = 1,
};

enum VIDEO_TRANS_TAG_STATUS {
    HORIZIONTAL_2_VERTICAL_STATUS = 1,
    VERTICAL_2_HORIZIONTAL_STATUS = 2,
};

enum OcpcPlusStrategyType {
    OCPC_PLUS_ANN = 0x01,
};

enum DeepOcpcStatus {
    BIDDIND_NOT_DISPLAY = 0,
    BIDDIND_BY_SHALLOW_BID = 1,
    BIDDIND_BY_BAGGING_BID = 2,
    BIDDIND_BY_DEEP_BID = 3,
};

enum RoiqBaggingMode {
    ROIQ_BAGGING_NONE = 0,
    ROIQ_BAGGING_FIRST_LEVEL = 1,
    ROIQ_BAGGING_SECOND_LEVEL = 2,
    ROIQ_BAGGING_CANCEL_FIRST_LEVEL = 3,
    OCPC_REVERSE_EXP = 4,
    OCPC_SECOND_LEVEL_OFF = 5, //关闭ocpc第二阶段
    OCPC_ZERO_START_AT = 6, //ocpc零启动暗投，直接进入第二阶段
    OCPC_ZERO_START_MT = 7, //ocpc零启动明投，直接进入第二阶段
    // OCPC_PLUS_ADD_FIRST_STATE = 8,
};

enum OcpxDeepFrom {
    OCPX_DEEP_FROM_CUSTOMER = 1,
    OCPX_DEEP_FROM_OFFLINE_EXP = 2,
    OCPX_DEEP_FROM_OFFLINE_FULL = 3,
    OCPX_DEEP_FROM_OFFLINE_FULL_REVERSE = 4,
};

enum TransType {
    TRANS_TYPE_ACTIVATE = 4,
    TRANS_TYPE_K12 = 10,
    TRANS_TYPE_FORM = 3,
    TRANS_TYPE_CREDIT = 42,
    TRANS_TYPE_ECOM_ORDER = 45,
    TRANS_TYPE_DEEPLINK = 71,
    TRANS_TYPE_ECOMMENCE_STORE_ORDER = 14,
    TRANS_TYPE_DXD_ONLINEPAY = 90,
    TRANS_TYPE_STORE_APP = 57,
    TRANS_TYPE_LOGIN = 49,
    TRANS_TYPE_PAY = 26,
};

enum AdFlag {
    DFT_AD_FLAG = 0,
    BC_AD_FLAG = 1,
    FC_AD_FLAG = 2,
    FC_PROXY_AD_FLAG = 3,
    GD_AD_FLAG = 9, //新增 GD 广告 ad_flag
};

enum AdType {
    BAICHUAN_AD_TYPE1       = 4,
    BAICHUAN_AD_TYPE2       = 187,
    BAICHUAN_FC_AD_TYPE     = 188,
    BAICHUAN_FC_PROXY_AD_TYPE     = 189,
    PA_CAMPAIGN_AD_TYPE     = 1000,
    PA_PRODUCT_AD_TYPE      = 1001,
    GD_PRODUCT_AD_TYPE      = 2000, //新增GD广告ad_type [jianghaohao]
    TIANYI_PRODUCT_AD_TYPE  = 3000, //新增前卡广告ad_type [wangkezhong]
    STORE_PRODUCT_AD_TYPE   = 4000, //新增门店广告ad_type [xuxueyi]
    PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE   = 5001, //电商店铺活动广告 [xuxueyi]
    PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE   = 5002, //电商店铺商品广告 [xuxueyi]
};

enum AppType {
    APPTYPE_NONE            = 1,
    APPTYPE_IOS             = 2,
    APPTYPE_ANDROID         = 3,
};
// 转置过滤id类型
enum TransFormFiterIdType {
    ENTITY_ID_TYPE          = 1,
    USER_ID_TYPE            = 2,
    PLAN_ID_TYPE            = 3,
    UNIT_ID_TYPE            = 4,
    IDEA_ID_TYPE            = 5,
    IDEA_ID_FILTER_TYPE   = 6,
    MEG_TRADE2_TYPE         = 7,
};

enum MappingTag {
    HIT_DICT_MAPPING_ADV                = 1, 
    HIT_XBOX_MAPPING_TITLE_ADV          = 2,
    HIT_XBOX_MAPPING_BRAND_TITLE_ADV    = 3,
};

enum BesSupportId {
    BES_COLDBOOT_ID = 999,
};

enum BesAdvSupportType {
    BES_NO_SUPPORT = 0,
    DEVICE_PV_SUPPORT = 1,
    COLDBOOT_SUPPORT = 2,
    BES_REMARK_STRONG_SUPPORT = 3,
    BES_GAME_STRONG_SUPPORT = 4,
    BES_AUTOMEDIA_CPM_SUPPORT = 5,
    BES_BOOST_SUPPORT = 6
};

enum BesAdvSupportTypeNew {
    BES_SUPPORT_NO = 0x0,
    BES_SUPPORT_REMARK_STRONG = 0x1,
    BES_SUPPORT_GAME_STRONG = 0x1 << 1,
    BES_SUPPORT_COLDBOOT = 0x1 << 2,
    BES_SUPPORT_BOOST = 0x1 << 3,
    BES_SUPPORT_DEVICE_PV = 0x1 << 4,
    BES_SUPPORT_AUTOMEDIA = 0x1 << 5,
};

enum MtCompLevelType {
    DEFAULT_MT_COMP_LEVEL = 0,
    HIGH_MT_COMP_LEVEL = 1,
};

enum EffectiveLevelType {
    DEFAULT_EFFECTIVE_LEVEL = 1,
    SHOWS_EFFECTIVE_LEVEL = 2,
};

enum EffectiveQType {
    SHOWS_LEVEL_MOCKCVRQ = 1,
    SHOWS_LEVEL_CTRQ = 2,
    SHOWS_LEVEL_ROIQ = 3,
    ESHOW_LEVEL_MOCKCVRQ = 4,
    ESHOW_LEVEL_CTRQ = 5,
    ESHOW_LEVEL_ROIQ = 6,
};

enum MtCompLevelTypeNew {
    MT_COMP_LEVEL_DEFAULT = 0,
    MT_COMP_LEVEL_LOW = 1,        // 低档
    MT_COMP_LEVEL_MID = 2,      // 中档
    MT_COMP_LEVEL_HIGH = 3,     // 高档, 特殊时段使用
    MT_COMP_LEVEL_REVERT = 1003,  // 反向
};

enum CallToActionButtonType {
    CALL_TO_ACTION_AUTO = 0,
    CALL_TO_ACTION_CUSTOMIZE = 1,
};

#define BES_UNIFY_RANK_TYPE_BIT(bits) (uint32_t)(0x1 << bits)
#define BES_UNIFY_RANK_TYPE_EXIT_BIT(bits) (~((uint32_t)((0x1 << bits) & 0xFFFFFFFF)))
// 注意bit不得超过 UNIFY_RANK_MAX_BIT=8
enum BesUnifyRankTypeBit {

    BES_RANK_ASSISTQ_BIT = 0,                       // 综合排序助攻q通路, 枚举1
    BES_RANK_RECALLQ_BIT = 1,                       // 综合排序触发q通路, 枚举2
    BES_RANK_DEEPROIQ_BIT = 2,                      // 综合排序深度q通路, 枚举4
    BES_RANK_EPLAYQ_BIT = 3,                        // 综合排序eplayq通路, 枚举8


    UNIFY_RANK_MAX_BIT = UNIFY_RANK_TYPE_MAX,         // 最大的bit, 上诉枚举必须小于当前值
};

/****** 联盟BOOST扶持框架-begin ******/
#define BES_BOOST_TYPE_BIT(bits) (uint32_t)(0x1 << bits)
#define BES_BOOST_TYPE_EXIT_BIT(bits) (~((uint32_t)((0x1 << bits) & 0xFFFFFFFF)))

enum BesBoostPvLevel {
    
    BES_BOOST_PV_LEVEL_NO = 0,      // 无扶持
    BES_BOOST_PV_LEVEL_1 = 1,       // 再营销
    BES_BOOST_PV_LEVEL_2 = 2,       // 暂时空着
    BES_BOOST_PV_LEVEL_3 = 3,       // 其他所有扶持暂时都放在第三层
};

enum BesCrowdTags {
    IAA_CROWD_TAG = 4,             // 买变
    MEDIA_USER_DEVICE_PV = 6,      // 单媒体用户刷次
    MEDIA_DEVICE_LATEST_ARRIVE = 11,     // 设备最近到达
    MEDIA_DEVICE_LONGEST_ARRIVE = 12,     // 设备最久到达
};

// boost业务分类拆分
// 不同level的业务不重合，同一level的业务可以有交集
// 目前枚举2, 枚举32已被其他占用，暂时不实用
enum BesAdvBoostType {
    
    BES_BOOST_NO = 0x0,                             // 无扶持
    
    // level1:
    BES_BOOST_REMARK_STRONG = 0x1,                  // 再营销扶持, 枚举1
    
    // level2:
    BES_BOOST_TRADE = 0x1 << 3,                     // 行业运营-boost，枚举8
    BES_BOOST_DEVICE_PV = 0x1 << 4,                 // 行业运营-刷次，枚举16
    
    // level3:
    BES_BOOST_COLDBOOT = 0x1 << 2,                  // 客户冷启动，枚举4
    BES_BOOST_EXPLORE = 0x1 << 6,                   // 客户explore，枚举64
    BES_BOOST_EXPLORE_BACKFILL = 0x1 << 7,          // 客户explore-后验补余asn=0，枚举128
};

// 目前枚举2, 枚举32已被其他占用，暂时不实用
// 注意bit不得超过BES_BOOST_TYPE_MAX=16
enum BesAdvBoostTypeBit {

    BES_BOOST_REMARK_BIT = 0,                       // 再营销扶持, 枚举1
    BES_BOOST_DIANSHANG = 1,                        // 电商客户rta扶持, 枚举2
    BES_BOOST_COLDBOOT_BIT = 2,                     // 客户冷启动, 枚举4
    BES_BOOST_TRADE_BIT = 3,                        // 行业运营-boost, 枚举8
    BES_BOOST_DEVICE_PV_BIT = 4,                    // 行业运营-刷次, 枚举16
    BES_BOOST_OVER_CHARGE_BIT = 5,                  // 超投控制, 枚举32
    BES_BOOST_ASSISTQ_BIT = 6,                      // 助攻扶持, 枚举64
    BES_BOOST_BACKFILL_BIT = 7,                     // mvp补余通路, 枚举128
    BES_BOOST_FILLED_BIT = 8,                       // mvp已填充通路, 枚举256
    BES_BOOST_TOP_BIT = 9,                          // mvp突破top1通路, 枚举512
    BES_BOOST_QIMAO_BIT = 10,                       // 七猫探量扶持通路，枚举1024
    BES_BOOST_REMARK_LOW_BIT = 6,                   // 再营销精排弱扶持，枚举64
    BES_BOOST_JINRONG_BIT = 5,                      // 新行业扶持, 枚举32
    BES_BOOST_ONE_CLICK_INHERIT_BIT = 11,           // 一键继承q继承标识, 枚举2048
    BES_BOOST_TRADE_WIN_LOSS = 12,                  // 行业竞败数据扶持, 枚举4096
    BES_BOOST_TRADE_TARGET = 13,                    // 行业tadcpm扶持, 枚举8192
    BES_BOOST_NEW_TRADE_CROWD_TAGS_BID = 14,        // 新行业crowd_tags_bid, 枚举16384
    BES_BOOST_IAA_CROWD_ADJUST_BIT = 15,            // IAA人群根据刷次次数调整, 枚举32768
    BES_BOOST_TCHARGE_SPACE_BIT = 16,               // cpa space sopport for mock, 65536
    BES_BOOST_ONE_CLICK_LIFT_BIT = 17,              // 一键起量策略，枚举131072
    BES_BOOST_BUY_SELL_BIT = 18,                    // 买变策略，枚举262144
    BES_BOOST_MT_COMP_BIT = 19,                     // 端智能策略，枚举524288
    BES_BOOST_DEVICE_ARRIVE_BIT = 20,               // 新老设备扶持，枚举1048576 

    BES_BOOST_MAX_BIT = BES_BOOST_TYPE_MAX,         // 最大的bit, 上诉枚举必须小于当前值
};

#define ESHOW_FREQ_CONTROL_EXIT_BIT(bits) (uint32_t)(0x1 << bits)
// 注意bit不得超过 ESHOW_FREQ_CONTROL_EXIT_MAX_BIT=8
enum EshowFreqControlExitBit {

    BID_EXIT_BIT = 0,                       // bid扶持策略退场, 枚举1
    PRICE_EXIT_BIT = 1,                     // price扶持策略退场, 枚举2
    ADCPM_EXIT_BIT = 2,                     // adcpm扶持策略退场, 枚举4
    OTHER_EXIT_BIT = 3,                     // 其它扶持策略退场(例如政策扶持), 枚举8
    WHITELIST_EXIT_BIT = 4,                 // 客户白名单, 枚举16 -- 修正为bid_trace高于bid策略
    MT_COMP_EXIT_BIT = 5,                   // 端智能策略退场, 枚举32
    ADCPM_LOWER_BIT = 6,                    // adcpm_ratio低于adcpm_ratio_trace未退场策略, 枚举64
    ADCPM_WHITELIST_BIT = 7,                // adcpm_ratio命中白名单，未退场策略, 枚举128

    ESHOW_FREQ_CONTROL_EXIT_MAX_BIT = ESHOW_FREQ_CONTROL_EXIT_MAX,         // 最大的bit, 上诉枚举必须小于当前值
};

// boost seek词表维度
enum BesBoostSeekDim {

    BACKFILL_UNITID_MININGTYPE_DIM = 1,
    BACKFILL_USERID_MININGTYPE_DIM = 2,
    BACKFILL_UNITID_DIM = 3,
    BACKFILL_USERID_DIM = 4,

    FILLED_UNITID_MININGTYPE_DIM = 11,
    FILLED_USERID_MININGTYPE_DIM = 12,
    FILLED_UNITID_DIM = 13,
    FILLED_USERID_DIM = 14,

    TOP_UNITID_MININGTYPE_DIM = 21,
    TOP_USERID_MININGTYPE_DIM = 22,
    TOP_UNITID_DIM = 23,
    TOP_USERID_DIM = 24,
};

// boost 退场状态, 需要与bs、proxy对齐
enum BoostExitStatus {
    
    BES_BOOST_EXIT_STATUS_NONE = 0,                     // 不退场
    BES_BOOST_EXIT_STATUS_OFFLINE = 0x1,                // 离线词表标记
    BES_BOOST_EXIT_STATUS_OVER_BUDGET =  0x1 << 1,      // 超预算
    BES_BOOST_EXIT_STATUS_TU = 0x1 << 2,                // 命中tu黑名单
    BES_BOOST_EXIT_STATUS_HIGH_ROIQ_THR = 0x1 << 3,     // roiq门槛过滤
    BES_BOOST_EXIT_STATUS_AS_ASSISTQ_THR = 0x1 << 4,    // as助攻q门槛过滤
    BES_BOOST_EXIT_STATUS_Q_THR = 0x1 << 5,             // 广告所有q都未满足条件
    BES_BOOST_EXIT_STATUS_FILLED = 0x1 << 6,            // pv已填充广告
    BES_BOOST_EXIT_STATUS_STRONG = 0x1 << 7,            // 强扶持占pv
    BES_BOOST_EXIT_STATUS_QIMAO = 0x1 << 8,             // 七猫探量退场
};

// boost 后验筛选的方式
enum BoostSelectQtypes {
    BES_BOOST_SELECT_NONE = 0,                          // 默认
    BES_BOOST_SELECT_DEEPROIQ = 0x1 << 1,               // deeproiq
    BES_BOOST_SELECT_ASSISTQ = 0x1 << 2,                // assistq
    BES_BOOST_SELECT_ROIQ = 0x1 << 3,                   // roiq
    BES_BOOST_SELECT_CTRQ = 0x1 << 4,                   // ctrq
    BES_BOOST_SELECT_REMAINQ = 0x1 << 5,                // remainq
};
/****** 联盟BOOST扶持框架-end ******/

enum BesMtTransformImageType {
    BES_MT_TRANSFORM_IMAGE_TYPE_NEW_BIG = 6,
    BES_MT_TRANSFORM_IMAGE_TYPE_BIG = 7,
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO = 8,
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_640_330 = 81, // 640*330
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_1280_720 = 82, // 1280*720
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_600_300 = 83, // 600*300
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_240_180 = 84, // 240*180
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_370_245 = 85, // 370*245
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_1080_1920 = 86, // 1080*1920,vivo transform
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_640_960 = 87, // 640*960,vivo transform
    BES_MT_TRANSFORM_IMAGE_TYPE_VERTICAL_BIG1 = 9,
    BES_MT_TRANSFORM_IMAGE_TYPE_VERTICAL_BIG2 = 10,
    BES_MT_TRANSFORM_IMAGE_TYPE_VERTICAL_BIG3 = 11,
    BES_MT_TRANSFORM_IMAGE_TYPE_VERTICAL_BIG4 = 12,
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_OPPO = 13,
    BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1 = 14, // 开屏带按钮
    BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN2 = 15, // 开屏不带按钮
    BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN3 = 16, // 开屏实验备用
    BES_MT_TRANSFORM_IMAGE_TYPE_BANNER1 = 101,
    BES_MT_TRANSFORM_IMAGE_TYPE_BANNER2 = 102,
    BES_MT_TRANSFORM_IMAGE_TYPE_BANNER3 = 103,
    BES_MT_TRANSFORM_IMAGE_TYPE_VIDEO_BIG = 104,//视频大图转置的image_type
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_PC_SIGNLE = 201,//pc二期转置的image_type,4:3单图转1:1 16570
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_PC_BIG = 202,//pc二期转置的image_type,,3:1大图转4:1,组图16:9转大图4：1    16571
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_PC_COM = 203,//pc二期转置的image_type,16:9组图转组图 新增1656666
    BES_MT_TRANSFORM_IMAGE_TYPE_FOR_BANNER_800_120 = 666, //bes横幅转置拼接物料统一image_type
};

// 意图触发随机选词所用score类型
enum INTENT_RANDOM_TYPE {
    SCORE_RANDOM = 1,
    INTENTQ_RANDOM = 2,
    RSQ_RANDOM = 3,
    PVR_RANDOM = 4,
};

enum MiningType {
    MINING_TYPE_DEFAULT = 0,
    MINING_TYPE_EXPLORE = 1,
    MINING_TYPE_EXPLOIT = 2,
    MINING_TYPE_OCPC_PLUS_CANDIDATE = 3,
    MINING_TYPE_QUERY_FROM_XBOX = 4,
    MINING_TYPE_TITLE_FROM_XBOX = 5,
    MINING_TYPE_CUID_FROM_XBOX = 6,
    MINING_TYPE_OCPC_PLUS_EXPAND_FLOW = 7,
    MINING_TYPE_QUERY_FROM_ANN = 8,
    MINING_TYPE_OCPC_PLUS_EXPAND_TIME = 9,
    MINING_TYPE_EUREKA = 10,
    MINING_TYPE_ANN_INDEX_CTR = 11,
    MINING_TYPE_ANN_INDEX_CROWDS = 12,
    MINING_TYPE_RELQ_ANN = 13,
    MINING_TYPE_ANN_INDEX_CTR_AUTO = 14,
    MINING_TYPE_ANN_INDEX_CROWDS_AUTO = 15,
    MINING_TYPE_ANN_INDEX_CTR_QUERY = 16,
    MINING_TYPE_ANN_INDEX_CROWDS_QUERY = 17,
    MINING_TYPE_HC_GAME_QUERY = 18,
    MINING_TYPE_HC_GAME_CATE_SUB = 19,
    MINING_TYPE_HC_GAME_TONGTOU = 20,
    MINING_TYPE_OCPC_ATTENTION = 21,
    MINING_TYPE_SEEK_UPIN_ADS = 22,
    MINING_TYPE_GAME_SP = 48,
    MINING_TYPE_BES_QUERY_TARGET_TAG_TO_AD = 74,
    MINING_TYPE_BES_INTENT_TARGET_TAG_TO_AD = 75,
    MINING_TYPE_AFTER_READ_ADS_FROM_XBOX = 92,
    MINING_TYPE_INFO_TITLE_ANN = 109,
    MINING_TYPE_OPENSCREEN = 179,
};

// lbsmatchtype的个数，后续保障每个lbs分支都出一个广告逻辑
const uint32_t LBS_MATCHTYPE_NUM = 3;
enum MatchType {
    MONITOR_PA              = 0,
    MATCH_TYPE_QUERY        = 1,
    MATCH_TYPE_PACKAGE      = 2,
    MATCH_TYPE_IT           = 3,
    MATCH_TYPE_LBS_BIZ_RGN  = 4,
    MATCH_TYPE_LBS_PLACE    = 5,
    MATCH_TYPE_LBS_CIRCLE   = 6,
    MATCH_TYPE_LOOKLIKE     = 7,
    MATCH_TYPE_TONGTOU      = 8,
    // 搜索关键字精确
    MATCH_TYPE_SEARCH_QUERY     = 9,
    // 搜索关键字宽泛
    MATCH_TYPE_SEARCH_QUERY_WIDE    = 10,
    // 意图关键词 
    MATCH_TYPE_INTENT_KEYWORDS = 11, 
    //吧目录触发
    MATCH_TYPE_CATEGORY = 12,
    MATCH_TYPE_HISTORY_POPULATION = 13,
    MATCH_TYPE_OCPC_ANN = 14,
    MATCH_TYPE_AUTO_TARGETING = 15,
    MATCH_TYPE_MEDIA_CATEGORY = 16, // 媒体分类
    MATCH_TYPE_MEDIA_NAME = 17, //媒体名称
    BS_ADV_COUNT            = 18,

    // PA added match tyeps
    MATCH_TYPE_KAIWU        = 100,
    // RT_PRODUCT = RT
    MATCH_TYPE_RT_PRODUCT   = 101,
    MATCH_TYPE_RT           = 101,
    MATCH_TYPE_SKU          = 102,
    MATCH_TYPE_RT_TAG       = 103,
    // 104 - 119 are reserved for future use
    PA_ADV_COUNT            = 120,
    // GD 新增单独触发类型 [jianghaohao]
    MATCH_TYPE_GD           = 200,
    GD_ADV_COUNT            = 220,
    MATCH_TYPE_STORE_LBS_CIRCLE  = 300,
    MATCH_TYPE_STORE_BIZ_RGN  = 301,
    STORE_ADV_COUNT  = 320,
};

enum ChargeMethodType {
    DFT_PRICE = 0,
    MINBID_PRICE = 1,
    BID_PRICE = 2,
    GSP_PRICE = 3,
    GSP_MINBID_PRICE = 4,
    GSP_BID_PRICE = 5,
    VCG_PRICE = 6,
    VCG_ZERO_MINBID_PRICE = 7,
    MINCPM_PRICE = 8,
    MINCPM_ADD_DELTA_PRICE = 9,
    MINCPM_SUB_DELTA_PRICE = 10,
    URL_MINBID_PRICE = 11,
    CLKQ_MINBID_PRICE = 12,
    ORI_BID_PRICE = 13,
    VCG_ZERO_URL_MINBID_PRICE = 14,
    VCG_ZERO_CLKQ_MINBID_PRICE = 15,
    OCPC_SECOND_LEVEL_BID = 17,
    POSITION_MINCPM_PRICE = 19,
    CPM_ADV_PRICE = 20,
    CPM_ADV_MINCPM_PRICE = 21,
    CPM_ADV_CPM_PRICE = 22,
    RIGQ_MINBID_PRICE = 23,
    VCG_ZERO_RIGQ_MINBID_PRICE = 24,
    PRICE_DISCOUNT_RATIO = 25,
    RIGQ_MINCPM_PRICE = 26,
    OCPC_CLICK_BID_PRICE = 27,
    HAOKAN_EXPLORE_EXPOLIT_PRICE = 28, // 用于好看流量explore实验计费
    FIRST_PRICE = 29,
    BES_OCPC_MINBID = 30,
    BES_OCPM_MINBID = 31,
    BES_CPC_BID = 32,
    BES_OCPC_UPPER_OBID = 33,
    BES_OCPC_UPPER_BID = 34,
    BES_OCPM_UPPER_OBID = 35,
    BES_OCPM_UPPER_BID = 36,
    BES_OCPC_MAX_PRICE = 37,
    BES_OCPM_MAX_PRICE = 38,
};

/*业务端传给feedbs，feedbs透传给feedas*/
/*保持业务端数据一致性,value 兼容业务端*/
/*广告主投放状态*/
enum DeliveryStatus {
    CONSTANT_SPEED_DELIVERY = 0, /*匀速投放*/
    STANDARD_DELIVERY = 1, /*标准投放,业务端也称作'不限'*/
    ACCELERATE_DELIVERY = 2, /*加速投放*/
};

/*广告主设置的投放版位信息,区分列表页和详情页,BS透传过来*/
enum ProductType {
    SHOUBAI_LIST = 1,
    SHOUBAI_CONTENT = 2,
    SHOUBAI_ALL = 3,
    TIEBA_LIST = 256,
    TIEBA_CONTENT = 512,
    BD_BROWSE = 65536,
};

/*样式产品标识,区分三转单和三转大*/
enum MtProductType {
    DFT_MT_PRODUCT_TYPE = 0,
    MT_PT_PIC3_TO_PIC1 = 1,
    MT_PT_PIC3_TO_LARGE = 2,
    MT_PT_BES_PIC_BANNER_TRANSFER = 3,
    MT_PT_PIC3_TO_VIDEO = 4,
    MT_PT_BIG_VIDEO_TRANSFER_BIG_PIC = 5,
    MT_PT_BIG_VIDEO_TRANSFER_SINGLE_PIC = 6,
    MT_PT_BIG_VIDEO_TRANSFER_SMALL_VIDEO = 7,
    MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_BIG_PIC = 8,
    MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_SMALL_PIC = 9,
    MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_LARGE_PIC_DOWNLOAD = 10,
    MT_PT_BIG_PIC_TRANSFER_SINGLE_PIC = 11,
    MT_PT_PA_PIC3_TO_PIC_ONE = 12,
    MT_PT_TRANS_TO_VERTICAL_VIDEO = 14,
    MT_PT_BES_TRANS_FOR_VIVO = 15,
    MT_PT_TRANS_TO_VERTICAL_BIG_PIC = 16,
    MT_PT_TRANS_VIDEO_BIG_PIC = 17,
    MT_PT_TRANS_VIDEO_BIG_PIC_DOWNLOAD = 18,
    MT_PT_DOWNLOAD_PIC3_TO_PIC1 = 19,
    MT_PT_SPLICE_OPEN_SCREEN = 20,
    MT_PT_BIG_PIC_TRANSFER_SMALL_PIC = 21,
    MT_PT_BES_TRANS_FOR_PC = 22,
    MT_PT_BIG_PIC_TRANS_SUSPENSION_BALL = 23,
    MT_PT_BES_BANNER_TRANSFORM = 24,
    // 针对付费用户做消费控制，涉及模块多，开发周期长，因此复用mt_product_type字段逻辑，用于细分流量
    // 目前这个字段在545没有使用，其他流量上的付费用户无法复用该字段
    PAY_USER = 25, //付费用户
    MT_PT_BES_VIDEO_VERTICAL_TO_HORIZONTAL = 26,
    MT_PT_BES_VIDEO_DOWNLOAD_VERTICAL_TO_HORIZONTAL = 27,
    MT_PT_BES_PIC_V2H = 28,
    MT_PT_BES_PIC_DOWNLOAD_V2H = 29,
    MT_PT_BES_LARGE_PIC_TO_VIDEO = 30,
    MT_PT_BES_LARGE_PIC_DOWNLOAD_TO_VIDEO = 31,
    MT_PT_BES_VERTICAL_PIC_TO_VIDEO = 32,
    MT_PT_BES_VERTICAL_PIC_DOWNLOAD_TO_VIDEO = 33,
    MT_PT_BES_VERTICAL_VIDEO_TO_PIC = 34,
    MT_PT_BES_VERTICAL_DOWNLOAD_VIDEO_TO_PIC = 35,
};

enum MtPt {
    MT_PT_DFT = 0,
    MT_PT_ONE_LICK_LIFT = 27,
};

enum AutoAddNewstyle {
    NOT_QUERY_NEWSTYLE_DICT = 0x0,
    NOT_HIT_PHONE_DICT = 0x1 << 1,
    HIT_PHONE_DICT = 0x1 << 2,
    NOT_HIT_DOWNLOAD_MT_DICT = 0x1 << 3,
    HIT_DOWNLOAD_MT_DICT = 0x1 << 4,
    NOT_HIT_FORM_PREPOSE_INFO = 0x1 << 5,
    HIT_FORM_PREPOSE_INFO = 0x1 << 6,
};

enum OpenFlag {
    PIC3_SELECT_OPEN = 0x1,
    COMMENT_DOWNLOAD_OPEN = 0x1 << 1,
    COMMENT_TUWEN_OPEN = 0x1 << 2,
    COMMENT_VIDEO_OPEN = 0x1 << 3,
    
    PIC_TO_VIDEO_OPEN = 0x1 << 5,

};

enum AsRenderFlag {
    AFTER_READ_DISPLAY_WINDOW = 0x1, 
    MULTI_ADV_DISPLAY_WINDOW = 0x1 << 1, 
}; 

#define IMPOSIBLE_ARRAY_IDX -1

enum OtpaSourceType{
    FEED_SHOW = 0,
    FEED_CLICK = 1,
    SEARCH_SHOW = 2,
    SEARCH_CLICK = 3,
    USER_UPLOAD = 4,
    NAD_LOOKLIKE = 5,
    USER_UPLOAD_KAIWU_ONLY = 120104,
    USER_UPLOAD_KAIWU_FEEDS = 120304,
};

enum FlowStatus {
    NORMAL_STATUS = 0,
    EXPLORE_STATUS = 1,
    EXPLOIT_STATUS = 2,
};

enum PositionChangeReason {
    OCPC_CTR_THR_CAUSED = 1,
    CTR_THR_CAUSED = 2,
    CLKQ_THR_CAUSED = 3,
    ADVQ_THR_CAUSED = 4,
    RIGQ_THR_CAUSED = 5,
    PROG_MATERIAL_THR_CAUSED = 6,
    ACTIONQ_THR_CAUSED = 7,
    NON_FEED_USER_VIDEO_ADV_CAUSED = 8,
    ROIQ_THR_CAUSED = 9,
    STOP_PRO_BY_NON_FEED_USER = 10,
    STOP_PRO_BY_REFRESH_STATE = 11,
    STOP_PRO_BY_REFRESH_NUM = 12,
    STOP_PRO_BY_ACTIONQ_COND = 13,
    STOP_PRO_BY_POSITION_CONTROL_BLK = 14,
    STOP_PRO_BY_POSITIONQ = 15,
    CTR_THR_POSITIONQ_CAUSED = 16,
    SELECT_POSITION_RANDOM = 17,
    POSITION_CHANGE_BY_FINAL_RANK_POS_CONTROL = 18,
    POSITION_CHANGE_REASON_MAX = 19,
};

enum AdvPosition {
    UP_TO_FIVE = 5,
};

enum AdrestFilterStatus {
    ADREST_UNSUPPORTED_VERSION = 1,

    ADREST_FILTER_COUNT,
};

enum AdLibSrc {
    BES_MINGSHI_DANXUAN = 4,
    HAOKAN_MINGSHI_DANXUAN = 8,
    IQIYI_MINGSHI_DANXUAN = 32,
};

enum ProgramIdeaStrategy {
    PROGRAM_RANDOM = 0,
    PROGRAM_EE,
    PROGRAM_MTQ,
    PROGRAM_TO_NORMAL,
    NORMAL_TO_PROGRAM,
    NORMAL_TO_PROGRAM_MTQ,
    MULTI_SRC_MT_RESET_STAGE_ONE,
    MULTI_SRC_MT_RESET_STAGE_TWO,
    PROGRAM_MTQ_FROM_BS,
    PROGRAM_HUDONG_TO_BIGPIC,
    PROGRAM_LIGHT_FRAMEWORK,
};

enum BidDiscountType {
    DISCOUNT_TYPE_NONO = 0,
    DISCOUNT_TYPE_TAG,
    DISCOUNT_TYPE_USER_SOURCE,
}; 

enum AsroiqType {
    ASROIQ_DEFAULT_TYPE = 0,
    ASROIQ_ABACUS_TYPE = 1,
};

enum DuxiaodianAdvType {
    OTHERS_ADV_TYPE     = 1,
    ERDIAN_ADV_TYPE     = 2,
    DUXIAODIAN_ADV_TYPE = 3,
};

enum DxdModelStageType {
    NOT_DXD_USE_DEFAULT_MODEL = 0, // 不走度小店独立模型
    DXD_MODEL_AND_CHANGE_TP = 1, // 走度小店独立模型并修改trans_type
    ONLY_DXD_MODEL = 2, // 走度小店独立模型
};

enum MiniprogGameMode {
    OTHER_GAME_MODE = 0,
    LUODIYE_GAME_MODE = 1,
    QIANKA_GAME_MODE = 2,
};

enum MegTradeType {
    MEGTRADE_DEFAULT_TYPE = 0,
    MEGTRADE_GAME_TYPE = 2018, //游戏行业
};

struct intent_package_info_t {
    uint64_t package_name_sign;
    string query;
    uint32_t type;  
    uint32_t rank;
    float weight;
    float similarity;
    double intentq;
    uint32_t intent_level;
    string package_name;

    void print() {
        CDEBUG_LOG("intent_package_info_t sign[%lu] query[%s] type[%u] rank[%u] "
                "weight[%f] similarity[%f] intentq[%f] intent_level[%u]",
            package_name_sign, query.c_str(), type, rank, 
            weight, similarity, intentq, intent_level);
    }

    void clear() {
        package_name_sign = 0;
        query.clear();
        type = 0;
        rank = 0;
        weight = 0.0;
        similarity = 0.0;
        intentq = 0.0;
        intent_level = 0;
        package_name.clear();
    }
};

struct appsid_property {
    std::string trade1;
    std::string trade2;
    uint32_t if_wangzhuan;

    void clear() {
        trade1.clear();
        trade2.clear();
        if_wangzhuan = 0;
    }
};

struct fc_ee_label_t {
    bool valid;
    double ee_ratio;
};

struct assist_q_params_t {
    uint32_t dim;
    string key_id;
    int32_t assistq_type;
    int32_t industry_id;

    // 溢价参数
    uint32_t his_val;
    double bid_ratio;
    uint32_t bid_delta;
    double k;
    vector<pair<uint32_t, float>> bucket_item;
    vector<pair<uint32_t, uint32_t>> bucket_bid_delta;
    double right_slope;
    double left_slope;
    double bid_ratio_max;
    double bid_ratio_min;
    uint32_t bid_ratio_ctrq_threshold;
    uint32_t bid_ratio_roiq_threshold;
    uint32_t bid_ratio_deeproiq_threshold;
    uint32_t bid_ratio_payq_threshold;

    // q bagging
    double ctrq_w;
    double roiq_w;
    double deeproiq_w;
    double payq_w;
    uint32_t bagging_ctrq_threshold;
    uint32_t bagging_roiq_threshold;
    uint32_t bagging_deeproiq_threshold;
    uint32_t bagging_payq_threshold;

    // filter
    uint32_t assistq_filter_threshold;

    assist_q_params_t() {
        clear();
    }

    void clear() {
        dim = 0;
        key_id = "0";
        assistq_type = -1;

        industry_id = -1;
        // bid_ratio
        his_val = 200000;
        bid_ratio = 1.0;
        bid_delta = 0;
        k = 1.0;
        bucket_item.clear();
        bucket_bid_delta.clear();
        right_slope = 0.0;
        left_slope = 0.0;
        bid_ratio_max = 1.0;
        bid_ratio_min = 1.0;
        bid_ratio_ctrq_threshold = 0;
        bid_ratio_roiq_threshold = 0;
        bid_ratio_deeproiq_threshold = 0;
        bid_ratio_payq_threshold = 0;

        // q bagging
        ctrq_w = 0.0;
        roiq_w = 0.0;
        deeproiq_w = 0.0;
        payq_w = 0.0;
        bagging_ctrq_threshold = 0;
        bagging_roiq_threshold = 0;
        bagging_deeproiq_threshold = 0;
        bagging_payq_threshold = 0;

        // assistq filter
        assistq_filter_threshold = 0;
    }
};

struct vv_q_params_t {
    uint32_t dim;
    string key_id;
    int32_t vvq_type;
    int32_t industry_id;

    vv_q_params_t() {
        clear();
    }

    void clear() {
        dim = 0;
        key_id = "0";
        vvq_type = -1;
        industry_id = -1;
    }
};

struct anti_q_params_t {
    uint32_t dim;
    string key_id;
    int32_t antiq_type;
    int32_t industry_id;

    anti_q_params_t() {
        clear();
    }

    void clear() {
        dim = 0;
        key_id = "0";
        antiq_type = -1;

        industry_id = -1;
    }
};

struct assist_q_value_t {
    bool valid;
    uint32_t qvalue;
    int32_t model_id;
    uint32_t strategy_type;
    assist_q_params_t params;

    void clear() {
        valid = false;
        qvalue = 0;
        model_id = -1;
        strategy_type = 0;

        params.clear();
    }
};

struct anti_q_value_t {
    bool valid;
    uint32_t qvalue;
    int32_t model_id;
    uint32_t strategy_type;
    anti_q_params_t params;

    void clear() {
        valid = false;
        qvalue = 0;
        model_id = -1;
        strategy_type = 0;

        params.clear();
    }
};

struct vv_q_value_t {
    bool valid;
    uint32_t qvalue;
    int32_t model_id;
    uint32_t strategy_type;
    vv_q_params_t params;

    void clear() {
        valid = false;
        qvalue = 0;
        model_id = -1;
        strategy_type = 0;
        params.clear();
    }
};

struct intent_info_t {
    uint64_t query_sign;
    string query;
    uint32_t branch;
    uint32_t time_type;
    uint32_t rank;
    float score;
    float intent_q;
    float rsq;
    float pvr;
    uint32_t intent_level;
    string query_trigger;

    void clear() {
        query_sign = 0;
        query = "";
        branch = 0;
        time_type = 0;
        rank = 0;
        score = 0.0;
        intent_q = 0.0;
        rsq = 0.0;
        pvr = 0.0;
        intent_level = 0.0;
        query_trigger = "";
    }

    intent_info_t() {
        clear();
    }

    ~intent_info_t() {
    }
    
    void print() {
        CDEBUG_LOG("intent_info_t sign[%lu] query[%s] branch[%u] time_type[%u] rank[%u] "
                "score[%f] intent_q[%f] rsq[%f] pvr[%f] intent_level[%u], query_trigger[%s]",
                query_sign, query.c_str(), branch, time_type, rank, 
                score, intent_q, rsq, pvr, intent_level, query_trigger.c_str());
    }
};

struct replace_pic_info_t {
    uint32_t pic_num;
    std::vector<std::string> pic;
    std::string title;
    uint32_t mt_id;
    void clear() {
        pic_num = 0;
        pic.clear();
        title.clear();
        mt_id = 0;
    } 

    bool empty() {
        if (pic.empty() || title.empty()) {
            return true;
        }
        return false;
    }

    replace_pic_info_t() {
        clear();
    }

    ~replace_pic_info_t() {
    }

};

struct smart_title_info_t {
    uint64_t title_id;
    uint64_t title_sign;
    std::string title;
    uint32_t titleq;
    uint32_t xbox_idx;
    bool is_get_titleq;

    void clear() {
        title_id = 0;
        title_sign = 0;
        title.clear();
        titleq = 0;
        xbox_idx = 0;
        is_get_titleq = false;
    } 

    smart_title_info_t() {
        clear();
    }

    ~smart_title_info_t() {
    }

};

struct slot_cvm_info_t {
    float show;
    float click;
    slot_cvm_info_t() {
        clear();
    }
    void clear() {
        show = 0.0;
        click = 0.0;
    }
};

struct adv_nl_showq_t {
    uint32_t nl_conf;
    float nl_showq;
    adv_nl_showq_t() {
        clear();
    }
    void clear() {
        nl_conf = 0;
        nl_showq = 0.0;
    }
};

const static uint32_t MINI_PROGRAM_MT_ID = 16533; 

struct AssistqCrowdRuleInfoItem {
    uint32_t crowd_rule_tid;
    uint32_t crowd_rule_ocpc_bid;
    uint32_t crowd_rule_deep_ocpc_bid;
    float crowd_rule_ocpc_bid_ratio;

    AssistqCrowdRuleInfoItem(uint32_t id, uint32_t ocpc_bid, uint32_t deep_ocpc_bid, float bid_ratio) {
        crowd_rule_tid = id;
        crowd_rule_ocpc_bid = ocpc_bid;
        crowd_rule_deep_ocpc_bid = deep_ocpc_bid;
        crowd_rule_ocpc_bid_ratio = bid_ratio;
    }

    void clear() {
        crowd_rule_tid = 0;
        crowd_rule_ocpc_bid = 0;
        crowd_rule_deep_ocpc_bid = 0;
        crowd_rule_ocpc_bid_ratio = 0.0;
    }

    AssistqCrowdRuleInfoItem() {
        clear();
    }
};

struct bes_mt_transform_candidate_t {
    bes_mt_transform_candidate_t() {
        clear();
    }

    void clear() {
        mt_id = 0;
        image_type = 0;
        urls.clear();
        pic_width = 0;
        pic_height = 0;
        bit_rate = 0.0;
        moov_size = 0;
        duration = 0;
        video_id = 0;
    }

    std::vector<std::string> urls;//
    uint32_t mt_id;
    uint32_t image_type;
    uint32_t pic_width;
    uint32_t pic_height;
    double bit_rate;
    uint32_t moov_size;
    uint32_t duration;
    uint64_t video_id;

};

struct tu_adv_profile_info {
    tu_adv_profile_info() {
        clear();
    }
    void clear(){
        eshow = 0;
        click = 0;
        qleft = 0;
    }

    uint32_t eshow;
    uint32_t click;
    uint64_t qleft;
};

struct openscreen_mt_transform_candidate_t {
    openscreen_mt_transform_candidate_t() {
        clear();
    }

    void clear() {
        mt_id = 0;
        pic_url = "";
        video_url = "";
        pic_width = 0;
        pic_height = 0;
        openscreen_mt_type = 0;   //1表示图片,2表示视频
    }

    uint32_t mt_id;
    string pic_url;
    string video_url;
    uint32_t pic_width;
    uint32_t pic_height;
    uint32_t openscreen_mt_type;
};

struct proq_pic_info_t {
    proq_pic_info_t() {
        clear();
    }

    void clear() {
        mt_id = 0;
        content.clear();
        pic_csid64.clear();
        pic_id.clear();
    }

    std::vector<std::string> content;  // 图片为pic url，视频为video_url, video_id, poster_url, duration
    uint32_t mt_id;
    std::vector<uint64_t> pic_csid64;  //用于imageq的csid，与key的分隔符不同
    std::vector<uint64_t> pic_id; 
};

#define DEFAULT_ELEMENT_Q 0.5
#define DEFAULT_COMB_Q 10.0
#define DEFAULT_RATIO 0.0

struct adrest_program_info_t {
    adrest_program_info_t() {
        clear();
    }

    void clear() {
        element_id = 0;
        etype = 0;
        element_sign = 0;
        ele_stage = 1;
        content.clear();
        pics_sign.clear();
        pic_csid.clear();
        frame_sign.clear();
        frame_csid.clear();
        frame_url.clear();
        pic_sign_mtq.clear();
        pic_csid_key.clear();
        archi_tag = 0;
        idea_id = 0;
        element_q = DEFAULT_ELEMENT_Q;
        pic_video_mt_id = 0;
        online_elementq = 0;
        high = 0;
        width = 0;
        taregt_program_pic_id.clear();
    }

    uint64_t element_id;    //程序化创意元素id
    uint32_t etype;         //元素类型：1标题，2小图，3大图，4三图
    uint64_t element_sign;  //和etype对应,标题或者图片签名
    int ele_stage;         // 标记元素所处阶段
    std::vector<std::string> content;   //和etype对应，为标题或者图片链接
    std::vector<std::string> pics_sign; //图片签名，64字节字符串
    std::vector<std::string> pic_csid;  //图片签名
    std::vector<std::string> frame_sign;  //视频帧签名
    std::vector<std::string> frame_csid;  //视频帧csid
    std::vector<std::string> frame_url;  //视频帧url
    std::string pic_sign_mtq; // mtq所用pic_sign
    std::string pic_csid_key; // 标识元素key 
    uint32_t archi_tag; // 建筑大师标记
    uint64_t idea_id; // 用于记录普通创意转程序化的ideaid
    float element_q; //元素预估q,用于分批探索 
    uint32_t pic_video_mt_id; //元素预估q,用于分批探索 
    uint32_t online_elementq;   // 在线元素优选q
    uint64_t high;//高度
    uint64_t width;//宽度
    std::vector<uint64_t> taregt_program_pic_id;//建筑大师目标program_pic_id
};

//建筑大师返回结构体
struct arch_master_info_t {
    arch_master_info_t() {
        clear();
    }

    void clear() {
        strategy = 0;
        source_csid.clear();
        source_video_sign = 0;
        target_etype = 0;
        target_element_id.clear();
        target_csid.clear();
        target_cisd_url.clear();
        target_element_sign = 0;
        target_video_url.clear();
        target_video_id.clear();
        duriatuon.clear();
        high = 0;
        width = 0;
        ex_content.clear();
    }

    uint64_t strategy;//建筑大师策略标识
    std::vector<std::string> source_csid;//原始csid 三图拼单图就有三个csid
    uint64_t source_video_sign;//原始video_sign
    uint64_t target_etype;
    std::string target_element_id;
    std::vector<std::string> target_csid; //替换后的csid
    std::vector<std::string> target_cisd_url; //替换后的图片url，和上面一一对应
    uint64_t target_element_sign;//替换后的element_sign
    std::string target_video_url;//替换后的视频url
    std::string target_video_id; //替换后的视频id
    std::string duriatuon; //替换后的视频时常
    uint64_t high;//高度
    uint64_t width;//宽度
    std::vector<std::string> ex_content;//备用扩展字段 1.目标prog_pic_id 2.图转视频的原始title_sign 3.建筑大师橱窗描述 
};

struct program_idea_title_t {
    program_idea_title_t() : title_sign(0), eshow(0), click(0), cvr(1.0), stage(1) {}
    uint64_t title_sign;
    uint64_t eshow;
    uint64_t click;
    float cvr;
    uint32_t stage;

    void clear() {
        title_sign = 0;
        eshow = 0;
        click = 0;
        cvr = 1.0;
        stage = 1;
    }
};

struct bs_mtq_value_t {
    bs_mtq_value_t(): mtq_comb_ctrq(0.0), mtq_comb_cvrq(0.0) {}
    double mtq_comb_ctrq;
    double mtq_comb_cvrq;

    void clear() {
        mtq_comb_ctrq = 0.0;
        mtq_comb_cvrq = 0.0;
    }
};

struct program_idea_picture_t {
    program_idea_picture_t() :
        csid(""), eshow(0), click(0), mt_id(0), is_picture_set(0), cvr(1.0), stage(1) {}
    std::string csid;
    uint64_t eshow;
    uint64_t click;
    uint32_t mt_id;
    uint32_t is_picture_set;
    float cvr;
    uint32_t stage;

    void clear() {
        csid = "";
        eshow = 0;
        click = 0;
        mt_id = 0;
        is_picture_set = 0;
        cvr = 1.0;
        stage = 1;
    }
};

struct program_idea_combine_t {
    program_idea_combine_t() :
        title_sign(0), csid(""), eshow(0),
        click(0), mt_id(0), is_picture_set(0), ele_sign(""), cvr(1.0), stage(1) {}
    uint64_t title_sign;
    std::string csid;
    uint64_t eshow;
    uint64_t click;
    uint32_t mt_id;
    uint32_t is_picture_set;
    std::string ele_sign;
    float cvr;
    uint32_t stage;

    void clear() {
        title_sign = 0;
        csid = "";
        eshow = 0;
        click = 0;
        mt_id = 0;
        is_picture_set = 0;
        ele_sign = "";
        cvr = 1.0;
        stage = 1;
    }
};

struct prog_material_comb_t {
    prog_material_comb_t() :
        title_sign(0), csid(""), 
        mt_id(0), video_sign(0),
        stage(1), ele_sign(""), 
        archi_tag(0) {}
    uint64_t title_sign;
    uint64_t video_sign;
    uint64_t idea_id;
    uint32_t mt_id;
    uint32_t rank;
    int stage;
    float comb_q;
    std::string csid;
    std::string ele_sign;
    uint32_t archi_tag; // 建筑大师标记
    uint64_t eshow;
    uint64_t click;
    float cvr;

    void clear() {
        title_sign = 0;
        csid = "";
        mt_id = 0;
        rank = 1;
        video_sign = 0;
        stage = 1;
        ele_sign = "";
        idea_id = 0;
        comb_q = 0.1;
        archi_tag = 0;
        eshow = 0;
        click = 0;
        cvr = 0.0;
    }
};

struct advanced_style_info {
    advanced_style_info ()
        : mt_json(""),
        plug_id_list({0})
    {};
    
    bsl::string mt_json;
    std::vector<uint32_t> plug_id_list;

    void clear() {
        mt_json = "";
        plug_id_list.clear();
    }
};

struct ord_program_sign_t {
    ord_program_sign_t() :
        title_sign(""), eshow(0), click(0),ideaid(0), 
        mt_id(0), best_sign(false), title_req_xbox(false), 
        title_sign_u64(0), video_sign_u64(0),
        title_req_xbox_success(false), pic_req_xbox_success(false){}
    std::string title_sign;
    std::vector<std::string> csid;
    uint64_t eshow;
    uint64_t click;
    uint32_t mt_id;
    uint64_t ideaid;
    bool best_sign;
    bool title_req_xbox;
    bool title_req_xbox_success;
    std::vector<bool> pic_req_xbox;
    std::vector<bool> pic_req_xbox_success;
    uint64_t title_sign_u64;
    uint64_t video_sign_u64;

    void clear() {
        title_sign = "";
        csid.clear();
        eshow = 0;
        click = 0;
        mt_id = 0;
        ideaid = 0;
        best_sign = false;
        title_req_xbox = false;
        pic_req_xbox.clear();
        title_req_xbox_success = false;
        pic_req_xbox_success.clear();
        title_sign_u64 = 0;
        video_sign_u64 = 0;
    }
}; 
struct ord_program_material_t {
    ord_program_material_t() :
        title(""), mt_id(0), idea_id(0), 
        title_sign_u64(0), video_sign_u64(0), title_sign("") {}
    std::string title;
    std::vector<std::string> url;
    std::string title_sign;
    std::vector<std::string> csid;
    uint32_t mt_id;
    uint64_t idea_id;
    uint64_t title_sign_u64;
    uint64_t video_sign_u64;

    void clear() {
        title = "";
        url.clear();
        mt_id = 0;
        idea_id = 0;
        title_sign = "";
        csid.clear();
        title_sign_u64 = 0;
        video_sign_u64 = 0;
    }
};

struct dynamic_material_info {
    dynamic_material_info ()
        :csid(""),
        url(""),
        titlesign(0),
        videosign(0),
        image_src(0),
        pos(0xFFFFFFFF),
        q(0),
        q_quality(0),
        q_res_idx(-1),
        q_quality_res_idx(-1),
        q_key(""),
        q_key_int64(0),
        q_after_calib(0),
        prog_adv(false),
        pic_type(0),
        prog_csid(""),
        content_idea_material_index(-1),
        content_idea_pic_order(-1),
        video_url(""),
        target_url(""),
        duration(0),
        idea_id(0),
        prog_stage_comb(FIRST_STAGE)
    {};

    std::string csid;
    std::string url;
    uint64_t titlesign;
    uint64_t videosign;

    uint32_t image_src;
    uint32_t pos;
    uint32_t q;
    uint32_t q_quality;

    int q_res_idx; // used in calc q
    int q_quality_res_idx; // used in calc q quality
    std::string q_key; // to req xbox
    uint64_t q_key_int64;
    uint32_t q_after_calib; // calibrated q

    bool prog_adv; // 标记是否是程序化创意
    uint32_t pic_type; //标记图片类型
    std::string prog_csid; //用于程序化创意的csid
    std::vector<std::string> url_vec; // 图片地址
    int content_idea_material_index; // 内容投放物料index
    int content_idea_pic_order; // 内容投放图片组内顺序 
    uint32_t archi_tag; // 建筑大师标记

    std::string video_url;      //内容投放视频url
    std::string target_url;     //内容投放落地页url
    uint32_t duration;          //内容投放视频时长

    uint64_t idea_id;  // 用于自定义转程序化记录物料所对应的idea_id

    uint32_t prog_stage_comb;// 标记该组合是一阶段还是二阶段 

    void clear() {
        csid = "";
        url = "";
        titlesign = 0;
        videosign = 0;
        image_src = 0;
        pos = 0xFFFFFFFF;
        q = 0;
        q_quality = 0;
        q_after_calib = 0;
        q_res_idx = -1;
        q_quality_res_idx = -1;
        q_key = "";
        q_key_int64 = 0;
        prog_adv = false;
        pic_type = 0;
        url_vec.clear();
        prog_csid = "";
        content_idea_material_index = -1;
        content_idea_pic_order = -1;
        archi_tag = 0;
        video_url = "";
        target_url = "";
        duration = 0;
        idea_id = 0;
        prog_stage_comb = FIRST_STAGE; 
    }
};

struct trans_material_info {
    trans_material_info () : 
       feed_mt_trans_tag(0),
       trans_key_type(0),
       trans_res_idx(-1) {};
    
    int32_t feed_mt_trans_tag;
    int trans_res_idx;
    uint32_t trans_key_type;
    
    void clear() {
        feed_mt_trans_tag = 0;
        trans_res_idx = -1;
        trans_key_type = 0;
    }
};

// boost 扶持框架字段
struct boost_info_t {
    boost_info_t() {
        clear();
    };
    uint64_t boost_id;              // boost策略id
    uint32_t boost_type;            // boost策略类型，1-非冷启动放量，2-冷启动
    uint64_t boost_target_budget;   // boost_id 目标预算
    uint64_t boost_budget_cost;     // boost_id 当前已消耗预算
    float trade_boost_cpm_coef;
    uint32_t cpm_boost;     //delta_cpm 
    bool is_boost_budget;           // boost_id 是否需要预算扶持
    bool is_boost_adv;
    float boost_unit_score; 

    void clear() {
        boost_id = 0;
        trade_boost_cpm_coef = 0;
        boost_type = 0;
        boost_target_budget = 0;
        boost_budget_cost = 0;
        cpm_boost = 0;
        is_boost_budget = false;
        is_boost_adv = false;
        boost_unit_score = 0;
    }
};

struct pa_idea_field_t {
    feed::IdeaFieldType type;
    std::string key;
    std::string value;
    pa_idea_field_t() {}
    pa_idea_field_t(feed::IdeaFieldType t, const char* k, const char* v) :
        type(t), key(k), value(v) {}
    pa_idea_field_t(feed::IdeaFieldType t, std::string& k, std::string& v) :
        type(t), key(k), value(v) {}
    pa_idea_field_t(feed::IdeaFieldType t, std::string&& k, std::string&& v) : 
        type(t), key(std::move(k)), value(std::move(v)) {}
};

// 慧图重构&慧图模板优选相关结构体
// 相关概念解释
// 1.模板Group：需要配置的动态字段相同，包括动态字段数量，每个字段允许填写的字数，模板支持的图片数量
// 2.Schema模板：在模板Group的基础上增加排版布局属性
// 3.Sub-Schema模板：在Schema模板的基础上增加颜色属性
// 基本概念有一定理解成本，参考icafe:http://newicafe.baidu.com/issue/PaFeed-466/show?from=page
// icafe里面有MRD和详细设计文档
struct pa_sub_schema_t {
    uint64_t huitu_id;  // 慧图模板id
    uint32_t huitu_version;  // 慧图模板版本
    uint32_t weight;  // 慧图模板权重
    uint32_t width;  // 慧图模板的width
    uint32_t height;  // 慧图模板的height

    pa_sub_schema_t() {
        clear();
    }

    void clear() {
        huitu_id = 0;
        huitu_version = 0;
        weight = 0;
        width = 0;
        height = 0;
    }
};

struct pa_schema_t {
    uint64_t schema_id;  // 慧图模板schema_id
    std::vector<pa_sub_schema_t> sub_schema_list;  // 慧图模板Schema下的所有SubSchema模板

    pa_schema_t() {
        clear();
    }

    void clear() {
        schema_id = 0;
        sub_schema_list.clear();
    }
};

struct pa_huitu_t {
    uint64_t trade_id;  // 慧图模板所属的行业
    uint64_t group_id;  // 慧图模板group id
    uint64_t product_count;  // 慧图配置需要的商品个数

    uint64_t config_index;  // 慧图模板对应的文案index
    std::vector<pa_idea_field_t> img_url_vec;  // 慧图图片URL列表
    std::string requirement;  // 慧图产品库字段要求
    std::string extend_fields;  // 扩展字段
    std::vector<pa_schema_t> schema_list;  // 慧图模板group下的Schema信息
    std::vector<uint64_t> mt_list; // 慧图模板对应的mt_list

    pa_huitu_t() {
        clear();
    }

    void clear() {
        trade_id = 0;
        group_id = 0;
        product_count = 0;

        config_index = 0;
        img_url_vec.clear();
        requirement.clear();
        extend_fields.clear();
        schema_list.clear();
        mt_list.clear();
    }

    std::string to_debug_string() {
        std::string buf;
        base::string_printf(&buf, 
                "trade_id:%u, group_id:%u, product_count:%u, config_index:%u,img_url_vec size:%u, requirement:%s, extend_fields:%s, schema list size:%d", 
                trade_id,
                group_id,
                product_count,
                config_index,
                img_url_vec.size(),
                requirement.c_str(),
                extend_fields.c_str(),
                schema_list.size());
        return buf;
    }
};

struct pa_huitu_index_t {
    bool is_valid;  // default为有效
    uint64_t huitu_id;
    uint64_t huitu_version;
    uint64_t schema_id;
    uint64_t group_id;
    uint64_t weight;
    uint32_t width;
    uint32_t height;
    std::vector<uint64_t> mt_list;
    // 慧图模板的宽高比(*1000),比如联盟的慧图模板都会有这个信息,方便进行尺寸适配
    uint32_t aspect_ratio_normalization;
    // 一个huitu_id可能对应多张慧图图片,比如两个慧图图片的文案不同，但是慧图模板相同
    // 因此需要huitu_list数组
    // adv_item不允许使用指针
    std::vector<pa_huitu_t> huitu_list;
    // 经模板优选后，huitu_id最终对应的慧图图片, 对应huitu_list的下标
    int64_t selected_huitu;

    pa_huitu_index_t() {
        clear();
    }

    void clear() {
        is_valid = false;
        huitu_id = 0;
        huitu_version = 0;
        schema_id = 0;
        group_id = 0;
        weight = 0;
        width = 0;
        height = 0;
        mt_list.clear();
        aspect_ratio_normalization = 0;
        huitu_list.clear();
        selected_huitu = -1;
    }
};

// 程序化创意:一个idea可能对应多个图片package
// 一个图片package可以包含一张图片,也可以包含多张图片(单品三图/三品三图/橱窗)
// 一个图片package有唯一的签名,签名跟package里图片的内容,图片的顺序有关(如果是多张图片)
// 一个图片package有对应的权重,可根据一定的规则给weight赋值,并按照weight权重优选图片pkg
struct pa_image_pkg_t {
    uint64_t sign;
    uint64_t weight;
    std::vector<pa_idea_field_t> img_list;

    pa_image_pkg_t() {
        clear();
    }

    void clear() {
        sign = 0;
        weight = 0;
        img_list.clear();
    }

    std::string to_debug_string() {
        std::string buf;
        base::string_printf(&buf, "sign:%ld, weight:%ld, img_list size:%u",
                sign, weight, img_list.size());
        return buf;
    }
};

struct pa_product_info_t {
    uint32_t third_category_sign;

    pa_product_info_t() {
        clear();
    }

    void clear() {
        third_category_sign = 0;
    }
};

struct store_idea_info_t {
    std::vector<feed::StoreInfo> store_info;

    void clear() {
        store_info.clear();
    }
};

struct pa_idea_info_t {
    std::vector<pa_product_info_t> product_info;

    uint32_t min_product_num;
    uint32_t max_product_num;
    feed::AlterImage alter_image;

    // 用于存储来自本地词表的慧图抠图模板
    std::vector<pa_huitu_index_t> huitu_ic_tpl_list;
    std::vector<pa_huitu_index_t> huitu_index_list;

    pa_huitu_index_t final_huitu_index;

    uint32_t image_type;
    std::string zhitou_url;

    pa_image_pkg_t final_image_pkg;

    bool enable_auto_poster;

    bool is_sec_kill;

    uint64_t prog_convert_mt_id;
    uint64_t prog_convert_ori_mt_id;
    uint64_t storelive_convert_mt_id;

    void clear() {
        image_type = 0;
        product_info.clear();
        min_product_num = 0;
        max_product_num = 0;
        PROTOBUF_CLEAR(feed::AlterImage, alter_image);
        huitu_ic_tpl_list.clear();
        final_huitu_index.clear();
        zhitou_url = "";
        final_image_pkg.clear();
        enable_auto_poster = false;
        is_sec_kill = false;
        prog_convert_mt_id = 0;
        prog_convert_ori_mt_id = 0;
        storelive_convert_mt_id = 0;
        huitu_index_list.clear();
    }
};

struct pa_bs_info_t {
    feed::Feature trigger_feature;
    bool use_dync_title;
    uint32_t rewrite_type;
    std::string rewrite_value;
    
    std::string extend_fields;

    uint32_t is_vvth_v2_adv;
    bool is_pa_prod_vv2h;

    void clear() {
        PROTOBUF_CLEAR(feed::Feature, trigger_feature);
        use_dync_title = false;
        rewrite_type = false;
        rewrite_value = "";
        extend_fields = "";
        is_vvth_v2_adv = 0;
        is_pa_prod_vv2h = false;
    }
};

struct pa_program_meta_t {
    int32_t comm_pa_program_picture_type;
    std::string comm_all_merge_title_content;

    std::string prod_single_pic_content; // 单图内容
    std::string prod_large_pic_content;  // 大图内容
    std::string prod_triple_pic_content; // 三图内容
    std::string prod_video_h_content;    // 横版视频
    std::string prod_video_v_content;    // 竖版视频

    // 基于 comm_all_merge_title_content 解析后的结果
    std::unordered_map<uint64_t, std::string> all_merge_title_content_map;

    void clear() {
        comm_pa_program_picture_type = -1;
        comm_all_merge_title_content = "";
        prod_single_pic_content = "";
        prod_large_pic_content = "";
        prod_triple_pic_content = "";
        prod_video_h_content = "";
        prod_video_v_content = "";

        all_merge_title_content_map.clear();
    }
};

// 混排策略使用
struct rank_position_info_t {
    rank_position_info_t(){
        clear();
    };
    int rank;               // 广告排序位次
    uint32_t adv_position;  // 广告展现楼层位置
    uint32_t positionq;     // 广告位置预估q

    void clear() {
        rank = 1;
        adv_position = 0;
        positionq = 0;
    }
};

//usq 和 posq返回结果使用
struct rank_pos_q_value_t {
    rank_pos_q_value_t(){
        clear();
    }
    int rank;
    int pos;
    uint32_t q_value;

    void clear() {
        rank = 0;
        pos = 0;
        q_value = 0;
    }
};

//联盟综合排序统一框架
struct bes_unify_rank_t {
    bes_unify_rank_t(){
        clear();
    };

    double multarget_score;                // 最终赋值排序score值
    uint32_t unify_rank_type;              // 综合排序类型,可叠加

    // 助攻排序score字段
    double assistq_score;                  // 助攻q排序score
    double assistq_score_model_id;         // 助攻q排序score model_id

    // 触发排序score字段
    double recallq_score;                  // 触发q排序score

    // 深度q排序score字段
    double deeproiq_score;                 // 深度q排序score

    // eplayq扶持
    double eplayq_score;

    // 各通道整体ratio
    double bes_scene_ratio;

    // 打压特定tu字段
    uint32_t suppress_dim;                 // 打压维度
    double suppress_ratio;                 // 打压比例
    double suppress_cpm;                   // 打压cpm

    // 排序score分通道作用赋排序值
    double multarget_score_vector[UNIFY_RANK_TYPE_MAX+1];

    uint32_t rank_q_value_vector[UNIFY_RANK_TYPE_MAX+1];
    double rank_base_ratio_vector[UNIFY_RANK_TYPE_MAX+1];
    double rank_w_cpm_vector[UNIFY_RANK_TYPE_MAX+1];

    // 打点排查专用字段
    double before_multarget_score;  

    void clear() {

        multarget_score = 0.0;
        unify_rank_type = 0;

        assistq_score = 0.0;
        assistq_score_model_id = -1;

        recallq_score = 0.0;
        deeproiq_score = 0.0;
        bes_scene_ratio = 1.0;

        suppress_dim = 0;
        suppress_ratio = 1.0;
        suppress_cpm = 0.0;

        before_multarget_score = 0.0;

        // vector初始化
        for (int i = 0; i < (UNIFY_RANK_TYPE_MAX+1); ++i) {
            multarget_score_vector[i] = 0.0;

            rank_q_value_vector[i] = 0;
            rank_base_ratio_vector[i] = 0.0;
            rank_w_cpm_vector[i] = 0.0;
        }
    }
};

// bes_boost 扶持框架字段, 与手百类似
struct bes_boost_info_t {
    bes_boost_info_t() {
        clear();
    };
    
    uint64_t bes_boost_id;              // bes_boost_id
    uint32_t bes_boost_type;            // bes_boost分类
    uint32_t bes_boost_sort_target;     // 排序类型
    bool is_bes_boost_adv;              // bes_boost广告的有效性
    
    // 预算
    bool bes_boost_need_cc;             // bes_boost广告是否需要访问customercenter
    uint64_t bes_boost_target_budget;   // boost_id 目标预算
    uint64_t bes_boost_spend_budget;    // boost_id 已消耗预算
    int bes_boost_cpm_spend;            // boost_id 当前pv扶持损失(设置int为了耦合手百字段)

    // boost积累数据
    uint64_t bes_boost_eshow;           // boost_id积累的曝光数
    uint64_t bes_boost_click;           // boost_id积累的点击数

    // 筛选q类型标记
    uint32_t bes_boost_select_qvalue;   // 后续会废弃
    uint32_t bes_boost_select_qtype;    // 后续会废弃

    uint32_t mvp_backfill_select_qvalue;    // mvp补余流量筛选q值
    uint32_t mvp_backfill_select_qtype;     // mvp补余流量筛选q类型

    uint32_t mvp_filled_select_qvalue;      // mvp填充流量筛选q值
    uint32_t mvp_filled_select_qtype;       // mvp填充流量筛选q值

    // deeproiq筛选
    uint32_t deeproiq_thr;
    vector<pair<uint32_t, uint32_t>> deeproiq_bucket_bid;
    vector<pair<uint32_t, uint64_t>> deeproiq_bucket_cpm;

    // assistq筛选
    uint32_t assistq;
    uint32_t assistq_thr;
    vector<pair<uint32_t, uint32_t>> assistq_bucket_bid;
    vector<pair<uint32_t, uint64_t>> assistq_bucket_cpm;

    // roiq筛选
    uint32_t roiq_thr;
    vector<pair<uint32_t, uint32_t>> roiq_bucket_bid;
    vector<pair<uint32_t, uint64_t>> roiq_bucket_cpm;

    // ctrq筛选
    uint32_t ctrq_thr;
    vector<pair<uint32_t, uint32_t>> ctrq_bucket_bid;
    vector<pair<uint32_t, uint64_t>> ctrq_bucket_cpm;

    // 排序扶持
    uint64_t bes_boost_cpm_delta;           // boost_id 当前pv扶持的cpm
    uint64_t bes_boost_fillback_cpm_delta;  // boost_id 补余流量的扶持cpm(只有补余流量才叠加)
    uint64_t bes_boost_extra_cpm_delta;     // boost_id 突破top1扶持cpm
    float bes_boost_extra_cpm_ratio;
    float bes_boost_cpm_ratio;
    float bes_boost_bs_cpm_ratio;
    float bes_boost_as_cpm_ratio;
    float ad_cpm_top_thr_ratio;             // 突破top1报价系数限定
    uint64_t bes_boost_cpm_delta_vector[BES_BOOST_TYPE_MAX+1];
    float bes_boost_cpm_ratio_vector[BES_BOOST_TYPE_MAX+1];

    // 溢价扶持
    uint32_t bes_boost_bid_delta;           // boost_id 当前pv扶持的bid扶持
    uint32_t bes_boost_fillback_bid_delta;  // boost_id 补余流量的bid扶持(只有补余流量才叠加)
    uint32_t bes_boost_fillback_bid_delta_ocpm; // 补余流量的bid扶持(从bes_boost_fillback_bid_delta转化到cpm的单位)
    float bes_boost_bid_ratio;          // bid溢价系数
    uint32_t bes_boost_before_bid;
    uint32_t bes_boost_after_bid;
    uint32_t bes_boost_bid_delta_vector[BES_BOOST_TYPE_MAX+1];
    float bes_boost_bid_ratio_vector[BES_BOOST_TYPE_MAX+1];

    uint32_t bes_boost_trade_mode; // 行业扶持方式
    uint64_t bes_boost_trade_target_cpm; // 行业扶持目标cpm

    // 计费修正
    float bes_boost_price_ratio;
    uint32_t bes_boost_price_fixed;
    uint32_t bes_boost_before_price;
    uint32_t bes_boost_after_price;
    float bes_boost_price_ratio_vector[BES_BOOST_TYPE_MAX+1];
    
    // 报价修正
    float bes_boost_adcpm_ratio;
    double bes_boost_under_cpm_thr;     // 流量底价门槛
    float bes_boost_adcpm_ratio_vector[BES_BOOST_TYPE_MAX+1];
    
    // 退场状态
    uint32_t bes_boost_exit_status; 

    void clear() {
        bes_boost_id = 0;
        bes_boost_type = 0;
        bes_boost_sort_target = 0;
        is_bes_boost_adv = false;
        
        // 预算
        bes_boost_need_cc = false;
        bes_boost_target_budget = 0;
        bes_boost_spend_budget = 0;
        bes_boost_cpm_spend = 0;

        // boost积累数据
        bes_boost_eshow = 0;
        bes_boost_click = 0;

        // 筛选q类型标记
        bes_boost_select_qvalue = 0;
        bes_boost_select_qtype = 0;

        mvp_backfill_select_qvalue = 0;
        mvp_backfill_select_qtype = 0;
        
        mvp_filled_select_qvalue = 0;
        mvp_filled_select_qtype = 0;

        // deeproiq筛选
        deeproiq_thr = 0;
        deeproiq_bucket_bid.clear();
        deeproiq_bucket_cpm.clear();

        // assistq筛选
        assistq = 0;
        assistq_thr = 0;
        assistq_bucket_bid.clear();
        assistq_bucket_cpm.clear();

        // roiq筛选
        roiq_thr = 0;
        roiq_bucket_bid.clear();
        roiq_bucket_cpm.clear();

        // ctrq筛选
        ctrq_thr = 0;
        ctrq_bucket_bid.clear();
        ctrq_bucket_cpm.clear();

        // 排序扶持
        bes_boost_cpm_delta = 0;
        bes_boost_fillback_cpm_delta = 0;
        bes_boost_extra_cpm_delta = 0;
        bes_boost_extra_cpm_ratio = 1.0;
        bes_boost_cpm_ratio = 1.0;
        bes_boost_bs_cpm_ratio = 1.0;
        bes_boost_as_cpm_ratio = 1.0;

        // 溢价扶持
        bes_boost_bid_delta = 0;
        bes_boost_fillback_bid_delta = 0;
        bes_boost_fillback_bid_delta_ocpm = 0;
        bes_boost_bid_ratio = 1.0;
        bes_boost_before_bid = 0;
        bes_boost_after_bid = 0;
        bes_boost_trade_mode = 0;
        bes_boost_trade_target_cpm = 0;

        // 计费修正
        bes_boost_price_ratio = 1.0;
        bes_boost_price_fixed = 0;
        bes_boost_before_price = 0;
        bes_boost_after_price = 0;
        
        // 报价修正
        bes_boost_adcpm_ratio = 1.0;
        bes_boost_under_cpm_thr = 0.0;
        ad_cpm_top_thr_ratio = 1.0;

        // 退场状态
        bes_boost_exit_status = 0;

        // vector初始化
        for (int i = 0; i < (BES_BOOST_TYPE_MAX+1); ++i) {

            bes_boost_cpm_delta_vector[i] = 0;
            bes_boost_cpm_ratio_vector[i] = 1.0;

            bes_boost_bid_delta_vector[i] = 0;
            bes_boost_bid_ratio_vector[i] = 1.0;

            bes_boost_price_ratio_vector[i] = 1.0;
            bes_boost_adcpm_ratio_vector[i] = 1.0;
        }
    }
};

struct live_room_t {
    uint64_t live_room_id;
    std::string live_room_id_replace; 
    uint64_t live_room_anchor_id;
    uint64_t live_room_start_time;
    std::string live_room_title;
    uint64_t live_room_watch_num;
    uint64_t live_room_living_time;
    uint64_t live_room_max_watch_num;
    uint64_t live_room_cmt_num;
    uint64_t live_room_like_num;
    uint64_t live_room_tbean_num;
    uint64_t live_room_order_num;
    uint64_t live_room_pay_num;
    uint64_t live_room_order_gmv;
    uint64_t live_room_pay_gmv;
    uint64_t live_room_share_num;
    uint64_t live_room_collect_num;
    uint64_t live_room_show;
    uint64_t live_room_click;
    uint64_t live_status;
    LiveRoom room_pb;
    uint32_t pass_field_check;

    std::string encode_str;
    void clear() {
        live_room_id = 0;
        live_room_id_replace = ""; 
        live_room_anchor_id = 0;
        live_room_start_time = 0;
        live_room_title = "";
        live_room_watch_num = 0;
        live_room_living_time = 0;
        live_room_max_watch_num = 0;
        live_room_cmt_num = 0;
        live_room_like_num = 0;
        live_room_tbean_num = 0;
        live_room_order_num = 0;
        live_room_pay_num = 0;
        live_room_order_gmv = 0;
        live_room_pay_gmv = 0;
        live_room_share_num = 0;
        live_room_collect_num = 0;
        live_room_show = 0;
        live_room_click = 0;
        live_status = 0;
        encode_str = "";
        PROTOBUF_CLEAR(LiveRoom, room_pb);
        pass_field_check = 0;
    }
};

// 计费串包装相关
// 目标场景：自定义计费串的各域值，包装处理后透传到需要重新计费包装拓扑模块
// 当前场景: 针对主计费串和物料计费串的i域，使用FeedCacheInfo经AFD透传NAR模块重新计费及包装
struct rcv_pass_through_t {
    rcv_fc_url_v6_i_t rcv_url_i_v6;
    rcv_pass_through_t() {
        clear();
    }
 
    void clear() {
        memset((void*)&rcv_url_i_v6, 0, sizeof(rcv_fc_url_v6_i_t));
    }
 
    void copy_from_rcv_obj(rcv_fc_url_v6_i_t& from_obj) {
        // INFO: 当前结构体不包含指针，可以直接拷贝
        // WARNING: 当结构体包含指针时，请升级处理指针
        rcv_url_i_v6 = from_obj;
    }
 
    int copy_assign_to_rcv_pb(feed::tiptop::RcvInfo* to_ptr) const {
        if (to_ptr == nullptr) {
            return -1;
        }
 
        to_ptr->set_i_accessid(rcv_url_i_v6.accessid);
        to_ptr->set_i_version(rcv_url_i_v6.version);
        to_ptr->set_i_check_sum(rcv_url_i_v6.check_sum);
        to_ptr->set_i_dtime(rcv_url_i_v6.dtime);
        to_ptr->set_i_winfoid(rcv_url_i_v6.winfoid);
        to_ptr->set_i_descid(rcv_url_i_v6.descid);
        to_ptr->set_i_unitid(rcv_url_i_v6.unitid);
        to_ptr->set_i_price(rcv_url_i_v6.price);
        to_ptr->set_i_bid(rcv_url_i_v6.bid);
        to_ptr->set_i_rank(rcv_url_i_v6.rank);
        to_ptr->set_i_userid(rcv_url_i_v6.userid);
        to_ptr->set_i_wordid(rcv_url_i_v6.wordid);
        to_ptr->set_i_planid(rcv_url_i_v6.planid);
        to_ptr->set_i_cmatch(rcv_url_i_v6.cmatch);
        to_ptr->set_i_wmatch(rcv_url_i_v6.wmatch);
        to_ptr->set_i_dipaddr(rcv_url_i_v6.dipaddr);
        to_ptr->set_i_drate(rcv_url_i_v6.drate);
        to_ptr->set_i_svalue_s1(rcv_url_i_v6.svalue.s1);
        to_ptr->set_i_svalue_s2(rcv_url_i_v6.svalue.s2);
        for(const u_int32& mac_id : rcv_url_i_v6.mac.mac) {
            to_ptr->add_i_mac_values(mac_id);
        }
        to_ptr->set_i_mac_key(rcv_url_i_v6.mac.key);
        to_ptr->set_i_charge_appid(rcv_url_i_v6.charge_appid);
        for(const u_int32& ip : rcv_url_i_v6.dispip6) {
            to_ptr->add_i_dispip6(ip);
        }
        for(const u_int32& buf : rcv_url_i_v6.buffer) {
            to_ptr->add_i_buffer(buf);
        }
 
        return 0;
    }

    bsl::string debug_string() {
        bsl::string debug_string;
        debug_string.appendf("[v=%u][a=%u][cs=%u][dt=%u][wi=%lu][di=%lu][ui=%lu][p=%u][b=%u][r=%u][usi=%u]"
        "[wdi=%lu][pi=%lu][cm=%u][wm=%u][d=%u][dr=%u][s=%u,%u][m=%u][ca=%u]",
        rcv_url_i_v6.version,
        rcv_url_i_v6.accessid,
        rcv_url_i_v6.check_sum,
        rcv_url_i_v6.dtime,
        rcv_url_i_v6.winfoid,
        rcv_url_i_v6.descid,
        rcv_url_i_v6.unitid,
        rcv_url_i_v6.price,
        rcv_url_i_v6.bid,
        rcv_url_i_v6.rank,
        rcv_url_i_v6.userid,
        rcv_url_i_v6.wordid,
        rcv_url_i_v6.planid,
        rcv_url_i_v6.cmatch,
        rcv_url_i_v6.wmatch,
        rcv_url_i_v6.dipaddr,
        rcv_url_i_v6.drate,
        rcv_url_i_v6.svalue.s1,
        rcv_url_i_v6.svalue.s2,
        rcv_url_i_v6.mac.key,
        rcv_url_i_v6.charge_appid);

        return debug_string;    
    }
};

struct adv_dca_info_t {

    uint32_t schemaid;
    uint64_t product_id;
    uint64_t userid;
    uint64_t catalogid;
    uint32_t price;
    uint32_t ori_price;
    uint32_t discount;
    std::string dca_name;
    std::string dca_brand;
    std::string bizcategory;
    std::string sellername;
    std::string actor;
    std::string director;
    std::string tags;
    std::string category;
    std::string subcategory;
    std::string thirdcategory; 

    adv_dca_info_t () {
        clear();
    }

    void clear() {
        schemaid = 0;
        product_id = 0;
        userid = 0;
        catalogid = 0;
        price = 0;
        ori_price = 0;
        discount = 0;
        dca_name.clear();
        dca_brand.clear();
        bizcategory.clear();
        sellername.clear();
        actor.clear();
        director.clear();
        tags.clear();
        category.clear();
        subcategory.clear();
        thirdcategory.clear();
        dca_name = "-";
        dca_brand = "-";
        bizcategory = "-";
        sellername = "-";
        actor = "-";
        director = "-";
        tags = "-";
        category = "-";
        subcategory = "-";
        thirdcategory = "-";
    }

};

struct sdpa_union_feature_info_t {
    std::string product_name;
    std::string product_category;
    std::string product_orig_tags;
    std::string product_content_tags;
    std::string product_seller_tags;
    std::string product_price_hot_tags;

    sdpa_union_feature_info_t () {
        clear();
    }

    void clear() {
        product_name = "-";
        product_category = "-";
        product_orig_tags = "-";
        product_content_tags = "-";
        product_seller_tags = "-";
        product_price_hot_tags = "-";
    }
};

struct advt_data_t {

public:
// =========广告结构数据成员定义区域=========

// =========广告结构数据成员以及结构体内子成员禁止使用指针=========
// =========广告结构数据成员以及结构体内子成员禁止使用指针=========
// =========广告结构数据成员以及结构体内子成员禁止使用指针=========

// =========能放到各自module中的，请勿定义于此============

    uint64_t product_id;

// =来自bs的字段=
    uint32_t user_id;
    uint64_t plan_id;
    uint64_t unit_id;
    uint64_t winfo_id;
    uint64_t word_id;
    uint64_t idea_id;
    uint64_t com_idea_id;
    uint64_t compose_id;
    uint64_t title_element_id;
    uint64_t media_element_id;
    uint64_t interest_id;
    uint32_t source;
    uint32_t bs_weight;
    uint64_t fourth_class_interest_id;
    bid_t bid;
    float float_bid; // float类型的bid
    uint32_t proq_ori_bid;  //原始bid
    uint32_t next_bid;
    uint32_t next_qleft;
    uint64_t next_pricesort_score;
    uint32_t orig_ctrq;
    uint32_t proq_ori_ctrq;  //原始ctrq，存储第一次请求asq获取的q值
    uint32_t ctrq;
    feed::predictor::api::UserEmbeddingData asq_dnn_layer_data;
    uint32_t ctrq_flt;
    uint32_t orig_eq; //  监控使用
    uint32_t orig_asq; // 用来存储feedasq的原始原始返回,配置中的默认值包含在内,单独用来noah监控使用,策略&模型相关操作请使用ctrq的值
    uint32_t orig_clkq;
    uint32_t clkq;
    uint32_t dislikeq;
    double dislikeq_based_ctr_thr;
    uint32_t actionq;
    double actionq_based_mincpm;
    uint32_t positionq; // 广告展现位置预估q
    uint32_t is_white_ad_floor4;
    uint64_t bjh_id; // 百家号id
    uint64_t project_id;
    double apk_size;
    std::string jimuyu_url;
    uint32_t article_id;
    
    uint32_t bes_mt_comp_retreat_roiq_thr;
    uint32_t bes_mt_comp_retreat_deepq_thr;
    
    uint64_t on_store_tag;
    
    uint32_t imageq;
    uint32_t imageq_after_calib;
    uint32_t imageq_quality;
    uint32_t title_elementq_ctr;
    uint32_t title_elementq_cvr;
    uint32_t title_elementq_mergeq;
    bool skip_title_elementq_filter;
    bool is_elastic_sla_ad;
    bool is_elastic_nosla_ad;
    uint32_t pic_elementq_ctr;
    uint32_t pic_elementq_cvr;
    uint32_t pic_elementq_mergeq;
    bool skip_pic_elementq_filter;
    uint32_t is_authentic_q;
    uint32_t bsq_value;
    uint32_t predict_q_value;
    uint32_t trade1;
    uint32_t trade2;
    uint32_t trade1_meg;
    uint32_t trade2_meg;
    std::string trade1_meg_name;
    uint32_t unit_total_shows;
    uint32_t unit_total_clicks;
    uint32_t unit_total_convs;
    uint32_t unit_day_shows;
    uint32_t unit_day_clicks;
    uint32_t unit_day_convs;
    uint64_t unit_cold_boot_cpm_decay;
    uint64_t unit_day_cold_boot_cpm_decay;
    uint32_t ocpc_feedback_type; //ocpc反馈系数类型, ocpm adv reused 
    float customer_center_reach_adjust_coe; //客户中心计算的反馈系数
    float ori_reach_adjust_coe;
    float ori_deep_adv_reach_adjust_coe;
    float customer_center_cpa;
    float customer_center_ocpc_bid_avg;
    uint32_t customer_center_convert_num;
    uint32_t meg_trade1;
    uint32_t meg_trade2;
    std::string trade2_name;
    uint32_t trade3[MAX_TRADE3_NUM];
    uint32_t cyc_time[WEEK_DAY_NUM]; /*一周的分时投放信息*/
    uint32_t cyc_today ; /*当天的投放时段 msj */
    DeliveryStatus delivery_status;
    bool hit_const_speed_exp_plan;
    bool slowed_in_first_n_minutes;
    uint32_t product_type;
    AdFlag ad_flag;
    uint32_t match_type;
    uint32_t word_type;
    std::string word;
    int charge_method_tag;
    int32_t word_branch;
    uint32_t intent_intension;
    std::string videoid_from_bs; // 来自bs透传的videoid
    std::string videourl_from_bs; // 来自bs透传的videourl
    std::string ori_videoid_from_bs; // 后续 videoid_from_bs 可能会被修改，拷贝一下原始数据
    bool if_auto_play; // auto play for eplayq
    uint32_t duration_from_bs; // 来自bs透传的video_duration
    uint32_t matchtype_priority;
    uint32_t ad_lib_src; /*广告库来源*/
    bool is_reward_video_mingtou; /*是否激励视频明投*/
    uint32_t cache_adv_type;/*ad 级别 cache 类型*/
    bool is_bes_cold_boot;
    bool is_bes_cpmdelta_support_rank_first;
    std::vector<uint32_t> mining_type_trigger_list;

    // qcache and predictor diff: cache-q - predictor-q, include roiq, deeproiq, ctrq, eplayq
    bsl::string cache_predictor_qdiff;
    
    //cache_aware
    float cache_aware_weight_sum_pair;
    std::vector<uint64_t> fea_sign_list_pair;

    // comp_level_aware
    std::vector<uint64_t> fea_sign_list_pair_new;
    std::map<std::string, float> ctrq_cal_comp_level_weight_map;
    std::vector<float> comp_level_weight_sum_pair_vec;

    uint32_t bes_app_install; //app安装状态
    float bes_app_install_bid_ratio; //安装状态调价系数
    float rta_bid_ratio; //rta直接出价调价系数
    float bes_rta_adjust_ratio;  //rta分桶调价系数
    bool is_need_rta_adjust; //是否需要调整系数

    bool is_low_bid_bsroiq_replace_asroiq;
    uint32_t bes_low_roiq_bid;
    uint32_t bes_low_bid_threshold;
    uint32_t bes_low_bid_upper_bound;
    double bes_low_bid_ratio;

    /****** bes 计费字段 ******/
    uint32_t ocpm_mincpm;

    /****** bes mvp相关字段 ******/
    // 花钱逻辑: 扶持上抬
    uint64_t bes_near_under_cpm;    // 广告扶持的报价上界(boost扶持底价后续也切到该字段)
    bool bes_mvp_cost_flag;         // mvp花钱标记(后续替代is_bes_mvp)
    double bes_mvp_bid_delta_limit_ratio; // mvp溢价扶持(暗投), 撬动比的限制bid_delta = min(bid_delta, price * ratio)
    uint32_t bes_mvp_bid_delta_limit; // mvp溢价扶持(暗投), 针对非补余流量，根据撬动比计算得到bid_delta的上限
    uint32_t bes_mvp_fillback_bid_delta_limit; // mvp溢价扶持(暗投), 针对补余流量，根据撬动比计算得到bid_delta的上限

    // 存钱逻辑: 报价下压
    uint64_t bes_near_push_cpm;    // 广告下压的报价下界
    bool bes_mvp_save_flag;         // mvp存钱标记
    double bes_mvp_save_ratio1;      // 依赖于流量的报价下界, 计算得到的mvp可下压的最大幅度
    double bes_mvp_save_ratio2;      // 依赖于词表的读取，表示词表下压的幅度
    double bes_mvp_save_ratio;      // mvp最终下压的幅度, bes_mvp_save_ratio = max(bes_mvp_save_ratio1, bes_mvp_save_ratio2)
    double bes_mvp_price_ratio;     // 根据save_ratio, 拆分得到的计费下压幅度, 可以存储到客户维度的bank
    int32_t user_bank;              // 客户维度的bank存储值
    double bes_mvp_tu_ratio;        // 根据save_ratio, 拆分得到的报价下压幅度, 可以存储到媒体维度的bank
    int64_t tu_bank;                // 媒体维度的bank存储值

    // 后续废弃字段
    bool is_bes_mvp;  // bes mvp(花钱标记, 后续被bes_mvp_cost_flag替代)
    uint64_t bes_mvp_budget; // bes mvp budget, mvp的预算，后续预算离线控制分析
    uint32_t bes_mvp_price; // bes mvp used price，mvp已花费，后续预算离线控制分析
    double bes_mvp_under_ratio;     // mvp可下压的最大幅度(依赖于流量的底价), 被bes_mvp_save_ratio1替换
    double bes_mvp_push_ratio;      // mvp词表下压的幅度(依赖于后验统计)，被bes_mvp_save_ratio2替换

    /****** 综合排序相关字段 ******/
    bes_unify_rank_t bes_unify_rank;
    uint32_t recallq;

    /****** bes 扶持相关字段 ******/
    // bes boost扶持通道
    bes_boost_info_t bes_boost_info;
    uint32_t bs_assistq_qvalue;
    uint32_t bs_assistq_model_id;
    bool bs_assistq_valid;
    

    // 拆分扶持通道的标记
    bool is_need_strong_support; // bes强扶持标记
    bool is_need_cpm_support; // bes cpm弱扶持
    uint32_t bes_support_type; // bes扶持通道(枚举)
    uint32_t bes_support_type_new; // bes扶持通道(按位枚举)

    // 强扶持/弱扶持标记字段
    bool is_bes_rank_first; // bes第一位广告
    bool is_bes_support_select; // bes扶持广告的选择
    bool is_bes_support_rank_first; // bes扶持广告扶持成功
    uint32_t bes_support_fillback_rank; // bes补余扶持rank(默认0, 如有效则大于0)

    // 扶持后用于排查得到字段(不限于冷启动扶持)
    uint32_t coldboot_ori_bid; //扶持前原始bid
    uint32_t coldboot_ori_price; //扶持前原始price
    uint32_t coldboot_ori_ctrq;  //扶持前原始ctrq
    double coldboot_ori_multarget_pricesort_score; //扶持前原始multarget_pricesort_score
    uint64_t coldboot_ori_pricesort_q; //扶持前原始pricesort_q
    double coldboot_ori_gsp_score; //扶持前原始gsp_score
    uint64_t coldboot_ori_ad_cpm;  //扶持前原始ad_cpm
    float coldboot_ori_adcpm_ratio; // 扶持前原始报价系数
    float coldboot_ori_price_ratio; // 扶持前原始计费打折系数

    // 直播扶持系数
    float live_ads_cpm_thr_ratio;
    float live_ads_minbid_ratio;
    float live_ads_ctr_thr_ratio;
    bool hit_liveads_support_dict;
    // 平台电商扶持系数
    float ecom_cpc_cpm_thr_ratio;
    float ecom_cpc_minbid_ratio;
    float ecom_cpc_ctr_thr_ratio;
    bool hit_ecom_cpc_support_dict;

    // 竞败扶持相关
    uint32_t compet_effect; // 竞败扶持是否生效
    
    // 排序相关
    float bes_support_cpm_a; // bes扶持机制-排序扶持-a系数
    uint64_t bes_support_cpm_b; // bes扶持机制-排序扶持-b系数
    uint64_t bes_cpm_delta; // 老逻辑-bes cpm弱扶持的delta_cpm; 新逻辑-bes_cpm_delta = (a-1) * 排序cpm + b;
    double bes_support_sort_cpm; // sort_cpm = 排序cpm + bes_cpm_delta
    double bes_support_under_cpm; // 流量底价
    bool is_bes_under_cpm_adv; // 是否为流量底价广告

    bool is_cache_take_onlineq;
    bsl::string cache_trunc_info_str;

    uint32_t mt_comp_level;     // 端智能,机制优选字段
    float mt_comp_ad_cpm_ratio;    // 端智能，报价扶持字段
    float mt_comp_price_ratio;     // 端智能，计费扶持字段
    float explore_ratio;           // 统一分配框架上探系数
    uint32_t persuit_comp_level;   // 端智能,追投字段
    uint32_t mt_comp_level_tmp;    // 端智能, 追投临时字段
    uint32_t mt_comp_orig_ctrq;    // 端智能原始ctrq,退场trace字段
    uint32_t mt_comp_exit_status;   // 端智能退场标记

    uint32_t is_eshow_freq_control;    // 曝光频控字段
    uint32_t bid_trace;                // bid追踪字段
    bool is_bid_traced;                // bid是否记录
    float ad_cpm_ratio_trace;          // ad_cpm_ratio追踪字段
    bool is_ad_cpm_ratio_traced;       // ad_cpm_ratio是否记录
    uint64_t ad_cpm_virtual;           //smart_bid虚拟adcpm


    uint32_t roiq_bucket;     // tu/appsid维度下userid/unitid映射的不同roiq分桶值
    uint32_t trigger_level;
    uint32_t compet_level;
    float max_compet_ratio;

    uint32_t bes_effective_interaction;     // BES有效归因上报字段
    uint32_t bes_effective_interaction_time;
    bool enable_effective_interaction_ctrq;
    bool enable_effective_interaction_mock_cvrq;
    std::string effective_interaction_time_series;
    int32_t bes_effective_q_tag;
    bool allow_shows_interaction;
    std::string effective_clk_defence_time;
    uint32_t effective_clk_defence_type;

    // bidding专项扶持
    uint32_t ee_fc_label;       // 探量标识
    float ee_ratio;             // 分成后高报ratio
    float ori_fc_ratio;         // 原分成系数
    float ee_fc_ratio;          // 扶持后分成系数
    uint64_t ori_ee_fc_adcpm;    // 原分成后报价
    uint64_t ee_fc_adcpm;       // 扶持分成后报价
    float ctr_ee_ratio;         // ctr分桶ee_ratio
    uint64_t target_ecpm;       // 锚定ecpm
    float ee_fc_ratio_min;      // ee_fc_ratio最小值
    bool hit_raise_maxbid_flag; // 是否被词表命中，提升bid上截断

    fc_ee_label_t fc_ee_labels[FC_EE_LABEL_CNT];  // 不同策略对应的ee_ratio配置
    
    uint32_t accelerate_type;

    // 计费相关
    float bes_support_price_ratio; // 扶持计费打折系数

    // 报价策略系数
    float bes_adx_strategy_ratio; 
    double bes_adx_target_ratio;
    bsl::string adx_adcpm_info;  // adx分桶报价信息
    std::vector<adx_adcpm_bucket_info_t> adx_adcpm_bucket_list;
    bsl::string adcpm_divid_info;
    bsl::string adcpm_vivo_info; // vivo竞败回传信息

    // 计费串生成相关
    std::map<bsl::string, rcv_pass_through_t> rcv_name_to_pass_through; // <计费串名称，自定义透传域字段>

    // 报价相关
    float bes_support_top1_ratio1; // 报价修正系数1-修正底价与原top1的gap
    float bes_support_top1_ratio2; // 报价修正系数2-修正计费打折的gap
    float bes_support_top1_ratio3; 
    float bes_support_adcpm_ratio; // 报价修正系数3-额外补充的报价系数

    // 扶持损失
    uint64_t bes_coldboot_id; //联盟冷启动广告id
    uint64_t bes_cold_boot_cpm_decay; // cpm扶持损失(仅包含冷启动广告)
    uint64_t bes_support_cpm_decay; // cpm扶持损失(全部扶持广告)
    /****** bes 扶持相关字段 ******/

    bsl::string compet_info_simu; // bes 竞败数据扶持生效信息
    bool is_cache_rank_first;  // bes cache原始广告队列第一位广告
    bool is_cache_select_first; // bes cache多样性随机筛选的第一位广告

    bool is_profit_rank_first;  // profit promotion原始广告队列第一位广告
    bool is_profit_select_first; // profit promotion广告队列第二位广告满足条件替换第一位广告

    uint32_t bes_match_scene_before_bid;     // 流量匹配预算计算前bid
    float bes_match_scene_bid_ratio;         // 流量匹配预算打折系数

    uint64_t atp_id;
    std::string ad_candidate_info; // topk候选广告信息

    std::string crowd_package_ids_return; // 策略使用的人群包id列表

    uint32_t showq;
    bool is_selected_by_showq;
    uint32_t mtq_eplay_value;
    uint32_t mtq_eshow_value;
    

    uint32_t basic_bid; // 广告的基础bid, 分版位后，不同版位出价不同
    uint64_t kw_pid; // kaiwu省份信息
    uint64_t kw_cid; // kaiwu城市信息
    std::string tb_category; // 贴吧目录
    std::string media_name;
    uint32_t media_category;
    uint32_t multarget_sort_loc;

    char target_url[MAX_ADV_URL_LEN];
    uint64_t target_url_sign;
    uint64_t ori_target_url_sign;
    uint32_t adv_quality_level;
    char show_url[MAX_ADV_URL_LEN];
    std::string ori_title;
    std::string title;
    std::string aigc_title;
    std::string aigc_prod_title;
    std::string desc1;
    std::string desc2;
    std::string fdmc_id;
    std::string bsmc_id;
    uint64_t fdmc_id_sign;
    std::string feedback_url;
    // 荣耀兼容华为oaid
    std::string feedback_url_hw;
    bool is_hit_huawei_oaid_whitelist;
    std::string app_category;
    std::vector<float> asq_embedding_list;
    bool is_bdvid_replaced;
    bool is_target_url_has_bdvid;
    bool is_json_invalid; //json物料是否非法，如图片
    
    std::vector<rank_pos_q_value_t> posq_struct_list;
    std::vector<rank_pos_q_value_t> posq_ue_struct_list;
    std::vector<rank_pos_q_value_t> posq_eshow_struct_list;
    uint32_t examq_cur_rank;

    uint64_t dedup_ignore_level;

    uint64_t replaced_media_id;
    bool check_media_id; 

    chargelog_field_t chargelog;
    int ad_type;
    uint32_t bmm_type;
    std::string videoid;
    std::string eshop_type;
    uint32_t etrade;
    uint64_t passid;
    uint64_t app_req_type;
    std::string app_req_key;
    std::string pa_ori_idea_title;
    uint64_t title_sign;
    uint64_t brand_sign;
    uint64_t video_sign;
    uint64_t ori_title_sign;

    std::string plan_name;
    std::string unit_name;

    std::string product_outerid;

    bool is_rta; //是否是来自rta的广告
    uint32_t rta_status;
    std::string rta_interact_info;
    float rta_bid_rise;
    uint32_t rta_bid_type;
    uint64_t rta_custom_exp_id;
    uint32_t ori_ocpc_bid;
    uint32_t rta_origin_bid; //保存RTA直接出价溢价修改前下游返回的客户出价
    bool rta_convs_control; 
    uint64_t rta_cache_qid;

    bool is_bes_tag_target_ad;
    uint32_t rta_user_score; //rta质量分
    uint32_t rta_expid; // RTA实验id

    float ecom_ads_price_bid_ratio;
    // 个数位1:标志在bs超投控制范围内, 0标志不在
    uint32_t state_type;

    uint32_t is_deeplink;
    uint32_t only_deeplink;
    std::vector<comp_info_t> comp_info; //创意绑定的组件信息
    const feed::feedas::new_dict::z::WechatFieldAppend::V* wechat_field_append_ptr; // 微信字段补余
    const feed::feedas::new_dict::z::WinLossBoost::V* win_loss_boost_ptr; // 竞败扶持
    const feed::feedas::new_dict::z::BesMvpTadcpm::V* bes_mvp_tadcpm_ptr; // tadcpm
    
    std::string package_name_for_iqiyi;

    uint64_t media_package_tag;
    uint32_t media_package_tag_version;
    uint64_t entity_id_new;
    std::string doc_id;

    char mt_json[MAX_ADV_JSON_LEN];
    char mt_newstyle[MAX_ADV_JSON_LEN];
    char mt_reserved[MAX_ADV_JSON_LEN];
    
    intent_package_info_t intent_package_info;
    intent_package_info_t intent_keywords_info;
    intent_package_info_t pa_intent_keywords_info;
    intent_info_t intent_info;

    // 人群再营销
    bool is_remarket_adv;
    uint32_t bes_remarket_adv;

    bool is_cache; //广告是否是cache的广告
    bool is_rta_use_cache; //rta广告是否使用缓存数据
    bool is_bes_cold_boot_rank_first; //bes冷启动第一位广告
    bool is_bes_cpmdelta_support;  //bes cpmdelta扶持广告
    bool is_bes_strong_support; 
    bool is_bes_weak_support;   //弱扶持标记
    float cur_conv_ratio; //当前转化数ratio
    float bes_cpmdelta_support_ratio; //cpmdelta扶持ratio
    bool is_author_ad_integrate_ads;

    bool is_selected_feedback_unit;

    uint64_t bes_coldboot_tag;
    uint32_t bes_orig_ctrq; 
    bool is_bes_request_feeddnnbesq_succ; //bes asq 请求是否成功
    bool is_request_feedbesroihq_coldboost_succ;
    bool is_cold_boost_hit;
    uint32_t feedbesroihq_coldboost;
    uint32_t feedbesroihq_orig;
    bool is_bes_cache_adv;
    // adv refresh_cpm_decay_factor
    double refresh_cpm_decay_factor;

    // 闪投商品信息
    // 商品组
    uint64_t product_set_id;
    // 商品列表
    std::vector<uint64_t> product_list;
    // 闪投往asp落日志的字段
    uint32_t pa_bid_word_type;
    uint32_t pa_extend_word_type;
    uint32_t pa_adv_trigger_type;
    std::vector<uint32_t> pa_product_trigger_type_list;
    uint32_t app_filter_method;
    uint64_t app_tag;
    uint64_t app_timestamp;
    uint32_t pa_replace_picture_num;
    bool is_water_mark;
    bool is_floating_layer;
    uint64_t pa_mt_id;
    uint64_t pa_unit_info;
    double pa_lat;
    double pa_lng;
    uint64_t huitu_id;
    std::vector<uint64_t> pa_pdsq_list;
    uint32_t mprogid;
    // 闪投是否自提图标记
    uint32_t all_img_ziti;

    // boost扶持框架相关字段
    boost_info_t boost_info;
    feed::BoostInfo boost_info_bundle;
    uint64_t boost_ctcvr_thr;
    double boost_cpm_delta;
    double boost_cpm_delta_start;
    uint32_t boost_spend_budget;
    int new_boost_spend_budget;
    bool is_boost;
    double boost_cpm_base;
    double boost_obid_delta;
    uint32_t add_delta_cpm_adv;
        
    double boost_cpm_for_sort;
    uint32_t replace_old_adv;
    uint32_t can_replace_old;
    uint64_t old_idea_id;
    uint32_t is_boost_successed;

    uint32_t boost_exit_status;
    int64_t boost_target_effect;

    // 闪投/门店/原生架构融合新增字段
    std::vector<uint64_t> store_list;
    std::vector<uint64_t> store_page_list;

    bool is_pa_refactor;
    bool is_store_refactor;
    bool is_valid_pastore;
    // 闪投/门店的内部过滤原因
    uint32_t filter_reason;
    std::string filter_message;
    feed::TriggerChannel trigger_channel;
    bool is_feedas_ocpc;
    bool is_conf_ocpc;
    uint32_t native_trans_from;
    feed::PricingModel pricing_model;
    pa_idea_info_t pa_idea_info;
    pa_bs_info_t pa_bs_info;
    store_idea_info_t store_idea_info;

    bool pa_is_from_adv;

    // 闪投, 程序化创意, pabs/pacombs 向 feedas 传递的信息, 商品/自提标记, 商品程序化元素信息等
    //std::vector<feed::PaProgramMeta> pa_program_meta_list;
    pa_program_meta_t pa_program_meta;

    // 闪投/门店/原生架构融合新增字段结束

    // 平台电商扶持相关字段
    bool ecom_cpc_need_price_adjust;
    float ecom_cpc_price_ratio;
    float ecom_cpc_max_price_bid_ratio; 
    float ecom_cpc_min_price_bid_ratio; 

    // adrest返回新样式
    std::vector<adrest_newstyle_info_t> adrest_newstyle_list;
    bool is_parallel_charge;
    uint32_t life_stage;
    uint32_t anti_reason_bid;
    uint32_t anti_virtual_bid;
    uint32_t anti_mod_time;
    uint32_t is_force_video;
    uint32_t novel_adv_page_interval;
    uint32_t novel_adv_time_interval;
    uint32_t novel_force_time_interval;
    uint64_t anti_time_delta;
    double anti_coff_a;
    uint32_t advanced_mt_id;
    advanced_style_info advanced_style;

    // === GD 广告信息====
    std::string gd_tpl_id; //GD广告模板
    std::string gd_ext_info; //透传给 als 打点字段
    std::string gd_expend;//透传给 afd 字段
    uint32_t gd_speed; //GD 订单投放速度

    // Newtrade
    std::string newtrade_point;
    std::string newtrade_entity;
    uint32_t newtrade_tag;

    // BuySell
    uint32_t user_tag;
    uint32_t budget_tag;
    uint32_t buy_sell_ori_bid;
    uint32_t buy_sell_ori_adcpm;
    uint32_t buy_sell_bid_delta;
    uint32_t buy_sell_save_price;
    uint64_t buy_sell_adcpm_delta;
    bool bid_flag;
    bool reward_browse_hack_flag; // hack 激励浏览逻辑
    bool recall_for_mincpm; // 标志从thr_filter捞回的广告
    uint32_t install_flag;
    std::string iaa_appsid;

    std::vector<uint32_t> trade_tags; // 客户属性

    // iap
    uint32_t iap_trade; // iap类型
    uint32_t iap_level; // userid分级

    // 跳过媒体包
    uint32_t skip_media_package;

    // 溢价
    float iaa_bid_ratio;
    float iaa_bid_delta; 
    float iap_bid_ratio;

    // antou freq control
    uint32_t antou_freq_value; // redis返回值
    uint32_t antou_freq_thr;
    uint32_t antou_freq_ttl;

    appsid_property _appsid_property;

    // === 天翊(前卡)广告信息 ===
    std::string tianyi_id; //前卡广告id
    uint32_t collaborate_recall_repeat_type;

// ====as计算得到的字段====
    uint32_t ori_richq;
    uint32_t new_richq;
    uint32_t ori_ideaid_richq;
    uint32_t ori_title_richq;
    uint32_t ori_tradeid_richq;
    uint32_t ori_brand_richq;
    uint32_t ori_picsign_richq;
    uint32_t ori_userid_richq;
    uint32_t ori_subject_richq;
    std::vector<double>title_sign_vector;
    std::vector<double>* title_vector;
    std::vector<double>* adv_vector;
    
    int has_smallapp;
    std::string smallapp_key;

    //mmdict
    std::string video_mmdict;
    std::string title_mmdict;

    // video content tag
    std::string mmdict_subid_all;
    std::string format;
    std::string content_type;

    double adv_quality_ue_loss;
    double richq_ue_loss;

    std::string title_quant_cluster_list; //当前广告title ernie量化id list

    std::string title_mmdict_cluster; // 当前广告title产出的mmdict聚类中心
    std::string url_mmdict_cluster; // 当前广告video_url产出的mmdict聚类中心

    uint32_t richq_count;
    uint32_t richq_tail_count;
    uint32_t richq_size;
    uint32_t skip_richq_trade;
    uint32_t adv_index;
    bool is_video;
    uint32_t blacklist_status;
    uint32_t roi_status;
    float bid_ratio;
    float cookie_brand_ctrq_ratio;
    double q_t_value;
    float transfer_ratio;
    uint32_t minbid;
    uint32_t conf_minbid;
    uint32_t url_minbid;
    uint32_t minbid_method;
    uint32_t ori_bid;
    double mincpm;
    double mincpm_thr;
    double ctr_thr;
    bool is_below_ctr_thr;
    uint32_t cvr_thr;
    double cpm_thr;
    uint64_t pricesort_q;
    uint64_t pricesort_score;
    uint64_t nl_sort_score;
    uint64_t proq_ori_pricesort_score;
    bool is_fixed_reshow_bid;
    bool is_ori_price_negative;
    bool need_optimize_deepcvr;
    float opt_deepcvr_coef;
    float optimize_deepcvr_bid_ratio;
    float deepcvr_diff_max;
    float deepcvr_ratio_max;
    float deepcvr_diff_min;
    float deepcvr_ratio_min;
    uint32_t deeproiq_thr;
    bool is_brand_freq_filter;
    bool is_set_deep_bid_weight;
    bool is_swap_deep_feedback;
    bool is_not_true_view_filter; /* 该广告未真实曝光，则需要标记该广告的信息 */
    bool is_release_from_minbid_filter;
    double price_ratio_for_released_adv;
    double multarget_pricesort_score;
    double multarget_weight_score;
    bool is_multarget_weight_score;
    double proq_ori_multarget_pricesort_score;
    double game_support_ori_multarget_pricesort_score;
    double ue_loss;
    double cpm_ue_thresh;
    double wdislikeq; 
    double dislikeq_sort_t;
    double pricesort_dislikeq;
    double wctr;
    double multarget_ctr_ctrq_sort_t;
    double multarget_clkq_ctrq_sort_t;
    double wclkq;
    double clkq_sort_t;
    double pricesort_clkq;
    uint32_t price_before_bank_accont;
    uint32_t price_before_bank_account_for_nar;
    price_t price;
    uint32_t click_price;
    uint32_t bank_account_delta_price;
    uint32_t bank_account_delta_price_for_nar;
    BankAccontPriceAdjustMode price_adjust_mode;
    BankAccontPriceAdjustMode price_adjust_mode_for_nar;
    
    float query_title_sim_price;
    double ctrq_decay_ratio;
    double gsp_score;
    double loss_score;
    ChargeMethodType charge_method;
    int rank;
    int cmatch;
    uint32_t hudong_degrade_mt_id;
    uint32_t advanced_style_degrade_flag;
    uint32_t degraded_image_idx;
    uint32_t mt_id;
    uint32_t position; /*广告的位置信息，主要用于7进5项目，用于标注该广告要展现在第7位还是第5位*/
    uint32_t position_change_reason; /*广告位置变化原因，主要用于7进5项目，用于标注该广告从第7位成功提升到第5位的原因*/
    uint32_t position_step; /*广告位置变化相对值*/
    double position_change_mincpm; /*广告位置变化后的cpm门槛*/
    double advq; /*广告的质量度值*/
    uint32_t image_type; /*mapping adapt_pic, cmatch*/
    float adv_sort_ratio;
    float adv_price_ratio;
    float adv_price_bid_ratio;
    float adv_price_bid_ratio_adjust;
    adcpm_ratio_t ad_cpm_ratio;
    float bes_support_top1_ratio;
    float aid_cpm_w;
    uint32_t hit_aid_trade_adjust;
    bool hit_video_quality_score;
    int32_t video_quality_score;
    float video_quality_score_ratio;
    float video_quality_score_mincpm_deta_w;
    float min_video_quality_score_w;
    uint32_t adcpm_type;
    std::vector<int32_t> idea_gr_position_whitelist;
    uint32_t price_tax_val;
    double price_support_ratio;
    std::set<int> idea_rank_blklist_set;
    uint32_t dynamic_interval_floor; // 719动态退楼字段
    std::string dynamic_stepback_features; // 719动态退楼特征
    bool is_hit_video_coldboot_support;
    float video_coldboot_support_level;
    float video_coldboot_support_ratio;
    uint64_t video_coldboot_ori_pricesort_score;
    double video_coldboot_ori_multarget_pricesort_score;
    uint32_t dynamic_interval_time; // 动态退楼时间间隔
    uint32_t bid_before_trunc; //bid阈值截断前的bid

    // video_target_rcv_url通配符的替换迁移标识字段
    bool is_video_rcv_url_replaced;

    std::string front_general_sign; // 前置通用标识字段（表单前置,下载前置等）
    bool is_form_front_in_adrest; // 命中表单前置实验词表，在adrest中处理

    std::vector<std::string> ad_ovlexp_id_list; // 爱迪生实验分userid/实体精准标识

    float prog_support_ratio;

    // =========广告结构数据成员以及结构体内子成员禁止使用指针=========
    std::string rcv_url;
    std::string k_field;
    std::string cpm_rcv_url;
    std::string cpv_rcv_url;
    int src_id;
    float tag_usersource_cpc_discount_ratio;
    uint32_t tag_usersource_discount_type;
    float cpc_hour_bid_ratio;

    // ocpc
    bool is_ocpc_api_callback;  // ocpc是否走api方式数据回传
    uint32_t trans_form; // 1:api, 2:移动营销页, 默认0
    uint32_t bid_type; // 1:cpc, 2:cpm, 3:ocpc
    uint32_t trans_type; // 1:咨询, 2:电话, 3:表单, 4:激活, 默认0
    int32_t trans_type_tag;
    int32_t level_trans_type_tag;
    int32_t deep_level_trans_type_tag;
    uint32_t ocpc_bid; // ocpc_bid
    uint32_t ocpc_level; // ocpc第几阶段, 非ocpc为0
    uint32_t pay_type; // 业务端下发，区分ocpc和ocpm
    uint32_t bid_source; //计划层级出价标识，1：单元层级出价，2：计划层级出价
    uint32_t attribute_list; // 广告的归因方式，二进制第一位标识点击，第二位标识曝光，第三位标识播放
    uint32_t attribution_eshow_score; // 流量等级, 0: 不建议回传转化，1:正常回传
    uint32_t reshow_ori_bid; //复投广告原始计算bid
    uint64_t ori_pricesort_score; //复投广告原始计算pricesort_score
    
    uint32_t bes_deep_mode;
    float deepq_prem_ratio;
    float remain_prem_ratio;
    bool is_cpc_req_roiq;
    uint32_t cpc_trans_type;
    
    uint32_t bid_before_limit;
    float float_bid_before_limit;

    float obid_ratio;
    uint32_t max_roiq;
    uint32_t max_ctrq;
    uint32_t feedback_agg_tag;
    uint64_t feedback_agg_id;
    uint32_t cost_retreat_tag;
    float cost_retreat_makeup_ratio;
    float reach_adjust_coe;
    uint32_t reach_adjust_coe_tag;
    uint32_t ori_reach_adjust_coe_tag;
    float shallow_reach_adjust_coe;
    double reach_adjust_coe_boost;
    double reach_adjust;
    uint32_t feedback_strategy_tag;
    bool is_feedback_online;
    float price_adjust_coe;
    float ocpm_reach_adjust_coe;
    float ocpm_price_adjust_coe;
    float ocpc_bid_ratio;
    float final_ocpx_bid_ratio;
    bool need_request_preconvq;
    uint32_t preconvq;
    uint32_t preconvq_his;
    uint32_t preconvq_thrd;
    float preconvq_bid_ratio;
    float liveroiq_bid_ratio;
    uint32_t bes_feedpayq_all_avg;
    vector<pair<uint32_t, float>> bes_feedpayq_bucket_vec;
    float bes_feedpayq_k_val;
    uint32_t feedpayq;
    uint32_t feedpayq_his;
    uint32_t feedpayq_bid;
    float feedpayq_bid_ratio;
    uint32_t feedpayq_antou_roi_ratio;
    float feedpayq_roi_bid_weight;
    uint32_t feedpayq_roi_optimize_mingtou_flag;
    uint32_t feedpayq_roi_optimize_antou_flag;
    uint32_t feedpayq_roi_bid_flag;
    uint32_t ltvq;
    uint32_t ltvq_multi_class;
    uint32_t ltvq_multi_class_his;
    uint32_t ltvq_multi_class_flag;
    float ltvq_multi_class_bid_ratio;
    uint32_t ltvq_multi_class_his_reach_adjust;
    float ltvq_multi_class_his_ave_bid_ratio;
    const char* bes_assistq_dedup_subkey;  // bes assistq观星请求去重subkey
    const char* bes_antiq_dedup_subkey;  // bes antiq观星请求去重subkey
    const char* bes_vvq_dedup_subkey;  // bes vvq观星请求去重subkey
    uint32_t bes_assistq;
    uint32_t bes_vvq;  // bes vvq
    uint32_t bes_assistq_all_avg;
    float bes_assistq_bid_ratio;
    float bes_assistq_k_val;
    vector<pair<uint32_t, float>> bes_assistq_bucket_vec;
    uint32_t bes_title_type;
    std::string title2;
    std::string sku_price_list;
    uint32_t feedpayroiq;
    bool feedpayroiq_rewrite_trans_type;
    uint32_t reachq;
    uint32_t bsroiq;
    uint32_t coec_trans_sum;
    uint32_t coec_click_sum;
    uint32_t is_ocpc_cpm_by_bsroiq;
    uint32_t is_ocpc_cpm_by_ctcvrq_value;
    uint32_t gbdt_roiq;
    uint32_t ctcvrq_value;
    float ctcvrq_ocpc_bid_ratio;
    bool is_ctcvrq_for_bid;
    uint32_t bid_ctcvrq;
    uint32_t predict_trans_type; // 预估用的transtype
    std::string pricedist_profile;
    
    adv_dca_info_t dca_info;
    sdpa_union_feature_info_t sdpa_union_info;

    // wx_game_mode
    uint32_t miniprog_game_mode;

    int32_t ori_gbdt_roiq;
    int64_t ori_gbdt_scvrq;
    uint64_t gbdt_scvrq;
    std::map<std::string, float> gbdt_scvrq_fea_value_map;
    uint32_t coec_click;
    uint32_t coec_trans;
    uint32_t ocpc_explore_mode;
    float feedbs_ocpc_bid_ratio;
    uint32_t minobid;
    float ocpc_manual_bidratio;
    float ocpc_level_bid_ratio;
    float bs_ocpc_rf_bid_ratio;
    float bs_ocpc_manual_bid_ratio;
    float bs_ocpc_level_bid_ratio;
    float tag_usersource_ocpc_discount_ratio;
    uint32_t ocpc_common_tag;
    uint32_t ocpc_explore_status;
    std::string ad_user_model_attention;
    std::string static_attention_word;
    uint32_t plan_type;
    uint32_t objective;
    uint32_t risk_control_trade_id;
    uint32_t bes_target_tag;
    uint32_t cold_hot_adv_type;   //标记联盟冷热库信息，1:冷库，2:热库，21:新单元，3:屏蔽
    float cold_hot_adv_sortq;     //标记联盟统一排序倒排广告排序因子
    uint64_t ad_bid_layer;
    uint64_t bid_layer_to_cpm;
    uint32_t cpc_bid;
    uint32_t is_cpc_to_ocpc;
    float ocpc_feedback_price_ratio;
    float ocpx_shallow_bid_truncate_ratio;

    //记录有效播放相关数据
    float eplay_cpm_ratio; // 查表获取的cpm_ratio
    uint32_t eplay_convq;     //预估有效播放到(非点击)转化的转化率
    float eplay_check_time;   //有效播放时长门槛，当达到门槛时记一次有效播放
    uint64_t eplay_pricesort_q;
    uint64_t eplay_pricesort_score;
    bool need_decode_duration;
    uint32_t eplay_bid;       //有效播放cpm按照点击计费
    float max_eplay_duration_threshold;
    float min_eplay_duration_threshold;
    uint64_t eplay_callback_time_interval; //播放归因请求去重时间间隔 
    uint32_t eplay_deep_bid; 
    float eplay_deepq_prem_ratio; // 视频模型深度q溢价
   
    // 记录曝光归因相关数据
    uint64_t eshow_convq;
    uint64_t ori_eshow_convq;
    uint64_t eshow_pricesort_score;
    uint32_t eshow_bid;
    bool is_need_eshow_convq;

    //出价框架字段
    float bid_fram_gap;
    float bid_fram_q_value;
    uint32_t bid_fram_tag;
    bool is_base_bid_fram;
    
    
    // 广告是否是由实时地址触发的广告，1是，0不是
    bool is_realtime_location;

    // 标识竖版视频广告 是否明投了横版场景 1是，0不是
    bool vertical_video_horizon_media_mingshi;

    // 标识是dpa商品库广告，TRUE是，FALSE不是
    bool is_pa_prod_vv2h;

    // 替换封面图类型，如竖版视频竖转方封面替换
    // feedas_thread_data.h: poster_replace_type定义了所有类型
    int poster_replace_type;

    //视频广告扶持系数
    float video_support_coe;

    // bes_winq
    uint32_t winq;
    uint32_t winq_param2;
    uint32_t winq_base;
    bsl::string winq_info;
    bsl::string winq_stra_profit;
    bsl::string coef_winq;
    vector<pair<float, uint32_t>> winq_list;
    uint32_t max_winq;
    uint32_t winq_stra;
    vector<uint32_t> winq_survival_model_res;
    uint64_t left_cpm;
    uint64_t right_cpm;
    uint64_t center_cpm;
    float extra_max_ratio;

    // mock_cvrq
    uint32_t mock_cvrq;
    // mock_time_level
    uint32_t mock_time_level;

    // remarketq
    uint32_t remarketq;

    // ocpc_deep_roiq
    bool is_ocpc_deep;  // 是否走深度转化策略
    bool is_ocpc_deep_mt;
    uint32_t deep_ocpc_status;
    uint32_t ocpc_deep_from;
    uint32_t ocpc_target_deep_cvr;
    uint32_t deeproiq;
    uint32_t remain_deeproiq;
    uint32_t delay_deeproiq;
    uint32_t ori_deeproiq;
    uint32_t logit_delta_deeproiq;
    uint32_t logit_delta_roiq;
    uint32_t bsdeeproiq_value;
    
    uint32_t installed_remark;
    
    // bes antiq strategy
    uint32_t bes_antiq;
    bool get_bes_antiq_strategy_info;
    uint32_t bes_antiq_thr1;
    uint32_t bes_antiq_thr2;
    float bes_antiq_bid_ratio;
    float bes_antiq_slope;
    float bes_antiq_ratio_min;
    float bes_antiq_ratio_max;
    
    // bes vvq strategy
    bool get_bes_vvq_strategy_info;
    uint32_t bes_vvq_thr1;
    uint32_t bes_vvq_thr2;
    float bes_vvq_bid_ratio;
    float bes_vvq_slope1;
    float bes_vvq_slope2;
    float bes_vvq_ratio_min;
    float bes_vvq_ratio_max;
    uint32_t bes_vvq_roiq_thr;
    
    // bes deeproiq strategy
    uint32_t bes_raw_deeproiq;
    uint32_t bes_deeproiq_thr;
    
    uint32_t roi_ratio;
    uint32_t use_roi;
    uint32_t post_sum_pay;
    uint32_t post_trans_num;
    uint32_t roi_ocpc_bid;
    uint32_t bs_dislikeq;
    std::map<std::string, float> gbdt_deeproiq_fea_value_map;
    float ocpc_deep_bid_ratio;
    uint32_t deep_trans_type;
    uint32_t remain_deep_trans_type;
    uint32_t remarket_deep_trans_type;
    uint32_t remain_cpa;
    float remain_bag_weight;
    uint32_t mapped_deep_trans_type;
    uint32_t deep_trade_id;
    uint32_t ocpc_his_deeproiq;
    uint32_t ocpc_his_deep_click;
    uint32_t ocpc_his_deep_trans;
    uint32_t deep_ocpc_bid;
    uint64_t ocpc_trans_id;
    uint32_t is_deep_bid;
    uint32_t loser_bid;
    float ocpc_deep_ad_pk_ratio;
    float ocpc_deep_ad_thr_max;
    float ocpc_deep_ad_thr_min;
    bool ocpc_deep_ad_bid_coef;
    uint32_t shallow_bid;
    uint32_t deep_bid;
    float ocpc_deep_bid_weight;
    float ocpc_deep_cmatch_coef;
    float ocpc_deep_ad_coef;
    float ocpc_deep_ad_coef_pre;
    bool ocpc_deepcoef_pre_get;
    uint32_t is_ocpc_deep_adjust;
    bool need_reshow;
    bool is_reshow_bid_adjust;

    bool is_new_adv;
    bool new_adv_flag;
    int is_valid_minbid_ratio;
    int is_valid_mincpm_ratio;
    int is_valid_minctr_ratio;

    // ocpc+
    bool is_ocpc_plus;
    uint32_t ocpc_plus_strategy_type;
    uint32_t is_ocpc_plus_budget;
    uint32_t match_type_before_ocpc_plus;
    uint32_t trans_id;
    uint32_t ocpc_click_bid;
    bool is_ocpc_cancel_1stage;
    uint32_t ocpc_lab_status;
    float ocpclab_stage_level_bid_ratio;

    int feedroiq_model_gid;
    int feedroiq_model_id;

    // auto_bid
    uint32_t auto_bid_bid_ori;
    uint32_t auto_bid_deep_obid_ori;

    // ocpx
    int ocpx_roiq_model_id;  
  
    // besroideepq
    uint32_t roideepq;

    uint32_t mining_type; // 1: explore, 2: expliot
    uint32_t trigger_signal_mining_type; // xbox理论召回的mining_type
    std::string adv_attention;

    bool is_ori_vcg_price_zero;
    double dynamic_gsp_score;
    double max_cpm_gsp_score;
    double dynamic_loss_score;
    double max_cpm_loss_score;
    double dynamic_ctrq_decay_ratio;
    double max_cpm_ctrq_decay_ratio;

    std::string dynamic_vcg_adv_info;

    uint32_t filter_id;
    bool is_filtered_forward; // 已经在前置被过滤了，但由于asn扩充，过滤后置
    bool enable_asn_expand; // 是否开启asn扩充
    /*预算控制一期*/
    bool is_accelerate_successful; /*加速投放状态，是否成功加速，计费时参考*/
    double pass_consume_ratio;
    double all_day_consume_ratio;
    double hour_before_consume_ratio;
    double now_hour_consume_ratio;
    double coefficient_a;
    std::map<uint32_t, adv_consume_t> multi_id_consume_map;//多个budget_id下的消费信息
    std::vector<adv_consume_t> multi_id_consume_list;
    std::string bc_result_info; // budget id 对应的消费数据
    std::string notice_bc_result_info; // budget id 对应的消费数据notice字段
    
    /*过消费控制over-charge control*/
    double oc_ori_chrg_speed;  /*原始消费速度*/
    double oc_chrg_speed; /*消费速度*/
    
    uint32_t is_cheat; /*是否作弊*/
    uint32_t cheat_reason; /*作弊原因*/
    uint32_t is_suspect; /*是否疑似作弊*/
    uint32_t suspect_level; /*疑似作弊的程度*/
    uint32_t is_hit_suspect_punish; /*疑似作弊账户按概率进行过滤惩罚*/

    /*匀速控制二期*/
    uint64_t history_consume; /*历史消费金额*/
    uint32_t history_t;       /*历史消费持续时间*/
    double const_prob_relax_coef; /*松弛因子*/
    // ====== pv win ratio ======
    double mincpm_add_delta;
    double mincpm_sub_delta;
    // ====== brand and subject ======
    std::string brand;
    std::string subject;
    std::string portrait_exp; /*ugc样式人格化实验替换头像*/
    std::string username_exp; /*ugc样式人格化实验替换品牌*/

    std::string age_interval;
    
    // budget server
    budget_svr_if::bcsvr_adv_t budget_info;
    
    uint64_t user_feed_budget;
    uint64_t plan_feed_budget;
    uint32_t user_total_consume;
    uint32_t plan_total_consume;

    uint64_t user_budget;
    uint64_t plan_budget;

    //bs解析分桶预算实验框架信息
    std::vector<bes::proxy::BudgetExpFrameworkInfoItem> budget_exp_framework_info;


    //自动出价信息
    uint32_t auto_bid_upper_bound;
    uint32_t orig_auto_bid_upper_bound;
    uint32_t reset_auto_bid_upper_bound;
    uint32_t auto_bid_lower_bound;
    uint32_t orig_auto_bid_lower_bound;
    uint32_t reset_auto_bid_lower_bound;
    uint32_t auto_bid_max_charge;
    uint32_t reset_auto_bid_max_charge;
    uint32_t auto_bid_deep_upper_bound;
    uint32_t orig_auto_bid_deep_upper_bound;
    uint32_t reset_auto_bid_deep_upper_bound;
    uint32_t auto_bid_deep_lower_bound;
    uint32_t orig_auto_bid_deep_lower_bound;
    uint32_t reset_auto_bid_deep_lower_bound;
    bool is_auto_bid;
    float autobid_personalized_ratio;
    bool is_cancel_feedback_coe;
    uint32_t cpa_level;
    float auto_bid_exp_flow_ratio;
    uint32_t auto_bid_exp_plan_consume;
    bool auto_bid_recv_exp_status;
    bool is_auto_bid_manual;
    bool is_auto_bid_explore;

    //landing page data
    std::string lp_title;
    std::string lp_keyword1;
    std::string lp_keyword2;
    std::string ocpc_lp_title;
    std::string ocpc_lp_query_profile;
    std::string ocpc_lp_query_profile2;
    std::string lp_download_number;
    std::string lp_recommendation;
    std::string lp_tags;
    std::string lp_score;
    std::string lp_comments;
    std::string lp_num_of_comments;
    std::string lp_package_size;
    std::string lp_age_class;

    std::string unitid_query_profile;
    std::string unitid_secondary_category;
    std::string unitid_attention_video;
    std::string unitid_video_sub_category;
    std::string unitid_short_attentions;

    //deeproiq coec info
    std::string unit_oneday_coec_info;
    std::string unit_threeday_coec_info;
    std::string unit_hour_coec_info;
    std::string user_oneday_coec_info;
    std::string user_threeday_coec_info;
    std::string user_hour_coec_info;
    std::string brand_oneday_coec_info;
    std::string brand_threeday_coec_info;
    std::string brand_hour_coec_info;

    // mt process
    uint32_t ori_mt_id;
    std::string replace_image;
    std::string replace_big_image;
    uint32_t select_idx; // replace image select index
    std::string ideaid_title;
    std::string intent_title;
    std::string storyline_title;
    std::string normalized_title;
    uint32_t pic3_pic1_blacklist_status;
    uint32_t pic3_pic1_whitelist_status;
    uint32_t pic3_pic1_peitu_status;
    uint32_t pic3_pic_big_status;
    uint32_t pic_transform_blacklist_status;
    uint32_t first_stage_comb_num;
    uint32_t sec_stage_comb_num;
    
    bool bes_trans_skip_mt_witelist;
    bool change_pic_size_need;
    uint32_t pic_transform_with_xbox;
    uint32_t bes_mt_transform_flag;
    std::vector<bes_mt_transform_candidate_t> bes_mt_transform_candidate;//候选集物料
    std::vector<bes_mt_transform_candidate_t> bes_mt_transform_material;//查xbox得到的物料
    std::string open_screen_size_adapt_url;
    bool need_open_screen_adapt;
    uint32_t size_id;
    uint32_t trans_tpl; // 开屏转置模板
    
    // openscreen schema
    uint32_t openscreen_mt_transform_flag;
    uint32_t openscreen_mt_type;   //1表示图片,2表示视频
    openscreen_mt_transform_candidate_t openscreen_mt_transform_candidate;//查xbox得到的物料
    
    uint32_t topview_video_hori2verti_trans_flag;
    bool topview_trans_h2v_success;

    int sjh_appid;
    int is_c2s;
    uint32_t is_gif;

    // 是否需要修改请求观星的mt_id
    bool is_need_fix_mt_id;
    uint32_t predictor_mt_id; 
    std::vector<std::string> schema_value; 

    std::vector<uint32_t> virtual_mt_ids;
    float virtual_mt_bid_ratio;
    float not_virtual_mt_bid_ratio;
    float ocpc_virtual_mt_bid_ratio;
   
    //floating data
    uint64_t floating_icon;
    uint64_t floating_title;
    uint64_t floating_subtitle;
    uint64_t floating_button; 

    // for link download
    bool if_link_download;

    // for animation video press
    bool if_video_press;
    bool if_video_animation;

    //encourage_video
    uint32_t video_width; //视频宽度
    uint32_t video_height; //视频高度
    uint32_t video_poster_width; //视频尾帧宽度
    uint32_t video_poster_height;//视频尾帧高度

    /**  
     * reward_video 添加新字段，2018-12-13,[hengleike]，
     * 为了区别于其他的视频字段，激励视频相关添加前缀 encourage_ 区分与其他视频，
     * 但是video_poster_url 共性字段不添加前缀
     */
    std::string video_poster_url;
    uint32_t reward_video_downloads;
    uint32_t reward_video_comments;
    float reward_video_score;

    /**  
     * reward_video 添加新侄危?2018-12-26,[hengleike]，ion
     * 添加视频时长和文件大小两个字段，但是因为这两个字段不是激励视频独有的字段，
     * 只是在激励视频中被添加，所以不添加激励视频的前缀
     */
    uint32_t video_file_size;
    uint32_t video_duration;
    uint32_t has_league; // 定向流量类型是否包含联盟媒体
    bsl::string app_pkg; // 推广下载类app信息, 格式[os,info], os:1IOS,2Android  info:IOS为app_id, Android为包名

    int floor_limit; // 广告风险系数（楼层控制）
    std::string apk_name;

    std::string tu_userid_8h_profile_schema;
    std::string tu_userid_4h_profile_schema;
    std::string tu_userid_2h_profile_schema;
    std::string tu_userid_1h_profile_schema;

    std::string tu_unitid_8h_profile_schema;
    std::string tu_unitid_4h_profile_schema;
    std::string tu_unitid_2h_profile_schema;
    std::string tu_unitid_1h_profile_schema;
    std::string app_id; // iOS app_id
    std::string app_id_new;

    // programmatic creative
    std::vector<ord_program_material_t> candidate_material_vec;
    std::vector<ord_program_sign_t> candidate_sign_vec;
    std::vector<std::string> program_url;
    uint32_t is_hit_programmatic_creative; // mark whether the adv hit the programmatic creative
    uint32_t best_programmatic_idx; // mark whether the adv hit the programmatic creative
    std::string programmatic_creative_ideaid; // proggrammatic creative ideaid
    replace_pic_info_t replace_pic_info; // the replace pic info for programmatic creative
    std::string program_ori_title;
    std::string program_real_show_title;
    int32_t prog_not_req_mtq_by_quota_limit;
    
    bool is_smart_title_adv;//是否是动态标题adv
    bool smart_title_change_adv;//是否是替换成功
    float smart_title_bid_ratio;

    bool is_trans_to_rotation_mt_adv;//是否是轮播样式adv 
    float rotation_mt_adv_bid_ratio; //轮播样式adv bid ratio
    std::vector<std::string> rotation_mt_pic_url;//轮播样式图片url
    std::vector<std::string> rotation_mt_pic_csid;//轮播样式图片csid
    
    uint32_t max_req_q_title_num;
    std::string smart_title_csid;// %分割用于获取组合
    std::string smart_title_q_csid;// #分割用于请求mtq
    //程序化创意
    bool is_program_idea;
    bool is_prog_adv;//从bs传来用于转为自定义的程序化的标识
    bool is_program_idea_req_xbox;
    bool is_program_idea_req_xbox_succ;
    bool is_picture_set;
    bool is_program_download_mt;
    bool is_program_idea_to_normal;
    bool prog_go_rand;
    bool prog_no_copy;
    bool get_mt_mtq;
    bool prog_go_fir_stage;
    uint32_t program_strategy;
    uint32_t prog_stage;
    uint32_t prog_stage_comb;
    uint32_t prog_pic_width;
    uint32_t prog_pic_height;
    uint64_t program_title_id;
    uint64_t program_video_sign;
    uint64_t program_video_id;
    uint64_t prog_comb_id;
    double stage_rand_prob;
    std::vector<uint64_t> program_pic_id;
    std::map<uint64_t, adrest_program_info_t> program_title_map;
    std::map<std::string, adrest_program_info_t> program_csid_map;
    std::map<uint64_t, adrest_program_info_t> program_video_map;
    
    std::string prog_csid;
    std::map<uint64_t, std::string> proq_title_map;
    std::map<std::string, proq_pic_info_t> proq_csid_map;
    std::map<uint64_t, uint64_t> proq_title_id_map;
    std::vector<feed::ProgramElementResItem> ori_pa_program_list;
    std::set<std::string> program_blk_comb_set;

    std::map<uint64_t, program_idea_title_t> program_candidate_title;
    std::map<std::string, program_idea_picture_t> program_candidate_picture;
    
    bool prog_freq_filter_idea;
    bool prog_mt_filter_idea;
    bool prog_comb_empty_idea;

    std::map<uint64_t, bs_mtq_value_t> bs_mtq_map;
    bs_mtq_value_t bs_mtq_value;
    std::set<std::string> best_title_sign_set;
    std::set<std::string> best_pic_sign_set;
    std::vector<program_idea_title_t> candidate_title_vec;
    std::vector<program_idea_picture_t> candidate_pic_vec;
    std::vector<program_idea_combine_t> candidate_comb_vec;
    std::vector<adrest_program_info_t> prog_total_title_vec;
    std::vector<adrest_program_info_t> prog_total_pic_vec;
    bool is_program_idea_req_arch_xbox_succ;
    std::map<uint64_t, program_idea_title_t> program_title_xbox_result;
    std::map<std::string, program_idea_picture_t> program_pic_xbox_result;
    std::map<uint64_t, program_idea_picture_t> program_video_xbox_result;
    std::map<std::string, program_idea_combine_t> program_combine_xbox_result;
    std::vector<std::string> pro_pic;
    std::vector<std::string> pro_video;
    std::vector<uint32_t> best_mtid_vec;
    std::vector<std::string> best_pic_sign_vec;
    std::vector<uint64_t> best_title_sign_vec;
    std::vector<uint32_t> fir_stage_best_mtid_vec;
    std::vector<std::string> fir_stage_best_pic_sign_vec;
    std::vector<uint64_t> fir_stage_best_title_sign_vec;
    std::vector<uint64_t> universe_title_sign_vec;
    std::vector<std::string> universe_small_pic_vec;
    std::vector<std::string> universe_big_pic_vec;
    std::vector<std::string> universe_set_pic_vec;
    std::vector<std::string> universe_multi_pic_vec;
    std::vector<uint64_t> universe_landscape_video_vec;  //横屏
    std::vector<uint64_t> universe_portrate_video_vec;   //竖屏
    //std::vector<std::string> universe_animation1_pic_vec;//互动图样式，镜头拉伸，etype=8，mt16557
    //std::vector<std::string> universe_animation2_pic_vec;//互动图样式，文字渐现，etype=9，mt16556
    //std::vector<std::string> universe_animation3_pic_vec;//互动图样式，颜色渲染，etype=10，mt16546
    std::map<uint32_t, std::vector<std::string> > universe_pic_vec_map;//程序化创意相关，key是etype，value是pic_vec
    std::vector<prog_material_comb_t> comb_vec_sec_stage; // 第二阶段组合向量
    std::vector<prog_material_comb_t> comb_vec_fir_stage; // 第一阶段组合向量
    std::vector<prog_material_comb_t> light_framework_comb_vec; // 轻量级框架组合
    std::vector<prog_material_comb_t> total_avaliable_comb_vec; //当前可用的全量组合
    std::vector<prog_material_comb_t> curr_comb_batch; //当前组合批次

    std::set<uint64_t> prog_total_title_set;
    std::set<std::string> prog_total_pic_set;
    std::set<uint64_t> prog_total_video_set;
    // 推荐理由
    uint64_t rec_reason_sign;
    uint32_t rec_reason_discard_flag;

    //推荐理由前置，用于模型预估
    std::string candidate_recreason;
    uint32_t recreasonOptType;

    // 广告标签
    uint64_t hot_tag_sign;

    // 行动号召文案
    std::string call_to_action_text;

    // 组件样式前置，仅用于模型预估，不用于组件样式的过滤
    std::vector<uint32_t> candidate_newstyle_list;

    // 二阶段元素集合
    std::vector<uint64_t> sec_stage_title_sign_vec;
    std::vector<std::string> sec_stage_small_pic_vec;
    std::vector<std::string> sec_stage_big_pic_vec;
    std::vector<std::string> sec_stage_set_pic_vec;
    std::vector<std::string> sec_stage_multi_pic_vec;
    std::vector<uint64_t> sec_stage_landscape_video_vec;  //横屏
    std::vector<uint64_t> sec_stage_portrate_video_vec;   //竖屏

    // 一阶段元素集合
    std::vector<uint64_t> fir_stage_title_sign_vec;
    std::vector<std::string> fir_stage_small_pic_vec;
    std::vector<std::string> fir_stage_big_pic_vec;
    std::vector<std::string> fir_stage_set_pic_vec;
    std::vector<std::string> fir_stage_multi_pic_vec;
    std::vector<uint64_t> fir_stage_landscape_video_vec;  //横屏
    std::vector<uint64_t> fir_stage_portrate_video_vec;   //竖屏
    
    //程序化创意漏斗平台监控所用字段
    uint32_t program_ori_title_num;
    uint32_t program_ori_video_num;
    uint32_t program_ori_pic_num;
    uint32_t program_title_freq_dedup_num;
    uint32_t program_video_freq_dedup_num;
    uint32_t program_pic_freq_dedup_num;

    uint32_t adrest_res_title_ele_num;
    uint32_t adrest_res_pic_ele_num;
    
    uint32_t prog_after_freq_title_num;
    uint32_t prog_after_freq_pic_num;
    
    uint32_t prog_exit_title_num;
    uint32_t prog_exit_pic_num;
    
    uint32_t prog_total_comb_num;
    uint32_t prog_curr_batch_num;
    uint32_t prog_exit_comb_num;
    uint32_t prog_first_stage_comb_num;
    uint32_t prog_sec_stage_comb_num;

    
    uint32_t prog_arch_maste_user_close_num;
    uint32_t prog_arch_master_check_fail_num;
    
    uint32_t prog_arch_master_tot_search_num;
    uint32_t prog_arch_master_insert_small_pic_num;
    uint32_t prog_arch_master_insert_big_pic_num;
    uint32_t prog_arch_master_insert_multi_pic_num;
    uint32_t prog_arch_master_insert_video_normal_num;
    uint32_t prog_arch_master_insert_video_erect_num;
    uint32_t prog_arch_master_insert_animation_pic_num;
    uint32_t prog_arch_master_not_support_etype_num;
    uint32_t prog_arch_master_transfer_error_num;
    uint32_t prog_arch_master_pic_freq_dedup_num;
    uint32_t prog_arch_master_video_freq_dedup_num;
    uint32_t prog_arch_master_aspect_ratio_filter_num;
    
    uint32_t prog_aspect_ratio_filter_num;

    // 标记该程序化广告是否是通过ee从xbox中选出来的
    bool is_program_idea_based_on_ee;
    std::vector<bool> is_program_idea_based_on_ee_vec;
    std::vector<smart_title_info_t> titleq_info_vec;
    std::map<uint64_t, smart_title_info_t> titleq_info_map;
    uint32_t archi_tag;

    uint32_t light_framework_comb_vec_size;//轻量级框架组合数
    bool get_light_framework_comb_success;//轻量级框架查词表成功

    // mt_product_type, for charge_control
    MtProductType mt_product_type;
    uint32_t bes_mt_product_type;
    
    uint32_t pic3_transform_allowed;
    
    uint32_t hit_pic_transfer_blacklist;

    //sub_mt, for record if auto add newstyle effect
    uint32_t auto_add_newstyle;
    uint32_t transfer_style;
    
    float program_adv_material_q;
    
    int32_t form_prepose_plug_type;

    //material xobox info 
    uint32_t material_xbox2_req_success;
   
    //橱窗流量专用，判断是否将key加入请求
    uint32_t pc_window_xbox_trans_success;

    std::string comment_num; // form prepose comment_num 
    
    uint32_t url_with_parameter;
    uint32_t add_param_to_lp_url;
    
    uint64_t idea_open_flag;

    //pic3 select best order 
    uint32_t pic3_best_order;
    std::vector<float> pic3_order_proq_vec;
    float pic3_best_proq;

    uint32_t entity_id;

    // channel process
    uint32_t channel_trade_blk_status;

    uint32_t video_ad_sim_status;
    std::vector<float> sem_vec;

    // 混排相关
    float clk_rew_thr_ratio_max;
    float clk_rew_thr_ratio_min;


//url通配符替换信息
    bsl::hashmap<std::string, std::string> adv_url_wildcard_map;

    //proxy 回传qury_title_sim
    float query_title_sim;
// ====== ROI ======== 
// roiq
    uint32_t roiq;
    // fugue-lite roiq 中间值
    uint32_t fl_roiq;
    uint32_t orig_roiq;
    uint32_t proq_ori_roiq; //原始roiq
    uint32_t wconvq;
    uint32_t avg_roiq;
    float roiq_bid_ratio;
    uint32_t roiq_thrd;
    uint32_t avg_wconvq;
    uint64_t model_bitmap;
    uint32_t mixcmd_bitmap;
    uint32_t post_roiq;
    uint32_t roiq_bagging_mode;
    bool is_roiq_bagging;
    uint32_t ocpc_ori_price;
    uint32_t ocpc_exp_tag;
    uint32_t roi_sortq;
    uint32_t assistq;
    uint32_t roi_ltvq;
    uint32_t roiq_livevideo_deepq;
    // fugue-lite roi_sortq 中间值
    uint32_t fl_roi_sortq;
    uint32_t ocpc_sort_bid;
    
    // 标示asroiq的类型，0为默认，1为命中abacus模型
    uint32_t asroiq_type;
    // 是否请求roi_sortq
    bool is_need_roi_sortq;

    //ocpc game sp
    uint32_t favor_tag;
    float favor_bidratio;
    uint32_t roiq_game;
    
    // 商铺roiq
    uint32_t storeroiq;
    uint32_t active_storeroiq;
    uint32_t is_storeroiq_cross_wconvq;

    bool ocpc_truncate;
    uint64_t ocpc_pricesort_score;

    // ocpc_click
    float convq_bid_ratio;
    uint32_t is_ocpc_click_bid;
    uint32_t is_hit_avg_convq_dict;
    uint32_t is_isite_flag;
    uint32_t ocpc_click_mode;
    uint32_t ocpc_click_mt_cut_price_bid;
    float ecpc_bid_ratio;

    //ctr postion bias
    uint64_t pricesortq_pos_bias;
    uint32_t ctrq_pos_bias;
    float ctrq_pos_bias_decay_pricing;
    float ctrq_pos_bias_rank;
    float ctrq_pos_bias_rank_cpc;

    // tax
    char tax_kfield_info[MAX_TAX_INFO_LEN];
    std::string tax_detail_json;

    // user_tradeid
    uint32_t trade_id;

    // thr_ratio
    float minbid_ratio;
    float ctr_thr_ratio;
    float mincpm_ratio;
    float cpm_thr_ratio;

    //ctrq_correc_ratio_vec
    std::vector<float> ctrq_correc_ratio_vec;
    float ctrq_correc_ratio;

    //flow status
    uint32_t flow_status;
    //browse status
    uint32_t browse_status;

    uint32_t is_unbiased_flow;
    //cpv video 
    //video mt price ratio
    float video_price_ratio;
    uint32_t is_cpv_mode;
    uint32_t is_video_idea_exp;
    std::string cpv_android_version;
    std::string cpv_ios_version;

    std::string wctrl;

    bsl::string cibao_info;

    //otpa history crowds package source
    uint32_t crowds_source;

    // dynamic ads - andersen picture open or close
    uint32_t andersen_status;
    uint32_t andersen_cover;
    uint32_t andersen_mt_id;
    bsl::string andersen_image_source;

    uint64_t open_flag;
    std::string business_tag;
    uint32_t andersen_selfimg_select_cover;

    // dynamic ads - andersen selfimg edit mode
    uint32_t andersen_selfimg_edit_mode;
    std::vector<std::string> selfimg_edit_imgurls;
    uint32_t andersen_image_source_mask;

    // dynamic ads - is modify by andersen title 
    uint32_t tit_t;
    // dynamic ads - andersen title id
    uint64_t tit_id;
    // candidate title info (id titleq eg.)
    std::string smart_title_info;
    
    // ---竖版视频样式的横图物料---
    std::string poster_ext_url;
    // 新图片的签名
    uint64_t poster_ext_csid;
    std::string bottom_pic;
    uint32_t cover_tag;
    float width_heigth_ratio;
    float right_margin_ratio;
    float start_clip_ratio;
    float end_clip_ratio;   

    std::vector<float> _ad_vec;

    double user_ad_relevance;
    
    // for material select
    std::vector<std::string> material_vec;
    uint32_t material_status;
    std::string material;
    std::string material_key;
    bool need_req_mt_xbox;
    
    //// for rigq
    std::vector<float> page_ad_vec;
    // record all tag
    std::vector<float> all_tag_relevance;
    // baijiahao paragraph tag
    std::vector<float> paragraph_tag_relevance;
    // the result
    double tag_ad_relevance;
    uint32_t rigq; 
    double rigq_mincpm_thr;

    //cpm_adv
    uint64_t cpm_transfer;
    float cpm_adv_ctr_thr_ratio;
    float cpm_adv_mincpm_ratio;

    uint32_t ocpc_plus_strategy;

    // adcpm_rl
    float fea_ratio_sum;

    //ubmq
    uint32_t ori_ubmq;
    uint32_t ubmq;

    uint64_t ad_cpm;
    uint64_t ori_ad_cpm;
    uint64_t bes_ori_ad_cpm;
    uint64_t before_ee_adcpm;

    uint32_t ad_pic_width;
    uint32_t ad_pic_height;

    uint32_t ocpm_level; // ocpm类型

    uint32_t cpm_unitid_type; //cpm广告用于判断unitid类型
    float cpm_unitid_type_ctr_thr_ratio;
    float cpm_unitid_type_cpm_thr_ratio;
    std::string exposure_url;
    
    uint32_t charge_mode; //临时性字段，为4代表是ocpm一期
    uint32_t cali_price_q; //ocpm 计费校正后Q值

    float last_ad_ideaid_ctrq_ratio;
    // ====== closeq =======
    uint32_t closeq;
    uint32_t orig_closeq;

    bool is_need_eplayq;
    uint32_t eplayq;
    uint32_t default_eplayq;
    bool pre_eplayq_cond;
    uint32_t duration;
    float eplayq_loss_cpm_delta;
    bool is_need_eplay_convq;
    bool is_need_vertical_eplay_convq;
    uint32_t ori_eplay_convq;
    uint32_t ceplayq;
    uint32_t ori_ceplayq;

    uint32_t userid_category;
    float userid_category_cpm_mincpm_ratio;
    std::vector<std::string> pic_csid;//图片签名
    std::vector<uint64_t> pic_csid64;

    // ===== e2e =====
    uint64_t e2e_ctcvrq;
    uint64_t orig_e2e_ctcvrq;
    uint32_t e2e_cvrq;
    uint32_t orig_e2e_cvrq;
    uint32_t e2e_ctrq;
    uint32_t orig_e2e_ctrq;

    // ===== credit =====
    uint32_t orig_credit_shallow_cvrq;
    uint32_t credit_shallow_cvrq;
    uint32_t orig_credit_deep_cvrq;
    uint32_t credit_deep_cvrq;

    // ===== grade model =====
    uint32_t grade_q_list[10];
    float grade_realtime_value;
    float grade_assist_ratio;

    // ===== labelmodel =====
    uint64_t feedroiq_labelmodel_convertq;
    uint64_t orig_feedroiq_labelmodel_convertq;
    uint32_t feedroiq_labelmodel_delayq;
    uint32_t orig_feedroiq_labelmodel_delayq;
    uint32_t orig_feedroiq_labelmodel_roiq;
    uint32_t feedroiq_labelmodel_roiq;

    // ===== miss info =====
    uint32_t slot_miss_to_int;
    std::vector<slot_cvm_info_t> slot_cvm_info_list; 
    float xbox_miss_ratio;

    // ===== scvr =====
    uint64_t scvr;
    uint64_t ori_scvr;

    // ===== entity control =====
    std::vector<uint64_t> entity_csid64;
    std::string feed_ad_entity_tag;
    uint64_t feed_ad_entity_sign;
    std::vector<entity_item> entity_item_list;
    std::vector<interest_item> interest_item_list;

    //支持ov机型出【跳ov应用商店下载】的标识，给render使用,
    //value=1代表普通跳转, value=2代表应用商店跳转[lixingdong]
    uint32_t target_type; 

    // ===== ocpm =====
    uint32_t ocpm_roiq;
    uint32_t orig_ocpm_roiq;
    uint32_t ocpm_asq;
    uint32_t orig_ocpm_asq;
    // history click ad similarity
    float max_jaccard_score;
    float avg_jaccard_score;
    float max_simq_score;
    float avg_simq_score;
    // ideaid sample time
    uint32_t ideaid_created_time;
    uint32_t unitid_created_time;

    // ====== dynamic ads ======
    uint32_t request_dynamic_ads_idx = 0;
    uint32_t dynamic_ad = 0;
    uint32_t dynamic_ad_image_source = 0;
    // mtq优选：是否需要填充自提图物料标志
    bool is_need_self_material = false;
    // 视频帧优选：是否含有编辑图物料标志
    bool has_video_frame_material = false;
    // 编辑图优选：是否含有编辑图物料标志
    bool has_edit_img_material = false;
    std::string rec_videoid;
    std::vector<dynamic_material_info> dynamic_ads_list;
    std::vector<dynamic_material_info> self_material_list;
    std::vector<dynamic_material_info> recommend_material_list;
    std::vector<dynamic_material_info> prog_material_list;
    std::vector<dynamic_material_info> single_element_list;

    std::vector<uint64_t> prog_titlesign_list;
    std::vector<dynamic_material_info> prog_selected_materials;
    bool is_get_bs_mtq = false;

    // 内容投放
    std::vector<std::string> content_idea_title_vec;
    std::vector<uint64_t> content_idea_title_sign_vec;
    std::string content_idea_title;
    bool is_content_idea;
    bool has_content_material;

    bsl::string wuliao_strategy_ver;
 
    // usq
    std::string usq_qleft_cate_v2;
    // usq使用 64位csid字符串 多个csid用#分隔
    std::string csid64;

    // explore
    int64_t historical_display;


    // ===== bucket_adjust_coe =====
    float ctrq_src_id_adjust_coe;
    float closeq_bucket_adjust_coe;

    //阅后推参数
    //下次访问时间
    uint32_t next_req_time;
    //阅后推下次广告切换动画开关，1：A->A,2：A->B,0:无变化
    uint32_t animation_switch;

    int idea_src_id; //分ideaid的src_id
    
    // === trans material ===
    int32_t feed_mt_trans_tag;
    std::vector<trans_material_info> trans_material_list;

    //rrate
    float rrate;

    // media feature  tags、 profiles、 coec
    // media clk tags 
    bsl::string clk_csid_as_tags;
    bsl::string clk_csid_vs_tags;
    bsl::string clk_vid_as_tags;
    bsl::string clk_vid_vs_tags;
    // media eplay coec
    bsl::string eplay_ideaid_coec;
    bsl::string eplay_unitid_coec;
    // media conv tags
    bsl::string conv_csid_as_tags;
    bsl::string conv_csid_vs_tags;
    bsl::string conv_vid_as_tags;
    bsl::string conv_vid_vs_tags;
    // media conv coec
    bsl::string conv_csid_as_coec;
    bsl::string conv_csid_vs_coec;
    bsl::string conv_vid_as_coec;
    bsl::string conv_vid_vs_coec;

    //用户历史在当前广告维度的播放时长序列
    bsl::string trade2_playtime_list;
    bsl::string brand_playtime_list;

    // common videoid 
    std::string common_videoid;

    // feed conv coec
    std::string roiq_unitid_coec;
    std::string roiq_userid_coec;
    std::string roiq_brand_coec;

    // unitid history cvr, last 1 day 3 day and last all
    std::vector<float> unitid_history_cvr_vec;

    // ecommerce good info
    std::string spu_id;
    std::string spu_price;
    std::string spu_product_name;
   

    // idmapping feature
    bool roiq_idmapping_status;
    uint32_t roiq_idmapping_tag;
    uint32_t mp_userid;
    uint64_t mp_planid;
    uint64_t mp_unitid;
    uint64_t mp_ideaid;
    uint32_t mp_transid;
    uint32_t mp_mtid;
    std::string mp_brand;
    std::string mp_title;
    uint32_t mp_transtype;
    uint32_t mp_deeptranstype;
    
    std::string bd_vid_for_clickid;

    float user_ctrq_adjust_ratio;
    float user_ocpc_bid_adjust_ratio;
    bool is_need_user_qratio_adjust;
    
    // image info
    bsl::string text_score;
    bsl::string table_score;
    bsl::string screen_score;
    bsl::string card_score;
    bsl::string doctor_score;
    bsl::string board_score;
    bsl::string disgust_score;
    bsl::string qr_score;
    bsl::string pure_score;
    bsl::string college_score;
    bsl::string face_number;
    bsl::string ocr_content;
    bsl::string ocr_ratio;
    bsl::string ocr_filter;
    bsl::string aesthetic_score;
    bsl::string sharpness_score;
    bsl::string class_4wtop1;
    bsl::string class_4wtop2;
    bsl::string class_4wtop3;
    bsl::string class_970top1;
    bsl::string class_970top2;
    bsl::string class_970top3;
    bsl::string class_4wtop1_id;
    bsl::string class_4wtop2_id;
    bsl::string class_4wtop3_id;
    bsl::string class_970top1_id;
    bsl::string class_970top2_id;
    bsl::string class_970top3_id;

    bool is_live_room_ad;
    bool is_liveroom_to_new_style;
    live_room_t live_room;
    std::string live_room_id_replace;
    std::map<uint64_t, std::vector<bsl::string> > csid64_richmedia_info_map;
    
    std::string bes_zhitou_dev;

    double multarget_pricesort_score_video_split;

    float union_eplayq_ratio;
    float union_aid_trade_ratio;
    float union_video_quality_score_ratio;
    float union_video_adjust_ratio;

    // 样式转置
    std::string feed_mt_trans_aeid;

    // 返利推广相关
    bool is_rebate_adv; //是否是返利创意
    uint32_t rebate_method; //返利方案，1为按照绝对金额返利，2为按照比例返利
    double rebate_proportion; //返利金额或者返利系数
    
    // k12 flq 

    uint32_t k12flq;
    bool is_k12flq_ad;

    // k12 fl expinfo 
    bool need_deliver_k12fl_expinfo;
    // 是否需要下发KEID 
    bool need_deliver_keid;
    std::string keid;

    float k12fl_roiq_ratio;
    uint32_t k12fl_his_avg_q;

    float assistq_bid_ratio;
    uint32_t assistq_his_avg_q;

    uint32_t roi_ltvq_his_avg_q;

    // transtype control q_ratio (by zhangxuepei)
    float transtype_roiq_ratio;    
    float ctrq_ecpc_bid_ratio;    

    // slideq
    uint32_t slideq;
    double slideq_ueloss;
    float slideq_ratio;

    // vc cvrq
    uint32_t vc_cvrq;
    uint32_t vc_ctrq;

    // assistq
    assist_q_value_t assistq_value[ASSISTQ_VALUE_SIZE];
    anti_q_value_t antiq_value[ANTIQ_VALUE_SIZE];
    vv_q_value_t vvq_value[VVQ_VALUE_SIZE];

    uint32_t assistq_predictor_type[ASSISTQ_VALUE_SIZE];
    uint32_t antiq_predictor_type[ANTIQ_VALUE_SIZE];
    uint32_t vvq_predictor_type[VVQ_VALUE_SIZE];

    int32_t cur_assistq_type;
    int32_t cur_antiq_type;
    int32_t cur_vvq_type;
    // 标记助攻q请求状态, 各位标志各个q是否已请求过
    int32_t assistq_req_tag_modelid;
    int32_t assistq_req_tag_modelversion;
    
    int32_t assistq_resp_tag; // 助攻q返回值的状态, 对于已经返回的则对应标志位置1

    bool is_bid_ratio_with_assistq;
    double gsp_score_without_assist;
    double price_cpm;

    // 度小店交互优化
    std::string dxd_product_id;
    std::string dxd_ori_product_id;
    float dxd_floating_price;
    float dxd_floating_origin_price;
    std::string dxd_floating_icon;
    std::string dxd_floating_title;
    std::string dxd_floating_button_url;
    std::string dxd_floating_detail_url;
    std::string dxd_floating_subtitle;
    std::string dxd_floating_taglist;
    std::string dxd_support_pay_type;
    bool is_dxd_order_opt_whitelist; // 运营白名单，度小店客户
    bool is_hit_dxd_order_opt; // 是否命中度小店策略
    uint32_t dxd_model_stage_level; //判断是否需要走度小店独立模型以及是否需要修改tp
    std::string dxd_spuid; // 小店落地页自有的商品id
    // 小说底部banner webp视频物料
    bool is_novel_webp_ad;
    std::string player_webp_url;    // webp视频物料url
    std::string poster_webp_url;    // webp封面
    bool add_webp_xbox_key_success; 
    std::string req_webp_xbox_key;

    bool add_style_opti_ctrq_xbox_key_success;
    std::string template_id_list;
    std::string legal_plugin_list;
    std::string slot_id_list;
    std::string plugin_id_list;
    std::string plugin_param_list;
    std::string legal_param_list;
    std::string style_optimization_template_res;
    feed::tianlu::TemplateOptimizeResult style_optimization_res;
    bool style_optizization_from_xbox;
    uint32_t style_optimizaiton_result_from_bs;
    bool is_get_style_optimizaiton_result_from_bs;

    // subject频次序列特征
    uint32_t show_sequence;
    uint32_t click_sequence;
    uint32_t conv_sequence;

    // entity频次序列特征
    uint32_t entity_eshow_sequence;
    uint32_t entity_click_sequence;
    uint32_t entity_conv_sequence;

    // brand频次序列特征
    uint32_t brand_eshow_sequence;
    uint32_t brand_click_sequence;
    uint32_t brand_conv_sequence;

    // 实时时序特征
    uint32_t realtime_subject_eshow_sequence;
    uint32_t realtime_subject_click_sequence;
    uint32_t realtime_entity_eshow_sequence;
    uint32_t realtime_entity_click_sequence;
    uint32_t realtime_brand_eshow_sequence;
    uint32_t realtime_brand_click_sequence;

    // mmdict时序特征
    std::string title_mmdict_cluster_stat;
    std::string title_mmdict_first_cluster_stat;
    std::string title_mmdict_second_cluster_stat;
    std::string title_mmdict_third_cluster_stat;
    std::string title_mmdict_fourth_cluster_stat;
    std::string url_mmdict_cluster_stat;
    std::string url_mmdict_first_cluster_stat;
    std::string url_mmdict_second_cluster_stat;
    std::string url_mmdict_third_cluster_stat;
    std::string url_mmdict_fourth_cluster_stat;
    std::string title_url_mmdict_cluster_stat;

    // field from json
    std::string url_from_json;
    std::string adappid_from_json_apkname;
    std::string videoid_from_json;
    std::string video_url_from_json;
    std::string apkname_from_json;
    std::string apk_name_from_json;
    uint32_t is_zhitou;
    std::string all_idtype_info;
    std::string ad_media_matched_idtype_info;
    std::string ad_media_matched_valid_idtype_info;
    std::string ad_idtype_num;
    std::string ad_media_matched_idtype_num;
    // bes shop
    std::string bes_shop_bundle_id;
    std::string bes_shop_market_id;
    std::string bes_shop_app_name;
    std::string bes_shop_app_base_category;
    std::string bes_shop_app_download_num;
    std::string bes_shop_app_comment_score;
    std::string bes_shop_app_comment_count;
    std::string bes_shop_app_dev_name;
    std::string bes_shop_app_size;
    std::string bes_shop_is_sale;

    std::string title_s_mmdict;
    std::string title_m_mmdict;
    std::string title_l_mmdict;
    std::string video_s_mmdict;
    std::string video_m_mmdict;
    std::string video_l_mmdict;
    std::string vid_brightness;
    std::string vid_gender;
    std::string vid_age;
    std::string vid_format;
    std::string vid_price_advantage;
    std::string vid_sell_point;
    std::string vid_introduction_method;
    std::string vid_ending;
    std::string vid_marketing;

    std::string item_url_from_json;
    uint64_t plan_open_flag; // plan 层级的 open_flag

    // 激励视频任务时长用于插件向response的传递
    uint32_t task_duration;
    uint32_t bstype;

    double assistq_score;
    int assistq_score_model_id;
    double multarget_score;

    uint64_t boost_top_ad_cpm;
    float boost_top_ad_cpm_ratio;

    uint32_t retreat_trade_adcpm_support;
    double retreat_trade_adcpm_limit;
    uint32_t userid_trade_tag;

    
    feed::GlobalBidAdjustment global_bid_adjustment;

    // 助攻按人群库出价相关信息
    bool is_crowd_bid;
    uint32_t bid_before_crowd;
    uint32_t deep_bid_before_crowd;
    bool is_auto_bid_banned;
    uint64_t source_crowd_tag;
    uint32_t crowd_rule_tid;
    uint32_t crowd_rule_ocpc_bid;
    uint32_t crowd_rule_deep_ocpc_bid;
    float crowd_rule_ocpc_bid_ratio;
    uint32_t crowd_bid_upper; 
    uint32_t crowd_bid_lower;
    uint32_t crowd_deep_bid_upper; 
    uint32_t crowd_deep_bid_lower;
    //开屏动态效果
    uint32_t gesture_lottie_type;
    //候选广告与用户历史点击term匹配
    std::string matched_term_2day_bes;
    std::string matched_term_7day_bes;
    std::string matched_term_14day_bes;
    std::string matched_term_30day_bes;

    std::string matched_term_2day_mtj;
    std::string matched_term_7day_mtj;
    std::string matched_term_14day_mtj;
    std::string matched_term_30day_mtj;

    std::string game_category;
    std::string ad_entity_category;
    std::string dxd_prod_cate1;
    std::string dxd_prod_cate2;
    std::string dxd_prod_name;
    std::string dxd_has_discounts;
    std::string dxd_prod_price;
    std::string seller_name;
    std::string shop_name;
    std::string prod_brand;

    std::string app_pair_sniff_pos;
    std::string app_pair_sniff_neg;
    std::string app_pair_visit_pos;
    std::string app_pair_visit_neg;
    std::string app_pair_active_pos;
    std::string app_pair_active_neg;

    std::string ads_entity;
    std::string ads_cate;

    std::string image_entity;
    std::string image_category_2rd;
    std::string image_category_3rd;
    std::string ocr_filter_text;
    std::string ocr_raw_text;

    std::string proxy_assistq_info;
    std::string index_assistq_info;

    // one click lift
    uint64_t lift_budget_id;
    uint32_t lift_budget;
    uint64_t lift_start_time;
    bool is_enter_one_click_lift;
    bool is_one_click_lift_consume;
    float one_click_lift_pid_ratio;
    float one_click_lift_personalized_ratio;
    float one_click_lift_ratio;
    float one_click_lift_reference_ratio;
    float one_click_lift_consume_ratio;
    MtPt mt_pt;
    uint64_t first_appear_time_of_lift; // 一键起量广告首次出现在精排的时间
    bool one_click_lift_compatible_status; // 一键起量是否使用兼容模式

    // 一键继承
    bool is_being_inherited;
    vector<uint64_t> unit_ids_inherited_from;
    feed::InheritorState inheritor_state;
    const advt_data_t* bound_adv_being_inherited; // 该广告继承自且与该广告形成绑定关系的父广告。
    uint32_t inherit_status; // 判断计划是否是一键继承计划以及计划状态
    uint64_t final_unit_id_inherited_from;
    uint64_t inherit_unitid_child;
    bool is_inherit_ctrq_black;
    bool is_inherit_coe_white;

    bool need_apply_assistq_strategy;

    bool is_recall_from_minbid_filter;
    
    bool is_monitor_url_blacklist = false;

    std::string search_id;

    uint32_t used_count = 0;
// ========= 公共函数定义区域 ======================
    advt_data_t() {
        clear();
    }
    
    void set_pastore_invalid(uint32_t reason) {
        filter_reason = reason;
        is_valid_pastore = false;
        filter_message.clear();
    }
    void set_pastore_invalid(uint32_t reason, const char* format, ...) {
        filter_reason = reason;
        is_valid_pastore = false;
        filter_message.clear();

        va_list ap;
        va_start(ap, format);
        const int rc = base::string_vprintf(&filter_message, format, ap);
        if (rc != 0) {
            filter_message.clear();
        }
        va_end(ap);
    }

    void set_pastore_valid() {
        filter_reason = 0;
        is_valid_pastore = true;
        filter_message.clear();
    }
   
    std::string print_multi_id_consume_map() {
        char temp_line[FEEDAS_LINE_SIZE] = {0};
        std::string consume_string;
        std::map<uint32_t, adv_consume_t>::iterator it = multi_id_consume_map.begin();
        for (; it != multi_id_consume_map.end(); ++it) {
            temp_line[0] = '\0';
            snprintf(temp_line, sizeof(temp_line), 
                    "budget_id:%u#user_consume:%u#plan_consume:%u#ratio:%lf#charge_ratio:%lf;", 
                    it->second.budget_id, 
                    it->second.user_consume,
                    it->second.plan_consume, 
                    it->second.ratio,
                    it->second.charge_ratio);
            consume_string += temp_line;
        }
        return consume_string;
    }

    std::string notice_print_multi_id_consume_map() {
        char temp_line[FEEDAS_LINE_SIZE] = {0};
        std::string consume_string;
        std::map<uint32_t, adv_consume_t>::iterator it = multi_id_consume_map.begin();
        for (; it != multi_id_consume_map.end(); ++it) {
            temp_line[0] = '\0';
            snprintf(temp_line, sizeof(temp_line), 
                    "%u,%u,%u,%.3f,%.3f;", 
                    it->second.budget_id, 
                    it->second.user_consume,
                    it->second.plan_consume, 
                    it->second.ratio,
                    it->second.charge_ratio);
            consume_string += temp_line;
        }
        return consume_string;
    }
   
    std::string print_multi_id_consume_list() {
        char temp_line[FEEDAS_LINE_SIZE] = {0};
        std::string consume_string;
        std::vector<adv_consume_t>::iterator it = multi_id_consume_list.begin();
        for (; it != multi_id_consume_list.end(); ++it) {
            temp_line[0] = '\0';
            snprintf(temp_line, sizeof(temp_line), 
                    "budget_id:%u#user_consume:%u#plan_consume:%u#ratio:%lf#charge_ratio:%lf;", 
                    it->budget_id, 
                    it->user_consume,
                    it->plan_consume, 
                    it->ratio,
                    it->charge_ratio);
            consume_string += temp_line;
        }
        return consume_string;
    }

    std::string notice_print_multi_id_consume_list() {
        char temp_line[FEEDAS_LINE_SIZE] = {0};
        std::string consume_string;
        std::vector<adv_consume_t>::iterator it = multi_id_consume_list.begin();
        for (; it != multi_id_consume_list.end(); ++it) {
            temp_line[0] = '\0';
            snprintf(temp_line, sizeof(temp_line),
                    "%u,%u,%u;", 
                    it->budget_id, 
                    it->user_consume,
                    it->plan_consume);
            consume_string += temp_line;
        }
        return consume_string;
    }
    std::string print_budget_exp_framework_info() {
        char temp_line[FEEDAS_LINE_SIZE] = {0};
        std::string info_string;
        auto it = budget_exp_framework_info.begin();
        for(; it != budget_exp_framework_info.end(); ++it) {
            temp_line[0] = '\0';
            snprintf(temp_line, sizeof(temp_line),
                    "budget_id:%u#user_consume:%u#plan_consume:%u#user_budget:%u#plan_budget:%u#flow_ratio:%.2f;",
                    it->budget_id,
                    it->budget_id_user_consume,
                    it->budget_id_plan_consume,
                    it->budget_id_user_budget,
                    it->budget_id_plan_budget,
                    it->budget_id_flow_ratio);
            info_string += temp_line;
        }
        return info_string;
    }

    void print_adv() {
        CDEBUG_LOG("user_id:%u, plan_id:%lu, unit_id:%lu, winfo_id:%lu, "
                "idea_id:%lu, price:%u, rank:%d, bid:%u, ad_cpm: %llu, ad_cpm_ratio: %.4f"
                "target_url:%s, rcv_url:%s, cmatch:%d, "
                "word_id:%lu,interest_id:%lu, mt:%u, ori_mt_id:%u, "
                "virtual_mt_bid_ratio:%f, not_virtual_mt_bid_ratio:%f, "
                "ocpc_virtual_mt_bid_ratio:%f, "
                "bid_type:%u, "
                "k_field:%s, show_url:%s, ad_type:%d, "
                "blacklist_status:%d, roi_status:%d, bid_ratio:%f, "
                "bmm_type:%u, product_id:%lu, "
                "package_name_sign:%lu, "
                "query:%s, type:%u, rank:%u, weight:%f, "
                "user_feed_budget:%lu, plan_feed_budget:%lu, "
                "user_total_consume:%u, plan_total_consume:%u, "
                "delivery_status:%u, is_accelerate_successful:%u "
                "match_type:%u, matchtype_priority:%u, "
                "tax_kfiled_info:%s, last_ad_ideaid_ctrq_ratio:%f, "
                "is_bdvid_replaced:%d, is_target_url_has_bdvid:%d, "
                "is_json_invalid:%d, idea_src_id:%d, com_idea_id:%lu, compose_id:%lu, "
                "title_element_id:%lu, media_element_id:%lu, program_strategy:%u",
                user_id, plan_id, unit_id, winfo_id,
                idea_id, price(), rank, bid(), ad_cpm, ad_cpm_ratio(),
                target_url, rcv_url.c_str(), cmatch, word_id, interest_id, mt_id, ori_mt_id,
                virtual_mt_bid_ratio, not_virtual_mt_bid_ratio, 
                ocpc_virtual_mt_bid_ratio,
                bid_type,
                k_field.c_str(), show_url, ad_type,
                blacklist_status, roi_status, bid_ratio, 
                bmm_type, product_id,
                intent_package_info.package_name_sign,
                intent_package_info.query.c_str(),
                intent_package_info.type, intent_package_info.rank, intent_package_info.weight,
                user_feed_budget, plan_feed_budget, user_total_consume, plan_total_consume, 
                delivery_status, is_accelerate_successful, match_type,
                matchtype_priority, tax_kfield_info, last_ad_ideaid_ctrq_ratio,
                is_bdvid_replaced, is_target_url_has_bdvid, is_json_invalid, 
                idea_src_id, com_idea_id, compose_id, title_element_id, media_element_id, program_strategy);
    }

    void clear() {
        is_rta = false;
        rta_status = 0;
        rta_bid_rise = 1.0;
        rta_bid_type = 0;
        rta_custom_exp_id = 0;
        ori_ocpc_bid = 0;
        rta_convs_control = false;
        rta_cache_qid = 0;
        rta_origin_bid = 0;
        rta_interact_info.clear();
        is_bes_tag_target_ad = false;
        is_remarket_adv = false;
        bes_remarket_adv = 0;
        rta_user_score = 0;
        rta_expid = 0;
        ecom_ads_price_bid_ratio = 1.0;
        product_id = PRODUCT_ID_DEFAULT;
        user_id = 0;
        plan_id = 0;
        unit_id = 0;
        state_type = 0;
        winfo_id = 0;
        word_id = 0;
        idea_id = 0;
        com_idea_id = 0;
        compose_id = 0;
        title_element_id = 0;
        media_element_id = 0;
        interest_id = 0;
        source = 0;
        bs_weight = 0;
        fourth_class_interest_id = 0;
        orig_ctrq = 0;
        proq_ori_ctrq = 0;
        bid.clear();
        float_bid = 0.0;
        ori_bid = 0;
        proq_ori_bid = 0;
        next_bid = 0;
        next_qleft = 0;
        next_pricesort_score = 0;
        ctrq = 0;
        PROTOBUF_CLEAR(feed::predictor::api::UserEmbeddingData, asq_dnn_layer_data);
        cache_aware_weight_sum_pair = 0.0;
        fea_sign_list_pair.clear();
        fea_sign_list_pair_new.clear();
        comp_level_weight_sum_pair_vec.clear();
        imageq = 0;
        imageq_after_calib = 0;
        imageq_quality = 0;
        title_elementq_ctr = 0;
        title_elementq_cvr = 0;
        title_elementq_mergeq = 0;
        skip_title_elementq_filter = false;
        is_elastic_sla_ad = false;
        is_elastic_nosla_ad = false;
        pic_elementq_ctr = 0;
        pic_elementq_cvr = 0;
        pic_elementq_mergeq = 0;
        skip_pic_elementq_filter = false;
        ctrq_flt = 0;
        orig_asq = 0;
        orig_eq = 0;
        orig_clkq = 0;
        clkq = 0;
        dislikeq = 0;
        dislikeq_based_ctr_thr = 0.0;
        actionq = 0;
        actionq_based_mincpm = 0.0;
        positionq = 0;
        is_white_ad_floor4 = 0;
        bjh_id = 0;
        project_id = 0;
        apk_size = 0.0;
        jimuyu_url.clear();
        bes_mt_comp_retreat_roiq_thr = 0;
        bes_mt_comp_retreat_deepq_thr = 0;
        on_store_tag = 0.0;
        is_authentic_q = 0;
        bsq_value = 0;
        predict_q_value = 0;
        trade1 = 0;
        trade2 = 0;
        trade1_meg = 0;
        trade2_meg = 0;
        trade1_meg_name.clear();
        wechat_field_append_ptr = nullptr;
        win_loss_boost_ptr = nullptr;
        bes_mvp_tadcpm_ptr = nullptr;
        unit_total_shows = 0;
        unit_total_clicks = 0;
        unit_total_convs = 0;
        unit_day_shows = 0;
        unit_day_clicks = 0;
        unit_day_convs = 0;
        unit_cold_boot_cpm_decay = 0;
        unit_day_cold_boot_cpm_decay = 0;
        ocpc_feedback_type = 0;
        customer_center_reach_adjust_coe = 1.0;
        ori_reach_adjust_coe = 1.0;
        ori_deep_adv_reach_adjust_coe = 1.0;
        customer_center_cpa = 0.0;
        customer_center_ocpc_bid_avg = 0.0;
        customer_center_convert_num = 0;
        meg_trade1 = 0;
        meg_trade2 = 0;
        trade2_name.clear();
        for (int i = 0; i < MAX_TRADE3_NUM; ++i) {
            trade3[i] = 0;
        }
        product_type = 0;
        mt_product_type = DFT_MT_PRODUCT_TYPE;
        bes_mt_product_type = 0;
        pic3_transform_allowed = 0;
        hit_pic_transfer_blacklist = 0;
        auto_add_newstyle = NOT_QUERY_NEWSTYLE_DICT;
        transfer_style = 0;
        program_adv_material_q = 0;
        form_prepose_plug_type = -1;
        material_xbox2_req_success = 0;
        pc_window_xbox_trans_success = 0;
        pic3_best_order = 0;
        pic3_order_proq_vec.clear();
        pic3_best_proq = 0.0;
        ad_flag = DFT_AD_FLAG;
        match_type = 0;
        word_type = 0;
        word.clear();
        word_branch = -1;
        intent_intension = 0;
        ad_candidate_info.clear();

        crowd_package_ids_return.clear();

        matchtype_priority = 0;
        ad_lib_src = 0;
        is_reward_video_mingtou = 0;
        cache_adv_type = 0;
        is_bes_cold_boot = false;
        is_bes_cpmdelta_support = false;
        is_bes_strong_support = false;
        is_bes_weak_support = false;
        cur_conv_ratio = 0.0;
        bes_cpmdelta_support_ratio = 1.0;

        cache_predictor_qdiff.clear();
        
        is_bes_request_feeddnnbesq_succ = false;
        is_request_feedbesroihq_coldboost_succ = false;
        is_bes_cache_adv = false;
        is_cold_boost_hit = false; 
        bes_orig_ctrq = 0;
        feedbesroihq_coldboost = 0; 
        feedbesroihq_orig = 0;

        blacklist_status = 0;
        roi_status = 0;
        bid_ratio = 0;
        cookie_brand_ctrq_ratio = 1.0;
        q_t_value = 1.0;
        transfer_ratio = 1.0;
        minbid = 0;
        multarget_sort_loc = 0;
        conf_minbid = 0;
        url_minbid = 0;
        minbid_method = 0;
        ori_bid = 0;
        is_cpc_to_ocpc = 0;
        cpc_bid = 0;
        mincpm = 0;
        mincpm_thr = 0;
        ctr_thr = 0;
        is_below_ctr_thr = false;
        cvr_thr = 0;
        cpm_thr = 0;
        pricesort_q = 0;
        pricesort_score = 0;
        proq_ori_pricesort_score = 0;
        multarget_pricesort_score = 0.0;
        multarget_weight_score = 0.0;
        is_multarget_weight_score = false;
        proq_ori_multarget_pricesort_score = 0.0;
        game_support_ori_multarget_pricesort_score = 0.0;
        ue_loss = 0.0;
        cpm_ue_thresh = 0.0;
        wdislikeq = 0.0;
        dislikeq_sort_t = 1.0;
        pricesort_dislikeq = 1.0;
        wctr = 0.0;
        multarget_ctr_ctrq_sort_t = 1.0;
        need_optimize_deepcvr = false;
        opt_deepcvr_coef = 1.0;
        optimize_deepcvr_bid_ratio = 1.0;
        deepcvr_diff_max = 1.0;
        deepcvr_ratio_max = 1.0;
        deepcvr_diff_min = 1.0;
        deepcvr_ratio_min = 1.0;
        deeproiq_thr = 1.0;
        multarget_clkq_ctrq_sort_t = 1.0;
        wclkq = 0.0;
        clkq_sort_t = 1.0;
        pricesort_clkq = 0.0;
        price_before_bank_accont = 0;
        price_before_bank_account_for_nar = 0;
        price.clear();
        click_price = 0;
        bank_account_delta_price = 0;
        bank_account_delta_price_for_nar = 0;
        query_title_sim_price = 0.0; 
        is_ori_price_negative = false;
        ctrq_decay_ratio = 0.0;
        gsp_score = 0.0;
        loss_score = 0.0;
        dynamic_gsp_score = 0.0;
        max_cpm_gsp_score = 0.0;
        dynamic_loss_score = 0.0;
        max_cpm_loss_score = 0.0;
        dynamic_ctrq_decay_ratio = 0.0;
        max_cpm_ctrq_decay_ratio = 0.0;
        charge_method = DFT_PRICE;
        is_ocpc_api_callback = false;
        is_ori_vcg_price_zero = false;
        is_brand_freq_filter = false;
        is_set_deep_bid_weight = false;
        is_swap_deep_feedback = false;
        is_not_true_view_filter = false;
        is_release_from_minbid_filter = false;
        bes_deep_mode = 0;
        deepq_prem_ratio = 1.0;
        remain_prem_ratio = 1.0;
        is_cpc_req_roiq = false;
        cpc_trans_type = 0;
        bid_before_limit = 0;
        float_bid_before_limit = 0.0;
        price_ratio_for_released_adv = 1.0;
        trans_form = 0;
        bid_type = 0;
        trans_type = 0;
        trans_type_tag = -1;
        level_trans_type_tag = -1; 
        deep_level_trans_type_tag = -1; 
        ocpc_bid = 0;
        reshow_ori_bid = 0;
        ori_pricesort_score = 0;
        is_fixed_reshow_bid = false;
        ocpc_level = 0;
        pay_type = 0;
        bid_source = 1;
        attribute_list = 1;
        attribution_eshow_score = 0;
        mining_type = 0;
        roideepq = 0;
        obid_ratio = 0.0;
        feedback_agg_tag = 0;
        feedback_agg_id = 0;
        cost_retreat_tag = 0;
        cost_retreat_makeup_ratio = 1.0;
        reach_adjust_coe = 1.0;
        reach_adjust_coe_tag = 0;
        ori_reach_adjust_coe_tag = 0;
        shallow_reach_adjust_coe = 1.0;
        reach_adjust_coe_boost = 1.0;
        reach_adjust = 1.0;
        feedback_strategy_tag = 0;
        is_feedback_online = false;
        price_adjust_coe = 1.0;
        ocpm_reach_adjust_coe = 1.0;
        ocpm_price_adjust_coe = 1.0;
        ocpc_bid_ratio = 1.0;
        final_ocpx_bid_ratio = 1.0;
        need_request_preconvq = false;
        preconvq = 0;
        preconvq_his = 0;
        preconvq_thrd = 0;
        preconvq_bid_ratio = 1.0;
        liveroiq_bid_ratio = 1.0;
        bes_feedpayq_all_avg = 0;
        bes_feedpayq_bucket_vec.clear();
        bes_feedpayq_k_val = 0.0;
        bes_assistq_dedup_subkey = nullptr;
        bes_antiq_dedup_subkey = nullptr;
        bes_vvq_dedup_subkey = nullptr;
        bes_assistq = 0;
        bes_vvq = 0;
        bes_assistq_all_avg = 0;
        bes_assistq_bid_ratio = 1.0f;
        bes_assistq_k_val = 1.0f;
        bes_assistq_bucket_vec.clear();
        bes_title_type = 0;
        title2.clear();
        feedpayq = 0;
        feedpayq_his = 0;
        feedpayq_bid = 0;
        feedpayq_bid_ratio = 0.0;
        feedpayq_antou_roi_ratio = 0;
        feedpayq_roi_bid_weight = 0.0;
        feedpayq_roi_optimize_mingtou_flag = 0;
        feedpayq_roi_optimize_antou_flag = 0;
        feedpayq_roi_bid_flag = 0;
        ltvq = 0;
        ltvq_multi_class = 0;
        ltvq_multi_class_his = 0;
        ltvq_multi_class_flag = 0;
        ltvq_multi_class_bid_ratio = 1.0;
        ltvq_multi_class_his_reach_adjust = 0;
        ltvq_multi_class_his_ave_bid_ratio = 1.0;
        sku_price_list.clear();
        feedpayroiq = 0;
        feedpayroiq_rewrite_trans_type = false;
        reachq = 0;
        max_roiq = 0;
        max_ctrq = 0;
        bsroiq = 0;
        coec_trans_sum = 0;
        coec_click_sum = 0;
        ocpc_explore_mode = 0;
        feedbs_ocpc_bid_ratio = 1.0;
        minobid = 0;
        ocpc_manual_bidratio = 1.0;
        ocpc_level_bid_ratio = 1.0;
        bs_ocpc_rf_bid_ratio = 1.0;
        bs_ocpc_manual_bid_ratio = 1.0;
        bs_ocpc_level_bid_ratio = 1.0;
        tag_usersource_ocpc_discount_ratio = 1.0;
        tag_usersource_cpc_discount_ratio = 1.0;
        tag_usersource_discount_type = 0;
        cpc_hour_bid_ratio = 1.0;
        ocpc_common_tag = 0;
        ocpc_explore_status = 0;
        is_ocpc_plus = false;
        ocpc_plus_strategy_type = 0x00;
        is_ocpc_plus_budget = 0;
        match_type_before_ocpc_plus = 0;
        auto_bid_bid_ori = 0;
        auto_bid_deep_obid_ori = 0;
        ocpc_lab_status = 0;
        trans_id = 0;
        ocpx_roiq_model_id = 0;
        feedroiq_model_gid = 0;
        feedroiq_model_id = 0;
        ctrq_src_id_adjust_coe = 1.0;
        closeq_bucket_adjust_coe = 1.0;
        ocpclab_stage_level_bid_ratio = 1.0;
        plan_type = 0;
        objective = 0;
        risk_control_trade_id = 0;
        bes_target_tag = 0;
        cold_hot_adv_type = 0;
        cold_hot_adv_sortq = 0.0;
        ad_bid_layer = 0;
        bid_layer_to_cpm = 0;
        ocpc_feedback_price_ratio = 1.0;
        eplay_cpm_ratio = 1.0;
        eplay_convq = 0;
        eplay_check_time = 0.0;
        eplay_pricesort_q = 0;
        eplay_pricesort_score = 0;
        need_decode_duration = false;
        eplay_bid = 0;
        eplay_deep_bid = 0;
        eplay_deepq_prem_ratio = 1.0;
        max_eplay_duration_threshold = 0.0;
        min_eplay_duration_threshold = 0.0;
        eplay_callback_time_interval = 0;
        ocpx_shallow_bid_truncate_ratio = 1.0;
        eshow_convq = 0;
        ori_eshow_convq = 0;
        eshow_pricesort_score = 0;
        eshow_bid = 0;
        is_need_eshow_convq = false;
        pricedist_profile.clear();

        dca_info.clear();
        sdpa_union_info.clear();

        bid_fram_gap = 0.0;
        bid_fram_q_value = 0.0;
        bid_fram_tag = 0;
        is_base_bid_fram = false;
        miniprog_game_mode = 0;

        ad_user_model_attention.clear();
        static_attention_word.clear();
        adv_attention.clear();
        lp_title.clear();
        lp_keyword1.clear();
        lp_keyword2.clear();
        ocpc_lp_title.clear();
        ocpc_lp_query_profile.clear();
        ocpc_lp_query_profile2.clear();
        lp_download_number.clear();
        lp_recommendation.clear();
        lp_tags.clear();
        lp_score.clear();
        lp_comments.clear();
        lp_num_of_comments.clear();
        lp_package_size.clear();
        lp_age_class.clear();
        video_mmdict.clear();
        title_mmdict.clear();

        mmdict_subid_all.clear();
        format.clear();
        content_type.clear();

        unitid_query_profile.clear();
        unitid_secondary_category.clear();
        unitid_attention_video.clear();
        unitid_video_sub_category.clear();
        unitid_short_attentions.clear();
        
        title_quant_cluster_list.clear();

        title_mmdict_cluster.clear();
        url_mmdict_cluster.clear();

        unit_oneday_coec_info.clear();
        unit_threeday_coec_info.clear();
        unit_hour_coec_info.clear();
        user_oneday_coec_info.clear();
        user_threeday_coec_info.clear();
        user_hour_coec_info.clear();
        brand_oneday_coec_info.clear();
        brand_threeday_coec_info.clear();
        brand_hour_coec_info.clear();

        showq = 0;
        is_selected_by_showq = false;
        mtq_eplay_value = 0;
        mtq_eshow_value = 0;

        floating_icon = 0;
        floating_title = 0;
        floating_subtitle = 0;
        floating_button = 0;        

        if_link_download = false;
        if_video_press = false;
        if_video_animation = false;

        is_ocpc_cancel_1stage = false;
        ocpc_click_bid = 0;
        is_ocpc_cpm_by_bsroiq = 1;
        is_ocpc_cpm_by_ctcvrq_value = 0;
        rank = 0;
        target_url[0] = '\0';
        show_url[0] = '\0';
        rcv_url.clear();
        cpm_rcv_url.clear();
        cpv_rcv_url.clear();
        asq_embedding_list.clear();
        mining_type_trigger_list.clear();
        title.clear();
        ori_title.clear();
        aigc_title.clear();
        aigc_prod_title.clear();
        desc1.clear();
        desc2.clear();
        fdmc_id.clear();
        bsmc_id.clear();
        fdmc_id_sign = 0;
        feedback_url.clear();
        feedback_url_hw.clear();
        is_hit_huawei_oaid_whitelist = false;
        chargelog.clear();
        mt_json[0] = '\0';
        mt_reserved[0] = '\0';
        mt_newstyle[0] = '\0';
        cmatch = 0;
        hudong_degrade_mt_id = 0;
        advanced_style_degrade_flag = 0;
        degraded_image_idx = 0;
        mt_id = 0;
        ori_mt_id = 0;
        sjh_appid = 255;//业务端约定这个字段默认值为255，0可能会有用
        is_c2s = 0;
        is_gif = 0;
        is_need_fix_mt_id = false;
        predictor_mt_id = 0;
        if (schema_value.size() == 0) {
            schema_value.resize(SchemaExtractorManager::instance()->extractor_size());
        } else {
            for (int i = 0; i < schema_value.size(); i++) {
                schema_value[i].clear();
            }
        }
        virtual_mt_ids.clear();
        virtual_mt_bid_ratio = 1.0;
        not_virtual_mt_bid_ratio = 1.0;
        ocpc_virtual_mt_bid_ratio =1.0;
        video_height = 0;
        video_width = 0;
        floor_limit = -1;
        apk_name.clear();
        app_id.clear();
        app_id_new.clear();
        video_file_size = 0; //激励视频项目中添加视频公共属性 video_file_size
        video_duration = 0; // 激励视频项目中添加视频公共属性 video_duration
        videoid_from_bs.clear(); // 来自bs透传的videoid
        videourl_from_bs.clear(); // 来自bs透传的videourl
        ori_videoid_from_bs.clear();
        url_from_json.clear();
        videoid_from_json.clear();
        adappid_from_json_apkname.clear();
        video_url_from_json.clear();
        apkname_from_json.clear();
        apk_name_from_json.clear();
        is_zhitou = 0;
        bes_shop_bundle_id.clear();
        bes_shop_market_id.clear();
        bes_shop_app_name.clear();
        bes_shop_app_base_category.clear();
        bes_shop_app_download_num.clear();
        bes_shop_app_comment_score.clear();
        bes_shop_app_comment_count.clear();
        bes_shop_app_dev_name.clear();
        bes_shop_app_size.clear();
        bes_shop_is_sale.clear();

        all_idtype_info.clear();
        ad_media_matched_idtype_info.clear();
        ad_media_matched_valid_idtype_info.clear();
        ad_idtype_num.clear();
        ad_media_matched_idtype_num.clear();

        title_s_mmdict.clear();
        title_m_mmdict.clear();
        title_l_mmdict.clear();
        video_s_mmdict.clear();
        video_m_mmdict.clear();
        video_l_mmdict.clear();

        vid_brightness.clear();
        vid_gender.clear();
        vid_age.clear();
        vid_format.clear();
        vid_price_advantage.clear();
        vid_sell_point.clear();
        vid_introduction_method.clear();
        vid_ending.clear();
        vid_marketing.clear();

        item_url_from_json.clear();
        
        if_auto_play = true;
        duration_from_bs = 0; // 来自bs透传的video_duration
        has_league = 0;
        app_pkg.clear();
        video_poster_height = 0;
        video_poster_width = 0;
        video_poster_url.clear(); // 字符串类型的进行clear操作
        reward_video_downloads = 100010; // 默认给予下载数为10万+
        reward_video_comments = 50010; // 默认给予评论数5万+
        reward_video_score = 4.5; // 默认给予评分4.5分
        select_idx = 0;
        is_hit_programmatic_creative = 0;
        best_programmatic_idx = IMPOSIBLE_ARRAY_IDX;
        prog_not_req_mtq_by_quota_limit = 0;
        candidate_sign_vec.clear();
        program_url.clear();
        candidate_material_vec.clear();
        programmatic_creative_ideaid.clear();
        best_title_sign_set.clear();
        best_pic_sign_set.clear();
        prog_total_title_vec.clear();
        prog_total_pic_vec.clear();
        is_program_idea_req_arch_xbox_succ = false;
        candidate_title_vec.clear();
        candidate_pic_vec.clear();
        candidate_comb_vec.clear();
        light_framework_comb_vec.clear();
        comb_vec_sec_stage.clear();
        comb_vec_fir_stage.clear();
        
        prog_total_title_set.clear();
        prog_total_pic_set.clear();
        prog_total_video_set.clear();
        
        total_avaliable_comb_vec.clear();
        curr_comb_batch.clear();
        pro_pic.clear();
        pro_video.clear();
        best_mtid_vec.clear();
        best_pic_sign_vec.clear();
        best_title_sign_vec.clear();
        fir_stage_best_mtid_vec.clear();
        fir_stage_best_pic_sign_vec.clear();
        fir_stage_best_title_sign_vec.clear();
        universe_landscape_video_vec.clear();
        universe_portrate_video_vec.clear();
        universe_multi_pic_vec.clear();
        universe_set_pic_vec.clear();
        universe_big_pic_vec.clear();
        universe_small_pic_vec.clear();
        universe_title_sign_vec.clear();
        //universe_animation1_pic_vec.clear();
        //universe_animation2_pic_vec.clear();
        //universe_animation3_pic_vec.clear();
        universe_pic_vec_map.clear();
        sec_stage_landscape_video_vec.clear();
        sec_stage_portrate_video_vec.clear();
        sec_stage_multi_pic_vec.clear();
        sec_stage_set_pic_vec.clear();
        sec_stage_big_pic_vec.clear();
        sec_stage_small_pic_vec.clear();
        sec_stage_title_sign_vec.clear();
        fir_stage_landscape_video_vec.clear();
        fir_stage_portrate_video_vec.clear();
        fir_stage_multi_pic_vec.clear();
        fir_stage_set_pic_vec.clear();
        fir_stage_big_pic_vec.clear();
        fir_stage_small_pic_vec.clear();
        fir_stage_title_sign_vec.clear();
        titleq_info_vec.clear();
        titleq_info_map.clear();
        comment_num.clear();
        url_with_parameter = 0;
        add_param_to_lp_url = 0;
        idea_open_flag = -1;
        program_ori_title_num = 0;
        rec_reason_sign = 0;
        rec_reason_discard_flag = 0;
        candidate_recreason.clear();
        recreasonOptType = 0;
        hot_tag_sign = 0;
        call_to_action_text.clear();
        candidate_newstyle_list.clear();
        program_ori_video_num = 0;
        program_ori_pic_num = 0;
        program_title_freq_dedup_num = 0;
        program_video_freq_dedup_num = 0;
        program_pic_freq_dedup_num = 0;
        adrest_res_title_ele_num = 0;
        adrest_res_pic_ele_num = 0;
        prog_after_freq_pic_num = 0;
        prog_after_freq_title_num = 0;
        prog_exit_title_num = 0;
        prog_exit_pic_num = 0;
        prog_exit_comb_num = 0;
        prog_total_comb_num = 0;
        prog_curr_batch_num = 0;
        prog_first_stage_comb_num = 0;
        prog_sec_stage_comb_num = 0;
        
        prog_arch_maste_user_close_num = 0;
        prog_arch_master_check_fail_num = 0;

        prog_arch_master_tot_search_num = 0;
        prog_arch_master_insert_small_pic_num = 0;
        prog_arch_master_insert_big_pic_num = 0;
        prog_arch_master_insert_multi_pic_num = 0;
        prog_arch_master_insert_video_normal_num = 0;
        prog_arch_master_insert_video_erect_num = 0;
        prog_arch_master_insert_animation_pic_num = 0;
        prog_arch_master_not_support_etype_num = 0;
        prog_arch_master_transfer_error_num = 0;
        prog_arch_master_pic_freq_dedup_num = 0;
        prog_arch_master_video_freq_dedup_num = 0;
        prog_arch_master_aspect_ratio_filter_num = 0;
        prog_aspect_ratio_filter_num = 0;
        tu_userid_8h_profile_schema = "-";
        tu_userid_4h_profile_schema = "-";
        tu_userid_2h_profile_schema = "-";
        tu_userid_1h_profile_schema = "-";
        tu_unitid_8h_profile_schema = "-";
        tu_unitid_4h_profile_schema = "-";
        tu_unitid_2h_profile_schema = "-";
        tu_unitid_1h_profile_schema = "-";
        replace_pic_info.clear();
        program_ori_title.clear();
        program_real_show_title.clear();
        k_field.clear();
        ad_type = 0;
        bmm_type = 0;
        replaced_media_id = 0;
        check_media_id = false;
        atp_id = 0;
        basic_bid = 0;
        kw_pid = 0;
        kw_cid = 0;
        tb_category.clear();
        src_id = 0;
        pic3_pic1_blacklist_status = 0;
        pic3_pic1_whitelist_status = 0;
        pic3_pic1_peitu_status = 0;
        pic3_pic_big_status = 0;
        pic_transform_blacklist_status=0;
        first_stage_comb_num = 0;
        sec_stage_comb_num = 0;
        pic_transform_with_xbox = 0;
        bes_trans_skip_mt_witelist = false;
        change_pic_size_need = false;
        bes_mt_transform_flag = 0;
        bes_mt_transform_candidate.clear();
        bes_mt_transform_material.clear();
        openscreen_mt_transform_flag = 0;
        openscreen_mt_type = 0;
        openscreen_mt_transform_candidate.clear();
        open_screen_size_adapt_url.clear();
        need_open_screen_adapt = false;
        size_id = 0;
        trans_tpl = 0;
        position = 0; 
        position_step = 0; 
        position_change_reason = 0; 
        position_change_mincpm = 0;
        advq = 0;
        image_type = 0;
        adv_sort_ratio = 1.0;
        adv_price_ratio = 1.0;
        adv_price_bid_ratio = 1.0;
        adv_price_bid_ratio_adjust = 1.0;
        ad_cpm_ratio.clear(1);
        bes_support_top1_ratio = 1.0;
        ocpc_plus_strategy = 0;
        examq_cur_rank = 0;
        dedup_ignore_level = 0;
        video_ad_sim_status = 0;
        sem_vec.clear();
        clk_rew_thr_ratio_max = 1.0;
        clk_rew_thr_ratio_min = 1.0;
        idea_gr_position_whitelist.clear();
        price_tax_val = 0;
        price_support_ratio = 1.0;
        idea_rank_blklist_set.clear();
        dynamic_interval_floor = 0;
        dynamic_interval_time = 0;
        dynamic_stepback_features.clear();
        topview_video_hori2verti_trans_flag = 0;
        topview_trans_h2v_success = false;
        
        bid_before_trunc = 0;

        posq_struct_list.clear();
        posq_ue_struct_list.clear();
        posq_eshow_struct_list.clear();

        fea_ratio_sum = 0.0;

        is_video_rcv_url_replaced = false;

        front_general_sign = "";
        is_form_front_in_adrest = false;

        ad_ovlexp_id_list.clear();

        aid_cpm_w = 1.0;
        hit_aid_trade_adjust = 0;
        hit_video_quality_score = false;
        video_quality_score = -1;
        video_quality_score_ratio = 1.0;
        video_quality_score_mincpm_deta_w = 0.0;
        min_video_quality_score_w = 1.0;
        adcpm_type = 0;
        is_bdvid_replaced = false;
        is_target_url_has_bdvid = false;
        is_json_invalid = false;
        entity_id = 0;
        target_url_sign = 0;
        ori_target_url_sign = 0;
        adv_quality_level = ADV_QUALITY_NORMAL;
        title_sign = 0;
        ori_title_sign = 0;
        brand_sign = 0;
        video_sign = 0;
        filter_id = 0;
        is_filtered_forward = false;
        enable_asn_expand = false;
        channel_trade_blk_status = 0;
        videoid.clear();
        unit_name.clear();
        product_outerid.clear();
        plan_name.clear();
        eshop_type = "0";
        etrade = 0;
        passid = 0;
        app_req_type = 0;
        app_req_key.clear();
        pa_ori_idea_title.clear();
        is_hit_video_coldboot_support = false;
        video_coldboot_support_level = 0.0;
        video_coldboot_support_ratio = 0.0;
        video_coldboot_ori_pricesort_score = 0;
        video_coldboot_ori_multarget_pricesort_score = 0.0;

        prog_support_ratio = 1.0;
        
        is_deeplink = 0;
        only_deeplink = 0;
        comp_info.clear();

        package_name_for_iqiyi.clear();
        
        media_package_tag = 0;
        media_package_tag_version = 0;
        entity_id_new = 0;
        doc_id = "0";
        ori_richq = 0;
        new_richq = 0;
        ori_ideaid_richq = 0;
        ori_title_richq = 0;
        ori_tradeid_richq = 0;
        ori_brand_richq = 0;
        ori_picsign_richq = 0;
        ori_userid_richq = 0;
        ori_subject_richq = 0;
        title_sign_vector.clear();
        title_vector = NULL;
        adv_vector = NULL;

        newtrade_point.clear();
        newtrade_entity.clear();
        newtrade_tag = 0;
        
        article_id = 0;
        memset(fc_ee_labels, 0, sizeof(fc_ee_labels));
        user_tag = 0;
        budget_tag = 0;
        buy_sell_ori_bid = 0;
        buy_sell_ori_adcpm = 0;
        buy_sell_bid_delta = 0;
        buy_sell_save_price = 0;
        buy_sell_adcpm_delta = 0l;
        bid_flag = false;
        recall_for_mincpm = false;
        reward_browse_hack_flag = false;
        install_flag = 0;
        trigger_signal_mining_type = 0;
        iaa_appsid.clear();
        trade_tags.clear();
        _appsid_property.clear();

        iap_trade = 0;
        iap_level = 0;

        iaa_bid_ratio = 0;
        iaa_bid_delta = 0;
        iap_bid_ratio = 0;

        antou_freq_value = 0;
        antou_freq_thr = 0;
        antou_freq_ttl = 0;

        has_smallapp = 0;
        smallapp_key.clear();

        adv_quality_ue_loss = 0.0;
        richq_ue_loss = 0.0;

        richq_count = 0;
        richq_tail_count = 0;
        richq_size = 0;
        adv_index = 0;
        is_video = false;
        skip_media_package = 0;
        skip_richq_trade = INT_MAX;

        product_set_id = 0;
        product_list.clear();
        pa_bid_word_type = 0;
        pa_extend_word_type = 0;
        pa_adv_trigger_type = 0;
        pa_product_trigger_type_list.clear();
        app_filter_method = 0;
        app_tag = 0;
        app_timestamp = 0;
        pa_replace_picture_num = 0;
        is_water_mark = 0;
        is_floating_layer = 0;
        pa_mt_id = 0;
        pa_unit_info = 0;
        pa_lat = 0.0;
        pa_lng = 0.0;
        huitu_id = 0;
        pa_pdsq_list.clear();
        mprogid = 0;
        life_stage = 0;
        anti_reason_bid = 0;
        anti_virtual_bid = 0;
        anti_mod_time = 0;
        anti_time_delta = 0;
        anti_coff_a = 0.0;
        all_img_ziti = 0;
        boost_info.clear();
        PROTOBUF_CLEAR(feed::BoostInfo, boost_info_bundle);
        boost_ctcvr_thr = 0;
        boost_cpm_delta = 0.0;
        boost_cpm_delta_start = 0.0;
        boost_spend_budget = 0;
        new_boost_spend_budget = 0;
        is_boost = false;
        add_delta_cpm_adv = 0;
        boost_cpm_base = 0.0;
        boost_obid_delta = 0.0;
       
        boost_cpm_for_sort = 0.0;
        replace_old_adv = 0;
        can_replace_old = 0;
        old_idea_id = 0;
        is_boost_successed = 0;

        boost_exit_status = 0;
        boost_target_effect = 0;

        app_category.clear();
        wctrl.clear();
        cibao_info.clear();

        program_blk_comb_set.clear();
        bs_mtq_map.clear();
        bs_mtq_value.clear();
        adrest_newstyle_list.clear();
        program_title_map.clear();
        program_video_map.clear();
        program_candidate_title.clear();
        program_candidate_picture.clear();
        program_title_xbox_result.clear();
        program_pic_xbox_result.clear();
        program_video_xbox_result.clear();
        program_combine_xbox_result.clear();
        proq_title_map.clear();
        proq_csid_map.clear();
        ori_pa_program_list.clear();
        pa_program_meta.clear();
        program_csid_map.clear();
        
        is_smart_title_adv = false; 
        smart_title_change_adv = false;
        smart_title_bid_ratio = 1.0;
        max_req_q_title_num = 6;
        smart_title_csid.clear();
        smart_title_q_csid.clear();
    
        is_trans_to_rotation_mt_adv = false;
        rotation_mt_adv_bid_ratio = 1.0; 
        rotation_mt_pic_url.clear();
        rotation_mt_pic_csid.clear();

        advanced_style.clear();
        advanced_mt_id = 0;
        is_force_video = 0;
        novel_adv_page_interval = 0;
        novel_adv_time_interval = 0;
        novel_force_time_interval = 0;
        is_parallel_charge = false;
        is_program_idea = false;
        is_prog_adv = false;
        is_program_idea_req_xbox = false;
        is_program_idea_req_xbox_succ = false;
        is_picture_set = false;
        is_program_download_mt = false;
        is_program_idea_to_normal = false;
        prog_go_rand = false;
        prog_no_copy = false;
        get_mt_mtq = false;
        prog_go_fir_stage = false;
        program_video_id = 0;
        prog_comb_id = 0;
        program_title_id = 0;
        prog_csid.clear();
        
        prog_freq_filter_idea = false;
        prog_mt_filter_idea = false;
        prog_comb_empty_idea = false;

        program_pic_id.clear();
        program_strategy = PROGRAM_RANDOM;
        stage_rand_prob = 0.5;
        prog_stage = FIRST_STAGE;
        prog_stage_comb = FIRST_STAGE;
        // 标记该程序化广告是否是通过ee从xbox中选出来的
        is_program_idea_based_on_ee = false;
        is_program_idea_based_on_ee_vec.clear();
        program_video_sign = 0;
        archi_tag = 0;

        light_framework_comb_vec_size = 0;
        get_light_framework_comb_success = false;

        //GD数据
        gd_tpl_id.clear();
        gd_ext_info.clear();
        gd_expend.clear();
        gd_speed = 0;

        //天翊(前卡)数据
        tianyi_id.clear();
        collaborate_recall_repeat_type = 0;

        /*预算控制一期*/
        is_accelerate_successful = false;
        delivery_status = STANDARD_DELIVERY; /*默认为标准投放,value 为1*/
        hit_const_speed_exp_plan = false;
        slowed_in_first_n_minutes = false;
        charge_method_tag = 0;
        for (int i = 0; i < WEEK_DAY_NUM; i++) {
            cyc_time[i] = 0;
        }
        cyc_today = 0;
        all_day_consume_ratio = 0.0;
        pass_consume_ratio = 0.0;
        hour_before_consume_ratio = 0.0;
        now_hour_consume_ratio = 0.0;
        coefficient_a = 0.0;
        multi_id_consume_map.clear();
        multi_id_consume_list.clear();
        bc_result_info.clear();
        notice_bc_result_info.clear();

        oc_ori_chrg_speed = 0.0;
        oc_chrg_speed = 0.0;

        is_cheat = 0;
        cheat_reason = 0;
        is_suspect = 0;
        suspect_level = 0;
        is_hit_suspect_punish = 0;

        /*匀速二期*/
        history_consume = 0;
        history_t = 0;
        const_prob_relax_coef = 0.0;
        mincpm_add_delta = 0;
        mincpm_sub_delta = 0;

        brand.clear();
        subject.clear();
        portrait_exp.clear();
        username_exp.clear();

        age_interval.clear();

        replace_image.clear();
        replace_big_image.clear();
        ideaid_title.clear();
        intent_title.clear();
        normalized_title.clear();
        storyline_title.clear();

        query_title_sim = -2.0;

        user_feed_budget = DFT_BUDGET_VALUE;
        plan_feed_budget = DFT_BUDGET_VALUE;
        user_total_consume = 0;
        plan_total_consume = 0;

        plan_budget = 0;
        user_budget = 0;

        budget_exp_framework_info.clear();
        auto_bid_upper_bound = 0;
        orig_auto_bid_upper_bound = 0;
        reset_auto_bid_upper_bound = 0;
        auto_bid_lower_bound = 0;
        orig_auto_bid_lower_bound = 0;
        reset_auto_bid_lower_bound = 0;
        auto_bid_deep_upper_bound = 0;
        orig_auto_bid_deep_upper_bound = 0;
        reset_auto_bid_deep_upper_bound = 0;
        auto_bid_deep_lower_bound = 0;
        orig_auto_bid_deep_lower_bound = 0;
        reset_auto_bid_deep_lower_bound = 0;
        auto_bid_max_charge = 0;
        reset_auto_bid_max_charge = 0;
        is_auto_bid = false;
        autobid_personalized_ratio = 1.0;
        is_cancel_feedback_coe = false;
        cpa_level = 0;
        auto_bid_exp_flow_ratio = 0.0;
        auto_bid_exp_plan_consume = 0;
        auto_bid_recv_exp_status = false;
        is_auto_bid_manual = false;
        is_auto_bid_explore = false;
        //ROI Q
        roiq = 0;
        fl_roiq = 0;
        orig_roiq = 0;
        proq_ori_roiq = 0;
        roi_sortq = 0;
        assistq = 0;
        roi_ltvq = 0;
        roiq_livevideo_deepq = 0;
        fl_roi_sortq = 0;
        ocpc_sort_bid = 0;
        asroiq_type = ASROIQ_DEFAULT_TYPE;
        is_need_roi_sortq = false;
        favor_tag = 0;
        favor_bidratio = 1.0;
        roiq_game = 0;
        ocpc_truncate = false;
        ocpc_pricesort_score = 0;
        wconvq = 0;
        avg_roiq = 0;
        roiq_bid_ratio = 1.0;
        roiq_thrd = 0;
        avg_wconvq = 0;
        storeroiq = 0;
        active_storeroiq = 0;
        is_storeroiq_cross_wconvq = 0;
        model_bitmap = 0xfffffffff;
        mixcmd_bitmap = 0x00000000;
        post_roiq = 0;
        roiq_bagging_mode = 0;
        is_roiq_bagging = false;
        ocpc_ori_price = 0;
        ocpc_exp_tag = 0;
        is_ocpc_deep = false;
        is_ocpc_deep_mt = false;
        deep_ocpc_status = 0;
        roi_ratio = 0;
        use_roi = 0;
        roi_ocpc_bid = 0;
        post_sum_pay = 0;
        post_trans_num = 0;
        ocpc_deep_from = 0;
        ocpc_target_deep_cvr = 0;
        is_realtime_location = false;
        vertical_video_horizon_media_mingshi = false;
        is_pa_prod_vv2h = false;
        mock_cvrq = 0;
        mock_time_level = 0;
        winq = 0;
        winq_param2 = 0;
        max_winq = 0;
        winq_stra = 0;
        winq_base = 0;
        winq_info.clear();
        winq_stra_profit.clear();
        coef_winq.clear();
        winq_list.clear();
        winq_survival_model_res.clear();
        left_cpm = 0;
        right_cpm = 0;
        center_cpm = 0;
        extra_max_ratio = 1.0;
        deeproiq = 0;
        remain_deeproiq = 0;
        delay_deeproiq = 0;
        ori_deeproiq = 0;
        logit_delta_deeproiq = 0;
        logit_delta_roiq = 0;
        remarketq = 0;
        bsdeeproiq_value = 0;
        installed_remark = 0;
        bes_antiq = 0;
        get_bes_antiq_strategy_info = false;
        bes_antiq_thr1 = 0;
        bes_antiq_thr2 = 0;
        bes_antiq_bid_ratio = 1.0;
        bes_antiq_slope = 0.0;
        bes_antiq_ratio_min = 0.0;
        bes_antiq_ratio_max = 1.0;
        get_bes_vvq_strategy_info = false;
        bes_vvq_thr1 = 0;
        bes_vvq_thr2 = 0;
        bes_vvq_bid_ratio = 1.0;
        bes_vvq_slope1 = 0.0;
        bes_vvq_slope2 = 0.0;
        bes_vvq_ratio_min = 0.0;
        bes_vvq_ratio_max = 2.0;
        bes_vvq_roiq_thr = 0;
        bes_raw_deeproiq = 0;
        bes_deeproiq_thr = 0;
        bs_dislikeq = 0;
        gbdt_deeproiq_fea_value_map.clear();
        ocpc_deep_bid_ratio = 1.0;
        deep_trans_type = 0;
        remain_deep_trans_type = 0;
        remarket_deep_trans_type = 0;
        remain_cpa = 0;
        remain_bag_weight = 0.0;
        mapped_deep_trans_type = 0;
        deep_trade_id = 0;
        ocpc_his_deeproiq = 0;
        ocpc_his_deep_click = 0;
        ocpc_his_deep_trans = 0;
        deep_ocpc_bid = 0;
        ocpc_trans_id = 0;
        is_deep_bid = 0;
        loser_bid = 0;
        ocpc_deep_ad_pk_ratio = 1.0;
        ocpc_deep_ad_thr_max = 1.0;
        ocpc_deep_ad_thr_min = 1.0;
        ocpc_deep_ad_bid_coef = false;
        shallow_bid = 0;
        deep_bid = 0;
        ocpc_deep_bid_weight = 0.0;
        ocpc_deep_cmatch_coef = 1.0;
        ocpc_deep_ad_coef = 1.0;
        ocpc_deep_ad_coef_pre = 1.0;
        ocpc_deepcoef_pre_get = false;
        is_ocpc_deep_adjust = 0;
        need_reshow = false;
        is_reshow_bid_adjust = false;
        is_new_adv = false;
        new_adv_flag = false;
        is_valid_minbid_ratio = 0;
        is_valid_mincpm_ratio = 0;
        is_valid_minctr_ratio = 0;
        gbdt_roiq = 0;
        ctcvrq_value = 0;
        ctcvrq_ocpc_bid_ratio = 1.0;
        is_ctcvrq_for_bid = false;
        bid_ctcvrq = 0;
        predict_trans_type = 0;
        ori_gbdt_roiq = 0;
        ori_gbdt_scvrq = 0;
        gbdt_scvrq = 0;
        coec_click = 0;
        coec_trans = 0;
        gbdt_scvrq_fea_value_map.clear();
        convq_bid_ratio = 1.0;
        ecpc_bid_ratio = 1.0;
        is_ocpc_click_bid = 0;
        is_hit_avg_convq_dict = 0;
        is_isite_flag = 0;
        ocpc_click_mode = OCPC_CLICK_MODE_NONE;
        ocpc_click_mt_cut_price_bid = 0;

        pricesortq_pos_bias = 0;
        ctrq_pos_bias = 0;
        ctrq_pos_bias_decay_pricing = 1.0;
        ctrq_pos_bias_rank = 1.0;
        ctrq_pos_bias_rank_cpc = 1.0;

        dynamic_vcg_adv_info.clear();
        adv_url_wildcard_map.clear();
        tax_kfield_info[0] = '\0';
        tax_detail_json.clear();

        trade_id = 0;

        minbid_ratio = 1;
        mincpm_ratio = 1;
        ctr_thr_ratio = 1;
        cpm_thr_ratio = 1;

        ctrq_correc_ratio_vec.clear();
        ctrq_correc_ratio = 1;

        flow_status = 0;
        browse_status = 0;
        is_unbiased_flow = 0;
        video_price_ratio = 1.0;
        is_cpv_mode = 0;
        is_video_idea_exp = 0;
        cpv_android_version = "";
        cpv_ios_version = "";
        crowds_source = 0;
        andersen_status = 0;
        andersen_cover = 0;
        andersen_mt_id = 0;
        andersen_image_source.clear();
        andersen_selfimg_edit_mode = 0;
        selfimg_edit_imgurls.clear();
        andersen_image_source_mask = 0;
        open_flag = 0;
        business_tag.clear();
        andersen_selfimg_select_cover = 0;
        tit_t = 0;
        tit_id = 0;
        smart_title_info.clear();
        poster_ext_url.clear();
        bottom_pic.clear();
        cover_tag = 1;
        width_heigth_ratio = 0.0;
        right_margin_ratio = 0.0;
        start_clip_ratio = 0.0;
        end_clip_ratio = 0.0;
        poster_ext_csid = 0;
        cpm_transfer = 0;
        cpm_adv_ctr_thr_ratio = 1.0;
        cpm_adv_mincpm_ratio = 1.0;
        _ad_vec.clear();
        user_ad_relevance = 0.0;
        page_ad_vec.clear();
        material_vec.clear();
        material_status = 0;
        material.clear();
        material_key.clear();
        need_req_mt_xbox = false;
        all_tag_relevance.clear();
        paragraph_tag_relevance.clear();
        rigq = 0;
        tag_ad_relevance = 0.0;
        rigq_mincpm_thr = 0.0;
        ori_ubmq = 0;
        ubmq = 0;

        ad_cpm = 0;
        ori_ad_cpm = 0;
        bes_ori_ad_cpm = 0;
        before_ee_adcpm = 0.0;
        ad_pic_width = 0;
        ad_pic_height = 0;

        prog_pic_width = 0;
        prog_pic_height = 0;

        ocpm_level = 0;

        cpm_unitid_type = 0;
        cpm_unitid_type_ctr_thr_ratio = 1.0;
        cpm_unitid_type_cpm_thr_ratio = 1.0;
        exposure_url.clear();
        charge_mode = 0;
        cali_price_q = 0;

        closeq = 0;
        orig_closeq = 0;
        eplayq = 0;
        default_eplayq = 0;
        is_need_eplayq = false;
        pre_eplayq_cond = false;
        duration = 0;
        ori_eplay_convq = 0;
        is_need_eplay_convq = false;
        is_need_vertical_eplay_convq = false;
        ceplayq = 0;
        ori_ceplayq = 0;
        media_name.clear();
        media_category = 0;
        last_ad_ideaid_ctrq_ratio = 1.0;
        eplayq_loss_cpm_delta = 0.0;

        pic_csid.clear();
        pic_csid64.clear();

        userid_category = 0;
        userid_category_cpm_mincpm_ratio = 1.0;

        max_jaccard_score = -1;
        avg_jaccard_score = -1;
        max_simq_score = -1;
        avg_simq_score = -1;
        ideaid_created_time = 0;
        unitid_created_time = 0;
        if (g_switches_on(no_parse_pamixer_res_diff)) {
            intent_package_info.clear();
            intent_keywords_info.clear();
            intent_info.clear();
            pa_intent_keywords_info.clear();
        }
        e2e_ctcvrq = 0;
        orig_e2e_ctcvrq = 0;
        e2e_cvrq = 0;
        orig_e2e_cvrq = 0;
        e2e_ctrq = 0;
        orig_e2e_ctrq = 0;

        orig_credit_shallow_cvrq = 0;
        credit_shallow_cvrq = 0;
        orig_credit_deep_cvrq = 0;
        credit_deep_cvrq = 0;

        memset(grade_q_list, 0, sizeof(grade_q_list));
        grade_realtime_value = 0.0;
        grade_assist_ratio = 0.0;

        feedroiq_labelmodel_convertq = 0;
        orig_feedroiq_labelmodel_convertq = 0;
        feedroiq_labelmodel_delayq = 0;
        orig_feedroiq_labelmodel_delayq = 0;
        orig_feedroiq_labelmodel_roiq = 0;
        feedroiq_labelmodel_roiq = 0;

        slot_miss_to_int = 0;
        slot_cvm_info_list.clear();
        xbox_miss_ratio = 0.0;

        scvr = 0;
        ori_scvr = 0;

        entity_csid64.clear();
        entity_item_list.clear();
        interest_item_list.clear();
        feed_ad_entity_tag.clear();
        feed_ad_entity_sign = 0;
        
        target_type = 0; 

        ocpm_roiq = 0;
        orig_ocpm_roiq = 0;
        ocpm_asq = 0;
        orig_ocpm_asq = 0;

        request_dynamic_ads_idx = 0;
        dynamic_ad = 0;
        dynamic_ad_image_source = 0;
        is_need_self_material = false;
        has_video_frame_material = false;
        has_edit_img_material = false;
        is_get_bs_mtq = false;
        rec_videoid.clear();
        dynamic_ads_list.clear();
        self_material_list.clear();
        recommend_material_list.clear();
        prog_material_list.clear();
        prog_titlesign_list.clear();
        prog_selected_materials.clear();
        single_element_list.clear();

        content_idea_title_vec.clear();
        content_idea_title_sign_vec.clear();
        content_idea_title.clear();
        wuliao_strategy_ver.clear();
        is_content_idea = false;
        has_content_material = false;
        usq_qleft_cate_v2 = "-";
        csid64 = "-";
        historical_display = 0;
        next_req_time = 0;
        animation_switch = 2;//默认从 A->B 动画效果
        idea_src_id = 0;
        feed_mt_trans_tag = 0;
        trans_material_list.clear();
        rrate = 1.0;

        is_cache = false;
        is_rta_use_cache = false;
        is_bes_cold_boot_rank_first = false;
        is_author_ad_integrate_ads = false; 
        is_selected_feedback_unit = false;

        bes_coldboot_tag = 0;    
        refresh_cpm_decay_factor = 1.0;

        is_bes_cpmdelta_support_rank_first = false;
        is_low_bid_bsroiq_replace_asroiq = false;
        bes_low_roiq_bid = 0;
        bes_low_bid_threshold = 0;
        bes_low_bid_upper_bound = 0;
        bes_low_bid_ratio = 1.0;

        /****** bes 计费字段 ******/
        ocpm_mincpm = 0;

        /****** bes mvp相关字段 ******/
        bes_near_under_cpm = 0;
        bes_mvp_cost_flag = false;
        bes_mvp_bid_delta_limit_ratio = 0.0;
        bes_mvp_bid_delta_limit = 0;
        bes_mvp_fillback_bid_delta_limit = 0;

        bes_near_push_cpm = 0;
        bes_mvp_save_flag = false;
        bes_mvp_save_ratio1 = 0.0;
        bes_mvp_save_ratio2 = 0.0;
        bes_mvp_save_ratio = 0.0;
        bes_mvp_price_ratio = 0.0;
        user_bank = 0;
        bes_mvp_tu_ratio = 0.0;
        tu_bank = 0;

        // 后续废弃
        is_bes_mvp = false; 
        bes_mvp_budget = 0;
        bes_mvp_price = 0;
        bes_mvp_under_ratio = 0.0;
        bes_mvp_push_ratio = 0.0;

        /****** 综合排序相关字段 ******/
        bes_unify_rank.clear();
        
        recallq = 1000000;

        /****** bes 扶持相关字段 ******/
        // bes boost扶持通道
        bes_boost_info.clear();
        bs_assistq_qvalue = 0;
        bs_assistq_model_id = 0;
        bs_assistq_valid = false;
        price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;
        price_adjust_mode_for_nar = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;

        bes_app_install = 0;
        bes_app_install_bid_ratio = 1.0;
        rta_bid_ratio = 1.0;
        bes_rta_adjust_ratio = 1.0;
        is_need_rta_adjust = false;

        // 拆分扶持通道的标记
        is_need_strong_support = false; // bes强扶持标记
        is_need_cpm_support = false; // bes cpm弱扶持
        bes_support_type = BES_NO_SUPPORT; // bes扶持通道(枚举)
        bes_support_type_new = BES_SUPPORT_NO; // bes扶持通道(按位枚举)
        
        // 强扶持/弱扶持标记字段
        is_bes_rank_first = false; // bes第一位广告
        is_bes_support_select = false; // bes扶持广告的选择
        is_bes_support_rank_first = false; // bes扶持广告扶持成功
        bes_support_fillback_rank = 0; // bes补余扶持rank(默认0, 如有效则大于0) 
        
        // 扶持后用于排查得到字段(不限于冷启动扶持)
        coldboot_ori_bid = 0; // 扶持前原始bid
        coldboot_ori_price = 0; // 扶持前原始price
        coldboot_ori_ctrq = 0;  // 扶持前原始ctrq
        coldboot_ori_multarget_pricesort_score = 0.0; // 扶持前原始multarget_pricesort_score
        coldboot_ori_pricesort_q = 0; // 扶持前原始pricesort_q
        coldboot_ori_gsp_score = 0.0; // 扶持前原始gsp_score
        coldboot_ori_ad_cpm = 0;  // 扶持前原始ad_cpm
        coldboot_ori_adcpm_ratio = 0.0; // 扶持前原始报价系数
        coldboot_ori_price_ratio = 0.0; // 扶持前原始计费打折系数

        live_ads_cpm_thr_ratio = 0.0;
        live_ads_minbid_ratio = 0.0;
        live_ads_ctr_thr_ratio = 0.0;
        hit_liveads_support_dict = false;

        ecom_cpc_cpm_thr_ratio = 0.0;
        ecom_cpc_minbid_ratio = 0.0;
        ecom_cpc_ctr_thr_ratio = 0.0;
        hit_ecom_cpc_support_dict = false;

        // 竞败扶持相关
        compet_effect = 0;   // 竞败扶持是否生效

        // 排序相关
        bes_support_cpm_a = 1.0; // bes扶持机制-排序扶持-a系数
        bes_support_cpm_b = 0; // bes扶持机制-排序扶持-b系数
        bes_cpm_delta = 0; // 老逻辑-bes cpm弱扶持的delta_cpm; 新逻辑-bes_cpm_delta = (a-1) * 排序cpm + b;
        bes_support_sort_cpm = 0.0; // sort_cpm = 排序cpm + bes_cpm_delta
        bes_support_under_cpm = 0.0; // 流量底价
        is_bes_under_cpm_adv = false; // 是否是流量底价广告

        is_cache_take_onlineq = false; // cache截断使用的广告
        cache_trunc_info_str.clear();

        mt_comp_level = 0;
        mt_comp_ad_cpm_ratio = 1.0;
        mt_comp_price_ratio = 1.0;
        explore_ratio = 1.0; 
        persuit_comp_level = 0;
        mt_comp_level_tmp = 0;
        mt_comp_orig_ctrq = 0;
        mt_comp_exit_status = 0;
        bes_effective_interaction = 0;
        bes_effective_interaction_time = 0;
        enable_effective_interaction_ctrq = false;
        enable_effective_interaction_mock_cvrq = false;
        effective_interaction_time_series.clear();
        effective_clk_defence_time.clear();
        bes_effective_q_tag = 0;
        effective_clk_defence_type = 0;
        allow_shows_interaction = false;
        roiq_bucket = 0;
        trigger_level = 0;
        compet_level = 0;
        max_compet_ratio = 1.0;

        is_eshow_freq_control = 0;
        bid_trace = 0;
        is_bid_traced = false;
        ad_cpm_ratio_trace = 1.0;
        is_ad_cpm_ratio_traced = false;
        ad_cpm_virtual = 0;

        // bidding专项扶持
        ee_fc_label = 0;        // 探量标识
        ee_ratio = 0.0;         // 分成后高报ratio
        ori_fc_ratio = 0.0;     // 原分成系数
        ori_ee_fc_adcpm = 0;    // 原分成后报价
        ee_fc_ratio = 0.0;      // 扶持后分成系数
        ee_fc_adcpm = 0;        // 扶持分成后报价
        ctr_ee_ratio = 1.0;     // ctr分桶ee_ratioo
        target_ecpm = 0;        // 锚定ecpm
        ee_fc_ratio_min = 0.0;  // ee_fc_ratio最小值
        hit_raise_maxbid_flag = false; // 是否被词表命中，提升bid上截断

        accelerate_type = 0;

        // 计费相关
        bes_support_price_ratio = 1.0; // 扶持计费打折系数

        // 报价策略系数
        bes_adx_strategy_ratio = 1.0; 
        bes_adx_target_ratio = 0.0;
        adx_adcpm_info.clear();
        adx_adcpm_bucket_list.clear();
        adcpm_divid_info.clear();
        adcpm_vivo_info.clear();

        ctrq_cal_comp_level_weight_map.clear();

        // 计费串生成相关
        rcv_name_to_pass_through.clear();

        // 报价相关
        bes_support_top1_ratio1 = 1.0; // 报价修正系数1 修正底价与原top1的gap
        bes_support_top1_ratio2 = 1.0; // 报价修正系数2 修正计费打折的gap
        bes_support_top1_ratio3 = 1.0; 
        bes_support_adcpm_ratio = 1.0; // 报价修正系数3-额外补充的报价系数

        // 扶持损失
        bes_coldboot_id = 0; //联盟冷启动广告id
        bes_cold_boot_cpm_decay = 0; // cpm扶持损失 仅包含冷启动广告)
        bes_support_cpm_decay = 0; // cpm扶持损失(全部扶持广告)
        /****** bes 扶持相关字段 ******/

        compet_info_simu.clear(); // bes 竞败数据扶持生效信息
        is_cache_rank_first = false; // bes cache原始广告队列第一位广告
        is_cache_select_first = false; // bes cache多样性随机筛选第一位广告

        is_profit_rank_first = false; // profit promotion原始广告队列第一位广告
        is_profit_select_first = false; // profit promotion广告队列第二位广告满足条件替换第一位广告

        bes_match_scene_before_bid = 0;      // 流量匹配预算计算前bid
        bes_match_scene_bid_ratio = 1.0;     // 流量匹配预算打折系数

        // media feature
        
        clk_csid_as_tags = "-";
        clk_csid_vs_tags = "-";
        clk_vid_as_tags = "-";
        clk_vid_vs_tags = "-";

        trade2_playtime_list.clear();
        brand_playtime_list.clear();

        eplay_ideaid_coec = "-";
        eplay_unitid_coec = "-";
        
        conv_csid_as_tags = "-";
        conv_csid_vs_tags = "-";
        conv_vid_as_tags = "-";
        conv_vid_vs_tags = "-";
 
        conv_csid_as_coec = "-";
        conv_csid_vs_coec = "-";
        conv_vid_as_coec = "-";
        conv_vid_vs_coec = "-";

        common_videoid = "-";
        
        roiq_unitid_coec = "-";
        roiq_userid_coec = "-";
        roiq_brand_coec = "-";

        unitid_history_cvr_vec.clear();

        spu_id = "-";
        spu_price = "-";
        spu_product_name = "-";
        
        // idmapping
        roiq_idmapping_status = false;
        roiq_idmapping_tag = 0;
        mp_userid = 0;
        mp_planid = 0;
        mp_unitid = 0;
        mp_ideaid = 0;
        mp_transid = 0;
        mp_mtid = 0;
        mp_brand = "-";
        mp_title = "-";
        mp_transtype = 0;
        mp_deeptranstype = 0;
        
        bd_vid_for_clickid = "-";
        
        user_ctrq_adjust_ratio = 1.0;
        user_ocpc_bid_adjust_ratio = 1.0;
        is_need_user_qratio_adjust = false;

        // image info
        text_score = "-";
        table_score = "-";
        screen_score = "-";
        card_score = "-";
        doctor_score = "-";
        board_score = "-";
        disgust_score = "-";
        qr_score = "-";
        pure_score = "-";
        college_score = "-";
        face_number = "-";
        ocr_content = "-";
        ocr_ratio = "-";
        ocr_filter = "-";
        aesthetic_score = "-";
        sharpness_score = "-";
        class_4wtop1 = "-";
        class_4wtop2 = "-";
        class_4wtop3 = "-";
        class_970top1 = "-";
        class_970top2 = "-";
        class_970top3 = "-";
        class_4wtop1_id = "-";
        class_4wtop2_id = "-";
        class_4wtop3_id = "-";
        class_970top1_id = "-";
        class_970top2_id = "-";
        class_970top3_id = "-";
        csid64_richmedia_info_map.clear();
        live_room.clear();
        is_live_room_ad = false;
        is_liveroom_to_new_style = false;
        live_room_id_replace = "";

        bes_zhitou_dev.clear();

        multarget_pricesort_score_video_split = 0;

        poster_replace_type = 0;

        video_support_coe = 1.0;

        union_eplayq_ratio = 1.0;
        union_aid_trade_ratio = 1.0;
        union_video_quality_score_ratio = 1.0;
        union_video_adjust_ratio = 1.0;
        feed_mt_trans_aeid = "-";

        is_rebate_adv = false;
        rebate_method = 0;
        rebate_proportion = 0.0;

        store_list.clear();
        store_page_list.clear();
        is_pa_refactor = false;
        is_store_refactor = false;
        is_valid_pastore = false;
        filter_reason = 0;
        filter_message = "";
        trigger_channel = feed::UNKNOWN_TRIGGER;
        is_feedas_ocpc = false;
        is_conf_ocpc = false;
        native_trans_from = 0;
        pricing_model = feed::CPC;
        pa_idea_info.clear();
        pa_bs_info.clear();
        store_idea_info.clear();

        pa_is_from_adv = false;

        ecom_cpc_need_price_adjust = false;
        ecom_cpc_price_ratio = 1.0;
        ecom_cpc_max_price_bid_ratio = 1.0;
        ecom_cpc_min_price_bid_ratio = 0.0; 

        k12flq = 0;
        is_k12flq_ad = false;

        need_deliver_k12fl_expinfo = false;
        need_deliver_keid = false;
        keid = "0";

        k12fl_roiq_ratio = 1.0f;
        k12fl_his_avg_q = 0;

        assistq_bid_ratio = 1.0f;
        assistq_his_avg_q = 0;

        roi_ltvq_his_avg_q = 0;

        transtype_roiq_ratio = 1.0f;
        ctrq_ecpc_bid_ratio = 1.0f;

        slideq = 0;
        slideq_ratio = 1.0;
        slideq_ueloss = 0;

        // vc cvrq
        vc_cvrq = 0;
        vc_ctrq = 0;

        // assist_q
        for (int i = 0; i < ASSISTQ_VALUE_SIZE; ++i) {
            assistq_value[i].clear();
            assistq_predictor_type[i] = ASSISTQ_DATA_PREPARE_ONLINE_PREDICTOR;
        }
        // anti_q
        for (int i = 0; i < ANTIQ_VALUE_SIZE; ++i) {
            antiq_value[i].clear();
            antiq_predictor_type[i] = ASSISTQ_DATA_PREPARE_ONLINE_PREDICTOR;
        }
        // vv_q
        for (int i = 0; i < VVQ_VALUE_SIZE; ++i) {
            vvq_value[i].clear();
            vvq_predictor_type[i] = ASSISTQ_DATA_PREPARE_ONLINE_PREDICTOR;
        }
        cur_assistq_type = -1;
        cur_antiq_type = -1;
        cur_vvq_type = -1;
        assistq_req_tag_modelid = 0;
        assistq_req_tag_modelversion = 0;
        assistq_resp_tag = 0;
        is_bid_ratio_with_assistq = false;
        gsp_score_without_assist = 0.0;
        price_cpm = 0.0;

        dxd_product_id = "";
        dxd_ori_product_id = "";
        dxd_floating_price = 0.0;
        dxd_floating_icon = "";
        dxd_floating_origin_price = 0.0;
        dxd_floating_title = "";
        dxd_floating_button_url = "";
        dxd_floating_detail_url = "";
        dxd_floating_subtitle = "";
        dxd_floating_taglist = "";
        dxd_support_pay_type = "";
        is_dxd_order_opt_whitelist = false;
        is_hit_dxd_order_opt = false;
        dxd_model_stage_level = 0;
        dxd_spuid = "";

        show_sequence = 0;
        click_sequence = 0;
        conv_sequence = 0;
        entity_eshow_sequence = 0;
        entity_click_sequence = 0;
        entity_conv_sequence = 0;
        brand_eshow_sequence = 0;
        brand_click_sequence = 0;
        brand_conv_sequence = 0;

        realtime_subject_eshow_sequence = 0;
        realtime_subject_click_sequence = 0;
        realtime_entity_eshow_sequence = 0;
        realtime_entity_click_sequence = 0;
        realtime_brand_eshow_sequence = 0;
        realtime_brand_click_sequence = 0;

        title_mmdict_cluster_stat.clear();
        title_mmdict_first_cluster_stat.clear();
        title_mmdict_second_cluster_stat.clear();
        title_mmdict_third_cluster_stat.clear();
        title_mmdict_fourth_cluster_stat.clear();
        url_mmdict_cluster_stat.clear();
        url_mmdict_first_cluster_stat.clear();
        url_mmdict_second_cluster_stat.clear();
        url_mmdict_third_cluster_stat.clear();
        url_mmdict_fourth_cluster_stat.clear();
        title_url_mmdict_cluster_stat.clear();

        is_novel_webp_ad = false;
        player_webp_url.clear();
        poster_webp_url.clear();
        add_webp_xbox_key_success = false;
        req_webp_xbox_key.clear();

        add_style_opti_ctrq_xbox_key_success = false;
        template_id_list.clear();
        legal_plugin_list.clear();
        slot_id_list.clear();
        plugin_id_list.clear();
        plugin_param_list.clear();
        legal_param_list.clear();
        style_optimization_template_res.clear();
        PROTOBUF_CLEAR(feed::tianlu::TemplateOptimizeResult, style_optimization_res);
        style_optizization_from_xbox = false;
        style_optimizaiton_result_from_bs = 0;
        is_get_style_optimizaiton_result_from_bs = false;

        plan_open_flag = 0;
        task_duration = 0;
        bstype = 0;

        is_crowd_bid = false;
        bid_before_crowd = 0;
        deep_bid_before_crowd = 0;
        is_auto_bid_banned = false;
        source_crowd_tag = 0;
        crowd_rule_tid = 0;
        crowd_rule_ocpc_bid = 0;
        crowd_rule_deep_ocpc_bid = 0;
        crowd_rule_ocpc_bid_ratio = 0.0;
        crowd_bid_upper = 0; 
        crowd_bid_lower = 0;
        crowd_deep_bid_upper = 0; 
        crowd_deep_bid_lower = 0;
        gesture_lottie_type = 1;

        assistq_score = 0.0;
        assistq_score_model_id = -1;
        multarget_score = 0;

        boost_top_ad_cpm = 0;
        boost_top_ad_cpm_ratio = 1.0;

        retreat_trade_adcpm_support = 0;
        userid_trade_tag = 0;
        retreat_trade_adcpm_limit = 1.0f;

        proxy_assistq_info.clear();
        index_assistq_info.clear();

        need_apply_assistq_strategy = false;

        is_recall_from_minbid_filter = false;

        matched_term_2day_bes.clear();
        matched_term_7day_bes.clear();
        matched_term_14day_bes.clear();
        matched_term_30day_bes.clear();
        matched_term_2day_mtj.clear();
        matched_term_7day_mtj.clear();
        matched_term_14day_mtj.clear();
        matched_term_30day_mtj.clear();

        game_category.clear();
        ad_entity_category.clear();
        dxd_prod_cate1.clear();
        dxd_prod_cate2.clear();
        dxd_prod_name.clear();
        dxd_has_discounts.clear();
        dxd_prod_price.clear();
        seller_name.clear();
        shop_name.clear();
        prod_brand.clear();
        ads_entity.clear();
        ads_cate.clear();
        app_pair_sniff_pos.clear();
        app_pair_sniff_neg.clear();
        app_pair_visit_pos.clear();
        app_pair_visit_neg.clear();
        app_pair_active_pos.clear();
        app_pair_active_neg.clear();

        image_entity.clear();
        image_category_2rd.clear();
        image_category_3rd.clear();
        ocr_filter_text.clear();
        ocr_raw_text.clear();

        PROTOBUF_CLEAR(feed::GlobalBidAdjustment, global_bid_adjustment);

        lift_budget_id = 0;
        lift_budget = 0;
        lift_start_time = 0;
        one_click_lift_pid_ratio = 0.0f;
        is_enter_one_click_lift = false;
        is_one_click_lift_consume = false;
        one_click_lift_personalized_ratio = 0.0f;
        one_click_lift_ratio = 0.0f;
        one_click_lift_reference_ratio = 0.0f;
        one_click_lift_consume_ratio = 0.0f;
        mt_pt = MT_PT_DFT;
        first_appear_time_of_lift = 0;
        one_click_lift_compatible_status = false;

        is_being_inherited = false;
        is_inherit_ctrq_black = false;
        is_inherit_coe_white = false;
        unit_ids_inherited_from.clear();
        inheritor_state = feed::INHERITOR_STATE_NONE;
        bound_adv_being_inherited = nullptr;
        final_unit_id_inherited_from = 0;
        inherit_unitid_child = 0;
        inherit_status = 0;
        is_monitor_url_blacklist = false;
        search_id.clear();
    }

    // 用于get_model_id时修改状态
    void update_assistq_req_tag_modelid(int32_t cur_tag) {
		assistq_req_tag_modelid |= cur_tag;
	}

    void update_assistq_req_tag_modelversion(int32_t cur_tag) {
		assistq_req_tag_modelversion |= cur_tag;
	}
};

struct adv_list_t {
private:

    const char* _name;
    size_t _size;

// ====为了防止as中各种操作adv_item空指针导致的core，这里不再暴露adv_item=========
// ====只允许用迭代器来访问=====
    std::list<advt_data_t*> adv_item;

public:

    adv_list_t(const char* name) : _name(name), _size(0) {
    }

    typedef std::list<advt_data_t*>::iterator iterator;
    typedef std::list<advt_data_t*>::const_iterator const_iterator;

    inline iterator begin() {
        return adv_item.begin();
    }
    inline const_iterator begin() const {
        return adv_item.begin();
    }

    inline iterator end() {
        return adv_item.end();
    }
    inline const_iterator end() const {
        return adv_item.end();
    }

    inline void insert_front_adv(advt_data_t* p_adv_item) {
        if (p_adv_item == NULL) {
            CFATAL_LOG("insert NULL to adv_list[%s]",
                    _name);
            return;
        }
        adv_item.insert(adv_item.begin(), p_adv_item);
        ++_size;
    }
    
    inline void insert_adv_pos(iterator position, advt_data_t* p_adv_item) {
        if (p_adv_item == NULL) {
            CFATAL_LOG("insert NULL to adv_list[%s]",
                    _name);
            return;
        }
        adv_item.insert(position, p_adv_item);
        ++_size;
    }

    inline void insert_adv(advt_data_t* p_adv_item) {
        if (p_adv_item == NULL) {
            CFATAL_LOG("insert NULL to adv_list[%s]",
                    _name);
            return;
        }
        adv_item.push_back(p_adv_item);
        ++_size;
    }
    
    inline void insert_advlist(iterator position, const adv_list_t* advlist) {
        if (NULL == advlist) {
            CFATAL_LOG("adv_list[%s].append failed, o_advlist is NULL.",
                    _name);
            return ;
        }
        if (advlist->size() > 0) {
            adv_item.insert(position, advlist->begin(), advlist->end());
            _size += advlist->size();
        }
    }

    inline iterator remove_adv(iterator position) {
        if (_size == 0) {
           if (adv_item.size() == 0) {
               CDEBUG_LOG("adv_list size is zero, can't not delete");
           } else {
               CFATAL_LOG("something is wrong, _size is zero,but adv_item.size[%u]", adv_item.size());
           }
           return adv_item.end();
        }
        --_size;
        CDEBUG_LOG("remove adv[%lu]", (*position)->idea_id);
        return adv_item.erase(position);
    }

    // must call compact_list after remove_adv_new
    inline void remove_adv_new(iterator position) {
        if (empty()) {
           return;
        }
        if (*position == nullptr) {
            return;
        }
        CDEBUG_LOG("remove adv[%lu]", (*position)->idea_id);
        *position = nullptr;
        // --_size; DO NOT modify _size untill compact_list
    }

    inline iterator delete_adv(iterator position, uint32_t filter_id) {
        if (_size == 0) {
            if (adv_item.size() == 0) {
                CDEBUG_LOG("adv_list size is zero, can't not delete");
            } else {
                CFATAL_LOG("something is wrong, _size is zero,but adv_item.size[%u]", adv_item.size());
            }
            return adv_item.end();
        }
        --_size;
        if (!(*position)->is_filtered_forward) {
            (*position)->filter_id = filter_id;
        }
        CDEBUG_LOG("delete adv[%lu], reason[%d]", (*position)->idea_id, (*position)->filter_id);
        return adv_item.erase(position);
    }

    // must call compact_list after delete_adv_new
    inline void delete_adv_new(iterator position, uint32_t filter_id) {
        if (empty()) {
            return;
        }
        if (*position == nullptr) {
            return;
        }
        if (!(*position)->is_filtered_forward) {
            (*position)->filter_id = filter_id;
        }
        CDEBUG_LOG("delete adv[%lu], reason[%d]", (*position)->idea_id, (*position)->filter_id);
        *position = nullptr;
        // --_size; DO NOT modify _size untill compact_list
    }

    inline void compact_list() {
        if (empty()) {
            return;
        }
        iterator iter = begin();
        size_t new_size = 0;
        while (iter != end()) {
            if (*iter == nullptr) {
                iter = adv_item.erase(iter);
                continue;
            }
            new_size++;
            iter++;
        }
        _size = new_size;
    }

    inline int size() const {
        return _size;
    }

    inline bool empty() const {
        return _size == 0;
    }

    // 注意千万不要保存迭代器并在sort之后再引用！！
    template <class Comparator>
    int sort(Comparator comp) {
        if (empty()) {
            return 0;
        }

        std::vector<advt_data_t*> adv_vector;
        std::copy(begin(), end(), std::back_inserter(adv_vector));
        std::sort(adv_vector.begin(), adv_vector.end(), comp);
        clear();
        std::copy(adv_vector.begin(), adv_vector.end(), std::back_inserter(adv_item));
        _size = adv_vector.size();

        return 0;
    }
   
    // 注意千万不要保存迭代器并在shuffle之后再引用！！
    int shuffle() {
        if (empty()) {
            return 0;
        }

        std::vector<advt_data_t*> adv_vector;
        std::copy(begin(), end(), std::back_inserter(adv_vector));
        std::random_shuffle(adv_vector.begin(), adv_vector.end());
        clear();
        std::copy(adv_vector.begin(), adv_vector.end(), std::back_inserter(adv_item));
        _size = adv_vector.size();

        return 0;
    }

    //之所以append_advlist设计成o(n)的，而不用splice，
    //是因为splice之后，被append的advlist可能还会使用；
    inline void append_advlist(const adv_list_t* advlist) {
        if (NULL == advlist) {
            CFATAL_LOG("adv_list[%s].append failed, o_advlist is NULL.",
                    _name);
            return ;
        }
        const_iterator iter = advlist->begin();
        for (; iter != advlist->end(); ++iter) {
            insert_adv(*iter);
        }
    }
    

    inline void clone(const adv_list_t* advlist) {
        clear();
        append_advlist(advlist);
    }

    inline void print_advlist(const char* msg = NULL) const {
        if (UL_LOG_DEBUG > _el_log_level) {
            // no need to trase advlist
            return;
        }

        if (msg != NULL) {
            CDEBUG_LOG("%s, advlist.size:%lu", msg, _size);
        } else {
            CDEBUG_LOG("advlist.size:%lu", _size);
        }
        const_iterator iter = begin();
        for (; iter != end(); ++iter) {
            (*iter)->print_adv();
        }
    }

    inline void clear() {
        adv_item.clear();
        _size = 0;
    }
};

// ***********************************************
// AdvDataPool, 负责维护申请和释放AdvData
//              非线程safe
// ************************************************
class AdvDataPool {
public:
    AdvDataPool () {
    }

    int initialize(size_t capacity);

    ~AdvDataPool();

    advt_data_t* allocate();
    void recycle();
    advt_data_t* get_deep_copy(advt_data_t* origin_adv);
    uint32_t object_pool_size() {
        return _object_pool.size();
    }

private:

    std::vector<advt_data_t*> _available_pool;
    std::vector<advt_data_t*> _used_pool;
    std::vector<advt_data_t*> _object_pool;
    uint32_t _max_last_allocate_num;
};

// 每个src的结果
struct src_adv_t
{
    src_adv_t() : src_id(0), cmatch(0), src_advlist("src adv_t") {
    }
    inline void clear() {
        src_advlist.clear();
        src_id = 0;
        cmatch = 0;
    }
    inline size_t adv_nums() {
        return src_advlist.size();
    }

    int src_id;
    int cmatch;
    adv_list_t src_advlist;

};

// 所有src的结果
struct src_res_t
{
    src_adv_t src_info[MAX_SRC_NUM];
    size_t src_res_num;

    src_res_t() : src_res_num(0) {

    }

    inline void clear() {
        for (size_t i = 0; i< src_res_num; ++i) {
            src_info[i].clear();
        }
        src_res_num = 0;
    }
};

class StraAdvStatGuard {
public:
    StraAdvStatGuard(bsl::string* log, adv_list_t* alist, char s) : l(log), a(alist), sp(s) {
        if (l && a) {
            l->appendf("%c%d", sp, a->size());
        }
    }

    ~StraAdvStatGuard() {
    }
private:
    bsl::string* l;
    adv_list_t* a;
    char sp;
};


} // namespace feedas
} // namespace feed

namespace base {
template <> 
struct ObjectPoolFreeChunkMaxItem<feed::feedas::advt_data_t> {
    static size_t value() { return 64; }
};
}

#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_ADV_DATA_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
