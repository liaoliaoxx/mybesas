#include "el_string.h"
#include "req_process_module.h"
#include "dyn_switches.yacl.h"
#include "xbox_query_trade.pb.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "data_manager_module.h"
#include "uas_process_module.h"
#include "feedas_utils.h"
#include "chpr_b64_ex.h"
#include "feedas_ubmonitor.h"
#include <im_ipmap.h>
#include "feedas_gflags.h"
#include "feedas_debugpf_api.h"
#include "feedas_dict.h"
#include <time.h>
#include <openssl/rsa.h> 
#include "base/base64.h"
#include "common_data_struct.h"
#include <rapidjson_1.0/document.h>
#include <rapidjson_1.0/writer.h>
#include <rapidjson_1.0/stringbuffer.h>
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"
#include "feedas_lib_md5.h"
#include <boost/foreach.hpp>
#include <xbuiltin/DictV2.h>
#include "tu_bes_level_dict.pb.h"
#include "tu_pamixer_filter_dict.pb.h"
#include "flow_level_dict.pb.h"
#include "simulationlog_cuid_whitelist_dict.pb.h"
#include "simulationlog_imei_whitelist_dict.pb.h"
#include "feedproxy_interface.pb.h"
#include "black_cuid_tag_list_dict.pb.h"
#include "session_ads_id_to_user_id_dict.pb.h"
#include "base/string_splitter.h"
#include "iad_applist_conf.yacl.h"
#include "intentservice_process_module.h"
#include "kaiwu_process_module.h"
#include "lite_kaiwu_tu_dict.pb.h"
#include "litesearch_redis_process_module.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "qimao_tu_priority.pb.h"
#include "tu_dict.pb.h"
#include "bes_tu_to_min_cpm_dict.pb.h"
#include "bes_mincpm_adjust_ratio_dict.pb.h"
#include "iad_app_trade_list_conf.yacl.h"
#include "feedproxy_process_module.h"
#include "tu_cache_blacklist.pb.h"
#include "common_data_struct.h"
#include "bes_third_adx_adcpm_ratio.pb.h"
#include "asp_tools.h"
#include "feedas_dict.h"
#include "feedas_mri_trace.h"
#include "termination_listener.h"
#include "feedas-proto/asp_cmd_def.h"
#include "feedas_bvar.h"
#include <base/strings/string_number_conversions.h>
#include <base/strings/string_util.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/evp.h>
#include "sonar.h"

#define MOD_NAME "ReqProcessModule"

namespace for_ep {
    extern __thread char thread_for_ep_sid[256];
    extern bthread_key_t bthread_for_ep_sid;
}

namespace feed {
namespace feedas {

MODULE_REGISTER(ReqProcessModule);

constexpr int32_t EPVQ_STEP = 10;
constexpr int32_t EPVQ_LEVEL_MAX = 100;
constexpr int32_t EPVQ_DEFAULT = -1;

static const size_t ASPREQ_MAP_LEN = 128;
static const size_t GENERAL_TRANS_MAP_SIZE = 1024;
static const uint32_t Q_FACTOR = 1000000;
static const uint32_t VEC_INIT_SIZE = 2;
static const uint32_t DEFAULT_TROCHI_INDEX = 1000;
const char* WISE_PRINT_DELIM = ";";
const char* WISE_PRINT_DELIM_KV = ":";
const char* WISE_OS_ID_KEY = "wosid";
const char* WISE_PT_ID_KEY = "wpt";
const char* WISE_NETTYPE_KEY = "wnettype";
const char* WISE_GPS_KEY = "gps";
const char* WISE_CUID_KEY = "cuid";
const char* WISE_GPSTAG_KEY = "wgtag";
const char* WISE_PBT = "pbt";
static const char* TIEBA_GENERAL_KEY = "tieba";
static const char* FEEDAS_GENERAL_KEY = "feedas";
const char* WISE_UA_KEY = "ua";
const char* WISE_BROWSER_ID_KEY = "wbwsid";
const char* AD_AUTO_PLAY = "ad_auto_play";
const char* AD_ENABLE_CPV = "ad_enable_cpv";
const char* USER_SOURCE = "user_source";
//屏幕宽度
static const char* WISE_SCREEN_WIDTH = "screenwidth";
//屏幕高度
static const char* WISE_SCREEN_HEIGHT = "screenheight";

static const size_t YACL_CONDITION_BUFFER_LEN = 16;

//openscreen material id
const char* OPENSCREEN_MATERIAL_ID = "ukey";

const char* WISE_USER_ID_KEY = "wuid";
const char* WISE_BROWSER_VER_KEY = "wbwsver";
const char* WISE_PHONE_ID_KEY = "wadptid";
const char* WISE_MOB_SPEED_KEY = "wspeed";
const char* WISE_PHONE_NUM_KEY = "wcallingid";
const char* WISE_OS_VERSION_KEY = "wosver";
static const char* FBWL = "fbwl";
//tieba_info_t
const char* FORUM_ID_KEY = "forum_id";
const char* FORUM_NAME_KEY = "forum_name";
const char* FORUM_DIR_KEY = "forum_dir";
const char* FORUM_SECOND_DIR_KEY = "forum_second_dir";
const char* FORUM_PAGE_NAME_KEY = "page_name";
const char* FORUM_THREAD_TITLE_KEY = "thread_title";
const char* FORUM_IDFA_KEY = "forum_idfa";
const char* FORUM_SDK_VERSION_KEY = "forum_sdk_version";
const char* FORUM_IMEI_KEY = "forum_imei";
const char* CLIENT_IDFA_KEY = "client_idfa";
const char* TIEBA_APP_VERSION_KEY = "app_version";

//tieba_context_info
const char * TIEBA_CONTEXT_TID = "ad_context_tid";
const char * TIEBA_CONTEXT_TITLE = "ad_context_title";
const char * TIEBA_CONTEXT_FNAME = "ad_context_fname";
const char * TIEBA_CONTEXT_ABSTRACT = "ad_context_abstract";
const char * TIEBA_CONTEXT_AUTHOR = "ad_context_author_id";
const char * TIEBA_CONTEXT_VIDEO = "ad_context_video_duration";

//1361 zhidao
const char* ZHIDAO_KEY_WORD = "keyword";
const char* ZHIDAO_TAG = "tag";
const char* ZHIDAO_PAGE_TRADE_ONE = "page_trade1";
const char* ZHIDAO_PAGE_TRADE_TWO = "page_trade2";
const char* ZHIDAO_PRE_QUERY = "pre_query";

//translate cmatch
const char* TRANSLATE_TAG = "translate_tag";

//aiqiyi interest_tag
const char* INTEREST_TAG = "interest_tag";
const char* AQIYI_VIDEO_TAG = "video_tag";

//nov chapter
const char* CHAPTER_NO = "cno";
const char* CHAPTER_TITLE = "chapter_title";
const char* CHAPTER_SIZE = "fontsize";
const char* CHAPTER_SPEED = "pagespeed";
const char* FONTSIZE_LEVEL = "novel_fontSizeLevel";
const char* NOVEL_READBG = "novel_readBg";
const char* NOVEL_BRIGHT_LEVEL = "novel_brightLevel";
const char* NOVEL_LINESPACE= "novel_lineSpace";
const char* NOVEL_FLIPSTYLE = "novel_flipStyle";
const char* NOVEL_SOURCEID = "novel_sourceId";
const char* PV_AGAIN = "pv_again";
const char* NOVEL_DURATION = "novel_duration";
const char* RFMTYPE = "rfmtype";
const char* NEW_CHAPTER_ID = "new_chapter_id";

//feedas
const char* SHOWN_INFO = "feedas_shown_info";
const char* USER_DISLIKE_AD = "user_dislike_ad";
const char* CLIENT_IDFA = "client_idfa";
const char* DEVICE_ID = "device_id";
const char* FB_TIME = "fbtime";
const char* UT_TIME = "sftime";
const char* DEVICE_ID2 = "device_id2";
const char* DEVICE_ID_ENCRYPT_TYPE = "device_id_encrypt_type";//0:plain,1:sh1,2:md5
const char* DEVICE_ID_IS_USE_OAID = "device_id_is_use_oaid";// true or false
const char* DEVICE_ID_TYPE = "device_id_type";//1:IMEI,2:OAID,3:OTHER
const char* CHARGELOG_WI = "wi";
const char* CHARGELOG_FN = "fn";
const char* CHARGELOG_CTK = "ctk";
const char* CHARGELOG_TU = "tu";
const char* CHARGELOG_ADCLASS = "adclass";
const char* CHARGELOG_TM = "tm";
const char* CHARGELOG_ACID = "acid";
const char* CHARGELOG_SDKV = "sdk_v";
const char* CHARGELOG_SSP = "ssp";
const char* CHARGELOG_TD = "td";
const char* CHARGELOG_CH = "ch";
const char* CHARGELOG_NTTP = "nttp";
const char* CHARGELOG_APPSID = "app_sid";
const char* CHARGELOG_ITM = "itm";
const char* REFRESH_STATE = "refresh_state";
const char* REFRESH_COUNT = "refresh_count";
const char* REFRESH_REQ_NUM = "refresh_req_num";
const char* SESSION_REFRESH_NUM = "session_refresh_num";
const char* IS_NEW_USER = "ad_block_flag";
const char* FIRST_CLICK_TIME = "first_click_time";
const char* FEED_LAST_ACTIVE_TIME = "user_active_recent_days";
const char* FEED_ACTIVE_DAY = "user_active_days";
const char* IS_FEED_ASYNC_AD = "feed_async_ad";
const char* MOTION_SCENE = "motion_scene";
const char* MOTION_TS = "motion_ts";
const char* MOTION_MODEL_VER = "motion_model_ver";
const char* PIC_WIDTH = "pic_width";
const char* PIC_HEIGHT = "pic_height";
const char* ACCT = "acct";
const char* DC_CUID = "dc_cuid";
const char* DC_REQ_PKG = "dc_req_pkg";
const char* DEV_TP = "dev_tp";
const char* SN = "sn";
const char* PROD = "prod";
const char* OS_ID_BES = "os_id";
const char* APP_TRADE1 = "app_trade1";
const char* APP_TRADE2 = "app_trade2";
const char* SITE_TRADE = "site_trade";
const char* VERTICAL_SEARCH = "vertical_search";
const char* BES_DEVICE_TYPE = "bes_device_type";
const char* USER_DEVICE_MAC = "mac";
const char* CPC_ANTI_CK = "cpc_anti_ck";
const char* OAID_V = "oaid_v";
const char* IDM_OAID_V = "idm_oaid";
const char* CAID_JSON = "caid";
const char* BES_SCENE = "bes_new_scene";
const char* FRAMEWORK_VER = "framework_ver";//小程序框架包版本
const char* SWAN_GAME_VER = "swan_game_ver";//小游戏框架包版本
const char* CUID_VISIT_MODE = "cmode";
const char* PRIVACY = "privacy_auth"; //小程序隐私授权
const char* BD265_VIDEO_PLAY_SCORE = "ps";
const char* BD265_VIDEO_DEVICE_SCORE = "ds_stc";

// liveroom
static const uint32_t SHOWLIST_MAX_LEN = 4096;
static const char* LIVEROOM_SHOWLIST = "zhibo_show_list";
static const char* LIVEROOM_SHOWLIST_KEY = "zhibo_show_list_pv";
static const char* LIVEROOM_SHOWLIST_ROOMID = "room_id";
static const char* LIVEROOM_SHOWLIST_UID = "author_id";
static const char* LIVEROOM_SHOWLIST_TS = "time_stamp";

// bai_jia_hao
const char* ARTICLE_NID = "nid";
const char* ARTICLE_UPDATE_TIME = "ts";
const char* ARTICLE_TITLE = "title";

static const size_t MAX_SEARCHID_LEN = 128;

//mt whitelist key
static const char* MT_WHITELIST_FILTER = "fc_mt_whitelist";
static const char* QUERY_TRADE_LIST = "query_trade_list";
//click adv info
static const char* CLICKED_ADV_INFO = "source_ad_ext_info";

//mt filter key new
static const char* MT_FILTER_NEW = "fc_mt_filter_new";
//mt whitelist key new
static const char* MT_WHITELIST_FILTER_NEW = "fc_mt_whitelist_new";
//ssp setting key
static const char* SSP_PROTECTION_SETTING = "ssp_protection_setting";

const char* WISE_GPS_DELIM = "%2C";       //gps编码后的分隔符
const char* WISE_GPS_DELIM_KV = "%3A";    //gps编码后的kv分隔符
const char* WISE_GPS_ADDR_KEY = "%22addr%22";
const char* WISE_GPS_CRD_KEY = "%22crd%22";
const char* WISE_GPS_TIMESTAMP = "%22t%22"; // gps编码后的时间字段

//shoubai 经纬度
const char* SHOUBAI_LONGITUDE = "longitude";
const char* SHOUBAI_LATITUDE = "latitude";
const char* SHOUBAI_COORDINATE_TYPE = "coordinate_type";
const char* COORDINATE_TYPE_BD_09 = "bd09mc";
const char* COORDINATE_TYPE_WGS_84 = "wgs84ll";

// afd透传passthrough
const char* PASS_THROUGH = "pass_through";
const char* IS_NAR_SWITCH = "is_nar_switch"; // 是否需要透传nar计费字段到tiptop

//pa deeplink
static const char* APP_PKG_NAME = "app_pkg_name";
static const char* ANDROID_VERSION = "os_version";
static const char* APP_VERSION = "app_version";
static const char* NEWS_TITLE = "title";
static const char* NEWS_CATEGORY = "news_category";
static const char* NEWS_SUB_CATEGORY = "news_sub_category";
static const char* NEWS_ATTENTION = "news_attention";

 // 媒体app的版本，本来应该放在app_version中下发，但是历史原因，真正的app_version没有下发，而当前app_version里面放的是sdk_version
static const char* APP_VER = "app_ver";

// afd透传人群包、app投放列表
static const char* APP_INFO = "appInfo";
static const char* CROWD_STATUS = "crowdStatus";
static const char* CROWD_PACKAGE_IDS = "crowdPackageIds";
static const char* FLOW_PACKAGE_IDS = "flowPkgIds";
static const char* CATEGORY_FIRST = "oppo_cat1";
static const char* CATEGORY_SECOND = "oppo_cat";
static const char* MEDIA_ATTRIBUTE = "media_attribute";
static const char* TRADE_WHITELIST = "trade_whitelist";
static const char* TRADE_BLACKLIST = "trade_blacklist";
static const char* IDEAID_BLACKLIST = "ideaid_blacklist";
static const char* HUAWEI_SEARCH_INFO = "huawei_search_info";
static const char* INCREASE_RATIOS = "increase_ratios";
static const char* BES_HD_CHAPING = "t_act_url";

static const uint32_t REALTIME_APP_IAD_ID_POS_SHIFT = 6;
static const uint64_t REALTIME_APP_IAD_ID_POS_MASK = 0x3F;
const static uint32_t BES_RANDOM_RATIO_MAX = 10000;

//bes media pass info
static const char* BES_ARTI_TITLE = "bes_arti_title";
static const char* BES_ARTI_CATEGORY = "bes_arti_category";
static const char* BES_ARTI_LABEL = "bes_arti_label";
static const char* BES_ARTI_ID = "bes_arti_id";
static const char* BES_ARTI_AUTHOR_ID = "bes_arti_author_id";
static const char* BES_ARTI_SOURCE = "bes_arti_source";
static const char* BES_ARTI_CTNTS_L1 = "bes_arti_ctnts_l1";
static const char* BES_ARTI_CTNTS_L2 = "bes_arti_ctnts_l2";
static const char* BES_ARTI_CHPTR_NUM = "bes_arti_chptr_num";
static const char* BES_ARTI_SERIES_STAT = "bes_arti_series_stat";
static const char* USER_INFO_GENDER = "user_info_gender";
static const char* USER_INFO_FAV_BOOK = "user_info_fav_book";

static const char* ANDROID_ID = "android_id";
static const char* ANDROID_ID_ENCRYPT_TYPE = "android_id_encrypt_type";//0:plain,1:sh1,2:md5

//渠道ID,广告位ID,频道ID
static const char* CP_ID = "cpid";
static const char* PLACE_ID= "place_id";
static const char* CHANNEL_ID = "channel_id";

static const char* VIDEO_TITLE = "video_title";
static const char* VIDEO_FIRST_LEVEL_TRADE = "first_level_trade";
static const char* VIDEO_SECOND_LEVEL_TRADE = "second_level_trade";
static const char* VIDEO_VID = "video_vid";
static const char* VIDEO_TIME_LENGTH = "video_time_length";
static const char* VIDEO_TAG = "tags";
static const char* VIDEO_LP_CHARGE_FLAG = "video_lp_charge_flag";

static const char* NEWS_CATEGORY_TAG = "category_tag";
static const char* NEWS_CATEGORY_ID  = "category_id";

const char* URL_WILDCARD_DEVICE_ID = "{{DEVICE_ID}}";
const char* URL_WILDCARD_DEVICE_ID_TYPE = "{{DEVICE_ID_TYPE}}";
const char* URL_WILDCARD_IDFA = "{{IDFA}}"; // IOS设备标识符
const char* URL_WILDCARD_IMEI = "{{IMEI}}"; // Android设备标识符
const char* URL_WILDCARD_IMEI_MD5 = "{{IMEI_MD5}}"; // Android设备标识符
static const char* URL_WILDCARD_OS = "{{OS}}"; // 操作系统
static const char* URL_WILDCARD_IP = "{{IP}}"; // IP地址
static const char* URL_WILDCARD_IPV6 = "{{IPV6}}"; // IPV6地址
static const char* URL_WILDCARD_TS = "{{TS}}"; // 时间戳(ms)
static const char* URL_WILDCARD_UA = "{{UA}}"; // user_agent
static const char* URL_WILDCARD_EXTERNAL_FLOW_TYPE = "{{EXTERNAL_FLOW_TYPE}}"; // 流量类型,目前通过gid给定
const char* URL_WILDCARD_BAIDU_ID = "{{BAIDU_ID}}"; //baidu id
const char* URL_WILDCARD_CUID = "{{CUID}}"; //mob_cuid
static const char* URL_WILDCARD_OS_VER = "{{OS_VER}}"; //os version
static const char* URL_WILDCARD_CLIENT_IDFA = "{{CLIENT_IDFA}}"; //client idfa
static const char* URL_WILDCARD_ANDROID_VER = "{{ANDROID_VER}}"; //android version
static const char* URL_WILDCARD_APP_VER = "{{APP_VER}}"; //app version
static const char* URL_WILDCARD_CP_ID = "{{CP_ID}}"; //渠道ID
static const char* URL_WILDCARD_CHAN_ID = "{{CHAN_ID}}"; //频道ID
static const char* URL_WILDCARD_SID = "{{SID}}"; //search_id
static const char* URL_WILDCARD_ANDROID_ID = "{{ANDROID_ID}}"; // android id
static const char* URL_WILDCARD_ANDROID_ID_MD5 = "{{ANDROID_ID_MD5}}"; // android id md5
static const char* URL_WILDCARD_PLACE_ID = "{{PLACE_ID}}"; // place id
static const char* URL_WILDCARD_MEDIA_ID = "{{MEDIA_ID}}"; // media_id refers to tu
const char* URL_WILDCARD_USER_DEVICE_MAC_MD5 = "{{MAC_MD5}}";
const char* URL_WILDCARD_NOCOLON_MAC_MD5 = "{{MAC}}";  
const char* URL_WILDCARD_OAID_MD5 = "{{OAID_MD5}}";
const char* URL_WILDCARD_OAID = "{{OAID}}"; 
static const char* URL_WILDCARD_SIZE = "{{SIZE}}";//screen width and height
static const char* MZ_URL_WILDCARD_SIZE = "__SIZE__";
static const char* URL_RTA_EXP = "{{RTA_EXP}}";//rta exp id
static const char* MZ_URL_RTA_EXP = "__RTA_EXP__";
static const char* URL_WILDCARD_MOBILE_MODEL = "{{MODEL}}"; 
static const char* MZ_URL_WILDCARD_MOBILE_MODEL = "__MODEL__"; 

//秒针通配符
static const char* MZ_URL_WILDCARD_UA = "__UA__"; // user_agent
static const char* MZ_URL_WILDCARD_TS = "__TS__"; // 时间戳(ms)
static const char* MZ_URL_WILDCARD_SID = "__SID__"; //search_id
static const char* MZ_URL_WILDCARD_PLACE_ID = "__PLACE_ID__"; // place id
static const char* MZ_URL_WILDCARD_MEDIA_ID = "__MEDIA_ID__"; // media_id refers to tu
static const char* MZ_URL_WILDCARD_EXTERNAL_FLOW_TYPE = "__EXTERNAL_FLOW_TYPE__"; // 流量类型,目前通过gid给定
const char* MZ_URL_WILDCARD_CUID = "__CUID__"; //mob_cuid
static const char* MZ_URL_WILDCARD_CP_ID = "__CP_ID__"; //渠道ID
static const char* MZ_URL_WILDCARD_CLIENT_IDFA = "__CLIENT_IDFA__"; //client idfa
static const char* MZ_URL_WILDCARD_ANDROID_VER = "__ANDROID_VER__"; //android version
static const char* MZ_URL_WILDCARD_APP_VER = "__APP_VER__"; //app version
const char* MZ_URL_WILDCARD_BAIDU_ID = "__BAIDU_ID__"; //baidu id
static const char* MZ_URL_WILDCARD_CHAN_ID = "__CHAN_ID__"; //频道ID
static const char* MZ_URL_WILDCARD_OS = "__OS__";
static const char* MZ_URL_WILDCARD_IP = "__IP__";
static const char* MZ_URL_WILDCARD_IPV6 = "__IPV6__";
const char* MZ_URL_WILDCARD_IDFA = "__IDFA__";
const char* MZ_URL_WILDCARD_IMEI_MD5 = "__IMEI__";
static const char* MZ_URL_WILDCARD_ANDROID_ID = "__ANDROIDID1__";
static const char* MZ_URL_WILDCARD_ANDROID_ID_MD5 = "__ANDROIDID__";
const char* MZ_URL_WILDCARD_USER_DEVICE_MAC_MD5 = "__MAC1__";
const char* MZ_URL_WILDCARD_NOCOLON_MAC_MD5 = "__MAC__"; 
const char* MZ_URL_WILDCARD_OAID_MD5 = "__OAID_MD5__";  
const char* MZ_URL_WILDCARD_OAID = "__OAID__";
static const char* URL_WILDCARD_CAID_JSON = "{{CAID}}";
static const char* MZ_URL_WILDCARD_CAID_JSON = "__CAID__";
static const char* URL_WILDCARD_AAID_JSON = "{{AAID}}";
static const char* MZ_URL_WILDCARD_AAID_JSON = "__AAID__";
static const char* URL_WILDCARD_OS_VERSION = "{{OS_VERSION}}";
static const char* MZ_URL_WILDCARD_OS_VERSION = "__OS_VERSION__";
static const char* URL_WILDCARD_OS_TYPE = "{{OS_TYPE}}";
static const char* MZ_URL_WILDCARD_OS_TYPE = "__OS_TYPE__";
static const char* URL_WILDCARD_HUAWEI_OAID = "{{HUAWEI_OAID}}";
static const char* MZ_URL_WILDCARD_HUAWEI_OAID = "__HUAWEI_OAID__";
static const char* URL_WILDCARD_HUAWEI_OAID_MD5 = "{{HUAWEI_OAID_MD5}}";
static const char* MZ_URL_WILDCARD_HUAWEI_OAID_MD5 = "__HUAWEI_OAID_MD5__";


// 闪投内容页
static const char* ARTICLE_ID_KEY = "nid"; // 文章id
static const char* AUTHOR_ID_KEY = "author_id"; // 文章作者id
static const char* PA_PRODUCT_LIST_KEY = "pa_product_list"; // 商品列表

// 机型
static const char* MOBILE_MODEL_KEY = "mobile_model";
// 运营商
static const char* OPERATOR_TYPE_KEY = "operator_type";
// App 探测
static const char* APP_IAD_KEY = "iad";
static const char* APP_IAD_EX_KEY = "iadex";
static const char* APP_IAD_EX_EFFECTIVE_KEY = "sdk_iadlist";
// GR Logid
static const char* LOG_ID = "logid";
// ums passport userid
static const char* PASSPORT_USER_ID_UMS = "passport_user_id_ums";
// GR Lastlogid
static const char* LAST_LOG_ID = "last_logid";
// Lastcpm
static const char* LAST_CPM = "last_cpm";
// idea_id#rank#bid#ocpc_bid#qleft#roiq
static const char* LAST_ADV_INFO = "last_adv_info";
// session id(session start time)
static const char* SESSION_ID = "session_id";
// session refresh_count
static const char* SESSION_REFRESH = "session_refresh";
// last refresh time
static const char* LAST_REFRESH_TIME = "last_refresh_time";
// immersive_play_type
static const char* IMMERSIVE_PLAY_TYPE = "immersive_play_type";
//afd_log_id
static const char* AFD_LOG_ID = "afd_log_id";
//hack_router_tag
static const char* HACK_ROUTER_TAG = "esaproxy_dz";

// huawe_supid
static const char* SUPID = "supid";

// raw_sid
static const char* RAW_SID = "raw_sid";
// mini program scene
static const char* SCENE = "scene";
// 特殊文章下限制的广告行业
static const char* TRADE2_BLOCK_LIST = "trade2_block_list";

// haokan, shoubai previous content was horizontal or vertical
static const char* SCREEN_TYPE = "screen_type";

// encourage_video 透传字段
static const char* SCREEN_DIRECTION = "screen_direction";
static const char* IOS_IDFA_MD5 = "idfa_md5";
static const char* ANDROID_IMEI_MD5 = "imei_md5";
static const char* MAX_VIDEO_DURATION = "max_video_duration";
static const char* VIDEO_FILE_SIZE = "video_file_size";
static const char* APP_SID = "app_sid";

/**
 * 激励视频流量中百度阅读APP内激励视频场景内小说或文章的各种属性
 * 传递进来的时候都是字符串类型，也全部按照字符串
 */
static const char* REWARD_VIDEO_BAIDUYUEDU_NEWS_ATTENTION = "yuedu_reward_video_news_attention";
static const char* REWARD_VIDEO_BAIDUYUEDU_NEWS_CATEGORY = "yuedu_reward_video_news_category";
static const char* REWARD_VIDEO_BAIDUYUEDU_NEWS_SUB_CATEGORY = "yuedu_reward_video_news_sub_category";
static const char* REWARD_VIDEO_BAIDUYUEDU_TITLE = "yuedu_reward_video_title";
static const char* REWARD_VIDEO_BAIDUYUEDU_NID = "yuedu_reward_video_nid";
static const char* REWARD_VIDEO_BAIDUYUEDU_AUTHOR_NAME = "yuedu_reward_video_author_name";
static const char* REWARD_VIDEO_BAIDUYUEDU_AUTHOR_ID = "yuedu_reward_video_author_id";

//小游戏宿主id
static const char* MINI_APP_HOSTID = "miniAPPHostId";
static const char* MINI_NAME = "mininame";

// tu
static const char* TU = "tu";
static const char* SDK_V = "sdk_v";

// bes_pic_width
static const char* BES_PIC_WIDTH = "bes_pic_width";
// bes_pic_height
static const char* BES_PIC_HEIGHT = "bes_pic_height";
static const char* BES_MEDIA_LEVEL = "bml";
static const char* MIN_CPM = "min_cpm";

// baidulite
static const char* BAIDULITE = "baidulite";

// itc_limit_app
static const char* ITC_LIMIT_MINIAPP = "itc_limit_miniapp";

// beid
static const char* BEID = "beid";
static const char* LOCATION_TYPE = "location_type";
static const char* SENSITIVE_PACKAGE = "sensitive_flag_words";
static const char* ADX_JIFANG = "mr";

// action_type
static const char* ACTION_TYPE = "action_type";

// go_gd
static const char* GO_GD = "go_gd";
// gd_extra_info
static const char* GD_EXTRA_INFO = "gd_extra_info";
//user agent replaced with new encoded_ua
static const char* ENCODED_UA_NEW = "encoded_ua_new";
//location from afd pid_cid_lbsType(1:GR,2:redis,3:afd-lbs)
static const char* LOCATION = "location";
//dislike_no_dsp from afd (1 or null)
static const char* DISLIKE_NO_DSP = "dislike_no_dsp";
//dislike_info_go_personalized from afd (1 or 0)
static const char* DISLIKE_NO_PERSONALIZED_AD = "dislike_info_go_personalized";
//feed_upload_list
static const char* FEED_UPLOAD_LIST = "feed_upload_list";
//feed_upload_list_async
static const char* FEED_UPLOAD_LIST_ASYNC = "feed_upload_list_async";
// device_charac scroll_trace
static const char* DEVICE_CHARAC = "device_characteristic";
static const char* SCROLL_TRACE = "scroll_trace";

//huichuan 透传字段multi_query
static const char* RONGHE_MULTI_QUERY = "rh_mul_qry";

//new_eid
static const char* NEW_EID = "new_eid";

// mt style with multi size
static const char* MT_GROUP = "mt_group";
// risk trade id list
static const char* ALLOWED_PRODUCT_CATEGORY = "allowed_product_category";
//bid layer info
static const char* BID_LAYER_INFO = "bid_layer_info";
static const char* EXPECTED_MIN_CPM = "expected_minimum_cpm";
// pd mincpm_thr from adx, prority dict mincpm_thr
static const char* ENABLE_EXPECTED_CPM = "enable_expected_cpm";
// 
static const char* ENABLE_BIDDING_ADCPM = "enable_bidding_adcpm";
static const char* BIDDING_ADCPM_RATIO = "bidding_adcpm_ratio";
//
static const char* REALTIME_CONTROL_LABEL = "realtime_control_label";
//
static const char* REALTIME_MT_COMP_BID = "realtime_mt_comp_bid";
//bdapp_query
static const char* BDAPP_QUERY = "bdapp_query";
// crowd_tags
static const char* CROWD_TAGS = "crowd_tags";

//小说单章价格
static const char* CHAPTER_PRICE = "chapter_price";

//blocked advertiser filter
static const char* BLOCKED_ADS_IDS_FILTER = "blocked_advertiser_ids";

//iqiyi data
static const char* IQIYI_VIDEO_DATA = "video";

//blocked creative ids filter
static const char* BLOCKED_CREATIVE_IDS_FILTER = "blocked_creative_ids";

// 阅后推异步pv楼层rank信息
static const char* FEED_ASYNC_RANK = "feed_async_rank";
// 阅后推异步pv楼层position_step信息
static const char* FEED_ASYNC_POSITION_STEP = "feed_async_positionstep";
// 后推异步pv广告上下文自然资讯信息
static const char* FEED_ASYNC_LAYOUT = "feed_async_layout";

// 主列表页上次pv最后一条广告后的自然资讯条数
static const char* FEED_PREV_FC = "feed_prev_fc";

// 首屏广告露出高度
static const char* CONTENT_AREA_HEIGHT = "content_area_height";

// 付费调起用户
static const char* IS_EXTERNAL_INVOKE = "is_external_invoke";

// 主列表页各细分场景的浏览时长
static const char* USA = "usa";

// 用户侧用户分类(沉默用户、敏感用户等)
static const char* USER_TYPE = "user_type";

// 用户侧允许的（列表页首屏）广告最高展现楼层
static const char* HIGHEST_ALLOW_POS = "highest_allow_pos";

// 用户侧是否允许pv内展现广告标识
static const char* ALLOW_ADS_FLAG = "allow_ads_flag";

// 好看沉浸式自动播放控制
static const char* CHENJIN_CONTROL = "auto_play";

// 小程序广告首次打开时间
static const char* XIAOCHENGXU_AD_FST_CLK_T = "t";

/**
* 媒体回传字段
*/
// 七猫回传:用户单次阅读时长
static const char* QMTIMEONCE = "qmtimeonce";
// 七猫回传:用户单日阅读时长
static const char* QMTIMEDAY = "qmtimeday";
// MTJ回传:微信首次安装时间
static const char* DATIME = "datime";
// MTJ回传:应用启动时间
static const char* ASTIME = "astime";

// fc_app
static const char* FC_APP_REQ_TYPE = "app_req_type";
static const char* FC_APP_REQ_KEY = "app_req_key";
static const char* FC_APP_RCM_TYPE = "app_rcm_type";
static const char* COOKIE_IDFA = "idfa";

// competition data
static const char* COMPET_DSP = "A";    // 竞胜DSP（穿山甲=1、百青藤=2、优量汇=3、快手=4、其他=5）
static const char* COMPET_ECPM = "B";   // 竞胜ecpm
static const char* COMPET_TYPE = "C";   // 竞价类型（1=分层保价、2=价格标签、3=bidding、4=其他）
static const char* COMPET_STATUS = "S"; // 曝光状态（1=曝光，0=未曝光）
static const char* COMPET_BRAND = "E";  // 广告主名称
static const char* COMPET_TITLE = "F";  // 广告主标题
static const char* COMPET_SECOND_CPM = "I";  // 竞胜二价

// bidding专项扶持
static const char* ORI_FC_RATIO = "ori_fc_ratio";    // 原始分成系数(可以转float, 保留6位小数即可)
static const char* EE_FC_LABEL = "ee_fc_label";      // 分成标签(0=默认、2=bidding下压、3=adx下压)
static const char* EE_RATIO = "ee_ratio";            // 修正后分成系数(可以转float, 保留6位小数即可)

// 联盟下载链路+竞品下载数据
static const char* MOBADS_ST = "mobads_st";   // 联盟下载链路信息
static const char* COMPET_ST = "compet_st";   // 竞品下载链路信息

// 汇川中间页fenlei字段
static const char* HUICHUAN_FENLEI = "fenlei";

static const char* XIAOPINDAO_QUERYCATE = "querycate970";

// 最近n次广告曝光信息
static const char* HISTORY_AD_INFOS = "history_ad_infos";
// 两次pv之间视频资讯信息
static const char* VIDEO_CONTEXT = "context";
// 短视频和小视频入口的区分字段
static const char* ENTRY_VIDEO_TYPE = "entry_video_type";
// 好看调起来源
static const char* SCHEME_FROM = "scheme_from";
static const char* OSBRANCH = "osbranch";
static const char* SUBMATRIX = "submatrix";

//  好看新用户标识 server下发字段：0否 1是
static const char* IS_HAOKAN_NEW_USER = "is_new_user";

static const char* TEMPLATE_AD_NUM = "templateAdNum";

// 从ua中解析os_version
static const std::string PATTERN_ANDROID_OV = "([Aa]ndroid)[\\s/:]*(\\d[\\d\\._]*)";
static const std::string PATTERN_IPHONE_IPAD_OV = "(i[Pp]hone|i[Pp]ad).*?OS\\s*(\\d[\\d\\._]*)";
static const int DEFAULT_OV_DOT_NUM = 2; // os_version 默认.号数量为2。如os_version=a.b.c
static const int AAID_VENDOR = 2;
static const char* AAID_VENDOR_STR = "2";
static const char* AAID_VERSION_STR = "00";
static const int CAID_VENDOR = 1;
static const char* CAID_VENDOR_STR = "1";

static const uint32_t RTASERVER_RANDOM_MAX = 100;

static const char* TOPVIEW_ESHOW = "topview_eshow";
static const char* UNION_FLOW_TYPE = "union_flow_type";
static const char* SUG_BID_PRICE = "sug_bid_price";

//输入法sug
static const char* INPUT_SUG  = "input_sug";

using im::remix::remix_ret_t;
using im::remix::Environment;
using im::remix::QueryContext;

// 打印notice日志
void ReqProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    bsl::string& notice_log = td.notice_log_buffer;
    char encode_buf[NORMAL_BUFFER_LEN];
    
    // 1. 基础信息
    notice_log.appendf("s=%s ", aspreq_data.search_id);
    notice_log.appendf("src=(");
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        notice_log.appendf("%d,", aspreq_data.src_id[i]);
    }
    notice_log.appendf(") ");
    
    notice_log.appendf("cmatch=(");
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        notice_log.appendf("%d,", aspreq_data.cmatch[i]);
    }
    notice_log.appendf(") ");
    
    int src_id = aspreq_data.src_id[0];
    std::string encourage_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
    if (is_src_in_config(encourage_srcids, src_id)) {
        notice_log.appendf("tu=%s ", aspreq_data.tu);
        notice_log.appendf("app_sid=%s ", aspreq_data.app_sid);
    } else if (g_switches_on(notice_add_tu_appsid_fix)) {
        notice_log.appendf("tu=(");
        for (int i = 0; i < aspreq_data.src_num; ++i) {
            notice_log.appendf("%s,", aspreq_data.chargelog[i].tu);
        }
        notice_log.appendf(") ");
        notice_log.appendf("app_sid=(");
        for (int i = 0; i < aspreq_data.src_num; ++i) {
            notice_log.appendf("%s,", aspreq_data.chargelog[i].app_sid);
        }
        notice_log.appendf(") ");
    }

    notice_log.appendf("tn=%s ", aspreq_data.template_name);
    notice_log.appendf("fn=%s ", aspreq_data.charge_name);
    notice_log.appendf("ovl=%s ", TD(q_ctx).ovlexp_id_list);
    notice_log.appendf("tl_ip=%s ", aspreq_data.router_ip);
    
    // 2. 用户信息
    notice_log.appendf("ip=%s ", aspreq_data.user_ip_str);
    
    notice_log.appendf("ipv6=%s ", aspreq_data.user_ipv6_str);
    
    notice_log.appendf("pn=%u ", aspreq_data.page_no);
    notice_log.appendf("bd=%s ", aspreq_data.baidu_id);
    notice_log.appendf("cd=%s ", aspreq_data.mob_cuid);
    notice_log.appendf("od=%u ", aspreq_data.os_id);
    notice_log.appendf("dd=%s ", aspreq_data.device_id);
    CDEBUG_LOG("add device_id to notice log");
    notice_log.appendf("nt=%u ", aspreq_data.nettype);
    notice_log.appendf("rc=%s ", aspreq_data.refresh_count);
    notice_log.appendf("app_v=%s ", aspreq_data.app_version);
    notice_log.appendf("ot=%s ", aspreq_data.operator_type);
    if (g_switches_on(url_wildcard_oaid)) {
        notice_log.appendf("oa=%s ", aspreq_data.oaid);
    }
    if (g_switches_on(add_trace_tag)) {
        notice_log.appendf("mmt=%ld ", aspreq_data.mri_trace_tag);
    }
    if (g_switches_on(record_crowd_info)) {
        notice_log.appendf("imei=%s ", aspreq_data.imei);
        notice_log.appendf("idfa=%s ", aspreq_data.idfa);
    }
    
    // 3. 位置信息
    notice_log.appendf("loc=%d|%d|%f|%f|%d|%u|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d ", 
            aspreq_data.region_idx[0],
            aspreq_data.region_idx[1], 
            aspreq_data.shoubai_longitude,
            aspreq_data.shoubai_latitude,
            aspreq_data.coordinate_type,
            aspreq_data.wgpstag,
            td.tl_pid, td.tl_cid, td.afd_pid, td.afd_cid, td.afd_location_type,
            td.intent_pid, td.intent_cid, td.intent_did,
            (td.aspreq_data.location_type[0] == '1' ? 1 : 0),
            td.aspreq_data.region_idx[0], td.aspreq_data.region_idx[1]);

    // 4. 过滤信息
    notice_log.appendf("shown_freq=%u|%u|%u",
            (uint32_t)_showninfo_winfo_dedup_set.size(),
            (uint32_t)_showninfo_user_dedup_set.size(),
            (uint32_t)_showninfo_ideaid_dedup_set.size());
    notice_log.appendf("|%u", (uint32_t)_showninfo_fdmcid_dedup_set.size());
    notice_log.appendf(" ");
    
    notice_log.appendf("u_dislike=%u|%u|0|0|0|%u ",
            (uint32_t)_user_dislike_idea_dedup_set.size(),
            (uint32_t)_user_dislike_userid_dedup_set.size(),
            (uint32_t)_user_dislike_idea_for_entity_dedup_set.size());
    
    if (g_switches_on(tu_ignore_feedas_module)) {
        notice_log.appendf("ig_as_m=%u " , aspreq_data.bes_stra.ignore_feedas_module);
    }
    
    notice_log.appendf("mt_wl_n=(");
    for (size_t i = 0; i < aspreq_data.mt_whitelist_new.size(); i++) {
        notice_log.appendf("%s|", aspreq_data.mt_whitelist_new[i].c_str());
    }
    notice_log.appendf(") ");
    
    if (g_switches_on(enable_notice_for_debug)) {
        notice_log.appendf("mt_fl_n=");
        for (size_t i = 0; i < aspreq_data.mt_filter_list_new.size(); i++) {
            notice_log.appendf("%s|", aspreq_data.mt_filter_list_new[i].c_str());
        }
    }

    // 5. 业务相关（临时字段请及时清理）
    notice_log.appendf("setid=(");
    std::vector<uint32_t> ssp_setting_list = aspreq_data.ssp_setting_list;
    if (ssp_setting_list.empty()) {
        CDEBUG_LOG("ssp_setting_list no settingids");
    } else {
        for (size_t i = 0; i < ssp_setting_list.size(); ++i) {
            uint32_t setting_id = ssp_setting_list[i];
             notice_log.appendf("%u,", setting_id);
        } 
    }
    notice_log.appendf(") ");

    {
        notice_log.appendf("mt_wl=(");
        for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
            notice_log.appendf("%u,", aspreq_data.mt_whitelist[i]);
            CDEBUG_LOG("notice log set mt_whitelist[%u]",
                             aspreq_data.mt_whitelist[i]);
        }
        notice_log.appendf(") ");
        CDEBUG_LOG("bes add mt_whitelist field to notice log");
    }

    {
        notice_log.appendf("min_cpm=%lu ", aspreq_data.min_cpm);
        CDEBUG_LOG("notice log set min_cpm[%lu]",
                         aspreq_data.min_cpm);
        if (g_switches_on(ad_cpm_layer_fix)) {
            notice_log.appendf("ept_cpm=%lu ", aspreq_data.expected_min_cpm);
        }

        if (g_switches_on(bes_req_pic_size)) {
            notice_log.appendf("bes_pw=%s ", aspreq_data.bes_pic_width);
            notice_log.appendf("bes_ph=%s ", aspreq_data.bes_pic_height);
            CDEBUG_LOG("notice log set bes_pic_width[%s] bes_pic_height[%s]",
                             aspreq_data.bes_pic_width,
                             aspreq_data.bes_pic_height);
        }
        notice_log.appendf("sdk_v=%s ", aspreq_data.chargelog_field.sdk_v);
        CDEBUG_LOG("notice log set sdk_v[%s]",
                         aspreq_data.chargelog_field.sdk_v);
        CDEBUG_LOG("bes add common field to notice log");
        notice_log.appendf("besdt=%u ", aspreq_data.bes_device_type);
        CDEBUG_LOG("bes add device type[%u] to notice log", aspreq_data.bes_device_type);
    }

    if (g_switches_on(oppo_mt_support)) {
        notice_log.appendf("req_size=(");
        for (size_t i = 0; i < aspreq_data.mt_group_list.size(); ++i) {
             notice_log.appendf("%s|%u|%u,", aspreq_data.mt_group_list[i].mt_id.c_str(),
                aspreq_data.mt_group_list[i].width, aspreq_data.mt_group_list[i].height);
        }
        notice_log.appendf(") ");
    }

    if (g_switches_on(enable_novel_bid_layer)) {
        notice_log.appendf("l_info=(");
        for (size_t i = 0; i < aspreq_data.bid_layer_info.size(); ++i) {
            notice_log.appendf("%lu,", aspreq_data.bid_layer_info[i]);
        }
        notice_log.appendf("%.2f) ", aspreq_data.divide_ratio);
    }

    notice_log.appendf("nid_ts=%s,%s ", aspreq_data.article_nid,
            aspreq_data.article_update_time);
    CDEBUG_LOG("baijiahao req nid[%s] ts[%s]", aspreq_data.article_nid,
            aspreq_data.article_update_time);

    notice_log.appendf("bes_l=%u ", aspreq_data.bes_stra.bes_level);

    if (g_switches_on(cold_boot_pv_tag)) {
        notice_log.appendf("cbt=%u ", td._cold_boot_info.cold_boot_tag());
    }

    notice_log.appendf("mda_id=%lu ", aspreq_data.media_id);
    CDEBUG_LOG("notice log add media_id[%lu]", aspreq_data.media_id);

    {
        notice_log.appendf("bes_l_f=%u|%u|%u|%u|%u", 
                aspreq_data.bes_stra.ignore_feedas_module,
                aspreq_data.bes_stra.ignore_proxy_module,
                aspreq_data.bes_stra.ignore_downstream,
                aspreq_data.bes_stra.strategy_gid,
                aspreq_data.kaiwu_client_id);
        notice_log.appendf("|%u", aspreq_data.bes_stra.ignore_bs_trigger);
        notice_log.appendf("|%d", aspreq_data.bes_stra.is_bes_level_req);
        notice_log.appendf("|%u", aspreq_data.bes_stra.quality_level);
        if (g_switches_on(flow_level_frame_v1)) {
            notice_log.appendf("|%u", aspreq_data.bes_stra.is_flow_level_req);
        }
        notice_log.appendf(" ");
    }

    notice_log.appendf("dvct=%s ", aspreq_data.device_id_encrypt_type);
    notice_log.appendf("add_cd=%u|%s|%s ", aspreq_data.is_add_cuid, 
            aspreq_data.android_version, aspreq_data.android_id);
    if (g_switches_on(adx_dmp_info)) {
        notice_log.appendf("adx_dmp=%u|%u ", aspreq_data.adx_ei_query.size(), 
                aspreq_data.adx_edu);
    }
    notice_log.appendf("bdlt=%u ", aspreq_data.baidulite);
    notice_log.appendf("iad_ex=%u ", aspreq_data.iad_ex_list.size());
    notice_log.appendf("gps=%s ", aspreq_data.encoded_gps);

    if (g_switches_on(adjust_pos_show_ratio_thr_by_channel_id)) {
        notice_log.appendf("channel_id=%s ", aspreq_data.channel_id);
    }

    if (g_switches_on(notice_print_with_rinfo_async)) {
        notice_log.appendf("rinfo=%s|%s ", aspreq_data.refresh_state, aspreq_data.session_refresh);
        notice_log.appendf("async=%u " , aspreq_data.is_feed_async_ad);
    }

    if (g_switches_on(device_id2)) {
        notice_log.appendf("dd2=%s ", aspreq_data.device_id2);
    }

    if (g_switches_on(add_pass_uid_and_logid_to_notice)) {
        notice_log.appendf("pass_uid=%lu ", aspreq_data.passport_user_id_ums);
        notice_log.appendf("logid=%lu ", aspreq_data.logid);
    }

    if (g_switches_on(parse_trochi_index)) {
        notice_log.appendf("trochi=%u ", aspreq_data.bes_stra.trochi_index);
    }

    if (g_switches_on(enforce_elastic_timeout)) {
        notice_log.appendf("e_tmo_plan=%u ", td.enforce_tmo_plan);
    }

    return ;
}

// 记录monitor监控项
void ReqProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);    
    FEEDAS_ADD_MONITOR(ubmonitor::FLOW_AVG, 1);
    FEEDAS_ADD_MONITOR(ubmonitor::REQ_PROCESS_TIME, _mod_query_time.usec_elapsed());
    aspreq_data_t& aspreq_data = TD(qctx).aspreq_data;

    int src_id = TD(qctx).aspreq_data.src_id[0];
    ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::PV_MONITOR, src_id);
    ubmonitor::add_monitor_item(_showninfo_winfo_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_WINFO_SET, src_id);
    ubmonitor::add_monitor_item(_showninfo_ideaid_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_IDEA_SET, src_id);
    ubmonitor::add_monitor_item(_showninfo_user_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_USER_SET, src_id);
    ubmonitor::add_monitor_item(_user_dislike_idea_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_DISLIKE_SET, src_id);
    ubmonitor::add_monitor_item(_user_dislike_idea_for_entity_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_DISLIKE_ENTITY_SET, src_id);
    ubmonitor::add_monitor_item(_showninfo_fdmcid_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::SHOW_FDMC_SET, src_id);
    
    if (g_switches_on(parse_project_shidian_revert_flag)) {
        if (TD(qctx).project_shidian_revert_flag) {
            ubmonitor::monitor_record_general_value(qctx, 1.0, "shidian_revert_pv_ratio",
                    "process_7to5");
        } else {
            ubmonitor::monitor_record_general_value(qctx, 0.0, "shidian_revert_pv_ratio",
                    "process_7to5");
        }
    }

    // gps to funnel
    ubmonitor::monitor_record_general_value(qctx, aspreq_data.encoded_gps[0] == '\0' ? 0 : 1.0,
            "user_gps_info", "user_character");
    return;
}

int ReqProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    CDEBUG_LOG("req proc init");
    CHECK_WARNING_RETURN(module_conf_unit);
    if (module_conf_unit->get_conf_uint32("time_interval", _time_interval) != 0) {
        CWARNING_LOG("failed to load time_interval");
        return -1;
    }
    return 0;
}

im::remix::remix_ret_t ReqProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ReqProcessModule::register_dict() {

    return im::remix::REMIX_GO_ON;
}

remix_ret_t ReqProcessModule::handle_data(Environment* env, QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env);
    CHECK_WARNING_RETURN_REMIX(q_ctx);

	MriLatencyTracer mri_tracer(&REQ);

    // 获取上游router信息：ip等
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "req_parse_router_info");
    CHECK_FUNC_FATAL(parse_router_info(env, q_ctx),
            im::remix::REMIX_ERROR, "failed to parse router_info");
    END_FUNC_TIME_TRACKER(q_ctx, "req_parse_router_info");
     
    // 读取请求并反序列化
    if (!FLAGS_req_read_request_idl_before) {
        BEGIN_FUNC_TIME_TRACKER(q_ctx, "req_read_request_idl");
        CHECK_FUNC_FATAL(read_request_idl(q_ctx),
                im::remix::REMIX_ERROR, "failed to read_request idl");
        END_FUNC_TIME_TRACKER(q_ctx, "req_read_request_idl");
    }
    CDEBUG_LOG("request body is :");
    print_debug_info<feedas_feed::asp_req_t>(TD(q_ctx).asp_req_idl);

    ////////// FETE_TRACE_LOG //////////
    if (FLAGS_qa_fete_trace) {
        feedas_feed::_asp_req_from_ui_t* asp_ui_req = TD(q_ctx).asp_req_idl->m_from_upper_ui();
        uint64_t qid_64 = (((uint64_t)asp_ui_req->s1()) << 32) | (asp_ui_req->s2());
        print_fete_trace_log_for_itp(qid_64, "besas", FETE_TRACE_REQUEST, TD(q_ctx).asp_req_idl);
    }
    ////////// FETE_TRACE_LOG //////////

    // 读取itp中的debugpf头部，判定当前请求是否是debugpf请求
    CHECK_FUNC_FATAL(parse_itp_req_info(q_ctx),
            im::remix::REMIX_ERROR, "failed to parse debugpf header from itp");

    // merge实验参数
    if (!FLAGS_besas_enable_main_sf) {
        CHECK_FUNC_FATAL(parse_epvq(env, q_ctx), im::remix::REMIX_ERROR, "failed to parse epvq");
        BEGIN_FUNC_TIME_TRACKER(q_ctx, "req_parse_exp_info");
        //FLAGS_bda_close_exp 只在线下测试屏蔽实验参数用，线上千万不要添加或者打开。也不要清理
        if (!FLAGS_bda_close_exp) {
            CHECK_FUNC(parse_exp_info(env, q_ctx),
                    im::remix::REMIX_ERROR, "failed to merge exp_info");
        }
        END_FUNC_TIME_TRACKER(q_ctx, "req_parse_exp_info");
    }

    if (FLAGS_enable_flow_header
            && g_switches_on(enable_flow_header)
            && g_switches_on(enable_afd_flow_header)) {
        parse_upstream_flow_header(q_ctx);
    }

    // 解析透传的asp信息到td->aspreq_data
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "req_parse_aspreq_data");
    CHECK_FUNC(parse_aspreq_data(env, q_ctx),
            im::remix::REMIX_ERROR, "failed to parse aspreq_data");
    END_FUNC_TIME_TRACKER(q_ctx, "req_parse_aspreq_data");

    //---------prepare module迁移到这里来-------------
    //计算query签名
    CHECK_FUNC(create_query_sign(env, q_ctx),
            im::remix::REMIX_ERROR, "failed to create_query_sign");
    //计算cmatch
    CHECK_FUNC(compute_cmatch(env, q_ctx),
            im::remix::REMIX_ERROR, "failed to compute cmatch");
    //------------迁过来的放在最后--------------------
    //解析完之后，计算逻辑可以放在这里
    CHECK_FUNC(req_data_prepare(env, q_ctx),
            im::remix::REMIX_ERROR, "failed to compute cmatch");

    return im::remix::REMIX_GO_ON;
}

int ReqProcessModule::read_request_idl(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx);
    bsl::mempool* mempool = q_ctx->get_mem_pool();
    CHECK_WARNING_RETURN(mempool);
    im::remix::buffer* request_buf = GET_REMIX_REQUEST(q_ctx);
    CHECK_WARNING_RETURN(request_buf);
    nshead_t* ns_head = (nshead_t*)(request_buf->c_str());
    CHECK_WARNING_RETURN(ns_head);
    
    char* body_head = request_buf->c_str() + sizeof(nshead_t);
    const int body_len = ns_head->body_len;

    try {
        // 1. load
        cur_ctx->_asp_req_reader =
            itp::req_reader_t<feedas_feed::asp_req_t>::create(mempool);
        CHECK_FUNC(cur_ctx->_asp_req_reader->load(ns_head, body_head, body_len),
             -1, "failed to load asp_request");

        //2. unpack
        CHECK_FUNC(
                cur_ctx->_asp_req_reader->unpack_user_data(TD(q_ctx).asp_req_idl),
                -1, "unpack asp request idl failed");
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return -1;
    }
    return 0;
}

int ReqProcessModule::parse_itp_req_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);
    itp::req_reader_t<feedas_feed::asp_req_t>* itp_req = cur_ctx->_asp_req_reader;
    CHECK_WARNING_RETURN(itp_req != NULL);
    // 判断是否是DEBUG请求，如果是则设置线程变量is_need_debugpf_info为true，
    // 后续将在各module执行完成后调用各自的record_debugpf_info
    if (FLAGS_debugpf && itp_req->get_flag() == 1) {
        uint32_t debug_req_size = 0;
        const void* debug_req_data = itp_req->get_debug_req(&debug_req_size);
        if (debug_req_data != NULL && debug_req_size > 0) {
            aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
            int ret = D_INIT_SEARCH_EX(
                aspreq_data.qid[0], aspreq_data.qid[1],
                debug_req_data, debug_req_size);
            CHECK_WARNING_RETURN(ret == 0);
            q_ctx->set_is_need_debugpf_info(true);
        }
    }
    debug_thread_data_init();
    CDEBUG_LOG("set is_need_debugpf_info: %d", static_cast<int>(q_ctx->is_need_debugpf_info()));
    return 0;
}

int ReqProcessModule::parse_epvq(im::remix::Environment *env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(env);
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);

    if (asp_req_idl->has_from_router()) {
        const feedas_feed::_router_as_req_head_t& router_info = asp_req_idl->from_router();
        if (router_info.has_epvq()) {
            aspreq_data.epvq = router_info.epvq();
            CDEBUG_LOG("parse epvq[%.6f] from fmp", aspreq_data.epvq);
        }
        if (router_info.has_epvq_level()) {
            aspreq_data.epvq_level = router_info.epvq_level();
            CDEBUG_LOG("parse epvq_level[%d] from fmp", aspreq_data.epvq_level);
        }
    }
    return 0;
}

char BES_ENFORCE_ELASTIC_TU_BLACK_DICT[] = "bes_enforce_elastic_tu_blacklist";
bool ReqProcessModule::judge_enforce_elastic_timeout(ThreadData& td) {
    char* app_sid = td.aspreq_data.app_sid;
    char* tu = td.aspreq_data.tu;
    std::string str_src_id = std::to_string(td.aspreq_data.src_id[0]);
    char* src_id = str_src_id.c_str();
    if (!is_src_in_config(PD()->global_params_conf->encourage_video_inside_srcids(), td.aspreq_data.src_id[0])
         && g_switches_on(notice_add_tu_appsid_fix)) {
        app_sid = td.aspreq_data.chargelog[0].app_sid;
        tu = td.aspreq_data.chargelog[0].tu;
    }

    bool is_elastic_tmo_enforce = true;
    std::tuple<const char*> keys[] = {
        {src_id},
        {app_sid},
        {tu},
    };
    if (BesEnforceElasticTuBlackDict::seek_any(keys, [&](const auto* item) {
        (void)item;
        return true;
        })
    ) {
        CDEBUG_LOG("appsid[%s] tu[%s] hit BesEnforceElasticTuBlackDict dict", app_sid, tu);
        is_elastic_tmo_enforce = false;
    } else {
        CDEBUG_LOG("appsid[%s] tu[%s] not hit BesEnforceElasticTuBlackDict dict", app_sid, tu);
    }

    return is_elastic_tmo_enforce;
}

void ReqProcessModule::go_enforce_elastic_timeout(ThreadData& td) {
    if (PD()->global_params_conf->has_elastic_tmo_threshold_upper()
        && PD()->global_params_conf->has_elastic_tmo_threshold_lower()
        && PD()->global_params_conf->has_elastic_id()) {
        //appsid/tu 是否走动态超时, 用词表控制
        if (judge_enforce_elastic_timeout(td)) {
            uint32_t elastic_tmo_threshold_lower = PD()->global_params_conf->elastic_tmo_threshold_lower();
            uint32_t elastic_tmo_threshold_upper = PD()->global_params_conf->elastic_tmo_threshold_upper();
            uint32_t elastic_id = PD()->global_params_conf->elastic_id();
            uint32_t dynamic_timeout_ms = td.elastic_manager.feedas_timeout();
            if (dynamic_timeout_ms > elastic_tmo_threshold_lower && dynamic_timeout_ms < elastic_tmo_threshold_upper) {
                CDEBUG_LOG("dynamic_timeout_ms[%u] is going to enforce dynamic timeout", dynamic_timeout_ms);
                td.elastic_manager.set_elastic_id(elastic_id);
                td.enforce_tmo_plan = 2;
            } else if (dynamic_timeout_ms >= elastic_tmo_threshold_upper) {
                CDEBUG_LOG("dynamic_timeout_ms[%u] is not going to enforce dynamic timeout", dynamic_timeout_ms);
                elastic_id = ELASTIC_STRATEGY_OFF;
                td.enforce_tmo_plan = 3;
            }
        }
    }
}

// 解析上游afdbes透传的控制信息
int ReqProcessModule::parse_elastic_params(im::remix::Environment *env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(env);
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);

    if (asp_req_idl->has_from_router()) {
        const feedas_feed::_router_as_req_head_t& router_info = asp_req_idl->from_router();
        if (router_info.has_elastic_id()) {
            td.elastic_manager.set_elastic_id(router_info.elastic_id());
        }
        if (router_info.has_elastic_ignore_downstream()) {
            td.elastic_manager.set_elastic_ignore_downstream(router_info.elastic_ignore_downstream());
        }
        if (router_info.has_elastic_timeout()) {
            td.elastic_manager.set_feedas_timeout(router_info.elastic_timeout());
        }
        CDEBUG_LOG("parse elastic_param from upstream with id[%u] ignore_downstream[%lu], timeout[%u]",
                td.elastic_manager.elastic_id(),
                td.elastic_manager.elastic_ignore_downstream(),
                td.elastic_manager.feedas_timeout());
    }

    if (g_switches_on(enforce_elastic_timeout)) {
        go_enforce_elastic_timeout(td);
    }

    if (td.elastic_manager.elastic_id() != 0) {
        // 开始计时
        td.elastic_manager.start();

        for (int i = 0; i < PD()->bes_framework_conf->elastic_conf_desc_size(); ++i) {
            const auto& elastic_conf_desc = PD()->bes_framework_conf->elastic_conf_desc(i);
            if (elastic_conf_desc.elastic_id() == td.elastic_manager.elastic_id()) {
                aspreq_data.bes_stra.strategy_gid = elastic_conf_desc.gid();
                td.gid = aspreq_data.bes_stra.strategy_gid;
                CDEBUG_LOG("set elastic_id[%u]:gid[%u]", td.elastic_manager.elastic_id(), td.gid);
                break;
            }
        }
    }

    if (!FLAGS_new_nl_platform && FLAGS_terminal_listener
         && g_switches_on(add_terminal_task) && td.elastic_manager.feedas_timeout()) {
        int64_t start_time_us = std::chrono::system_clock::now().time_since_epoch().count() / 1000;
        int64_t terminal_time = td.elastic_manager.feedas_timeout() - PD()->global_params_conf->terminal_gap();
        if (terminal_time < 0) {
            CWARNING_LOG("feedas timeout[%u] less than terminal_gap[%u]",
                    td.elastic_manager.feedas_timeout(), PD()->global_params_conf->terminal_gap());
        } else {
            CDEBUG_LOG("qid_64 is %lu", td.aspreq_data.qid_64);
            q_ctx->init_terminal_signal(td.aspreq_data.qid_64);
            TerminationListener::instance()->add_task(
                    start_time_us + terminal_time * 1000, q_ctx, td.aspreq_data.qid_64,
                    q_ctx->terminal_closure_guard(), q_ctx->terminal_nshead_message());
        }
    }

    return 0;
}

const FlowTagDegradedDesc* find_flow_degraded_desc(
        const yacl::VectorWrapper<FlowTagDegradedDesc>& flow_degraded_descs,
        uint32_t flow_tag) {
    for (int i = 0; i < flow_degraded_descs.size(); ++i) {
        const auto& degraded_conf = flow_degraded_descs.Get(i);
        for (int i = 0; i<degraded_conf.flow_tag_size(); ++i) {
            if (degraded_conf.flow_tag(i) == flow_tag) {
                return  &degraded_conf;
            }
        }
    }
    return NULL;
}

int ReqProcessModule::parse_epvq_flow_degraded_param(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    if (td.aspreq_data.epvq_level == EPVQ_DEFAULT) {
        return 0;
    }
    
    const auto& flow_degraded_conf = PD()->bes_framework_conf->flow_degraded_conf();
    // 读beslvl的降级配置
    const FlowTagDegradedDesc* degraded_conf = find_flow_degraded_desc(
            flow_degraded_conf.beslvl_flow_degraded_desc(),
            td.aspreq_data.bes_stra.bes_level);
    // 读src的降级配置
    if (!degraded_conf) {
        degraded_conf = find_flow_degraded_desc(
                flow_degraded_conf.src_flow_degraded_desc(),
                td.aspreq_data.src_id[0]);
    }

    // 读epvqlevel的分档配置
    const auto* epvq_flow_degraded_confs = degraded_conf? &degraded_conf->epvq_flow_degraded_conf() : NULL;
    int32_t old_epvq_level = -1;
    if (epvq_flow_degraded_confs) {
        if (epvq_flow_degraded_confs->size() > EPVQ_LEVEL_MAX / EPVQ_STEP) {
            CFATAL_LOG("epvq_flow_degraded_conf size is too large[%d]",
                    epvq_flow_degraded_confs->size());
        } else {
            for (int i = 0; i < epvq_flow_degraded_confs->size(); ++i) {
                const auto* epvq_degraded_conf = &epvq_flow_degraded_confs->Get(i);
                if (old_epvq_level >= epvq_degraded_conf->epvq_level_upper_limit()) {
                    CFATAL_LOG("epvq_level_upper_limit[%d] is smaller than before[%d]",
                            epvq_degraded_conf->epvq_level_upper_limit(),
                            old_epvq_level);
                }
                old_epvq_level = epvq_degraded_conf->epvq_level_upper_limit();

                if (epvq_degraded_conf->epvq_level_upper_limit() >= td.aspreq_data.epvq_level) {
                    td.elastic_manager.set_flow_degraded_desc(epvq_degraded_conf);
                    break;
                }
            }
        }
    }

    CDEBUG_LOG("beslevel[%d] src[%d] epvq[%d] has degraded conf epvq_level_upper_limit[%d]",
            td.aspreq_data.bes_stra.bes_level, td.aspreq_data.src_id[0], td.aspreq_data.epvq_level, 
            td.elastic_manager.flow_degraded_desc()? 
            td.elastic_manager.flow_degraded_desc()->epvq_level_upper_limit() : -1);
    return 0;
}

void ReqProcessModule::parse_upstream_flow_header(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    td.enable_flow_header = true;


    try {
        auto itp_req = cur_ctx->_asp_req_reader->get_itp_req();
        if (!itp_req || !itp_req->has_flow_header()) {
            CDEBUG_LOG("no flow header found in upstream request");
            return;
        }
        uint32_t size = 0;
        const void* data = itp_req->flow_header(&size);
        if (size == 0) {
            // afd ensures that flow header is not empty
            CFATAL_LOG("flow header is empty in upstream request");
            return;
        }
        if (!td.versioned_flow_header.parse(data, size)) {
            CFATAL_LOG("fail to parse upstream flow header");
            td.versioned_flow_header.clear();
            return;
        }
        CDEBUG_LOG("versioned_flow_header set by upstream");

        if (UL_LOG_DEBUG <= _el_log_level) {
            auto s = mesh_ecom::FlowHeaderManager::get_flow_header();
            if (s) {
                CDEBUG_LOG("parse flow header from afd: [%s]", s->short_debug_string().c_str());
            }
        }
    } catch (...) {
        CFATAL_LOG("fail to get upstream flow header");
    }
}


int ReqProcessModule::parse_exp_info(im::remix::Environment *env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(env != NULL); 
    CHECK_WARNING_RETURN(q_ctx != NULL); 
    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);
    CHECK_WARNING_RETURN(cur_ctx->_asp_req_reader != NULL);
    const control_header::ovlexp_t* p_ovlexp =
        cur_ctx->_asp_req_reader->get_ovlexp();
    // 1.保存lvlexp_info，后续跟cs和bs通信时需要使用
    control_header::lvlexp_t* p_lvlexp = cur_ctx->_asp_req_reader->get_lvlexp();
    TD(q_ctx).lvlexp_info->assign(*p_lvlexp);
    yacl::YaclManager& ym = env->get_yacl_manager();
    yacl::YaclContext* thread_ctx = q_ctx->get_yacl_context();

    // 2.设置yacl_condition
    if (FLAGS_yacl_set_condition) {
        const aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
        char epvq_buff[YACL_CONDITION_BUFFER_LEN];
        snprintf(epvq_buff, sizeof(epvq_buff), "%d", aspreq_data.epvq_level);
        ym.set_condition(*thread_ctx, "EPVQ", epvq_buff);
        
        if (FLAGS_yacl_set_hour_condition) {
            auto& td = TD(q_ctx);
            time(&td.now);
            localtime_r(&td.now, &td.now_tm);
            char hour_buff[YACL_CONDITION_BUFFER_LEN];
            snprintf(hour_buff, sizeof(hour_buff), "%d", td.now_tm.tm_hour);
            ym.set_condition(*thread_ctx, "HOUR", hour_buff);
            CDEBUG_LOG("yacl set_condition HOUR:%s", hour_buff);
        }

        if (FLAGS_yacl_set_condition_flow) {
            feedas_feed::asp_req_t* asp_req_idl = TD(q_ctx).asp_req_idl;
            CHECK_WARNING_RETURN(asp_req_idl != NULL);

            int src_num = asp_req_idl->src_list().size();
            bool src_num_valid = (MAX_SRC_NUM > src_num) && (src_num > 0);
            CHECK_STAT(src_num_valid, -1, "invalid request! [version=%u query=%s src_num=%lu page_no=%d]",
                    asp_req_idl->m_from_upper_ui()->version(),
                    asp_req_idl->m_from_upper_ui()->query(),
                    asp_req_idl->src_list().size(),
                    asp_req_idl->m_from_upper_ui()->page_no());

            int idx = 0;
            feedas_feed::asp_src_t* p_asp_src = asp_req_idl->mutable_src_list(idx);
            CHECK_STAT(p_asp_src != NULL, -1, "asp_src_list(%d) is NULL", idx);

            // 以第一个srcid作为yacl_condition FLOW 的值
            int src_id = p_asp_src->m_from_upper_ui()->src_id();
            bool src_valid = src_id > 0 && src_id < MAX_SRCID_RANGE;
            CHECK_STAT(src_valid, -1, "(%d)th Wrong src id[%d]", 0, p_asp_src->m_from_upper_ui()->src_id());

            char srcid_buff[YACL_CONDITION_BUFFER_LEN];
            snprintf(srcid_buff, sizeof(srcid_buff), "%d", src_id);
            ym.set_condition(*thread_ctx, "FLOW", srcid_buff);
        }
        CHECK_FUNC(ym.set_all_condition_value(*thread_ctx), -1, "YaclManager set condition failed!");
    }

    // 3.保存ovlexp_info并merge
    TD(q_ctx).ovlexp_info->assign(*p_ovlexp);
    if (FLAGS_yacl_merge_ovlexp) {
        CHECK_FUNC((ym.context_merge_overlap(*thread_ctx, p_ovlexp)),
                -1, "failed to merge ovlexp");
    }

    // 用'_'分割
    if (cat_all_expids(TD(q_ctx).ovlexp_info, TD(q_ctx).ovlexp_id_list,
                sizeof(TD(q_ctx).ovlexp_id_list), '_') < 0) {
        CWARNING_LOG("ovlexp cat all expid failed!");
    }

    return 0;
}

void copy_lvlexp(control_header_pb::lvlexp_t* lvlexp_info, 
        const control_header::lvlexp_t& lvlexp_info_idl) {
    if (lvlexp_info == NULL) {
        CWARNING_LOG("lvlexp_info is NULL");
        return;
    }
    lvlexp_info->set_cmd(lvlexp_info_idl.cmd());
    lvlexp_info->set_status(lvlexp_info_idl.status());
    for (size_t i = 0; i < lvlexp_info_idl.routes_size(); ++i) {
        control_header_pb::route_t* route_info = lvlexp_info->add_routes();
        const ::control_header::route_t& route_info_idl = lvlexp_info_idl.routes(i);
        route_info->set_communication_name(route_info_idl.communication_name());
        route_info->set_expect_route_path(route_info_idl.expect_route_path());
        route_info->set_actual_route_path(route_info_idl.actual_route_path());
        route_info->set_status(route_info_idl.status());
        for (size_t j = 0; j < route_info_idl.backup_route_path_size(); ++j) {
            route_info->add_backup_route_path(route_info_idl.backup_route_path(j));
        }
    }
}

void copy_ovlexp(control_header_pb::ovlexp_t* ovlexp_info, 
        const control_header::ovlexp_t& ovlexp_info_idl) {
    if (ovlexp_info == NULL) {
        CWARNING_LOG("ovlexp_info is NULL");
        return;
    }
    for (size_t i = 0; i < ovlexp_info_idl.module_params_size(); ++i) {
        control_header_pb::module_param_t* module_info = ovlexp_info->add_module_params();
        if (module_info == NULL) {
            CWARNING_LOG("module_info is NULL");
            return;
        }
        const ::control_header::module_param_t& module_info_idl = ovlexp_info_idl.module_params(i);
        module_info->set_module_name(module_info_idl.module_name());
        for (size_t para_idx = 0; para_idx < module_info_idl.params_size(); ++para_idx) {
            control_header_pb::ovlexp_param_t* para = module_info->add_params();
            if (para == NULL) {
                CWARNING_LOG("module_info is NULL");
                return;
            }
            const control_header::ovlexp_param_t & para_idl = module_info_idl.params(para_idx);
            para->set_name(para_idl.name());
            para->set_value(para_idl.value());
        }
        for (size_t id = 0; id < module_info_idl.exp_ids_size(); ++id) {
            module_info->add_exp_ids(module_info_idl.exp_ids(id));
        }
    }
    for (size_t i = 0; i < ovlexp_info_idl.exp_ids_size(); ++i) {
        ovlexp_info->add_exp_ids(ovlexp_info_idl.exp_ids(i));
    }
}

template <class M, class T>
void protoz_copy_from_proto(const M& from, T* to, __decltype(&T::ShallowCopyFrom)) {
    std::string str;
    from.SerializeToString(&str);
    to->ParseFromString(str);
}

void ReqProcessModule::parse_float_blue_word_list(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();
    if (get_general_trans_list(aspreq_data.general_trans_list_map,
                FBWL, general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            const std::string& word_str = pair.value();
            if (!word_str.empty()) {
                aspreq_data.float_blue_word_list.push_back(word_str);
                CDEBUG_LOG("aspreq get real component word :[%s]",
                        word_str.c_str());
            }
        }
    }
}

int ReqProcessModule::parse_router_info(
        im::remix::Environment *env, im::remix::QueryContext* q_ctx) {
    if (!FLAGS_use_baidu_rpc) {
        CHECK_WARNING_RETURN(env);
        CHECK_WARNING_RETURN(q_ctx);
        get_ip(q_ctx->get_upstream_data()->_client_fd,
                    TD(q_ctx).aspreq_data.router_ip,
                    sizeof(TD(q_ctx).aspreq_data.router_ip));
        CDEBUG_LOG("request is from router_ip:%s",
                TD(q_ctx).aspreq_data.router_ip);
    }

    return 0;
}

char REMOVE_TITLE_WILDCARD_PRODUCT[] = "remove_title_wildcard_product";
void ReqProcessModule::select_remove_title_wildcard_product(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    if (RemoveTitleWildcardProduct::seek(app_sid, tu) != NULL) {
        CDEBUG_LOG("tu[%s] app_sid[%s] need remove title wildcard", tu, app_sid);
        td.is_need_remove_title_wildcard = true; 
    } else if (RemoveTitleWildcardProduct::seek(app_sid, "*") != NULL) {
        CDEBUG_LOG("tu[*] app_sid[%s] need remove title wildcard", app_sid);
        td.is_need_remove_title_wildcard = true; 
    } 
}

void ReqProcessModule::_normalize_device_id(im::remix::QueryContext* q_ctx,
                                            std::string& normalized_device_id,
                                            uint32_t& device_id_type) {
    // 如果 已经传入 device_id 直接使用 device_id
    const std::string& device_id = TD(q_ctx).aspreq_data.device_id;
    const std::string& mob_cuid = TD(q_ctx).aspreq_data.mob_cuid;
    if (!device_id.empty() && device_id != "0") {
        normalized_device_id.assign(device_id.begin(), device_id.end());
    } else if (!mob_cuid.empty()) {
        // cu_id包含"|"时"|"后半段是IMEI逆序，否则为加密后的idfa
        // idfa解密方式不明确，暂时直接传输密文
        const std::string& mob_cuid = TD(q_ctx).aspreq_data.mob_cuid;
        size_t pos = mob_cuid.find("|");
        if (pos != std::string::npos) {
            std::string imei = mob_cuid.substr(pos + 1);
            if (imei.size() == 15 || imei.size() == 16) { // imei为15或16位
                normalized_device_id.assign(imei.rbegin(), imei.rend());
            }
        }
    }

    // 归一化
    if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (g_switches_on(fix_dpa_deviceid_android)) {
            if(TD(q_ctx).pa_is_use_oaid) {
                device_id_type = DEVICE_ID_TYPE_OAID;
                return;
            } else {
                // imei
                device_id_type = DEVICE_ID_TYPE_IMEI;
            }
            StringToLowerASCII(normalized_device_id);
        } else {
            if (g_switches_on(dpa_support_oaid) && TD(q_ctx).pa_is_only_oaid) {
                device_id_type = DEVICE_ID_TYPE_OAID;
                return;
            } else {
                // imei
                device_id_type = DEVICE_ID_TYPE_IMEI;
            }
            // IMEI小写
            StringToLowerASCII(normalized_device_id);
        }
    } else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        // IDFA大写
        StringToUpperASCII(normalized_device_id);
        device_id_type = DEVICE_ID_TYPE_IDFA;
    }
}

int ReqProcessModule::_encrypt_device_id(im::remix::QueryContext* q_ctx,
                                         const std::string& normalized_device_id,
                                         std::string& md5_device_id,
                                         std::string& base64_device_id) {
    const std::string& device_id = normalized_device_id;
    if (device_id.empty() || device_id == "0") {
        return 0;
    }
    if (device_id == "000000000000000" || device_id == "00000000-0000-0000-0000-000000000000") {
        return 0;
    }

    // md5编码
    unsigned char encrypt_buf[EVP_MAX_MD_SIZE] = {'\0'};
    unsigned int encrypt_device_id_len = 0;
    if (0 == EVP_DigestInit_ex(get_self_context(q_ctx)->get_evp_ctx(), EVP_md5(), NULL)) {
        CWARNING_LOG("EVP_DigestInit_ex fail");
        return -1;
    }
    if (0 == EVP_DigestUpdate(get_self_context(q_ctx)->get_evp_ctx(), device_id.c_str(), device_id.length())) {
        CWARNING_LOG("EVP_DigestUpdate fail");
        return -1;
    }
    if (0 == EVP_DigestFinal_ex(get_self_context(q_ctx)->get_evp_ctx(), encrypt_buf, &encrypt_device_id_len)) {
        CWARNING_LOG("EVP_DigestFinal_ex fail");
        return -1;
    }
    if (0 == EVP_MD_CTX_cleanup(get_self_context(q_ctx)->get_evp_ctx())) {
        CWARNING_LOG("EVP_DigestFinal_ex fail");
    }

    // base64 encode using openssl library
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO *bmem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, bmem);
    BIO_write(b64, encrypt_buf, encrypt_device_id_len);
    BIO_flush(b64);
    BUF_MEM *bptr = NULL;
    BIO_get_mem_ptr(b64, &bptr);
    if (bptr == NULL) {
        BIO_free_all(b64);
        return -1;
    }
    if (bptr->data == NULL) {
        // some error happened
        BIO_free_all(b64);
        return -1;
    }
    // 256编码到64长度为原4/3
    const size_t BASE64_BUF_LEN = (size_t)(EVP_MAX_MD_SIZE * 1.5);
    char base64_buf[BASE64_BUF_LEN];
    int print_len = BASE64_BUF_LEN;
    if (bptr->length < BASE64_BUF_LEN) {
        print_len = bptr->length + 1;
    }
    if (bptr->length >= bptr->max) {
        CWARNING_LOG("bptr.length[%u] >= bptr.max[%u]", bptr->length, bptr->max);
        BIO_free_all(b64);
        return -1;
    } else {
        bptr->data[bptr->length] = '\0';
    }
    int enc_len = snprintf(base64_buf, print_len, "%s", bptr->data);
    BIO_free_all(b64);
    if (enc_len < 0 || enc_len >= print_len) {
        return -1;
    }
    // Web Safe
    // ‘-’, ‘_’, ‘’依次代替‘+’, ‘/’, ‘=’
    for (int i = 0; i < enc_len; ++i) {
        if (base64_buf[i] == '+') {
            base64_buf[i] = '-';
        } else if (base64_buf[i] == '/') {
            base64_buf[i] = '_';
        } else if (base64_buf[i] == '=') {
            base64_buf[i] = '\0';
            break;
        }
    }

    md5_device_id.assign(base::HexEncode(encrypt_buf, encrypt_device_id_len));
    base64_device_id.assign(base64_buf);
    CDEBUG_LOG("deviceid: [%s][%s][%s]", 
            device_id.c_str(), 
            md5_device_id.c_str(), 
            base64_device_id.c_str());
    return 0;
}

void ReqProcessModule::fill_aspreq_url_wildcard_map(
        im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 != aspreq_data.aspreq_url_wildcard_map.create(ASPREQ_MAP_LEN)) {
        CFATAL_LOG("aspreq_url_wildcard_map create fail");
    }

    ThreadData& td = TD(q_ctx);
    //获得时间戳
    timeval ts;
    gettimeofday(&ts, NULL);
    bsl::string str_tm;
    if (g_switches_on(tm_diff_xinxin)) {
        str_tm.appendf("%ld", 100);
    }
    else
    {
        str_tm.appendf("%ld", ts.tv_sec * 1000 + ts.tv_usec / 1000);
    }

    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OS, aspreq_data.os_id);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_TS, str_tm);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_EXTERNAL_FLOW_TYPE, TD(q_ctx).gid);
    
    //ip=123.34.221.1&ip_type=v4
    //ip=2001:da8:208:10::6&ip_type=v6
    bsl::string ip_type="&ip_type=v";//非常重要,不可随意改动
    bsl::string ip_str_with_type;
    if (g_switches_on(add_ipv6_support)) {
        // ipv6
        auto ipv6_len = strlen(aspreq_data.user_ipv6_str);
        char* final_ipv6 = ipv6_len ? aspreq_data.user_ipv6_str: "NULL";
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IPV6, final_ipv6);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IPV6, final_ipv6);
        CDEBUG_LOG("set final_ipv6 into aspreq_url_wildcard_map:[%s]", final_ipv6);

        // ipv4
        if (aspreq_data.user_ip == 0) {
            if (ipv6_len) {
                ip_type.appendf("%u",6);
                ip_str_with_type.appendf("%s%s", final_ipv6, ip_type.c_str());
            } else {
                ip_str_with_type.appendf("%s", final_ipv6); // 即为NULL
            }
            CDEBUG_LOG("Append for IPV4 with final_ipv6, ip_str_with_type:[%s]", ip_str_with_type.c_str());
        } else {
            ip_type.appendf("%u",4);
            ip_str_with_type.appendf("%s%s", aspreq_data.user_ip_str, ip_type.c_str());
            CDEBUG_LOG("Append for IPV4 with self, ip_str_with_type:[%s]", ip_str_with_type.c_str());
        }
    } else {
        if (aspreq_data.user_ip == 0) {
            ip_type.appendf("%u",6);
            ip_str_with_type.appendf("%s%s", aspreq_data.user_ipv6_str, ip_type.c_str());
        } else {
            ip_type.appendf("%u",4);
            ip_str_with_type.appendf("%s%s", aspreq_data.user_ip_str, ip_type.c_str());
        }
    }

    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IP, 
            ip_str_with_type);
    
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_BAIDU_ID, aspreq_data.baidu_id);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_CUID, aspreq_data.mob_cuid);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OS_VER, aspreq_data.os_version);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_ANDROID_VER, aspreq_data.android_version);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_APP_VER, aspreq_data.app_version);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_CP_ID, aspreq_data.cp_id);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_CHAN_ID, aspreq_data.channel_id);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_SID, aspreq_data.search_id);

    if (!g_switches_on(android_id_encode)) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_ANDROID_ID,
                aspreq_data.android_id);
    } else {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_ANDROID_ID,
                aspreq_data.android_id_encode);

    }
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_ANDROID_ID_MD5, aspreq_data.android_id_md5);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_PLACE_ID, aspreq_data.place_id);
    if (g_switches_on(enable_parse_user_device_mac)) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_USER_DEVICE_MAC_MD5, aspreq_data.mac_md5);
        CDEBUG_LOG("set URL_WILDCARD_USER_DEVICE_MAC_MD5 with aspreq_data.mac_md5[%s]",
                          aspreq_data.mac_md5); 
        if (g_switches_on(add_new_mac_format)) {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_NOCOLON_MAC_MD5, aspreq_data.mac_nocolon_md5);
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_NOCOLON_MAC_MD5, aspreq_data.mac_nocolon_md5);
        }
    }

    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_SIZE, aspreq_data.screen_width_height);
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_SIZE, aspreq_data.screen_width_height);

    if (g_switches_on(url_wildcard_rta_exp) && PD()->global_params_conf->has_bes_rta_exp_num_list()) {
        const std::string& bes_rta_exp_num_list = PD()->global_params_conf->bes_rta_exp_num_list();   
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_RTA_EXP, bes_rta_exp_num_list);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_RTA_EXP, bes_rta_exp_num_list);
    }
    // 增加安卓设备oaid通配符
    if (g_switches_on(url_wildcard_oaid)) {
        if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_oaid_md5[0] != '\0')) {
            // 大括号格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OAID_MD5, aspreq_data.raw_oaid_md5);
            CDEBUG_LOG("parse_original_mobileid: set URL_WILDCARD_OAID_MD5 with aspreq_data.raw_oaid_md5[%s]", aspreq_data.raw_oaid_md5);

            // 下划线格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID_MD5, aspreq_data.raw_oaid_md5);
            CDEBUG_LOG("parse_original_mobileid: set MZ_URL_WILDCARD_OAID_MD5 with aspreq_data.raw_oaid_md5[%s]", aspreq_data.raw_oaid_md5);
        } else {
            // 大括号格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OAID_MD5, aspreq_data.oaid_md5);
            CDEBUG_LOG("set URL_WILDCARD_OAID with aspreq_data.oaid_md5[%s]",
                    aspreq_data.oaid_md5);
            // 下划线格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID_MD5, aspreq_data.oaid_md5);
            CDEBUG_LOG("set MZ_URL_WILDCARD_OAID with aspreq_data.oaid_md5[%s]", 
                    aspreq_data.oaid_md5);
        }
    }
    if (g_switches_on(url_willcard_original_oaid)) {

        if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_oaid[0] != '\0')) {
            // 大括号格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OAID, aspreq_data.raw_oaid);
            CDEBUG_LOG("parse_original_mobileid: set URL_WILDCARD_OAID with aspreq_data.raw_oaid[%s]", aspreq_data.raw_oaid);
            
            // 下划线格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID, aspreq_data.raw_oaid);
            CDEBUG_LOG("parse_original_mobileid: set MZ_URL_WILDCARD_OAID with aspreq_data.raw_oaid[%s]", aspreq_data.raw_oaid);

        } else {
            // 大括号格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OAID, aspreq_data.oaid);
            CDEBUG_LOG("set URL_WILDCARD_OAID original with aspreq_data.oaid[%s]",
                            aspreq_data.oaid);
            // 下划线格式
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID, aspreq_data.oaid);
            CDEBUG_LOG("set MZ_URL_WILDCARD_OAID original with aspreq_data.oaid[%s]",
                            aspreq_data.oaid); 
        }
    }

    if (g_switches_on(monitor_url_add_media_id)){
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_MEDIA_ID, aspreq_data.media_id);
        CDEBUG_LOG("set URL_WILDCARD_MEDIA_ID with aspreq_data.media_id[%lu]",
                          aspreq_data.media_id);
    }

    //填充client_idfa
    //此处直接进行填充
    //后续替换时根据广告列表中user_id在本地词表的seek结果
    //决定是否利用map中的值进行填充
    FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_CLIENT_IDFA, aspreq_data.client_idfa);
    //填充idfa|imei|imei_md5
    
    // 只有BES生效,对手百不影响
    if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_idfa[0] != '\0')) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IDFA, aspreq_data.raw_idfa);
        CDEBUG_LOG("parse_original_mobileid: set URL_WILDCARD_IDFA with aspreq_data.raw_idfa[%s]", aspreq_data.raw_idfa);
    } else {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IDFA, aspreq_data.idfa);
    }

    // 只有BES生效,对手百不影响
    if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_imei[0] != '\0')) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IMEI, aspreq_data.raw_imei);
        CDEBUG_LOG("parse_original_mobileid: set URL_WILDCARD_IMEI with aspreq_data.raw_imei[%s]", aspreq_data.raw_imei);
    } else {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IMEI, aspreq_data.imei);
    }
    
    // 只有BES生效,对手百不影响
    if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_imei_md5[0] != '\0')) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IMEI_MD5, aspreq_data.raw_imei_md5);
        CDEBUG_LOG("parse_original_mobileid: set URL_WILDCARD_IMEI_MD5 with aspreq_data.raw_imei_md5[%s]", aspreq_data.raw_imei_md5);
    } else {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_IMEI_MD5, aspreq_data.imei_md5);
    }

    if (g_switches_on(exposure_url_enable)) {
        if (strlen(aspreq_data.encoded_ua_new) > 0) {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_UA, aspreq_data.encoded_ua_new);
            CDEBUG_LOG("replace fix URL_WILDCARD_UA with [%s]", aspreq_data.encoded_ua_new);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_UA, aspreq_data.encoded_ua);
            CDEBUG_LOG("use old ua [%s]", aspreq_data.encoded_ua);
        }
    }

    // 新增秒针 __XXX__ 格式通配符 参考：http://i.miaozhen.com/mobile/mobile_tracking_api.html
    if (g_switches_on(miaozhen_url_wildcard)){
        // os对应的映射关系与以前不同
        // 现有： 0：其他   1:ios   2:Android   3:Windows Phone  
        // 秒针： 0:Android 1:ios   2:Windows Phone 3:其他
        std::string tmp_os;
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            tmp_os = "0";
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            tmp_os = "1";
        } else if (aspreq_data.os_id == MOB_OS_ID_WINDOWS) {
            tmp_os = "2"; 
        } else {
            tmp_os = "3";
        }
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OS, tmp_os);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IP, ip_str_with_type);

        // 只影响BES, 不影响手百流量
        if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_idfa[0] != '\0')) {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IDFA, aspreq_data.raw_idfa);
            CDEBUG_LOG("parse_original_mobileid: set MZ_URL_WILDCARD_IDFA with aspreq_data.raw_idfa[%s]", aspreq_data.raw_idfa);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IDFA, aspreq_data.idfa);
        }
        if (g_switches_on(parse_original_mobileid) && (aspreq_data.raw_imei_md5[0] != '\0')) {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IMEI_MD5, aspreq_data.raw_imei_md5); 
            CDEBUG_LOG("parse_original_mobileid: set MZ_URL_WILDCARD_IMEI_MD5 with aspreq_data.raw_imei_md5[%s]", aspreq_data.raw_imei_md5);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_IMEI_MD5, aspreq_data.imei_md5);
        }
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_ANDROID_ID, aspreq_data.android_id_encode);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_ANDROID_ID_MD5, aspreq_data.android_id_md5);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_USER_DEVICE_MAC_MD5, aspreq_data.mac_md5);
        CDEBUG_LOG("set miaozhen url wildcard finish at req");

    }
    if (g_switches_on(compatible_wildcard)) {
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_ANDROID_VER, aspreq_data.android_version);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_APP_VER, aspreq_data.app_version);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_BAIDU_ID, aspreq_data.baidu_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_CHAN_ID, aspreq_data.channel_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_CLIENT_IDFA, aspreq_data.client_idfa);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_CP_ID, aspreq_data.cp_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_CUID, aspreq_data.mob_cuid);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_EXTERNAL_FLOW_TYPE, TD(q_ctx).gid);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_MEDIA_ID, aspreq_data.media_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_PLACE_ID, aspreq_data.place_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_SID, aspreq_data.search_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_TS, str_tm);
        if (strlen(aspreq_data.encoded_ua_new) > 0) {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_UA, aspreq_data.encoded_ua_new);
            CDEBUG_LOG("replace fix URL_WILDCARD_UA with [%s]", aspreq_data.encoded_ua_new);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_UA, aspreq_data.encoded_ua);
            CDEBUG_LOG("use old ua [%s]", aspreq_data.encoded_ua);
        }
       CDEBUG_LOG("add compatible_wildcard");
    }

    if (g_switches_on(wildcard_url_encode) && strlen(aspreq_data.caid_json) > 10) {
        char encoded_tmp_value[MAX_ADV_JSON_LEN] = {0};
        if (!im_url_encode(encoded_tmp_value, sizeof(encoded_tmp_value), aspreq_data.caid_json)) {
            CWARNING_LOG("url_encode fail[%s]", aspreq_data.caid_json);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_CAID_JSON, encoded_tmp_value);
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_CAID_JSON, encoded_tmp_value);
            CDEBUG_LOG("caid_json wildcard is[%s]", encoded_tmp_value);
        }
    }

    if (g_switches_on(add_aaid) && strlen(aspreq_data.aaid_json) > 10) {
        char encoded_tmp_value[MAX_ADV_JSON_LEN] = {0};
        if (!im_url_encode(encoded_tmp_value, sizeof(encoded_tmp_value), aspreq_data.aaid_json)) {
            CWARNING_LOG("url_encode fail[%s]", aspreq_data.aaid_json);
        } else {
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_AAID_JSON, encoded_tmp_value);
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_AAID_JSON, encoded_tmp_value);
            CDEBUG_LOG("aaid_json wildcard is[%s]", encoded_tmp_value);
        }
    }

    if (g_switches_on(add_wildcard_mobile_model)) {
        char encoded_tmp_value[MAX_ADV_URL_LEN] = {0};
        // 无需判断 im_url_encode 是否执行成功, 若 aspreq_data.mobile_model 为空, 或 im_url_encode 执行失败, 则用 "NULL" 替换通配符
        im_url_encode(encoded_tmp_value, sizeof(encoded_tmp_value), aspreq_data.mobile_model);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_MOBILE_MODEL, encoded_tmp_value);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_MOBILE_MODEL, encoded_tmp_value);
        CDEBUG_LOG("mobile_model wildcard is [%s]", encoded_tmp_value);
    }

    if (g_switches_on(configurable_wildcard_from_afd)) {
        //之前已经从afd下发的general_trans_data里解析到aspreq_data.general_trans_value_map里
        //在这里读取配置，将general_trans_value_map里的key value映射到通配符的key value
        int wildcard_from_afd_size = PD()->wildcard_from_afd_conf->wildcard_from_afd_size();
        CDEBUG_LOG("configurable_wildcard wildcard size[%d]", wildcard_from_afd_size);
        for (int i = 0; i < wildcard_from_afd_size; ++i) {
            if (1 != PD()->wildcard_from_afd_conf->wildcard_from_afd(i).alive()) {
                continue;
            }
            std::string wildcard_key = 
                PD()->wildcard_from_afd_conf->wildcard_from_afd(i).wildcard_key();
            std::string general_trans_map_key = 
                PD()->wildcard_from_afd_conf->wildcard_from_afd(i).general_trans_map_key();
            char tmp_value[NORMAL_BUFFER_LEN] = {0};//NORMAL_BUFFER_LEN = 512
            if (!get_general_trans_value(aspreq_data.general_trans_value_map, general_trans_map_key.c_str(),
                    tmp_value, NORMAL_BUFFER_LEN)) {
                CDEBUG_LOG("configurable_wildcard cannot get_general_trans_value key[%s]",
                        general_trans_map_key.c_str());
                if (!g_switches_on(fix_wildcard_from_afd)) {
                    continue;
                }
            }
            if (g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut) && aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                if (wildcard_key == "__BT__") {
                    std::string& rta_ios_bt = TD(q_ctx).rta_ios_bt;
                    if (!g_switches_on(bes_rta_fix_bt_ut) || check_bt_format(tmp_value)) {
                        rta_ios_bt = tmp_value;
                        CDEBUG_LOG("rta_ios_bt[%s] is ok", rta_ios_bt.c_str());
                    }
                    CDEBUG_LOG("rta get ios BT:[%s]", rta_ios_bt.c_str());
                }
                if (wildcard_key == "__UT__") {
                    std::string& rta_ios_ut = TD(q_ctx).rta_ios_ut;
                    if (g_switches_on(bes_ios_ut_update)) {
                        replace_char_str(tmp_value, ',', '.');
                        CDEBUG_LOG("bes_ios_ut_update __UT__[%s]", tmp_value);
                    }
                    if (!g_switches_on(bes_rta_fix_bt_ut) || check_ut_format(tmp_value)) {
                        rta_ios_ut = tmp_value;
                        CDEBUG_LOG("rta_ios_ut[%s] is ok", rta_ios_ut.c_str());
                    }
                    CDEBUG_LOG("rta get ios UT:[%s]", rta_ios_ut.c_str());
                }
            }

            if (g_switches_on(bes_adapt_honor_oaid) &&
                       (aspreq_data.oaid_r[0] != 0 ) &&
                       (wildcard_key == URL_WILDCARD_HUAWEI_OAID_MD5 || wildcard_key == MZ_URL_WILDCARD_HUAWEI_OAID_MD5)) {
                    MDString(tmp_value, aspreq_data.oaid_r);
                    CDEBUG_LOG("hit wildcard_key[%s] wildcard_value[%s]", wildcard_key.c_str(), tmp_value);
            }
            
            FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, wildcard_key, tmp_value);
            CDEBUG_LOG("configurable_wildcard wildcard[%s] map_key[%s] value[%s]",
                    wildcard_key.c_str(), general_trans_map_key.c_str(), tmp_value);
        }
    }

    if (g_switches_on(nad_render_pa_wildcard)) {
        std::string normalized_device_id;
        // 存入td, 后续dpa相关Module无需再计算device_id
        _normalize_device_id(q_ctx, normalized_device_id, td.device_id_type);
        _encrypt_device_id(q_ctx, normalized_device_id, td.md5_device_id, td.base64_device_id);
        CDEBUG_LOG("nad_render_pa_wildcard: base64_device_id[%s] device_id_type[%u]", 
                        td.base64_device_id.c_str(), td.device_id_type);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_DEVICE_ID, td.base64_device_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_DEVICE_ID_TYPE, td.device_id_type);
    }
    
    if (g_switches_on(wildcards_add_os_type)) {
        CDEBUG_LOG("wildcards_add_os_type source");
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OS_VERSION, aspreq_data.android_version);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OS_VERSION, aspreq_data.android_version);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, URL_WILDCARD_OS_TYPE, aspreq_data.os_id);
        FILL_URL_MAP(aspreq_data.aspreq_url_wildcard_map, MZ_URL_WILDCARD_OS_TYPE, aspreq_data.os_id);
    }

    CDEBUG_LOG("fill aspreq_url_wildcard_map finish");
}

// 判断当前pv的sid是否命中十点项目实验列表
int parse_sid_list_to_sign_project_shidian_flag(
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    std::string revert_sid_list_str = PD()->global_params_conf->project_shidian_revert_sid_list();
    std::vector<std::string> revert_sid_vec;
    string_split(revert_sid_vec, revert_sid_list_str.c_str(), ',');

    for(int idx = 0; idx < revert_sid_vec.size(); ++idx) {
        std::string sid = revert_sid_vec[idx];
        if (aspreq_data.gr_sid_list.find(sid.c_str()) != bsl::string::npos) {
            // 标识本次pv命中十点项目长期revert实验
            td.project_shidian_revert_flag = true;
            CDEBUG_LOG("hit shidian revert sid[%s]", sid.c_str());
            break;
        }
    }
    CDEBUG_LOG("project_shidian_revert_flag[%d] revert_sid_list_str[%s]",
            td.project_shidian_revert_flag, revert_sid_list_str.c_str());

    return 0;
}

char HC_GAME_VERTICAL_INFO_DICT[] = "huichuan_game_vertical_info_dict";
char ENCOURAGE_VIDEO_STRUCTURED_DICT[] = "encourage_video_structured_dict";
char TU_BES_LEVEL_DICT[] = "tu_bes_level_dict";
char TRANS_ACT_BES_LEVEL_BLACKLIST[] = "trans_act_bes_level_blacklist";
char SIMULATIONLOG_CUID_WHITELIST_DICT[] = "simulationlog_cuid_whitelist_dict";
char SIMULATIONLOG_IMEI_WHITELIST_DICT[] = "simulationlog_imei_whitelist_dict";
char DEVICE_ID_BLACKLIST_DICT[] = "device_id_blacklist_dict";
char BUNDLE_ID_APPSID_BLACK_DICT[] = "bundle_id_appsid_black_dict";
char APPSID_CROWD_TAG[] = "appsid_crowd_tag";
char BUY_SELL_CROWD_MINING_TYPE[] = "buy_sell_crowd_mining_type";
char APPSID_PROPERTY[] = "appsid_property";
int ReqProcessModule::parse_aspreq_data(
        im::remix::Environment *env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(env);
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;

    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    feedas_feed::_asp_req_from_asp_t* asp_info_req = asp_req_idl->m_from_asp();

    if (g_switches_on(parse_as_plat) && asp_ui_req->has_as_ori_plat()) {
        aspreq_data.ori_platform = asp_ui_req->as_ori_plat();
        CDEBUG_LOG("parse ori_platform[%s]", aspreq_data.ori_platform.c_str());
    }

    if (g_switches_on(dynamic_quota) && asp_ui_req->has_dynamic_quota()) {
        //解析afdbes下发
        CDEBUG_LOG("parse afdbes dynamic adv quota");
        uint32_t dynamic_quota_size = asp_ui_req->dynamic_quota_size();
        for (uint32_t i = 0; i < dynamic_quota_size; ++i) {
            const feedas_feed::_dynamic_adv_quota& _module_quota = asp_ui_req->dynamic_quota(i);
            aspreq_data.dynamic_quota[_module_quota.module_enum()] = _module_quota.adv_quota();
        }
    }

    //解析general_trans_data，先存到map里
    int res = parse_general_trans_data_map(q_ctx);
    if (res == -1) {
        CWARNING_LOG("failed to parse_general_trans_data_map");
    } else {
        CDEBUG_LOG("successfully parse_general_trans_data_map");
    }
    // 解析additional_limit信息
    // AdditionalLimit字段在tianlu-interface.proto中和feedproxy_interface.proto中
    // 是两个不同的字段，只是name一致。担心后面as也要用其中的字段,所以这里解析存储于td中。
    // 如果未来长期一段时间as都不需要其中的字段,可以将两个接口中的字段统一成完全相同，as直接用
    // CopyFrom将该字段透传给下游feedproxy,从而后续的需求as就可以不用再开发。
    if (g_switches_on(addi_limit) && asp_ui_req->has_additional_limit()) {
        try {
            std::string addi_limit_str("");
            uint32_t addi_limit_size = 0;
            const void* addi_limit_pb = asp_ui_req->additional_limit(&addi_limit_size);
            if (addi_limit_size != 0 && (addi_limit_pb != NULL)) { 
                addi_limit_str.append((const char*)addi_limit_pb, addi_limit_size);
                td._tianlu_additional_limit.ParseFromString(addi_limit_str);
                CDEBUG_LOG("tianlu additional limit:%s", td._tianlu_additional_limit.DebugString().c_str());
            }
        } AS_EXCEPT_CATCH(-1)
    }
    if (g_switches_on(cold_boot_pv_tag) && asp_ui_req->has_cold_boot_info()) {
        try {
            std::string cold_boot_info_str("");
            uint32_t cold_boot_info_size = 0;
            const void* cold_boot_info_pb = asp_ui_req->cold_boot_info(&cold_boot_info_size);
            if (cold_boot_info_size != 0 && (cold_boot_info_pb != NULL)) {
                cold_boot_info_str.append((const char*)cold_boot_info_pb, cold_boot_info_size);
                td._cold_boot_info.ParseFromString(cold_boot_info_str);
                CDEBUG_LOG("tianlu cold_boot_info:%s", td._cold_boot_info.DebugString().c_str());
            }
        } AS_EXCEPT_CATCH(-1)
    }

    if (g_switches_on(add_adx_trans) && asp_ui_req->has_adx_trans_req()) {
        try {
            std::string adx_trans_req_str("");
            uint32_t adx_trans_req_size = 0;
            const void* adx_trans_req_pb = asp_ui_req->adx_trans_req(&adx_trans_req_size);
            if (adx_trans_req_size != 0 && (adx_trans_req_pb != NULL)) {
                adx_trans_req_str.append((const char*)adx_trans_req_pb, adx_trans_req_size);
                td.aspreq_data.adx_trans_req.ParseFromString(adx_trans_req_str);
                CDEBUG_LOG("tianlu adx_trans_req:%s", td.aspreq_data.adx_trans_req.ShortDebugString().c_str());
            }
        } AS_EXCEPT_CATCH(-1)
    }
    if (g_switches_on(add_style_candidates) && asp_ui_req->has_style_candidates()){
        try {
            std::string style_candidates_str("");
            uint32_t style_candidates_size = 0;
            const void* style_candidates_pb = asp_ui_req->style_candidates(&style_candidates_size);
            if (style_candidates_size != 0 && (style_candidates_pb != NULL)) {
                style_candidates_str.append((const char*)style_candidates_pb, style_candidates_size);
                td.aspreq_data.style_candidates.ParseFromString(style_candidates_str);
                CDEBUG_LOG("tianlu style_candidates:%s", td.aspreq_data.style_candidates.ShortDebugString().c_str());
            }
        } AS_EXCEPT_CATCH(-1)       
    }
    if (asp_ui_req->has_common_filter_trans_data()) {
        try {
            std::string common_filter_trans_data_str("");
            uint32_t common_filter_trans_data_size = 0;
            const void* common_filter_trans_data_pb =
                asp_ui_req->common_filter_trans_data(&common_filter_trans_data_size);
            if (common_filter_trans_data_size != 0 && common_filter_trans_data_pb != NULL) {
                common_filter_trans_data_str.append(
                        (const char*)common_filter_trans_data_pb, common_filter_trans_data_size);
                td._common_filter_trans_data.ParseFromString(common_filter_trans_data_str);
                CDEBUG_LOG("tianlu common_filter_trans_data[%s]",
                        td._common_filter_trans_data.ShortDebugString().c_str());
            }
        } AS_EXCEPT_CATCH(-1)
    }

    try {
    // 先解析数据源信息
    CHECK_FUNC(parse_src_info(q_ctx), -1, "failed to parse asp-src_info");

    // 解析wepvq
    if (asp_req_idl->has_from_router()) {
        const feedas_feed::_router_as_req_head_t& router_info = asp_req_idl->from_router();
        if (router_info.has_wepvq()) {
            aspreq_data.wepvq = router_info.wepvq();
        }
    }

    // 如果使用sf框架，则将解析search_id前置
    if (!g_switches_on(besas_enable_main_sf)) {
        // 解析search_id
        aspreq_data.qid[0] = asp_ui_req->s1();
        aspreq_data.qid[1] = asp_ui_req->s2();
        aspreq_data.qid_64 = (((uint64_t)aspreq_data.qid[0]) << 32) | (aspreq_data.qid[1]);
        aspreq_data.search_id = td.stringpool.snprintf(
                MAX_SEARCHID_LEN, "%08x%08x",
                aspreq_data.qid[0], aspreq_data.qid[1]);
        CHECK_STAT(aspreq_data.search_id != NULL, -1,
                "failed to malloc search_id");
        _g_feedas_search_id = aspreq_data.search_id;
        _g_feedas_search_id_uint64 = aspreq_data.qid_64;
        td.rand_seed = aspreq_data.qid[1];
    }

    if (FLAGS_qa_full_cov) {
        bthread_setspecific(for_ep::bthread_for_ep_sid, (void *)aspreq_data.search_id);
        snprintf(for_ep::thread_for_ep_sid, MAX_SEARCHID_LEN, "%s", aspreq_data.search_id);
    }

    CDEBUG_LOG("search_id[%08x%08x] qid1[%u] set rand_seed[%u]", aspreq_data.qid[0], aspreq_data.qid[1], aspreq_data.qid[1], td.rand_seed);
    CDEBUG_LOG("[sf_log] begin in %s %s ctx:%p %p %p %p", __FILE__, aspreq_data.search_id, q_ctx, &TD(q_ctx), thread_data_ptr, xbox::xbox_query_context);

    // 解析adx_request_id
    if (g_switches_on(enable_bes_req_dump) && asp_ui_req->has_adx_request_id()) {
        snprintf(aspreq_data.adx_request_id, NORMAL_BUFFER_LEN, "%s", asp_ui_req->adx_request_id());
        CDEBUG_LOG("parse adx_request_id[%s]", aspreq_data.adx_request_id);
    }

    if (g_switches_on(url_wildcard_add_bundle_id)) {
        const cm::Mobile& mobile = td.aspreq_data.adx_trans_req.mobile();
        if (!mobile.app_identifier().empty()) {
            char bes_app_identifier[NORMAL_BUFFER_LEN] = {0};
            snprintf(bes_app_identifier, sizeof(bes_app_identifier), "%s%s",
                                                "bes_", mobile.app_identifier().c_str());
            MDString(td.aspreq_data.app_identifier_md5, const_cast<char*>(bes_app_identifier));
        }
    }

    //如果使用sf框架，则将QueryEnv初始化前置
    if (!g_switches_on(besas_enable_main_sf)) {
        if (im::g_mempool == NULL) {
            im::g_mempool = new im::Mempool;
            CWARNING_LOG("g_mempool is NULL, create g_mempool");
        }

        if (!td._env_initializer) {
            // data manager reset, 此处不再重复
            (td._env_initializer).reset(new im::gst::QueryEnvInitializer<QueryEnv>());
        }

        (*(td._env_initializer))->init(td.aspreq_data.search_id, &td, q_ctx);
        td._env_initializer->reset();
        CDEBUG_LOG("reset query_env %p", (*td._env_initializer.get()).operator->());
    }

    int src_id = td.aspreq_data.src_id[0];

    if (g_switches_on(request_src_whitelist_check)) {
        const std::string& expected_src_ids = PD()->global_params_conf->expected_src_ids();
        if (!is_src_in_config(expected_src_ids, src_id)) {
            CFATAL_LOG("unexpected src: %d", src_id);
        }
    }

    // 解析flow_tag
    snprintf(aspreq_data.flow_tag, sizeof(aspreq_data.flow_tag),
            "%s", asp_info_req->flow_tag());

    // query_source
    if (asp_ui_req->has_query_source()) {
        aspreq_data.query_source = asp_ui_req->query_source();
    }

    // original_query
    snprintf(aspreq_data.original_query, FEED_MAX_QUERY_LEN, "%s", asp_ui_req->query());
    if (g_switches_on(enable_original_query_hierarchy_trigger_signals)) {
        parse_original_query_hierarchy_trigger_signals(q_ctx);
    }

    snprintf(aspreq_data.befor_minning_original_query, FEED_MAX_QUERY_LEN, "%s", asp_ui_req->query());
    CDEBUG_LOG("befor_minning_original_query:[%s]", aspreq_data.befor_minning_original_query);
    snprintf(aspreq_data.extend_query, FEED_MAX_QUERY_LEN, "%s",  asp_ui_req->extend_query());

    // user_ip
    aspreq_data.user_ip = (int)asp_ui_req->ip();
    im::lib::ipmap_t::ip_to_str(ntohl(aspreq_data.user_ip), aspreq_data.user_ip_str, INET_ADDRSTRLEN);
    // user_ipv6
    if (aspreq_data.user_ip == 0) {
        if (asp_ui_req->has_ipv6() && asp_ui_req->ipv6_size() == IPV6_BYTE_NUM) {
            for (uint32_t idx = 0; idx < IPV6_BYTE_NUM; idx++) {
                aspreq_data.user_ipv6[idx] = asp_ui_req->ipv6(idx);
                CDEBUG_LOG("IPV6:%u", aspreq_data.user_ipv6[idx]);
            }
            if (inet_ntop(AF_INET6, aspreq_data.user_ipv6, 
                        aspreq_data.user_ipv6_str, INET6_ADDRSTRLEN) != NULL) {
                CDEBUG_LOG("user_ip_v6_str:%s", aspreq_data.user_ipv6_str);
            } else {
                bsl::string debug_str;
                for (uint32_t idx = 0; idx < IPV6_BYTE_NUM; idx++) {
                    debug_str.appendf("%u.", asp_ui_req->ipv6(idx));
                }
                CFATAL_LOG("parse ipv6:%s failed", debug_str.c_str());
            }
        } else {
            CWARNING_LOG("do not have ipv4,and ipv6 is wrong size:%u", 
                    asp_ui_req->has_ipv6() ? asp_ui_req->ipv6_size(): 0);
        }
    }

    // region info
    if (!g_switches_on(use_intent_pid_cid)) {
        aspreq_data.region_idx[0] = (int)asp_info_req->province();
        aspreq_data.region_idx[1] = (int)asp_info_req->city();
        CDEBUG_LOG("pid[%u] cid[%u]", aspreq_data.region_idx[0], aspreq_data.region_idx[1]);
	}
    td.tl_pid = (int)asp_info_req->province();
    td.tl_cid = (int)asp_info_req->city();
    // 模板名 & 计费名
    snprintf(aspreq_data.template_name, NORMAL_BUFFER_LEN,
            "%s", asp_ui_req->ui_template_name());
    snprintf(aspreq_data.charge_name, NORMAL_BUFFER_LEN, "%s",
            asp_req_idl->mutable_src_list(0)->m_from_upper_ui()->charge_name());
    // 页号
    aspreq_data.page_no = asp_ui_req->page_no();
    
    // bes_level
    aspreq_data.bes_stra.bes_level = asp_ui_req->bes_level();
    CDEBUG_LOG("add bes_level[%u] from upstream", aspreq_data.bes_stra.bes_level);
    if (FLAGS_is_besas) {
        aspreq_data.bes_stra.trans_bes_level = asp_ui_req->trans_bes_level();
        CDEBUG_LOG("add trans_bes_level[%u] from upstream", aspreq_data.bes_stra.trans_bes_level);
    }
    // lite_bes_level
    if (g_switches_on(lite_bes_level)){
        aspreq_data.bes_stra.lite_bes_level = asp_ui_req->lite_bes_level();
        CDEBUG_LOG("add lite_bes_level[%u] from upstream", aspreq_data.bes_stra.lite_bes_level);
    }

    if (g_switches_on(parse_trochi_index)) {
        if (asp_ui_req->has_trochi_index() && asp_ui_req->trochi_index() != 0) {
            aspreq_data.bes_stra.trochi_index = asp_ui_req->trochi_index();
            CDEBUG_LOG("add trochi_index[%u] from afd-bes", aspreq_data.bes_stra.trochi_index);
        } else {
            uint32_t default_trochi_without_afdbes = PD()->global_params_conf->default_trochi_without_afdbes();
            aspreq_data.bes_stra.trochi_index = default_trochi_without_afdbes;
            CDEBUG_LOG("add trochi_index[%u] from param", aspreq_data.bes_stra.trochi_index);
        }

        if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && aspreq_data.bes_stra.trochi_index) {
            auto& trochi_framework_conf = PD()->trochi_framework_conf;
            uint32_t trochi_index = aspreq_data.bes_stra.trochi_index;

            if (FLAGS_enable_use_quote_conf && g_switches_on(enable_use_quote_conf)) {
                uint32_t quote_index = 0;
                auto& quote_conf = PD()->quote_conf;

                auto* quote_pair = quote_conf->get_quote_pair_by_key(trochi_index);
                if (quote_pair) {
                    quote_index = quote_pair->quoted_index();
                }
                if (quote_index != 0) {
                    quote_pair = quote_conf->get_quote_pair_by_key(quote_index);
                    if (quote_pair) {
                        // 不允许多层引用
                        CFATAL_LOG("quoted index[%u] quote another index[%u]", quote_index, quote_pair->quoted_index());
                    } else {
                        CDEBUG_LOG("set quote_index[%u] from default[%u]", quote_index, trochi_index);
                        trochi_index = quote_index;
                    }
                }
            }
    
            td.trochi_index_conf = trochi_framework_conf->get_trochi_index_by_key(trochi_index);

            if (!td.trochi_index_conf) {
                CFATAL_LOG("not found trochi_index_conf by trochi_index[%u]", trochi_index);
                td.trochi_index_conf = trochi_framework_conf->get_trochi_index_by_key(DEFAULT_TROCHI_INDEX);
            } else {
                CDEBUG_LOG("trochi_index[%u] found config", trochi_index);
            }
        }
    }

    if (g_switches_on(enable_cache_from_afd) && asp_ui_req->has_cache_package()) {
        auto& cache_package = aspreq_data.bes_stra.cache_package;
        auto& pack = asp_ui_req->cache_package();
        if (pack.has_req_succ()) {
            cache_package.req_succ = pack.req_succ();
        }
        CDEBUG_LOG("req cache[%u] from afd-bes", cache_package.req_succ);
        if (pack.has_req_succ()) {
            cache_package.multi_tu = pack.multi_tu();
        }
        if (pack.has_cache_resp() && pack.cache_resp_size()) {
            for (size_t i = 0; i < pack.cache_resp_size(); i++) {
                try {
                    std::string cache_res_str("");
                    uint32_t cache_res_size = 0;
                    const void* cache_res_pb = pack.cache_resp(i, &cache_res_size);
                    if (cache_res_size != 0 && (cache_res_pb != NULL)) {
                        cache_res_str.append((const char*)cache_res_pb, cache_res_size);
                        cache_package.cache_res_str.emplace_back(cache_res_str);
                    }
                } AS_EXCEPT_CATCH(-1)   
            }
        }
        if (pack.has_cache_res_size() && pack.cache_res_size_size()) {
            for (size_t i = 0; i < pack.cache_res_size_size(); i++) {
                cache_package.cache_res_size.emplace_back(pack.cache_res_size(i));
            }
        }
    }

    // parse router_tag
    if (g_switches_on(enable_bes_level_hack) && asp_req_idl->has_from_router()) {
        const feedas_feed::_router_as_req_head_t& router_info = asp_req_idl->from_router();
        if (router_info.has_router_tag()) {
            snprintf(aspreq_data.router_tag, MAX_ROUTER_TAG_LEN, "%s", router_info.router_tag());
            CDEBUG_LOG("parse router_tag[%s]", aspreq_data.router_tag);
        }
    }

    if (g_switches_on(enable_media_back_info)) {
        parse_media_back_info(q_ctx);
    }

    if (g_switches_on(enable_bes_device_id_info)) {
        parse_bes_device_id_info(q_ctx);
    }

    // baiduid
    snprintf(aspreq_data.baidu_id, FEED_BAIDU_ID_LEN, "%s", asp_ui_req->baidu_id());
    if (toupper(aspreq_data.baidu_id) < 0) {
        CFATAL_LOG("toupper baiduid failed");
    }
    CDEBUG_LOG("baidu_id toupper from [%s] to [%s]",
            asp_ui_req->baidu_id(), aspreq_data.baidu_id);

    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = td.bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);
        add_req_id->set_id_type(DUMP_BAIDU_ID);
        char dump_baidu_id[FEED_BAIDU_ID_LEN];
        snprintf(dump_baidu_id, FEED_BAIDU_ID_LEN, "%s", asp_ui_req->baidu_id());
        add_req_id->set_id_value(dump_baidu_id);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

    // passport-id
    aspreq_data.passport_user_id = asp_ui_req->passport_user_id();
    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = td.bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);
        add_req_id->set_id_type(DUMP_PASSPORT_ID);
        char passport_user_id_for_dump[NORMAL_BUFFER_LEN];
        snprintf(passport_user_id_for_dump, NORMAL_BUFFER_LEN, "%d", asp_ui_req->passport_user_id());
        add_req_id->set_id_value(passport_user_id_for_dump);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

    // gr sid_list
    if (g_switches_on(req_parse_sid_list)
            && asp_ui_req->has_sid_list()) {
        char gr_sid_list_str[MAX_EXPID_LEN + 1];
        gr_sid_list_str[0] = 0;
        snprintf(gr_sid_list_str, MAX_EXPID_LEN, "%s", asp_ui_req->sid_list());
        aspreq_data.gr_sid_list = gr_sid_list_str;
        CDEBUG_LOG("parse gr_sid_list[%s]", aspreq_data.gr_sid_list.c_str());
        // 十点项目实验标识
        if (g_switches_on(parse_project_shidian_revert_flag)) {
            parse_sid_list_to_sign_project_shidian_flag(q_ctx);
        }
    }

    // user-agent
    snprintf(aspreq_data.req_print, USER_AGENT_SIZE, "%s",
            const_cast<char*>(asp_req_idl->m_from_asp()->req_print()));

    // refer
    if (asp_req_idl->m_from_upper_ui()->has_refer()) {
        snprintf(aspreq_data.refer, REFERER_SIZE, "%s",
                const_cast<char*>(asp_req_idl->m_from_upper_ui()->refer()));
        if (aspreq_data.refer[0] == '\0') { // 处理空值异常
            aspreq_data.refer[0] = '-';
            if (FLAGS_warning_clear) {
                snprintf(aspreq_data.refer, REFERER_SIZE, "%s", "-");
            }
        }
    }

    if (g_switches_on(fix_new_cur_time_and_ns_refer)) {
        // fix ns_refer
        char ns_refer[REFERER_SIZE] = { 0 };
        if (NULL != aspreq_data.refer && '\0' != aspreq_data.refer[0] && 0 != strcmp(aspreq_data.refer, "-")) {
            ctrstat_encode(ns_refer, REFERER_SIZE, aspreq_data.refer);
            CDEBUG_LOG("add ns_refer[%s]", ns_refer);
            snprintf(aspreq_data.ns_refer, REFERER_SIZE, "%s", ns_refer);
        } else {
            CDEBUG_LOG("add ns_refer[-]");
        }
    
        // fix new_cur_time
        struct tm _tm;
        time_t now = time(0);
        struct tm* p_time = (g_switches_on(use_localtime_r) ? localtime_r(&now, &_tm) : localtime(&now));
        CHECK_STAT_FATAL(p_time != NULL, -1, "how come localtime is NULL");
        char new_cur_time[NORMAL_BUFFER_LEN] = {0};
        strftime(new_cur_time, NORMAL_BUFFER_LEN, "%Y-%m-%d %H:%M:%S", p_time);
        snprintf(aspreq_data.new_cur_time, NORMAL_BUFFER_LEN, "%s", new_cur_time);
        CDEBUG_LOG("add new cur time [%s]", aspreq_data.new_cur_time);
    }
    

    // ui_url
    if (asp_req_idl->m_from_upper_ui()->has_url()) {
        snprintf(aspreq_data.ui_url, MAX_UI_URL, "%s",
                const_cast<char*>(asp_req_idl->m_from_upper_ui()->url()));
        if (aspreq_data.ui_url[0] == '\0') {
            snprintf(aspreq_data.ui_url, MAX_UI_URL, "%s", "-");
        }
    }

    // request time
    if (asp_req_idl->m_from_asp()->has_request_time()) {
        aspreq_data.request_time = asp_req_idl->m_from_asp()->request_time();
    }

    // 解析gps,cuid(加密的),wpt,os_id等信息,注意必须要在12 之后解析
    // 因为依赖于td.aspreq_data.req_print。
    wise_parse_req_print(q_ctx);

    // decode cuid
    decode_mob_cuid(q_ctx);

    //  解析tieba_info_t 信息
    parse_tieba_transfer_info(q_ctx);

    //  解析开屏信息
    if (g_switches_on(enable_parse_openscreen_info)) {
        const std::string& openscreen_srcids = PD()->global_params_conf->openscreen_srcids();
        if (is_src_in_config(openscreen_srcids, src_id)) {
            parse_openscreen_transfer_info(q_ctx);
            aspreq_data.is_openscreen_src = true;
            CDEBUG_LOG("start parse_openscreen for srcid[%d], openscreen_src is[%d]", src_id, aspreq_data.is_openscreen_src);
        }
    }

    if (g_switches_on(enable_set_rewardvideoid_black_srcids)) {
        const std::string& rewardvideoid_black_srcids = PD()->global_params_conf->rewardvideoid_black_srcids();
        if (is_src_in_config(rewardvideoid_black_srcids, src_id)) {
            aspreq_data.is_rewardvideoid_black_src = true;
            CDEBUG_LOG("set is_rewardvideoid_black_src true for srcid[%d], is_rewardvideoid_black_src is[%d]", src_id, aspreq_data.is_rewardvideoid_black_src);
        }
    }

    // 17. shown_info
    parse_shown_info(q_ctx);

    parse_chargelog_field(q_ctx);
    parse_multi_chargelog(q_ctx);

    // 18. user_dislike_ad
    parse_user_dislike_ad(q_ctx);
    parse_client_idfa(q_ctx);
    
    parse_user_refresh_info(q_ctx);

    // 手百列表页刷新吸顶状态
    if (g_switches_on(user_refresh_ceiling_state)) {
        parse_user_refresh_ceiling_state(q_ctx);
    }

    //手百device_id追踪
    parse_shoubai_device_id(q_ctx);
    parse_idfa_and_imei(q_ctx);
    
    //user device mac and mac_md5
    if (g_switches_on(enable_parse_user_device_mac)) {
        parse_user_device_mac(q_ctx); 
    }
    // 安卓设备的oaid 
    if (g_switches_on(url_wildcard_oaid)) {
        parse_android_oaid(q_ctx); 
    } 
    
    //手百的caid字段获取
    if (g_switches_on(wildcard_url_encode)) {
        parse_caid(q_ctx);
    }

    if (g_switches_on(enable_parse_paid)) {
        parse_paid(q_ctx);
    }

    check_flow_for_full_width_title(q_ctx);

    // 判断计费串是否添加ck
    if (g_switches_on(ck_anti_cheat)) {
        parse_anti_ck_flag(q_ctx); 
    }

    if (g_switches_on(enable_parse_blocked_ads_ids_filter)) {
        parse_blocked_ads_ids_filter(q_ctx);
    }

    if (g_switches_on(enable_parse_iqiyi_data)) {
        CDEBUG_LOG("enable_parse_iqiyi_data is on");
        parse_iqiyi_data(q_ctx);
    }

    if (g_switches_on(enable_parse_iqiyi_url_sign_filter)) {
        parse_iqiyi_url_sign_filter(q_ctx);
    }

    if (g_switches_on(enable_liveroom_freq_control)) {
        CDEBUG_LOG("begin. parse_liveroom_showlist. ");
        parse_liveroom_showlist(q_ctx);
        CDEBUG_LOG("end. parse_liveroom_showlist. ");
    }

    parse_mt_filter(q_ctx);
    if (g_switches_on(add_float_blue_word)) {
        parse_float_blue_word_list(q_ctx);
    }
    if (!g_switches_on(add_mt_whitelist_new)) {
        parse_mt_whitelist(q_ctx);
    }
    if (g_switches_on(query_trade_list)) {
        parse_query_trade_list(q_ctx); 
    }
    
    parse_clicked_adv_info(q_ctx);

    parse_shoubai_news_content(q_ctx);
    parse_shoubai_video_content(q_ctx);

    if (FLAGS_enable_video_feature) {
        parse_shoubai_video_detailed_info(q_ctx);
    }
    
    parse_feed_video_tag(q_ctx);

    parse_feed_category_info(q_ctx);

    if (g_switches_on(bes_page_attention)) {
        parse_bes_article_content(q_ctx);
    }

    parse_bes_arti_fields(q_ctx);

    // 解析手百经纬度
    parse_shoubai_coordinate(q_ctx);

    // 解析afd透传passthrough字段
    if(g_switches_on(enable_rcv_pass_through)) {
        CDEBUG_LOG("DYNC_enable_rcv_pass_through is on");
        const std::string& nar_switch_src_ids = PD()->global_params_conf->nar_switch_srcids();
        if (is_src_in_config(nar_switch_src_ids, src_id)) {
            CDEBUG_LOG("parse pass through start, src_id[%d] start", src_id);
            parse_pass_through_data(q_ctx); 
        }
    }

    parse_deeplink_info(q_ctx);
    // 解析os_version信息
    if (g_switches_on(os_version_into_k)) {
        parse_os_version_info(q_ctx);
    }

    if (FLAGS_enable_ssp_protection && g_switches_on(ssp_protection)) {
        CDEBUG_LOG("DYNC_ssp_protection is on");
        parse_ssp_protection(q_ctx);
    }

    if (g_switches_on(monitor_url_add_media_id)) {
       //find tu_refer_to_meiti_dict map then add value to media_id
       CDEBUG_LOG("DYNC_monitor_url_add_media_id is on");
       if (g_switches_on(tu_to_media_id_update)) {
           set_media_id_by_tu_update(q_ctx);
       }
       else {
           set_media_id_by_tu(q_ctx);
       }
    }

    parse_charge_monitor_field(q_ctx);
    
    if (g_switches_on(mt_mulit_size_info)) {
        CDEBUG_LOG("parse mt mulit size info is on");
        parse_mt_multi_size(q_ctx);
    }
    if (g_switches_on(enable_bes_adjust_mt_info)) {
        set_bes_mt_group_info(q_ctx);
    }

    if (g_switches_on(enable_bes_appsid_pay_categorize)){
        parse_appsid_pay_categorize(q_ctx);
    }

    if (g_switches_on(enable_bes_mobile_profile_log)){
        parse_bes_mobile_info(q_ctx);
    }

    if (g_switches_on(enable_new_trade_profile_v1)){
        parse_bes_new_trade_profile(q_ctx);
    }

    if (g_switches_on(enable_risk_trade)) {
        CDEBUG_LOG("parse risk trade id is on");
        parse_allowed_product_category(q_ctx);
    }

    // parse crowd_tags
    if (g_switches_on(parse_crowd_tags)) {
        CDEBUG_LOG("parse crowd_tags in general_trans_data.");
        parse_crowd_tags_from_adx(q_ctx);
    }

    // for PD tu, use adx general_trans_info expected_minimum_cpm first
    // then tu_dict bes_tu_to_min_cpm media_minimum_cpm, final tu default minimum_cpm
    if (g_switches_on(enable_parse_enable_expected_cpm)) {
        parse_enable_expected_cpm(q_ctx);
    }
    
    if (g_switches_on(enable_novel_bid_layer)) {
        parse_flow_bid_layer_info(q_ctx);
    }
    
    if (g_switches_on(ad_cpm_layer_fix)) {
        parse_expected_min_cpm(q_ctx);
    }

    if (g_switches_on(enable_realtime_control_label)) {
        parse_realtime_control_label(q_ctx);
    }

    if (g_switches_on(enable_realtime_mt_comp_bid)) {
        parse_realtime_mt_comp_bid(q_ctx);
    }

    if (g_switches_on(enable_input_sug)){
        parse_inputting_sug(q_ctx);
    }

    if (g_switches_on(enable_bes_device_prices)){
        parse_device_prices_info(q_ctx);
    }

    if (g_switches_on(enable_bidding_adcpm)) {
        parse_enable_bidding_adcpm(q_ctx);
    }

    parse_pa_content_page_info(q_ctx);

    CDEBUG_LOG("DYNC_parse_mobile_model_and_operator_type is on");
    parse_mod_and_operator(q_ctx);

    CDEBUG_LOG("DYNC_enable_pa_iad is on");
    parse_app_deeplink(q_ctx);

    parse_new_user(q_ctx);

    CDEBUG_LOG("parse new user info");
    parse_first_click_time(q_ctx);
    parse_feed_active_day(q_ctx);
    parse_last_active_time(q_ctx);

    if (g_switches_on(is_feed_async_ad)) {
        CDEBUG_LOG("DYNC_is_feed_async_ad is on");
        parse_feed_async_ad(q_ctx);
    }

    CDEBUG_LOG("DYNC_is_parse_motion_scene is on");
    parse_motion_scene(q_ctx);
    
    CDEBUG_LOG("DYNC_parse_pic_size is on");
    parse_common_req_info(q_ctx);

    if (g_switches_on(enable_video_bd265)) {
        parse_video_bd265_params(q_ctx);
    }

    parse_gr_logid_info(q_ctx);
    parse_passport_user_id_ums(q_ctx);
    
    // raw_sid
    parse_raw_sid_info(q_ctx);

    CDEBUG_LOG("DYNC_bes_pid_cid_from_afd is on");
    parse_afd_location_info(q_ctx);

    CDEBUG_LOG("DYNC_enable_dislike_no_dsp is on");
    parse_dislike_no_dsp_info(q_ctx);

    if (g_switches_on(enable_cuid_visit_mode)) {
        parse_cuid_visit_mode(q_ctx);
    }

    if (g_switches_on(bes_get_crowdpackage_appinfo)) {
        parse_crowdpackage_appinfo(q_ctx);
    }

    if (g_switches_on(enable_parse_flow_package_ids)) {
        parse_flow_package_ids(q_ctx);
    }

    if (g_switches_on(enable_parse_oppo_cat)) {
        parse_oppo_cat(q_ctx);
    }

    if (g_switches_on(bes_shop_increase_ratio)) {
        parse_shop_increase_ratio(q_ctx);
    }

    if (g_switches_on(enable_parse_media_attribute)) {
        parse_media_attribute(q_ctx);
    }

    if (g_switches_on(enable_parse_huawei_search_info_v2)) {
        parse_huawei_search_info_v2(q_ctx);
    } else if (g_switches_on(enable_parse_huawei_search_info)) {
        parse_huawei_search_info(q_ctx);
    }

    if (g_switches_on(enable_pkg_whitelist_hierarchy_trigger_signals)) {
        parse_pkg_whitelist_hierarchy_trigger_signals(q_ctx);
    }

    if (g_switches_on(bes_pkg_whitelist_hierarchy_pos_signal)) {
        parse_pkg_whitelist_hierarchy_pos_signal(q_ctx);
    }

    if (g_switches_on(enable_parse_trade_list)) {
        parse_trade_list(q_ctx);
    }

    if (g_switches_on(enable_ideaid_blacklist)) {
        parse_ideaid_blacklist(q_ctx);
    }

    if (g_switches_on(enable_parse_bes_hd_chaping)) {
        parse_bes_hd_chaping(q_ctx);
    }

    if (g_switches_on(bundle_id_use_plaintext)) {
        const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        if (BundleIdAppsidBlackDict::seek(app_sid) != NULL) {
            snprintf(td.aspreq_data.bundle_id, sizeof(td.aspreq_data.bundle_id), 
                                            "%s", td.aspreq_data.app_identifier_md5);
            CDEBUG_LOG("app_sid[%s] in black dict not use plaintext[%s]", 
                                                    app_sid, td.aspreq_data.bundle_id);
        } else {
            const cm::Mobile& mobile = td.aspreq_data.adx_trans_req.mobile();
            snprintf(td.aspreq_data.bundle_id, sizeof(td.aspreq_data.bundle_id), 
                                            "%s", mobile.app_identifier().c_str());
            CDEBUG_LOG("app_sid[%s] not in black dict use plaintext[%s]", 
                                                    app_sid, td.aspreq_data.bundle_id);
        }
    }

    // 解析dislike_info_go_personalized 字段
    parse_dislike_info_go_personalized(q_ctx);

    //可以抽一个函数出去
    std::string huichuan_game_midpage_srcids = PD()->global_params_conf->huichuan_game_midpage_srcids();
    if (is_src_in_config(huichuan_game_midpage_srcids, src_id)) {
        ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
        CHECK_WARNING_RETURN(cur_ctx);
        uint64_t sign;
        uint32_t sign1;
        uint32_t sign2;
        char* query = const_cast<char*>(TD(q_ctx).aspreq_data.original_query);
        CDEBUG_LOG("huichuan game midpage original_query[%s]", query);
        creat_sign_fs64(query, strlen(query), &sign1, &sign2);
        sign = ((static_cast<uint64_t>(sign1)) << 32) + sign2;
        CDEBUG_LOG("huichuan game midpage original_query sign[%lu]", sign);
        std::vector<vertical_info_t> vertical_info_vector;
        const feed::feedas::new_dict::z::HuichuanGameVerticalInfoDict::V* hc_game_vertical_info_res_ptr = NULL;
        if ((hc_game_vertical_info_res_ptr = HuichuanGameVerticalInfoDict::seek(sign)) != NULL) {
            CDEBUG_LOG("query_sign[%lu] is fould in huichuan_game_vertical_info_dict", sign);
            int num = hc_game_vertical_info_res_ptr->huichuan_game_query_info_size();
            for (int i=0; i < num; i++) {
                vertical_info_t vertical_info_t;
                vertical_info_t.query = hc_game_vertical_info_res_ptr->huichuan_game_query_info(i).query().c_str();
                vertical_info_t.query_sign = hc_game_vertical_info_res_ptr->huichuan_game_query_info(i).sign();
                vertical_info_t.branch = hc_game_vertical_info_res_ptr->huichuan_game_query_info(i).type();
                vertical_info_t.print();
                vertical_info_vector.push_back(vertical_info_t);
            }

            for (int i=0; i < vertical_info_vector.size(); i++) {
                cur_ctx->get_vertical_info_vec().push_back(vertical_info_vector[i]);
            }
        } else {
            CWARNING_LOG("query_sign[%u] is not fould in huichuan_game_vertical_info_dict", sign);
        }
    }

    if (g_switches_on(encourage_video)) {
        parse_encourage_video(q_ctx);
    }

    parse_encourage_video_duration(q_ctx);

    parse_encourage_video_file_size(q_ctx);

    parse_tu(q_ctx);

    // 激励视频项目：添加tu和appsid
    parse_app_sid(q_ctx);
    
    // 激励视频项目：词典的解析需要在解析AFD的时长和视频大小后面，词典优先级高
    parse_encourage_video_duration_file_dict(q_ctx);

    // 激励视频项目：结构化触发词典
    parse_encourage_video_structured(q_ctx);
    
    // 激励视频项目：解析百度阅读传递的小说或文章的字段
    if (g_switches_on(set_reward_video_baiduyuedu_fields_into_asplog)) {
        parse_reward_video_baiduyuedu_fields(q_ctx);
    }
    
    // 激励视频项目，将百度阅读传递的标题 分类 二级分类 兴趣点用来做结构化触发
    if (g_switches_on(parse_baiduyuedu_fields_into_reward_video_structured)) {
        parse_reward_video_baiduyuedu_fields_to_structured_trigger(q_ctx);
    }
    
    //获取小游戏宿主id
    if (g_switches_on(xiaoyouxi_mini_app_hostid)) {
        parse_mini_app_hostid_info(q_ctx);
    }
    if (g_switches_on(xiaoyouxi_mininame)) {
        parse_mini_name_info(q_ctx);
    }

    // 解析媒体表达能否调起微信
    if (g_switches_on(support_wechat_miniapp)){
        parse_media_support_wechat(q_ctx);
    }

    // 解析sdk版本号
    if (g_switches_on(sdk_version)) {
        parse_sdk_version(q_ctx);
    }

    // parse_bes_req_size 
    if (g_switches_on(bes_req_pic_size)) {
        CDEBUG_LOG("DYNC_bes_req_pic_size is on");
        parse_bes_req_size(q_ctx);
    }

    //parse zhidao field
    if (g_switches_on(enable_zhidao_field_analysis)) {
        CDEBUG_LOG("enable_zhidao_field_analysis is on");
        std::string zhidao_field_analysis_srcids = PD()->global_params_conf->zhidao_field_analysis_srcids();
        if (is_src_in_config(zhidao_field_analysis_srcids, aspreq_data.src_id[0])) {
            parse_zhidao_field_analysis(q_ctx);
            CDEBUG_LOG("tag->forum_id[%s], keyword->forum_name[%s], page_trade1->forum_dir[%s], page_trade2->forum_second_dir[%s], pre_query->thread_title[%s]", aspreq_data.tieba_info.forum_id, aspreq_data.tieba_info.forum_name, aspreq_data.tieba_info.forum_dir, aspreq_data.tieba_info.forum_second_dir, aspreq_data.tieba_info.thread_title);
        }
    }
    
    if (g_switches_on(enable_translate_field_analysis)) {
        parse_translate_field_analysis(q_ctx);
    }

    if (g_switches_on(enable_aiqiyi_tag_parse) && aspreq_data.is_video_aiqiyi) {
        parse_video_aiqiyi_tag_list(q_ctx);
    }

    if (g_switches_on(enable_nov_chapter_title)) {
        parse_nov_chapter_analysis(q_ctx);
    }

    if (g_switches_on(bes_media_level)) {
        parse_bes_media_level(q_ctx);
    }
    //parse beid
    if (g_switches_on(beid_on)) {
        parse_beid(q_ctx);
    }
    td.time_stamp = td.feedas_cur_time = time(NULL);

    //parse location_type
    parse_location_type(q_ctx);

    //parse sensitive
    if (g_switches_on(add_sensitive_package)) {
        parse_sensitive_package(q_ctx);
    }
    //parse adx jifang
    if (g_switches_on(adx_jifang_on)) {
        parse_adx_jifang(q_ctx);
    }

    // parse_baidulite 
    parse_baidulite(q_ctx);
    
    // parse_itc_limit_miniapp 
    if (g_switches_on(itc_limit_miniapp_on)) {
        parse_itc_limit_miniapp(q_ctx);
    }

    // parse_action_type 
    parse_action_type(q_ctx);
   
    //parse afd general_trans_data/extlist
    if (g_switches_on(ronghe_multi_query)) {
        parse_ronghe_multi_query(q_ctx);
    }

    //parase afd_log_id
    if (g_switches_on(afd_log_id)) {
        CDEBUG_LOG("DYNC_afd_log_id is on");
        parse_afd_log_id(q_ctx);
    }

    //parse huawei supid
    if (g_switches_on(kfield_add_supid)) {
        CDEBUG_LOG("parse huawei supid is on");
        parse_huawei_supid(q_ctx);
    }

    // parse supid to deviceid
    if (g_switches_on(enable_supid_to_deviceid)) {
        CDEBUG_LOG("DYNC_enable_supid_to_deviceid is on");
        parse_supid_to_deviceid(q_ctx);
    }
    
    // parse timeout config
    parse_timeout_conf(q_ctx);

    // parse bes device type
    parse_device_type(q_ctx);

    //parse min_cpm
    parse_min_cpm(q_ctx);

    // parse fc app info
    if (g_switches_on(enable_fc_app_seek)) {
        parse_fc_app_req_info(q_ctx);
    }

    // must after parse_min_cpm && parse_flow_bid_layer_info
    if (g_switches_on(bes_gsp_update)) {
        set_bes_cpm_thr_list(q_ctx);
        CDEBUG_LOG("set cpm_thr_list[%u] end", td.bes_cpm_thr_list.size());
    }

    if (g_switches_on(novel_chapter_price_filter)) {
        parse_chapter_price_info(q_ctx);
    }
    if (g_switches_on(fix_looklike)){
        if (g_switches_on(add_new_intent)){
            if (td.src_info != NULL && td.src_info->has_intentservice_id() && td.src_info->src_params().intent_service_alive() == 1) {
                td._is_req_intent = true;
                CDEBUG_LOG("request intent service");
            }
        }
    } else {
        if (g_switches_on(add_new_intent)){
            if (td.src_info != NULL && td.src_info->has_intentservice_id()) {
                td._is_req_intent = true;
                CDEBUG_LOG("request intent service");
            }
        }
    }

    if (g_switches_on(adx_dmp_info)) {
        CDEBUG_LOG("DYNC_adx_dmp_info on.");
        parse_dmp_info_data(q_ctx);
    }

    if (g_switches_on(add_adx_trans) && g_switches_on(adx_blacklist_info)) {
        CDEBUG_LOG("DYNC_add_adx_trans and DYNC_adx_blacklist_info on.");
        parse_adx_blacklist_info(q_ctx);
    }
 
    if (g_switches_on(add_adx_trans) && g_switches_on(adx_uas_info)) {
        CDEBUG_LOG("DYNC_add_adx_trans and DYNC_adx_uas_info on.");
        if (use_adx_trans_uas(aspreq_data)) {
            auto res = parse_adx_uas_info(q_ctx);
            CDEBUG_LOG("parse_adx_uas_info res[%u]", res);
        }
    }

    if (g_switches_on(enable_parse_extension)) {
        CDEBUG_LOG("DYNC_enable_parse_extension on.");
        parse_extension(q_ctx);
    }

    if (g_switches_on(budget_exp)) {
        if (asp_info_req->has_budget_bucket_id()) {
            aspreq_data.budget_bucket_id = asp_info_req->budget_bucket_id();
            switch (td.aspreq_data.budget_bucket_id) {
                case BASE_BUCKET_ID: //大盘组:8001
                    aspreq_data.budget_id = FLAGS_base_budget_id;
                    break;
                case EXP_BUCKET_ID: //实验组:8002
                    aspreq_data.budget_id = FLAGS_exp_budget_id;
                    break;
                case DZ_BUCKET_ID: //对照组:8003
                    aspreq_data.budget_id = FLAGS_dz_budget_id;
                    break;
                default: //其余非法值:8001 大盘组
                    aspreq_data.budget_id = FLAGS_base_budget_id;
                    break;
            }
        }
    }

    if (g_switches_on(add_trace_tag)) {
        if (asp_info_req->has_mri_trace_tag()) {
            aspreq_data.mri_trace_tag = asp_info_req->mri_trace_tag();
        }
    }
    //解析 GD 相关参数
    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        parse_gd_request_info(q_ctx);
    }

    //解析 afd下发上一刷资讯相应特征
    //key feed_upload_list
    //a 资讯id，带资讯类前缀
    //b 标题
    //c 新的分类
    //d 新的二级分类
    //e 来源：百家号作者名
    //f 作者id
    //g 视频位tag，资讯位attention（按照英文逗号,分隔）
    //h clk
    //i news_mt 样式信息
    //j show_ts 曝光时间戳（s）
    //k clk_ts 点击时间戳（s）
    //l 资讯所处的刷新次数 refresh_count
    parse_feed_upload_list(q_ctx);
    //解析 545列表页阅后推资讯相应特征，与上一刷资讯不并存
    
    parse_feed_upload_list_async(q_ctx);
    if (g_switches_on(parse_async_next_req)) {
        parse_async_next_req(q_ctx);
    }
    
    if (g_switches_on(async_process_position_dynamic)) {
        // 阅后推异步pv楼层rank信息
        parse_feed_async_rank(q_ctx);
        // 阅后推异步pv楼层position_step信息
        parse_feed_async_position_step(q_ctx);
        // 阅后推异步pv广告上下文自然资讯位置 & 样式信息
        parse_feed_async_layout(q_ctx);
    }

    // 主列表页上次pv最后一条广告后的自然资讯条数解析
    parse_feed_prev_fc(q_ctx);

    // 首屏广告露出高度
    if (g_switches_on(enable_parse_content_area_height)) {
        parse_content_area_height(q_ctx);
    }

    // 付费调起用户
    if (g_switches_on(enable_parse_is_external_invoke)) {
        parse_is_external_invoke(q_ctx);
    }

    if (g_switches_on(parse_feed_gr_adv_control_info)) {
        // 用户侧用户分类(沉默用户、敏感用户等)
        parse_feed_gr_user_type(q_ctx);
        
        // 用户侧允许的（列表页首屏）广告最高展现楼层
        parse_feed_gr_highest_allow_pos(q_ctx);
        
        // 用户侧是否允许pv内展现广告标识
        parse_feed_gr_allow_ads_flag(q_ctx);
    }
    
    // 主列表页各细分场景的浏览时长
    if (g_switches_on(enable_parse_usa)) {
        parse_usa(q_ctx);
    }
    
    //解析手百列表页阅后推相关参数
    parse_feed_async_info(q_ctx);

    //解析设备信息和滑动信息
    if (g_switches_on(parse_device_charac)) {
        parse_device_charac(q_ctx);
    }

    //解析透传的 new_eid 参数
    parse_new_eid(q_ctx);
    
    //解析小程序流量入口场景参数
    parse_mini_program_scene(q_ctx);
    
    //解析二级行业黑名单参数
    parse_trade2_block_list(q_ctx);
    
    // 根据adx下发的场景标识tu场景，和LU侧对齐
    if (g_switches_on(enable_bes_scene)) {
        parse_bes_scene(q_ctx);
    }

    if (g_switches_on(bes_media_package) && !g_switches_on(media_package_key_fix)) {
        CDEBUG_LOG("DYNC_bes_media_package is on and is feed bes");
        parse_media_package_tag_version(q_ctx);
    } else if (g_switches_on(media_package_key_fix)) {
        CDEBUG_LOG("DYNC_media_package_key_fix is on and is feed bes");
        parse_media_package_tag_version_use_mediaid(q_ctx);
    }

    // get flow_level and set flow_level_strategy
    if (FLAGS_flow_level_frame_v1 && g_switches_on(flow_level_frame_v1)) {
        if (!aspreq_data.bes_stra.is_flow_level_req) {
            CDEBUG_LOG("not in flow_level_frame_srcids, no flow level");
        } else {
            parse_flow_level(q_ctx);
        }
    }
    //针对vivo流量的tu，如果命中字典，则不访问闪投
    if (g_switches_on(tu_pamixer_filter_on)) {
        vivo_flow_pamixer_filter(q_ctx);
    }
    if (g_switches_on(plugin_advlist_split) || g_switches_on(stra_advlist_split)) {
        const std::string& video_mt_ids = PD()->global_params_conf->all_video_mts();
        parse_string_into_int_set(video_mt_ids, td.video_mt_id_set); 
    }
    if (g_switches_on(add_bes_cache_by_tu)) {    
        if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
            // 位存储哪些产品线开cache
            judge_hit_cache(q_ctx);
        } else {
            judge_tu_hit_bes_cache_dict(q_ctx);
        }
    } else {
        if (g_switches_on(add_bes_cache)) {
            judge_in_cache_srcid_list(q_ctx);
        }
    }

    if (g_switches_on(fix_lite_kaiwu)) {
        judge_is_request_lite_kaiwu_by_tu(q_ctx);
    }
    
    //初始化as漏斗信息,可以放到req_data_prepare
    for (int idx = 0; idx < aspreq_data.src_num; ++idx) {
        std::vector<std::map<uint32_t, uint32_t> > tmp_feed_filter_info_vector;
        for (int i=0; i< ADV_FILTER_COUNT; ++i) {
            std::map<uint32_t, uint32_t> tmp;
            tmp_feed_filter_info_vector.push_back(tmp);
        }
        TD(q_ctx).src_feed_filter_info_vector.push_back(tmp_feed_filter_info_vector);

        if (g_switches_on(funnel_bid_type_update)) {
            std::vector<std::map<uint32_t, std::vector<uint32_t> > > tmp_feed_filter_bidtype_info_vector;
            for (int i = 0; i < ADV_FILTER_COUNT; i++) {
                std::map<uint32_t, std::vector<uint32_t> > matchtype_bidtype_map; 
                tmp_feed_filter_bidtype_info_vector.push_back(matchtype_bidtype_map);
            }
            TD(q_ctx).src_feed_filter_bidtype_info_vector.push_back(tmp_feed_filter_bidtype_info_vector);
        }

        std::vector<std::map<uint32_t, uint32_t> > tmp_pa_filter_info_vector;
        for (int i=0; i< ADV_FILTER_COUNT; ++i) {
            std::map<uint32_t, uint32_t> tmp;
            tmp_pa_filter_info_vector.push_back(tmp);
        }
        TD(q_ctx).src_pa_filter_info_vector.push_back(tmp_pa_filter_info_vector);

        if (g_switches_on(funnel_bid_type_update)) {
            std::vector<std::map<uint32_t, std::vector<uint32_t> > > tmp_pa_filter_bidtype_info_vector;
            for (int i = 0; i < ADV_FILTER_COUNT; i++) {
                std::map<uint32_t, std::vector<uint32_t> > matchtype_bidtype_map; 
                tmp_pa_filter_bidtype_info_vector.push_back(matchtype_bidtype_map);
            }
            TD(q_ctx).src_pa_filter_bidtype_info_vector.push_back(tmp_pa_filter_bidtype_info_vector);
        }

        if (g_switches_on(funnel_store)) {
            std::vector<std::map<uint32_t, std::vector<uint32_t> > > tmp_store_filter_bidtype_info_vector;
            for (int i = 0; i < ADV_FILTER_COUNT; i++) {
                std::map<uint32_t, std::vector<uint32_t> > matchtype_bidtype_map; 
                tmp_store_filter_bidtype_info_vector.push_back(matchtype_bidtype_map);
            }
            TD(q_ctx).src_store_filter_bidtype_info_vector.push_back(tmp_store_filter_bidtype_info_vector);
            TD(q_ctx).src_onlinestore_filter_bidtype_info_vector.push_back(tmp_store_filter_bidtype_info_vector);
        }

        std::vector<uint32_t> tmp_gd_filter_info;
        for (int i = 0; i < ADV_FILTER_COUNT; ++i) {
            tmp_gd_filter_info.push_back(0);
        }
        TD(q_ctx).src_gd_filter_info.push_back(tmp_gd_filter_info);
    }

    //最好抽个函数出去
    if (aspreq_data.mob_cuid[0] == '\0') {
        std::string add_null_cuid_srcids = PD()->global_params_conf->add_null_cuid_srcids();
        char int_version[2] = {aspreq_data.android_version[0], '\0'};
        int android_version = std::atoi(int_version);
        if (is_src_in_config(add_null_cuid_srcids, aspreq_data.src_id[0]) &&
                aspreq_data.os_id == MOB_OS_ID_ANDROID &&
                aspreq_data.android_id[0] != '\0' &&
                android_version >= 6) {
            char out_md5[NORMAL_BUFFER_LEN] = {0};

            bsl::string in_md5;
            in_md5.appendf("com.baidu%s", aspreq_data.android_id);
            MDString(out_md5, const_cast<char*>(in_md5.c_str()));
            CDEBUG_LOG("android_id[%s] md5[%s] imei[%s]", aspreq_data.android_id, out_md5, aspreq_data.imei);

            std::string reverse_imei;
            if (aspreq_data.imei[0] != '\0') {
                if (strlen(aspreq_data.imei) == 32) {
                    reverse_imei = "0";
                    CDEBUG_LOG("not use md5 imei to create cuid");
                } else {
                    std::string imei = aspreq_data.imei;
                    std::string reverse_str(imei.rbegin(), imei.rend());
                    reverse_imei = reverse_str;
                }
            } else {
                reverse_imei = "0";
            }
            if (toupper(out_md5) < 0) {
                CFATAL_LOG("toupper md5 failed");
            } else {
                snprintf(aspreq_data.mob_cuid, sizeof(aspreq_data.mob_cuid), "%s|%s", 
                        out_md5, reverse_imei.c_str());
                aspreq_data.is_add_cuid = 1;
                CDEBUG_LOG("supplement null cuid: %s", aspreq_data.mob_cuid);
            }
        }
    }

    //parse user_source & cuid_tag
    if (g_switches_on(enable_cuid_tag_and_user_source)) {
        parse_user_source_and_cuid_tag(q_ctx);
        CDEBUG_LOG("parse user_source and cuid_tag");
    }
	
	//解析汇川app_trade
    if (g_switches_on(changshang_tradeid_fix)) {
        parse_huichuan_media_info(q_ctx);
    }

    if (g_switches_on(media_cate_v2)) {
        parse_media_cate(q_ctx);
    }
    
    //appsid+tu粒度的标题控制逻辑，将读取阈值存入td数据结构title_trunc_bottom/top_num
    if (g_switches_on(enable_appsid_tu_title_trunc)) {
        parse_appsid_tu_title_trunc(q_ctx);
    }

    // 随着安卓版本升级，应用无法获取imei，以后可以用oaid代替imei，
    // 此处: 若没有取到用oaid覆盖device_id，
    // 如有用到device_id来计算imei和idfa的逻辑, 请放在此处之前
    if (g_switches_on(cover_deviceid_by_oaid)) {
        // 若oaid存在，则覆盖device_id
        use_oaid_cover_deviceid(q_ctx);
    }

    // 下移beslevl判断置于解析cuid，baiduid，deviceid，ovid之后
    // 注意：修改cuid，baiduid，deviceid, oaid解析需放于此处之前
    // tu_bes_level for bes_strategy
    if (aspreq_data.bes_stra.is_bes_level_req) {
        parse_tu_bes_level_dict(q_ctx);
    } else {
        CDEBUG_LOG("not in bes_level_frame_srcids, no bes level");
    }

    if (g_switches_on(elastic_framework)) {
        parse_elastic_params(env, q_ctx);
    }

    if (g_switches_on(predictor_degraded_by_epvq)) {
        parse_epvq_flow_degraded_param(q_ctx);
    }

    // 根据srcid和nettype判断视频是否是自动播放
    if (g_switches_on(enable_set_video_autoplay)) {
        set_video_autoplay(q_ctx);
    }

    parse_xiaopindao_querycate(q_ctx);

    if (g_switches_on(add_title_to_pamixer)) {
        set_detail_page_info(q_ctx);
    }

    // 好看沉浸式控制字段解析
    parse_chenjin_control(q_ctx);

    parse_xiaochengxu_ad_first_clk_time(q_ctx);
    
    // 中间页fenlei字段解析
    if (g_switches_on(parse_hc_fenlei)) {
        std::string hc_fenlei_srcids = PD()->global_params_conf->hc_fenlei_srcids();
        if (is_src_in_config(hc_fenlei_srcids, src_id)) {
            CDEBUG_LOG("start parse_huichuan_fenlei for srcid[%d]", src_id);
            parse_huichuan_fenlei(q_ctx);
        }
    }

    // 近线修改aspreq_data
    if (g_switches_on(simns_nl_tag)) {
        nearline_adjust_aspreq_data(q_ctx);
    }

    //  两次pv之间视频资讯信息解析
    if (g_switches_on(enable_parse_video_context)) {
        parse_video_context(q_ctx);
        // 视频资讯状态信息解析
        if g_switches_on(enable_video_context_status) {
            parse_video_context_status(q_ctx);    
        }
        // 好看视频资讯状态信息解析
        if (g_switches_on(enable_haokan_video_context_status)) {
            const std::string& haokan_video_context_status_srcids = PD()->global_params_conf->haokan_video_context_status_srcids();
            if (is_src_in_config(haokan_video_context_status_srcids, src_id)) {
                CDEBUG_LOG("start parse_haokan_video_context_status for srcid[%d]", src_id);
                parse_haokan_video_context_status(q_ctx);
            }    
        }
    }

    //  短视频和小视频入口的区分字段解析
    if (g_switches_on(enable_entry_video_type)) {
        parse_entry_video_type(q_ctx);
    }

    // 好看调起来源字段解析
    parse_scheme_from(q_ctx);

    // 好看新用户标识解析
    const std::string& haokan_new_user_srcids = PD()->global_params_conf->haokan_new_user_srcids();
    if (g_switches_on(enable_haokan_new_user_floor_strategy) && is_src_in_config(haokan_new_user_srcids, src_id)) {
        parse_is_haokan_new_user(q_ctx);
    }

    // 激励图集-图片数解析
    const std::string& encourage_srcids = PD()->global_params_conf->encourage_pics_inside_srcids();
    if (g_switches_on(enable_encourage_pics) && is_src_in_config(encourage_srcids, src_id)) {
        CDEBUG_LOG("start parse_encourage_pics_num for srcid[%d]", src_id);
        parse_encourage_pics_num(q_ctx);
    }
    

    parse_osbranch_and_submatrix(q_ctx);

    // 实验流量中视频广告做explore
    if (g_switches_on(enable_video_explore)) {
        set_video_explore_params(q_ctx);
    }

    // set_pid_and_cid里调用的set_ignore_dmp需要用到cmatch，移到compute_cmatch后
    if (!g_switches_on(fix_use_intent_pid_cid)) {
        if (g_switches_on(use_intent_pid_cid)) {
            set_pid_and_cid(q_ctx);
        }
    }
    if (g_switches_on(topview_floor_ctrl)) {
        std::string topview_floor_ctrl_srcids = PD()->global_params_conf->topview_floor_ctrl_srcids();
        if (is_src_in_config(topview_floor_ctrl_srcids, src_id)) {
            parse_topview_eshow(q_ctx);
        }
    }

    if (g_switches_on(topview_add_pic_mt)) {
        std::string topview_placeids = PD()->global_params_conf->topview_placeids();
        if (is_string_in_config(topview_placeids, aspreq_data.place_id)) {
            aspreq_data.is_topview_placeid = true;
            CDEBUG_LOG("place_id[%s] is topview", aspreq_data.place_id);
        }
    }

    if (g_switches_on(enable_parse_competition_info)) {
        parse_competition_info(q_ctx);
    }

    // 解析上游圈定tu(bidding)透传媒体分成系数
    if (g_switches_on(bes_bidding_ee_v1)) {
        parse_ori_fc_ratio(q_ctx);
    }

    if (g_switches_on(enable_parse_mobads_info)) {
        parse_mobads_info(q_ctx);
    }

    // 联盟device_id 用上游adx下发的 raw_oaid/raw_oaid_md5/raw_imei/raw_imei_md5/raw_idfa 赋值
    // 后续相关修改联盟device_id逻辑请放在前面
    if (g_switches_on(enable_deviceid_use_raw_ids)) {
        const std::string& bes_deviceid_use_raw_ids = PD()->global_params_conf->bes_deviceid_use_raw_ids();
        if (is_src_in_config(bes_deviceid_use_raw_ids, src_id)) {
            CDEBUG_LOG("start deviceid use raw adx_ids src_id[%d]", src_id);
            cover_deviceid_raw_ids(q_ctx);
        }
    }

    if (FLAGS_enable_force_attribution && g_switches_on(enable_force_attribution)) {
        LiteSearchRedisProcessModule* lsr = GET_MODULE(LiteSearchRedisProcessModule);
        if (lsr != nullptr) {
            lsr->force_attribution_redis_async_call(td);
            CDEBUG_LOG("force_attribution redis");
        } else {
            CWARNING_LOG("force_attribution fail to get LiteSearchRedisProcessModule");
        }
    }

    if (g_switches_on(iap_support_v1)) {
        iap_logic(q_ctx);
    }

    if (g_switches_on(bes_quick_app_media_into_model_asp)) {
        parse_union_flow_type(q_ctx);
        const char* app_sid = aspreq_data.chargelog[0].app_sid;
        td._appsid_property.trade1 = aspreq_data.union_flow_type;
        td._appsid_property.trade2 = aspreq_data.union_flow_type;
        td._appsid_property.if_wangzhuan = 0;
        CDEBUG_LOG("besas: quick app appsid[%s] trade1[%s] trade2[%s] if_wangzhuan[%u]", app_sid,
            td._appsid_property.trade1.c_str(), aspreq_data.union_flow_type.c_str(), td._appsid_property.if_wangzhuan);
    } 

    if (g_switches_on(bes_huawei_sug_bid_price)) {
        parse_bes_huawei_sug_bid_price(q_ctx);
    }

    if (g_switches_on(bes_union_flow_type_trigger)) {
        parse_unionflowtype_trigger(q_ctx);
    }

    buy_sell_logic(q_ctx);

    if (g_switches_on(mt_comp_update)) {
        parse_mt_comp_conf(q_ctx);
    }

    if (g_switches_on(supply_device_id)) {
        if (g_switches_on(check_device_id)) {
            if (DeviceIdBlacklist::seek(td.aspreq_data.device_id) != NULL) {
                CDEBUG_LOG("device_id[%s] in device_id_blacklist_dict", td.aspreq_data.device_id);
                td.invalid_deviceid = true;
            }
        }
        if ((g_switches_on(check_device_id) && td.invalid_deviceid)
                || td.aspreq_data.device_id[0] == '\0') {
            bsl::string in_md5;
            in_md5.appendf("%s%s", td.aspreq_data.encoded_ua_new, td.aspreq_data.user_ip_str);
            MDString(td.device_id_cache, const_cast<char*>(in_md5.c_str()));
        }
    }

    if (g_switches_on(cache_empty_adv_list) && PD()->global_params_conf->has_cache_empty_by_epvq()) {
        td.cache_empty_by_epvq = PD()->global_params_conf->cache_empty_by_epvq();
        CDEBUG_LOG("cache_empty_by_epvq[%d] for epvq_level[%d]", td.cache_empty_by_epvq, aspreq_data.epvq_level);
    }

    if (g_switches_on(enable_device_v2_cover_v1)) {
        const feed::BesDeviceIdInfo& bes_device_id_info_src = aspreq_data.bes_device_id_info;
        if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id()
            && bes_device_id_info_src.device_id().id().length() > 0) {
            CDEBUG_LOG("before cover deviceId v1 by v2: [%s]", aspreq_data.device_id);
            snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.bes_device_id_info.device_id().id().c_str());
            CDEBUG_LOG("cover deviceId v1 by v2: [%s]", aspreq_data.device_id);
        }
        if (bes_device_id_info_src.has_cuid() && bes_device_id_info_src.cuid().has_id()
                    && bes_device_id_info_src.cuid().id().length() > 0) {
            CDEBUG_LOG("before cover mob_cuid v1 by v2: [%s]", aspreq_data.mob_cuid);
            snprintf(aspreq_data.mob_cuid, NORMAL_BUFFER_LEN, "%s", aspreq_data.bes_device_id_info.cuid().id().c_str());
            CDEBUG_LOG("cover mob_cuid v1 by v2: [%s]", aspreq_data.mob_cuid);
        }

    }
#define CONCAT(x,y) x##y 
#define STR(x) #x
#define STR2(x) STR(x)
#define GET_ID_INFO(name) \
    is_valid = "0"; \
    is_md5_valid = "0"; \
    id_source = "-1"; \
    id_md5_source = "-1"; \
    if (bes_device_id_info_src.has_##name() && bes_device_id_info_src.name().has_id() \
        && bes_device_id_info_src.name().id().length() > 0) { \
            CDEBUG_LOG("type["#name"] in bes_device_id_info_src"); \
            if (bes_device_id_info_src.name().crypto() == 1) { \
                is_valid = "1"; \
                is_md5_valid = "1"; \
                id_source = std::to_string(bes_device_id_info_src.name().source());\
                id_md5_source = id_source; \
            } else if (bes_device_id_info_src.name().crypto() == 3) { \
                is_md5_valid = "1"; \
                id_md5_source = std::to_string(bes_device_id_info_src.name().source());\
            } \
    } \
    type_info.insert(std::make_pair(#name, std::make_pair(is_valid, id_source))); \
    type_info.insert(std::make_pair(STR2(CONCAT(name,_md5)), std::make_pair(is_md5_valid, id_md5_source))); \
    CDEBUG_LOG("type["#name"] is_valid[%s], is_md5_valid[%s], id_source[%s]", is_valid.c_str(), is_md5_valid.c_str(), id_source.c_str()); 



    if (g_switches_on(enable_get_media_idtype)) {
        const feed::BesDeviceIdInfo& bes_device_id_info_src = aspreq_data.bes_device_id_info;
        std::map<std::string, std::pair<std::string, std::string>>& type_info = td.media_idtype_map; 
        if (!type_info.empty()) {
            std::map<std::string, std::pair<std::string, std::string>>::iterator ret = type_info.erase(type_info.begin(), type_info.end());
        }
        std::string is_valid, is_md5_valid;
        std::string id_source, id_md5_source;
        GET_ID_INFO(oaid);
        GET_ID_INFO(idfa);
        GET_ID_INFO(caid);
        GET_ID_INFO(cuid);
        GET_ID_INFO(imei);
        is_valid = "0";
        id_source = "-1";
        if (!td.rta_ios_bt.empty()) {
            is_valid = "1";
        }
        type_info["bt"].first = is_valid;
        type_info["bt"].second = id_source;

        is_valid = "0";
        if (!td.rta_ios_ut.empty()) {
            is_valid = "1";
        }
        type_info["ut"].first = is_valid;
        type_info["ut"].second = id_source;

        is_valid = "0";
        if (strlen(aspreq_data.encoded_ua_new) > 0) {
            is_valid = "1";
        }
        type_info["ua"].first = is_valid;
        type_info["ua"].second = id_source;

        is_valid = "0";
        if (aspreq_data.user_ip_str[0] != '\0') {
            is_valid = "1";
        }
        type_info["ip"].first = is_valid;
        type_info["ip"].second = id_source;

        for (std::map<std::string, std::pair<std::string, std::string>>::iterator it_map = type_info.begin(); it_map != type_info.end(); it_map++) {
            CDEBUG_LOG("type_info traverse key[%s], value1[%s], value2[%s]", it_map->first.c_str(), it_map->second.first.c_str(), it_map->second.second.c_str());
        }

        if (type_info["imei"].first == "0") {
            GET_ID_INFO(imei2);
            CDEBUG_LOG("type_info_map[imei2] is_valid[%s], id_source[%s]", type_info["imei2"].first.c_str(), type_info["imei2"].second.c_str());
            CDEBUG_LOG("type_info_map[imei2_md5] is_valid[%s], id_source[%s]", type_info["imei2_md5"].first.c_str(), type_info["imei2_md5"].second.c_str());
            if (type_info["imei2"].first == "1") {
                type_info["imei"].first = type_info["imei2"].first;
                type_info["imei"].second = type_info["imei2"].second;
                CDEBUG_LOG("imei invalid and use imei2, after replace type[imei] is_valid[%s], id_source[%s]", type_info["imei"].first.c_str(), type_info["imei"].second.c_str());
            }
            if (type_info["imei_md5"].first == "0" && type_info["imei2_md5"].first == "1") {
                type_info["imei_md5"].first = type_info["imei2_md5"].first;
                type_info["imei_md5"].second = type_info["imei2_md5"].second;
                CDEBUG_LOG("imei_md5 invalid and use imei2_md5, after replace type[imei_md5] is_valid[%s], id_source[%s]", type_info["imei_md5"].first.c_str(), type_info["imei_md5"].second.c_str());
            }
        }
        const std::vector<std::string> id_type_list {"oaid", "imei", "idfa", "caid", "cuid", 
            "oaid_md5", "imei_md5", "idfa_md5", "caid_md5", "cuid_md5", "bt", "ut", "ua", "ip"};
        std::string media_idtype_info = "-";
        std::string media_valid_idtype_info = "-";
        std::string id_res;
        std::pair<std::string, std::string> id_info;
        for (size_t i = 0; i < id_type_list.size(); i++) {
            id_res = base::string_printf("%s:0:-1", id_type_list[i].c_str());
            if (type_info.find(id_type_list[i]) != type_info.end()) {
                CDEBUG_LOG("idtype [%s] in thread data type_info", id_type_list[i].c_str());
                id_info = type_info[id_type_list[i]]; 
                id_res = base::string_printf("%s:%s:%s", id_type_list[i].c_str(), id_info.first.c_str(), id_info.second.c_str());
                if (id_info.first == "1") {
                    if (media_valid_idtype_info == "-") {
                        media_valid_idtype_info = base::string_printf("%s:%s", id_type_list[i].c_str(),id_info.second.c_str());
                    } else {
                        base::string_appendf(&media_valid_idtype_info, "%s:%s", id_type_list[i].c_str(), id_info.second.c_str());
                    }
                    CDEBUG_LOG("idtype [%s] is valid and inserted into media_valid_idtype_info", id_type_list[i].c_str());
                }
            }
            CDEBUG_LOG("idtype[%s] idinfo[%s]", id_type_list[i].c_str(), id_res.c_str());
            if (i == 0) {
                media_idtype_info = base::string_printf("%s", id_res.c_str());
            } else {
                base::string_appendf(&media_idtype_info, "%s", id_res.c_str());
            }
        } 
        td.media_idtype_info = media_idtype_info; 
        td.media_valid_idtype_info = media_valid_idtype_info;

        CDEBUG_LOG("media_idtype_info[%s]", media_idtype_info.c_str());
        CDEBUG_LOG("media_valid_idtype_info[%s]", media_valid_idtype_info.c_str());
    }

    if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace)) {
        CDEBUG_LOG("Start to parse sonar trace context");
        parse_sonar_trace_context(q_ctx);
        if (TD(q_ctx).sonar_mgr) {
            TD(q_ctx).sonar_mgr->server_begin(q_ctx);
        }
    }

    if (g_switches_on(udwid_pass_intent)) {
        parse_udwid(q_ctx);
    }

    aspreq_data.print();
    } AS_EXCEPT_CATCH(-1)

    return 0;
}

#undef GET_ID_INFO

void ReqProcessModule::parse_udwid(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();
    if (mobile.has_udwid()) {
        aspreq_data.udwid = mobile.udwid();
        CDEBUG_LOG("parse aspreq_data udwid = %s", aspreq_data.udwid.c_str());
    }
    return;
}

void ReqProcessModule::nearline_adjust_aspreq_data(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    // 近线修改channel_id
    const std::string& nearline_channel_id = PD()->global_params_conf->nearline_channel_id();
    if (0 < nearline_channel_id.length()) {
        snprintf(aspreq_data.channel_id, sizeof(aspreq_data.channel_id), "%s", nearline_channel_id.c_str());
        CDEBUG_LOG("set nearline_channel_id[%s]", aspreq_data.channel_id);
    }
    // 近线关闭样式黑名单
    aspreq_data.mt_filter_list_new.clear();
}

// 解析是否支持微信
static const char* MEDIA_SUPPORT_ABILITY = "media_support_ability";
static const char* MEDIA_APPID = "wechat_appid";
void ReqProcessModule::parse_media_support_wechat(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, MEDIA_SUPPORT_ABILITY,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &(aspreq_data.media_support_ability));
        aspreq_data.media_support_ability &= WECHAT_SDK_MSA;
        CDEBUG_LOG("media support ability:[%u]", aspreq_data.media_support_ability);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, MEDIA_APPID,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        aspreq_data.media_support_ability |= WECHAT_APPID;
        CDEBUG_LOG("media has appid[%s], change media support ability to [%u]", 
            tmp_buf, aspreq_data.media_support_ability);
    }
}

// 解析sdk版本
static const char* SDK_VERSION = "sdk_version";
void ReqProcessModule::parse_sdk_version(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SDK_VERSION,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        aspreq_data.sdk_version = std::string(tmp_buf);
        CDEBUG_LOG("get sdk version[%s]", tmp_buf);
    }
}

#define SEEK_DEVICE_ID(dict_name, device_id, ...) \
    do { \
        if (ptr_##dict_name == nullptr && strlen(device_id) > 7) { \
            ptr_##dict_name = dict_name::seek(__VA_ARGS__); \
            CDEBUG_LOG("after seek " #device_id " from " #dict_name " [%u]", ptr_##dict_name == nullptr); \
        } \
    } while(0) 

char DIRTY_DEVICE_ID[] = "dirty_device_id";
char BUY_SELL_REDIS_INFO[] = "buy_sell_redis_info";
char DEVICE_ADJUST_RATIO[] = "device_adjust_ratio";
void ReqProcessModule::buy_sell_logic(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t cmatch = aspreq_data.cmatch[0];
    uint32_t trochi_index = aspreq_data.bes_stra.trochi_index;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* device_id = aspreq_data.device_id;
    const char* imei = aspreq_data.imei; 
    const char* oaid = aspreq_data.oaid;
    const char* idfa = aspreq_data.idfa;


    const feed::feedas::new_dict::z::AppsidCrowdTag::V* ptr_AppsidCrowdTag = nullptr;
    SEEK_DEVICE_ID(AppsidCrowdTag, device_id, app_sid, device_id);
    SEEK_DEVICE_ID(AppsidCrowdTag, imei, app_sid, imei);
    SEEK_DEVICE_ID(AppsidCrowdTag, oaid, app_sid, oaid);
    SEEK_DEVICE_ID(AppsidCrowdTag, idfa, app_sid, idfa);

    const feed::feedas::new_dict::z::DirtyDeviceID::V* ptr_DirtyDeviceID = nullptr;
    SEEK_DEVICE_ID(DirtyDeviceID, device_id, device_id);
    SEEK_DEVICE_ID(DirtyDeviceID, imei, imei);
    SEEK_DEVICE_ID(DirtyDeviceID, oaid, oaid);
    SEEK_DEVICE_ID(DirtyDeviceID, idfa, idfa);

    if (g_switches_on(buy_sell_device_classify)) {
        td.buy_sell_device_level = ptr_DirtyDeviceID == nullptr ? 0 : ptr_DirtyDeviceID->tag();
        td.is_dirty_device = td.buy_sell_device_level == BLACKLIST_DEVICE_TAG;
    } else {
        td.is_dirty_device = ptr_DirtyDeviceID == nullptr ? 0 : ptr_DirtyDeviceID->tag();
    }

    CDEBUG_LOG("check if dirty device_id[%u] tag[%u]", td.is_dirty_device, td.buy_sell_device_level);

    td.cvt_crowd = ptr_AppsidCrowdTag == nullptr ? 0 : (td.is_dirty_device ? 0 : ptr_AppsidCrowdTag->tag());
    CDEBUG_LOG("check if app_sid[%s], device_id[%s] hit appsid_crowd_tag_dict, result[%u]", 
            app_sid, device_id, td.cvt_crowd());

    if (g_switches_on(buy_sell_signals)) {
        if (td.cvt_crowd > 0) {
            feed::HierarchyTriggerSignals hierarchy_signals_item;
            hierarchy_signals_item.set_signal_type("buy_sell");
            hierarchy_signals_item.add_signals(std::to_string(uint32_t(td.cvt_crowd)));
            td._hierarchy_trigger_signals.emplace_back(std::move(hierarchy_signals_item));
            CDEBUG_LOG("hierarchy_trigger_signals add buy_sell_crowd");
        }
    }

    if (g_switches_on(buy_sell_asp_log_v8)) {
        td.iaa_buy_redis.set_status(false);
        td.iaa_freq_redis.set_status(false);
        td.iaa_install_redis.set_status(false);
    }

    if (g_switches_on(buy_sell_interact_with_redis) && !td.is_dirty_device) {
        const feed::feedas::new_dict::z::BuySellRedisInfo::V* redis_ptr = BuySellRedisInfo::seek(app_sid);
        if (redis_ptr != nullptr) {
            bsl::string appsid_time_key(app_sid);

            if (!FLAGS_bda_test) {
                time(&td.now);
                localtime_r(&td.now, &td.now_tm);
                appsid_time_key.appendf("_%04d%02d%02d", 
                    td.now_tm.tm_year + 1900, td.now_tm.tm_mon + 1, td.now_tm.tm_mday);
                CDEBUG_LOG("appsid_localtime[%s]", appsid_time_key.c_str());
            }

            td.iaa_buy_redis.set_status(g_switches_on(iaa_buy_redis) && is_src_in_config(PD()-> \
                    global_params_conf->iaa_buy_redis_srcids(), src_id));
            td.iaa_freq_redis.set_status(g_switches_on(iaa_freq_redis) && is_src_in_config(PD()-> \
                    global_params_conf->iaa_freq_redis_srcids(), src_id));
            td.iaa_install_redis.set_status(g_switches_on(iaa_install_redis) && is_src_in_config(PD()-> \
                    global_params_conf->iaa_install_redis_srcids(), src_id));

            // 仅在词表未命中情况下做转化预估
            // request -> data_prepare
            if (td.iaa_buy_redis.get_status() && !td.cvt_crowd) {
                iaa_fill_redis_key(td, &td.iaa_buy_redis, redis_ptr, app_sid, app_sid, 
                        "buy", iaa_buy_redis_index);
                td.iaa_buy_redis.read_redis();
            }
        }
    }

    if (g_switches_on(buy_sell_asp_log_v8)) {
        base::string_appendf(&td.iaa_buy_redis_read_info, "%u|%u|%u|%u|", 
                td.is_dirty_device, // 脏设备不请求redis，同时也会过滤所有iaa广告
                td.iaa_buy_redis.get_status(), // redis启用状态
                td.iaa_buy_redis.redis_keys.size(), // redis理论请求key数量
                td.iaa_buy_redis.get_request()->command_size()// redis实际请求command数量
            );
    }

    const feed::feedas::new_dict::z::AppsidProperty::V* ptr_AppsidProperty = AppsidProperty::seek(app_sid);
    if (ptr_AppsidProperty != nullptr) {
        td._appsid_property.trade1 = ptr_AppsidProperty->trade1().c_str();
        td._appsid_property.trade2 = ptr_AppsidProperty->trade2().c_str();
        td._appsid_property.if_wangzhuan = ptr_AppsidProperty->if_wangzhuan();
        CDEBUG_LOG("appsid[%s] trade1[%s] trade2[%s] if_wangzhuan[%u]", app_sid,
                td._appsid_property.trade1.c_str(), td._appsid_property.trade2.c_str(), td._appsid_property.if_wangzhuan);
    }

    // 分设备层级的扶持 & 打压
    if (g_switches_on(buy_sell_device_classify) && td.buy_sell_device_level > 0 && !td.is_dirty_device) {
        std::tuple<uint32_t, uint32_t, uint32_t, uint32_t> keys[] = {
            {1, trochi_index, td.cvt_crowd, td.buy_sell_device_level},
            {2, src_id, td.cvt_crowd, td.buy_sell_device_level},
        };
        if (!DeviceAdjustRatio::seek_any(keys, [&](const auto* item) {
                td.buy_sell_device_meta = item;
                CDEBUG_LOG("trochi_index[%u] src_id[%u] crowd_tag[%u] device_level[%u] hit dict", 
                        trochi_index, src_id, td.cvt_crowd(), td.buy_sell_device_level);
                return true;
            })) {
            CDEBUG_LOG("trochi_index[%u] src_id[%u] crowd_tag[%u] device_level[%u] miss dict", 
                    trochi_index, src_id, td.cvt_crowd(), td.buy_sell_device_level);
        }
    }
}

char IAP_MEDIA_INFO[] = "iap_media_info";
void ReqProcessModule::iap_logic(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t src_id = aspreq_data.src_id[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    std::tuple<uint32_t, const char*, const char*> keys[] = {
        {src_id, app_sid, tu},
        {src_id, app_sid, "*"},
        {src_id, "*", "*"},
        {0, "*", "*"},
    };

    IapMediaInfo::seek_any(keys, [&td](const auto* item) {
        td.iap_media_info_ptr = item;
        return true;
    });

    if (td.iap_media_info_ptr == nullptr) {
        CDEBUG_LOG("src_id[%u] appsid[%s] tu[%s] miss iap_media_info",
            src_id, app_sid, tu);
    } else {
        CDEBUG_LOG("src_id[%u] appsid[%s] tu[%s] hit iap_media_info "
            "media_level[%u] skip_minbid_level[%u] "
            "bid_ratio[%.2f] bid_ratio_k[%.2f] "
            "bid_ratio_b[%.2f] bid_ratio_max[%.2f]",
            src_id, app_sid, tu,
            td.iap_media_info_ptr->media_level(),
            td.iap_media_info_ptr->skip_minbid_level(),
            td.iap_media_info_ptr->bid_ratio(),
            td.iap_media_info_ptr->bid_ratio_k(),
            td.iap_media_info_ptr->bid_ratio_b(),
            td.iap_media_info_ptr->bid_ratio_max());
    }
}
#undef SEEK_DEVICE_ID

char MEDIA_MT_COMP_LEVEL_CTR[] = "media_mt_comp_level_ctr";
void ReqProcessModule::parse_mt_comp_conf(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t trochi_index = aspreq_data.bes_stra.trochi_index;
    const char* adclass = aspreq_data.chargelog[0].adclass;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    const char* valid_mt_comp_str = PD()->global_params_conf->valid_mt_comp_str().c_str();
    const uint32_t valid_mt_comp_label_min = PD()->global_params_conf->valid_mt_comp_label_min();
    const uint32_t valid_mt_comp_label_max = PD()->global_params_conf->valid_mt_comp_label_max();
    
    enum RecordState { UNSEEK = 0, PENDING, CHECKED };
    std::vector<uint32_t> records(valid_mt_comp_label_max); // 记录候选mt_comp_level
    std::vector<float> ctr_map(valid_mt_comp_label_max); // 不同mt_comp_level的ctr，用于排序

    // 目前上游下发字段、格式暂未确定，先按照','分隔，字符串自定义的形式设计
    if (valid_mt_comp_str[0] != '\0' &&
            get_general_trans_value(aspreq_data.general_trans_value_map, valid_mt_comp_str, tmp_buf, NORMAL_BUFFER_LEN)) {
        td._valid_mt_comp_list_str = tmp_buf;
        CDEBUG_LOG("appsid[%s] tu[%s] trans %s[%s]", app_sid, tu, valid_mt_comp_str, tmp_buf);

        for (base::StringSplitter s(tmp_buf, ',', base::SKIP_EMPTY_FIELD); bool(s); ++s) {
            uint32_t label = 0;
            if (s.to_int(&label) != -1 && label > valid_mt_comp_label_min && label < valid_mt_comp_label_max) {
                records[label] = RecordState::PENDING;
                CDEBUG_LOG("appsid[%s] tu[%s] trans mt_comp_level[%u]", app_sid, tu, label);
            }
        }
    }

    std::string src_id_str = std::to_string(src_id);
    std::tuple<uint32_t, const char*, const char*> keys[] = {
        {1, src_id_str.c_str(), tu},
        {2, adclass, tu},
        {1, src_id_str.c_str(), app_sid},
        {2, adclass, app_sid},
        {1, src_id_str.c_str(), "*"},
        {2, adclass, "*"},
    };

    MediaMtCompLevelCtr::seek_any(keys, [&](const auto* item) {
        for (uint32_t i = 0; i < item->mt_comp_pair_size(); i++) {
            auto _pair = item->mt_comp_pair(i);
            uint32_t label = _pair.label();

            if (_pair.ctr() >= 0 && label > valid_mt_comp_label_min && label < valid_mt_comp_label_max) {
                ctr_map[label] = _pair.ctr();

                CDEBUG_LOG("label[%u] enable[%u] record[%u]", label, _pair.enable(), records[label]);

                // (媒体下发 && 词表命中) || 词表配置enable，才加入到候选mt集合，避免adv级别遍历开销过大
                if (records[label] != RecordState::CHECKED 
                        && (_pair.enable() || records[label] == RecordState::PENDING)) {
                    records[label] = RecordState::CHECKED;
                    td._valid_mt_comp_list.emplace_back(label);
                    CDEBUG_LOG("appsid[%s] tu[%s] add mt_comp_level[%u]", app_sid, tu, label);
                }
            }
        }
        return true;
    });

    std::sort(td._valid_mt_comp_list.begin(), td._valid_mt_comp_list.end(), [&](const uint32_t a, const uint32_t b) {
        return ctr_map[a] > ctr_map[b];
    });
}

// 设置详情页信息
void ReqProcessModule::set_detail_page_info(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.content_title[0] != '\0') {
        snprintf(aspreq_data.thread_title, sizeof(aspreq_data.thread_title), "%s", aspreq_data.content_title);
        snprintf(aspreq_data.forum_dir, sizeof(aspreq_data.forum_dir), "%s", aspreq_data.news_category);
        snprintf(aspreq_data.forum_second_dir, sizeof(aspreq_data.forum_second_dir), "%s",
                aspreq_data.news_sub_category);
    } else if (aspreq_data.video_title[0] != '\0') {
        snprintf(aspreq_data.thread_title, sizeof(aspreq_data.thread_title), "%s", aspreq_data.video_title);
        snprintf(aspreq_data.forum_dir, sizeof(aspreq_data.forum_dir), "%s", aspreq_data.video_first_level_trade);
        snprintf(aspreq_data.forum_second_dir, sizeof(aspreq_data.forum_second_dir), "%s",
                aspreq_data.video_second_level_trade);
    } else if (aspreq_data.bes_arti_title[0] != '\0') {
        snprintf(aspreq_data.thread_title, sizeof(aspreq_data.thread_title), "%s", aspreq_data.bes_arti_title);
        snprintf(aspreq_data.forum_dir, sizeof(aspreq_data.forum_dir), "%s", aspreq_data.bes_arti_category);
    } else {
        CDEBUG_LOG("feed xiangqing info is empty");
    }
}
char TU_TO_MEDIA_ID[] = "tu_to_media_id_dict";
void ReqProcessModule::set_media_id_by_tu(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (aspreq_data.chargelog[i].tu == NULL || aspreq_data.chargelog[i].tu[0] == '\0') {
            CDEBUG_LOG("tu is empty, continue");
            continue;
        }
       
        const feed::feedas::new_dict::z::TuMappingMediaId::V* media_id_res_ptr = NULL;
        //CDEBUG_LOG("before tu_to_media_id: tu[%s] and media_id[%lu]",
        //aspreq_data.chargelog[i].tu, media_id_res.media_id());
        if ((media_id_res_ptr = TuMappingMediaId::seek(
            aspreq_data.chargelog[i].tu)) != NULL) {
            aspreq_data.media_id = media_id_res_ptr->media_id();
            CDEBUG_LOG("tu_to_media_id: tu[%s] to media_id[%lu]",
            aspreq_data.chargelog[i].tu, aspreq_data.media_id);
        }
        else if ((media_id_res_ptr = TuMappingMediaId::seek(
            "*")) != NULL) {
            aspreq_data.media_id = media_id_res_ptr->media_id();
            CDEBUG_LOG("tu_to_media_id: default tu[%s] to media_id[%lu]",
            "*", aspreq_data.media_id);
        }
        else {
            CDEBUG_LOG("tu_to_media_id: dict error!");
        }
    }
}


char TU_TO_MEDIA_ID_UPDATE[] = "tu_to_media_id_update_dict";
int ReqProcessModule::set_media_id_by_tu_update(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if ((aspreq_data.chargelog[i].tu == NULL || aspreq_data.chargelog[i].tu[0] == '\0') && 
                (!g_switches_on(shoubai_novel_add_virtual_tu) ||
               (g_switches_on(shoubai_novel_add_virtual_tu) && td.src_info != NULL && td.src_info->is_set_virtual_tu() == 0))) {
            CDEBUG_LOG("tu is empty, continue");
            continue;
        }
       
        const feed::feedas::new_dict::z::TuMappingMediaIdUpdate::V* media_id_res_ptr = NULL;
        uint32_t media_id_list_index = 0;
        uint32_t key = 12345678;
        char text_key [16];
        text_key[0] = '\0';
        snprintf(text_key, sizeof(text_key), "%08d", key);
        text_key[8] = '\0';
        
        if (aspreq_data.mob_cuid[0] != '\0') {
            u_int32 md5_result[4];
            hmac_md5((unsigned char*)(&md5_result), aspreq_data.mob_cuid, text_key); 
            media_id_list_index = md5_result[0];
        } else if (aspreq_data.baidu_id[0] != '\0') {
            u_int32 md5_result[4];
            hmac_md5((unsigned char*)(&md5_result), aspreq_data.baidu_id, text_key); 
            media_id_list_index = md5_result[0];
        } else {
            u_int32 md5_result[4];
            hmac_md5((unsigned char*)(&md5_result), aspreq_data.search_id, text_key); 
            media_id_list_index = md5_result[0];
        }
        if ((media_id_res_ptr = TuMappingMediaIdUpdate::seek(src_id, aspreq_data.chargelog[i].tu)) != NULL) {
            CHECK_STAT(media_id_res_ptr->media_id_size() != 0, -1, "medid_id is null");
            media_id_list_index = media_id_list_index % media_id_res_ptr->media_id_size();
            aspreq_data.media_id = media_id_res_ptr->media_id(media_id_list_index);
            CDEBUG_LOG("tu_to_media_id_update: tu[%s] to media_id[%lu]",
            aspreq_data.chargelog[i].tu, aspreq_data.media_id);
        } else if (g_switches_on(shoubai_novel_add_virtual_tu) && (td.src_info->is_set_virtual_tu() == 1)){
            std::string virtual_tu = "";
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                virtual_tu = td.src_info->ios_virtual_tu();
            } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                virtual_tu = td.src_info->and_virtual_tu();
            }
            if ((media_id_res_ptr = TuMappingMediaIdUpdate::seek(
                src_id, virtual_tu.c_str())) != NULL) {
                CHECK_STAT(media_id_res_ptr->media_id_size() != 0, -1, "medid_id is null");
                media_id_list_index = media_id_list_index % media_id_res_ptr->media_id_size();
                aspreq_data.media_id = media_id_res_ptr->media_id(media_id_list_index);
                CDEBUG_LOG("virtual_tu_to_media_id_update: virtual_tu[%s] to media_id[%lu]",
                virtual_tu.c_str(), aspreq_data.media_id);
            }
        } else if ((media_id_res_ptr = TuMappingMediaIdUpdate::seek(
            src_id, "*")) != NULL) {
            CHECK_STAT(media_id_res_ptr->media_id_size() != 0, -1, "medid_id is null");
            media_id_list_index = media_id_list_index % media_id_res_ptr->media_id_size();
            aspreq_data.media_id = media_id_res_ptr->media_id(media_id_list_index);
            CDEBUG_LOG("tu_to_media_id_update: default tu[%s] to media_id[%lu]",
            "*", aspreq_data.media_id);
        } else {
            CDEBUG_LOG("tu_to_media_id_update: dict error!");
        }
    }
    return 0;
}

//对请求中不区分手百贴吧流量的字段后续请添加到这里
void ReqProcessModule::parse_common_req_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, PIC_WIDTH, 
                aspreq_data.adapt_pic_width, sizeof(aspreq_data.adapt_pic_width))) {
        td._need_adapt_pic_size = 1;
        CDEBUG_LOG("get general str[width] is [%s]", aspreq_data.adapt_pic_width);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, PIC_HEIGHT,
                aspreq_data.adapt_pic_height, sizeof(aspreq_data.adapt_pic_height))) {
        td._need_adapt_pic_size = 1;
        CDEBUG_LOG("get general str[height] is [%s]", aspreq_data.adapt_pic_height);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ARTICLE_NID,
                aspreq_data.article_nid, sizeof(aspreq_data.article_nid))) {
        CDEBUG_LOG("get general str article_nid is %s", aspreq_data.article_nid);
    } else {
        CDEBUG_LOG("get general str article_nid failed");
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ARTICLE_UPDATE_TIME,
        aspreq_data.article_update_time, sizeof(aspreq_data.article_update_time))) {
        CDEBUG_LOG("get general str article_update_time is %s",
                aspreq_data.article_update_time);
    } else {
        CDEBUG_LOG("get general str article_update_time failed");
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ARTICLE_TITLE,
                aspreq_data.article_title, sizeof(aspreq_data.article_title))) {
        CDEBUG_LOG("get general str article_title is %s", aspreq_data.article_title);
    } else {
        CDEBUG_LOG("get general str article_title failed");
    }
    const int TEMP_SIZE = 2;//bool 0 or 1 last char \0
    char temp[TEMP_SIZE];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, AD_AUTO_PLAY,
                temp, TEMP_SIZE)){
        aspreq_data.ad_auto_play = atoi(temp) == 1;
        CDEBUG_LOG("get general bool[ad_auto_play] is [%u]", aspreq_data.ad_auto_play);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, AD_ENABLE_CPV,
                temp, TEMP_SIZE)){
        aspreq_data.ad_enable_cpv = atoi(temp) == 1;
        CDEBUG_LOG("get general bool[ad_enable_cpv] is [%u]", aspreq_data.ad_enable_cpv);
    }
    CDEBUG_LOG("now need_adapt_pic_size value is [%u]", td._need_adapt_pic_size);
}

void ReqProcessModule::parse_video_bd265_params(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    char bd265_video_play_score[NORMAL_BUFFER_LEN] = {0};
    char bd265_video_device_score[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BD265_VIDEO_PLAY_SCORE, 
                bd265_video_play_score, NORMAL_BUFFER_LEN)) {
        convert_to_float(bd265_video_play_score, &(td.bd265_video_play_score));
        CDEBUG_LOG("get BD265_VIDEO_PLAY_SCORE is [%f]", td.bd265_video_play_score);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BD265_VIDEO_DEVICE_SCORE, 
                bd265_video_device_score, NORMAL_BUFFER_LEN)) {
        convert_to_float(bd265_video_device_score, &(td.bd265_video_device_score));
        CDEBUG_LOG("get BD265_VIDEO_DEVICE_SCORE is [%f]", td.bd265_video_device_score);
    }
 
    return;
}

int ReqProcessModule::parse_src_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);

    // .解析数据源相关
    aspreq_data.src_num = asp_req_idl->src_list().size();
    bool src_num_valid = (MAX_SRC_NUM > aspreq_data.src_num) &&
        (aspreq_data.src_num > 0);
    CHECK_STAT(src_num_valid, -1,
                "invalid request! [version=%u query=%s src_num=%lu page_no=%d]",
                asp_req_idl->m_from_upper_ui()->version(),
                asp_req_idl->m_from_upper_ui()->query(),
                asp_req_idl->src_list().size(),
                asp_req_idl->m_from_upper_ui()->page_no());

    for (int idx = 0; idx < aspreq_data.src_num; ++idx) {
        feedas_feed::asp_src_t* p_asp_src = asp_req_idl->mutable_src_list(idx);
        CHECK_STAT(p_asp_src != NULL, -1, "asp_src_list(%d) is NULL", idx);

        int cur_src_id = p_asp_src->m_from_upper_ui()->src_id();
        bool src_valid = cur_src_id > 0 && cur_src_id < MAX_SRCID_RANGE;
        CHECK_STAT(src_valid, -1,
            "(%d)th Wrong src id[%d]", idx, p_asp_src->m_from_upper_ui()->src_id());
        // 0. 保存src_id
        aspreq_data.src_id[idx] = p_asp_src->m_from_upper_ui()->src_id();
        // 1. 是否deny
        bool has_deny_info = p_asp_src->m_from_upper_ui()->has_is_masked();
        aspreq_data.deny_src[idx] = has_deny_info ?
            p_asp_src->m_from_upper_ui()->is_masked() : false;
        // 2. 请求广告数
        aspreq_data.req_num[idx] = p_asp_src->m_from_upper_ui()->req_num();
        if (g_switches_on(parse_place_id) && p_asp_src->m_from_upper_ui()->has_place_id()) {
            aspreq_data.src_to_placeid[cur_src_id] = p_asp_src->m_from_upper_ui()->place_id();
            CDEBUG_LOG("src_to_placei add src[%d] place_id[%s]", 
                    cur_src_id, aspreq_data.src_to_placeid[cur_src_id].c_str());
        }
        // 判断src是wise_req,feed_wap,feed_shoubai or feed_tieba
        config_flow_info(q_ctx, aspreq_data.src_id[idx]);
        
    }

    int src_id = td.aspreq_data.src_id[0];

    return 0;
}

int ReqProcessModule::parse_pass_through_data(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // TODO(fachen): 增加data_type判断shoubai_feed
    char tmp_buff[NORMAL_BUFFER_LEN] = {0};
    CDEBUG_LOG("parse_pass_through_data get_general_trans_value start");
    if (get_general_trans_value(aspreq_data.general_trans_value_map, IS_NAR_SWITCH,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
        if (-1 == convert_to_uint32(tmp_buff, &aspreq_data.is_nar_switch)) {
            CWARNING_LOG("parse_pass_through_data convert faild, [%s]", tmp_buff);
        }

        CDEBUG_LOG("parse_pass_through_data done, [%u]", aspreq_data.is_nar_switch);
    }

    return 0;
}

int ReqProcessModule::parse_multi_chargelog(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 != aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        return 0;
    }
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        bsl::string fengrun_srcid;
        fengrun_srcid.appendf("fenrun_%d", aspreq_data.src_id[src_idx]);
        std::vector<im::trans_data::Pair> general_trans_list;
        general_trans_list.clear();
        if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                    fengrun_srcid.c_str(), general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                GET_CHARGELOG_FIELD(CHARGELOG_WI, wi)
                GET_CHARGELOG_FIELD(CHARGELOG_FN, fn)
                GET_CHARGELOG_FIELD(CHARGELOG_CTK, ctk)
                GET_CHARGELOG_FIELD(CHARGELOG_TU, tu)
                GET_CHARGELOG_FIELD(CHARGELOG_ADCLASS, adclass)
                GET_CHARGELOG_FIELD(CHARGELOG_TM, tm)
                GET_CHARGELOG_FIELD(CHARGELOG_ACID, acid)
                GET_CHARGELOG_FIELD(CHARGELOG_SDKV, sdk_v)
                GET_CHARGELOG_FIELD(CHARGELOG_SSP, ssp)
                GET_CHARGELOG_FIELD(CHARGELOG_TD, td)
                GET_CHARGELOG_FIELD(CHARGELOG_CH, ch)
                GET_CHARGELOG_FIELD(CHARGELOG_NTTP, nttp)
                GET_CHARGELOG_FIELD(CHARGELOG_APPSID, app_sid)
                if (g_switches_on(use_itm_from_req)) {
                    GET_CHARGELOG_FIELD(CHARGELOG_ITM, itm)
                }
            }
            aspreq_data.chargelog[src_idx].valid = 1;
        }

        if (1 != aspreq_data.chargelog[src_idx].valid) {
            aspreq_data.chargelog[src_idx] = aspreq_data.chargelog_field;
            CDEBUG_LOG("add old chargelog to src_id[%d]", aspreq_data.src_id[src_idx]);
        } else {
            CDEBUG_LOG("add new chargelog to src_id[%d]", aspreq_data.src_id[src_idx]);
        }
        if (g_switches_on(use_itm_from_req)) {
            CDEBUG_LOG("src_id[%d] [valid=%d,wi=%s,fn=%s,ctk=%s,tu=%s,adclass=%s,tm=%s,acid=%s,"
                       "sdk_v=%s,ssp=%s,td=%s,ch=%s,nttp=%s,app_sid=%s,itm=%s]",
                aspreq_data.src_id[src_idx],
                aspreq_data.chargelog[src_idx].valid,
                aspreq_data.chargelog[src_idx].wi,
                aspreq_data.chargelog[src_idx].fn,
                aspreq_data.chargelog[src_idx].ctk,
                aspreq_data.chargelog[src_idx].tu,
                aspreq_data.chargelog[src_idx].adclass,
                aspreq_data.chargelog[src_idx].tm,
                aspreq_data.chargelog[src_idx].acid,
                aspreq_data.chargelog[src_idx].sdk_v,
                aspreq_data.chargelog[src_idx].ssp,
                aspreq_data.chargelog[src_idx].td,
                aspreq_data.chargelog[src_idx].ch,
                aspreq_data.chargelog[src_idx].nttp,
                aspreq_data.chargelog[src_idx].app_sid,
                aspreq_data.chargelog[src_idx].itm);
        }
        else {
            CDEBUG_LOG("src_id[%d] [valid=%d,wi=%s,fn=%s,ctk=%s,tu=%s,adclass=%s,tm=%s,acid=%s,"
                       "sdk_v=%s,ssp=%s,td=%s,ch=%s,nttp=%s,app_sid=%s]",
                aspreq_data.src_id[src_idx],
                aspreq_data.chargelog[src_idx].valid,
                aspreq_data.chargelog[src_idx].wi,
                aspreq_data.chargelog[src_idx].fn,
                aspreq_data.chargelog[src_idx].ctk,
                aspreq_data.chargelog[src_idx].tu,
                aspreq_data.chargelog[src_idx].adclass,
                aspreq_data.chargelog[src_idx].tm,
                aspreq_data.chargelog[src_idx].acid,
                aspreq_data.chargelog[src_idx].sdk_v,
                aspreq_data.chargelog[src_idx].ssp,
                aspreq_data.chargelog[src_idx].td,
                aspreq_data.chargelog[src_idx].ch,
                aspreq_data.chargelog[src_idx].nttp,
                aspreq_data.chargelog[src_idx].app_sid);
        }
    }
    return 0;
}

void ReqProcessModule::parse_tu(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 != aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        return;
    }
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        std::string tu_srcids = PD()->global_params_conf->huichuan_tu_srcids();
        std::string encourage_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
        if (is_src_in_config(tu_srcids, aspreq_data.src_id[src_idx]) || 
            is_src_in_config(encourage_srcids, aspreq_data.src_id[src_idx])) {
            char tu[NORMAL_BUFFER_LEN] = {0};
            if (get_general_trans_value(aspreq_data.general_trans_value_map, TU,
                        tu, NORMAL_BUFFER_LEN)) {
                CDEBUG_LOG("tu_req: %s", tu);
                snprintf(aspreq_data.tu, NORMAL_BUFFER_LEN, "%s", tu);
            }
        }
    }
}

void ReqProcessModule::parse_app_sid(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("into encourage_video_req");
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 != aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        CDEBUG_LOG("return encourage_video_req");
        return;
    }

    int src_id = aspreq_data.src_id[0];
    std::string encourage_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
    CDEBUG_LOG("encourage_video_req %d", src_id);
    if (is_src_in_config(encourage_srcids, src_id)) {
        char appsid[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_SID,
                    appsid, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("encourage_video_req app_sid: %s", appsid); 
            snprintf(aspreq_data.app_sid, NORMAL_BUFFER_LEN, "%s", appsid);
        } 
    }
}

int ReqProcessModule::parse_chargelog_field(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_WI,
            aspreq_data.chargelog_field.wi, sizeof(aspreq_data.chargelog_field.wi));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_FN,
            aspreq_data.chargelog_field.fn, sizeof(aspreq_data.chargelog_field.fn));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_CTK,
            aspreq_data.chargelog_field.ctk, sizeof(aspreq_data.chargelog_field.ctk));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_TU,
            aspreq_data.chargelog_field.tu, sizeof(aspreq_data.chargelog_field.tu));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_ADCLASS,
            aspreq_data.chargelog_field.adclass, sizeof(aspreq_data.chargelog_field.adclass));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_TM,
            aspreq_data.chargelog_field.tm, sizeof(aspreq_data.chargelog_field.tm));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_ACID,
            aspreq_data.chargelog_field.acid, sizeof(aspreq_data.chargelog_field.acid));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_SDKV,
            aspreq_data.chargelog_field.sdk_v, sizeof(aspreq_data.chargelog_field.sdk_v));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_SSP,
            aspreq_data.chargelog_field.ssp, sizeof(aspreq_data.chargelog_field.ssp));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_TD,
            aspreq_data.chargelog_field.td, sizeof(aspreq_data.chargelog_field.td));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_CH,
            aspreq_data.chargelog_field.ch, sizeof(aspreq_data.chargelog_field.ch));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_NTTP,
            aspreq_data.chargelog_field.nttp, sizeof(aspreq_data.chargelog_field.nttp));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHARGELOG_APPSID,
            aspreq_data.chargelog_field.app_sid, sizeof(aspreq_data.chargelog_field.app_sid));
    return 0;
}

/**
 * 解析激励视频流量中百度阅读流量的相关字段用来做结构化触发
 */
void ReqProcessModule::parse_reward_video_baiduyuedu_fields_to_structured_trigger(im::remix::QueryContext* q_ctx) {

    // 第一部分：前置准备操作

    // 1.q_ctx前置拦截
    if (q_ctx == NULL) {
        CWARNING_LOG("parse_reward_video_baiduyuedu_fields_to_structured_trigger q_ctx is NULL");
        return;
    }
    
    // 2.声明变量   
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    /**
     * 3.是否在允许的src_ids里面，添加的目的是为了防止每个流量进来都要空转,
     * 因为只在激励视频的百度阅读流量上才有相关字段传递
     */
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    std::string allowed_srcids = PD()->global_params_conf->encourage_video_baiduyuedu_srcids();
    
    if (!is_src_in_config(allowed_srcids, src_id)) {
        // 正常拦截，不能打warning，否则线上会fatal不断
        CDEBUG_LOG("parse_reward_video_baiduyuedu_fields_to_structured_trigger is not allowed src_id is:[%d]", src_id); 
        return;
    }
    
    // 4.获取当前的context
    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (NULL == cur_ctx) {
        return;
    }


    // 第二部分: 进行字段的相关处理
    // 1.定义承接结果的结构体
    std::vector<vertical_info_t> vertical_info_vector;
    
    // 2.定义要处理的字段
    const char* category = TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_category;
    const char* sub_category = TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_sub_category;
    const char* title = TD(q_ctx).aspreq_data.reward_video_baiduyuedu_title;
    const char* attention = TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_attention;

    // 3.处理category字段
    if (NULL != category && '\0' != category[0]) {
        uint64_t category_sign;
        category_sign = get_creat_sign64(category);
        CDEBUG_LOG("baiduyue fields structured category sign[%lu]", category_sign);
        vertical_info_t vertical_info_t;
        vertical_info_t.query = category; // query是字符串，char* 可以直接赋值
        vertical_info_t.query_sign = category_sign;
        vertical_info_t.branch = 1; // 可能后期会调整
        vertical_info_t.print();
        vertical_info_vector.push_back(vertical_info_t);
    }

    // 4.处理sub_category字段
    if (NULL != sub_category && '\0' != sub_category[0]) {
        uint64_t sub_category_sign;
        sub_category_sign = get_creat_sign64(sub_category);
        CDEBUG_LOG("baiduyue fields structured sub_category sign[%lu]", sub_category_sign);
        vertical_info_t vertical_info_t;
        vertical_info_t.query = sub_category; // query是字符串，char* 可以直接赋值
        vertical_info_t.query_sign = sub_category_sign;
        vertical_info_t.branch = 1; // 可能后期会调整
        vertical_info_t.print();
        vertical_info_vector.push_back(vertical_info_t);
    }
  
    // 5.处理title字段
    if (NULL != title && '\0' != title[0]) {
        uint64_t title_sign;
        title_sign = get_creat_sign64(title);
        CDEBUG_LOG("baiduyue fields structured title sign[%lu]", title_sign);
        vertical_info_t vertical_info_t;
        vertical_info_t.query = title; // query是字符串，char* 可以直接赋值
        vertical_info_t.query_sign = title_sign;
        vertical_info_t.branch = 1; // 可能后期会调整
        vertical_info_t.print();
        vertical_info_vector.push_back(vertical_info_t);
    }

    // 6.处理attention字段
    if (NULL != attention && '\0' != attention[0]) {
        std::vector<std::string> vector_p;
        boost::split(vector_p, attention, boost::is_any_of(","));    
        if (!vector_p.empty()) {
            for (uint32_t i = 0; i < vector_p.size(); i++) {
                if (NULL != vector_p[i][0] && '\0' != vector_p[i][0]) {
                    uint64_t vector_p_sign;
                    vector_p_sign = get_creat_sign64(vector_p[i].c_str());
                    CDEBUG_LOG("baiduyue fields structured attention sign[%lu]", vector_p_sign);
                    vertical_info_t vertical_info_t;
                    vertical_info_t.query = vector_p[i];
                    vertical_info_t.query_sign = vector_p_sign;
                    vertical_info_t.branch = 1; // 可能后期会调整
                    vertical_info_t.print();
                    vertical_info_vector.push_back(vertical_info_t);      
                }
            }
        } // if vector_p.empty() end
    }

    // 8.压入触发的队列中
    for (int i=0; i < vertical_info_vector.size(); i++) {
        cur_ctx->get_vertical_info_vec().push_back(vertical_info_vector[i]);
    }

} // parse_reward_video_baiduyuedu_fields_to_structured_trigger end


/**
 * 解析激励视频流量中百度阅读流量的相关字段,2018-12-18,add by hengleike
 * 析目的:接受百度阅读APP中激励视频场景中的小说或文章的相关属性，用来做相关相似性触发
 */
void ReqProcessModule::parse_reward_video_baiduyuedu_fields(im::remix::QueryContext* q_ctx) {

    // 第一部分：前置准备操作

    // 1.q_ctx前置拦截
    if (q_ctx == NULL) {
        CWARNING_LOG("parse_reward_video_baiduyuedu_fields q_ctx is NULL");
        return;
    }
    
    // 2.声明变量   
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    /**
     * 3.是否在允许的src_ids里面，添加的目的是为了防止每个流量进来都要空转,
     * 因为只在激励视频的百度阅读流量上才有相关字段传递
     */
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    std::string allowed_srcids = PD()->global_params_conf->encourage_video_baiduyuedu_srcids();
    
    if (!is_src_in_config(allowed_srcids, src_id)) {
        // 正常拦截，不能打warning，否则线上会fatal不断
        CDEBUG_LOG("parse reward_video_baiduyuedu_fields is not allowed src_id is:[%d]", src_id);   
        return;
    }

    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_NEWS_ATTENTION,
                    aspreq_data.reward_video_baiduyuedu_news_attention, sizeof(aspreq_data.reward_video_baiduyuedu_news_attention))) {
            CDEBUG_LOG("reward_video_baiduyuedu_news_attention enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_NEWS_CATEGORY,
                    aspreq_data.reward_video_baiduyuedu_news_category, sizeof(aspreq_data.reward_video_baiduyuedu_news_category))) {
            CDEBUG_LOG("reward_video_baiduyuedu_news_category enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_NEWS_SUB_CATEGORY,
                    aspreq_data.reward_video_baiduyuedu_news_sub_category, sizeof(aspreq_data.reward_video_baiduyuedu_news_sub_category))) {
            CDEBUG_LOG("reward_video_baiduyuedu_news_sub_category enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_TITLE,
                    aspreq_data.reward_video_baiduyuedu_title, sizeof(aspreq_data.reward_video_baiduyuedu_title))) {
            CDEBUG_LOG("reward_video_baiduyuedu_title enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_NID,
                    aspreq_data.reward_video_baiduyuedu_nid, sizeof(aspreq_data.reward_video_baiduyuedu_nid))) {
            CDEBUG_LOG("reward_video_baiduyuedu_nid enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_AUTHOR_NAME,
                    aspreq_data.reward_video_baiduyuedu_author_name, sizeof(aspreq_data.reward_video_baiduyuedu_author_name))) {
            CDEBUG_LOG("reward_video_baiduyuedu_author_name enter");
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REWARD_VIDEO_BAIDUYUEDU_AUTHOR_ID,
                    aspreq_data.reward_video_baiduyuedu_author_id, sizeof(aspreq_data.reward_video_baiduyuedu_author_id))) {
            CDEBUG_LOG("reward_video_baiduyuedu_author_id enter");
        }
    }
} // parse_reward_video_baiduyuedu_fields end

int ReqProcessModule::parse_shown_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    // parse freq_control_conf
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    if (NULL == src_conf) {
        CWARNING_LOG("src_id[%u] search freq_control_conf fail", src_id);
        return -1;
    }
    curr_ctx->set_showninfo_time_interval(src_conf->showninfo_time_interval());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_ti[%u]",
        src_id, curr_ctx->get_showninfo_time_interval());
    if (g_switches_on(random_showninfo_freq_control_time)) {
        if (!FLAGS_bda_test) {
            if (src_conf->showninfo_random_time_range()) {
                curr_ctx->set_showninfo_time_interval(std::rand() % src_conf->showninfo_random_time_range());
            }
        }
    }
    if (g_switches_on(showninfo_freq_control_random_by_day)) {
        if (src_conf->showninfo_random_freq_control()
                && src_conf->showninfo_random_time_slot_num() != 0) {
            uint32_t showninfo_random_time_range = 0;
            uint64_t cuid_sign = get_creat_sign64(aspreq_data.mob_cuid);
            uint32_t event_day = get_cur_day();
            CDEBUG_LOG("upin_freq_control_random_by_day event_day[%u]", event_day); 
            if (!FLAGS_bda_test) {
                showninfo_random_time_range = ((cuid_sign + event_day) % src_conf->showninfo_random_time_slot_num()) * src_conf->per_slot_time_interval() 
                    + src_conf->random_freq_control_base_time_interval(); 
            }
            curr_ctx->set_showninfo_time_interval(showninfo_random_time_range);
            TD(q_ctx).showninfo_random_time_range = showninfo_random_time_range;
            CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_ti[%u], cuid_sign[%lu]", 
                src_id, curr_ctx->get_showninfo_user_dedup_freq(), cuid_sign);
        }
    }
    
    // 冷启动流量放低整体 showninfo 频控
    if (g_switches_on(cold_boot_pv_showninfo_freq_control) && (TD(q_ctx)._cold_boot_info.cold_boot_tag() == COLD_BOOT_PV)) {
        curr_ctx->set_showninfo_time_interval(src_conf->cold_boot_pv_showninfo_time_interval());
        CDEBUG_LOG("src_id[%u] hit cold boot pv, cold_boot_tag[%u] update _showninfo_time_interval[%u]",
                         src_id, TD(q_ctx)._cold_boot_info.cold_boot_tag(), curr_ctx->get_showninfo_time_interval());
    }

    curr_ctx->set_showninfo_user_dedup_freq(src_conf->showninfo_user_dedup_freq());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_user_dedup_freq[%u]",
            src_id, curr_ctx->get_showninfo_user_dedup_freq());
    curr_ctx->set_showninfo_winfo_dedup_freq(src_conf->showninfo_winfo_dedup_freq());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_winfo_dedup_freq[%u]",
            src_id, curr_ctx->get_showninfo_winfo_dedup_freq());
    curr_ctx->set_showninfo_ideaid_dedup_freq(src_conf->showninfo_ideaid_dedup_freq());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_ideaid_dedup_freq[%u]",
            src_id, curr_ctx->get_showninfo_ideaid_dedup_freq());
    curr_ctx->set_showninfo_winfo_freq_time_interval(src_conf->showninfo_winfo_time_interval());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_winfo_freq_time_interval[%u]",
            src_id, curr_ctx->get_showninfo_winfo_freq_time_interval());
    {
        curr_ctx->set_showninfo_ideaid_freq_time_interval(src_conf->showninfo_ideaid_time_interval());
        CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_ideaid_freq_time_interval[%u]",
                src_id, curr_ctx->get_showninfo_ideaid_freq_time_interval());
    }

    if (g_switches_on(showninfo_freq_title_sign)){
        curr_ctx->set_showninfo_title_sign_freq_time_interval(src_conf->showninfo_title_sign_time_interval());
        CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_title_sign_freq_time_interval[%u]",
                src_id, curr_ctx->get_showninfo_title_sign_freq_time_interval());
        curr_ctx->set_showninfo_title_sign_dedup_freq(src_conf->showninfo_title_sign_dedup_freq());
    }

    if (g_switches_on(showninfo_freq_brand_sign)){
        curr_ctx->set_showninfo_brand_sign_freq_time_interval(src_conf->showninfo_brand_sign_time_interval());
        CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_brand_sign_freq_time_interval[%u]",
                src_id, curr_ctx->get_showninfo_brand_sign_freq_time_interval());
        curr_ctx->set_showninfo_brand_sign_dedup_freq(src_conf->showninfo_brand_sign_dedup_freq());
    }

    curr_ctx->set_showninfo_video_sign_freq_time_interval(src_conf->showninfo_video_sign_time_interval());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_video_sign_freq_time_interval[%u]",
            src_id, curr_ctx->get_showninfo_video_sign_freq_time_interval());
    curr_ctx->set_showninfo_video_sign_dedup_freq(src_conf->showninfo_video_sign_dedup_freq());

    curr_ctx->set_showninfo_csid_freq_time_interval(src_conf->showninfo_csid_time_interval());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_csid_freq_time_interval[%u]",
            src_id, curr_ctx->get_showninfo_csid_freq_time_interval());
    curr_ctx->set_showninfo_csid_dedup_freq(src_conf->showninfo_csid_dedup_freq());

    curr_ctx->set_showninfo_user_freq_time_interval(src_conf->showninfo_userid_time_interval());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_user_freq_time_interval[%u]",
            src_id, curr_ctx->get_showninfo_user_freq_time_interval());
    curr_ctx->set_showninfo_fdmcid_dedup_freq(src_conf->showninfo_fdmcid_dedup_freq());
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_fdmcid_dedup_freq[%u]",
            src_id, curr_ctx->get_showninfo_fdmcid_dedup_freq());

    curr_ctx->set_showninfo_trade2_dedup_freq(src_conf->showninfo_trade2_dedup_freq());
    curr_ctx->set_showninfo_trade2_freq_time_interval(src_conf->showninfo_trade2_freq_time_interval());
    std::set<uint32_t>& freq_control_trade2_set = curr_ctx->get_freq_control_trade2_set();
    const char* trade2_control_list = src_conf->trade2_control_list().c_str();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for showninfo_trade2_dedup_freq[%u] "
                "showninfo_trade2_freq_time_interval[%u] trade2_control_list[%s]",
                src_id, curr_ctx->get_showninfo_trade2_dedup_freq(),
                curr_ctx->get_showninfo_trade2_freq_time_interval(), trade2_control_list);
    int err = str_to_int_set(trade2_control_list, ',' , freq_control_trade2_set);
    if (0 != err) {
            CFATAL_LOG("src_id[%u] search freq_control_conf for trade2_control_list fail", src_id);
    }


    if (g_switches_on(showninfo_freq_control_buffer)) {
        char shown_info[MAX_SHOWN_INFO_LEN_NEW];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SHOWN_INFO,
                    shown_info, sizeof(shown_info))) {
            CDEBUG_LOG("aspreq get shown_info from general_trans_data");
            aspreq_data.shown_info.assign(shown_info);
        }
    } else {
        char shown_info[MAX_SHOWN_INFO_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SHOWN_INFO,
                    shown_info, sizeof(shown_info))) {
            CDEBUG_LOG("aspreq get shown_info from general_trans_data");
            aspreq_data.shown_info.assign(shown_info);
        }
    }

    if (aspreq_data.shown_info.empty()) {
        CDEBUG_LOG("aspreq get empty shown_info");
        return -1;
    }
    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
    std::set<uint32_t>& showninfo_trade2_dedup_set = curr_ctx->get_showninfo_trade2_dedup_set();
    std::set<uint64_t>& showninfo_winfo_dedup_set = curr_ctx->get_showninfo_winfo_dedup_set();
    std::set<uint32_t>& showninfo_user_dedup_set = curr_ctx->get_showninfo_user_dedup_set();
    std::set<uint64_t>& showninfo_ideaid_dedup_set = curr_ctx->get_showninfo_ideaid_dedup_set();
    std::set<std::string>& showninfo_fdmcid_dedup_set = curr_ctx->get_showninfo_fdmcid_dedup_set();
    std::set<uint64_t>& showninfo_brand_sign_dedup_set = curr_ctx->get_showninfo_brand_sign_dedup_set();
    std::set<uint64_t>& showninfo_title_sign_dedup_set = curr_ctx->get_showninfo_title_sign_dedup_set();
    std::set<uint64_t>& showninfo_video_sign_dedup_set = curr_ctx->get_showninfo_video_sign_dedup_set();
    std::set<uint64_t>& showninfo_csid_dedup_set = curr_ctx->get_showninfo_csid_dedup_set();

    std::map<uint32_t, uint32_t>& showninfo_trade2_dedup_table
        = curr_ctx->get_showninfo_trade2_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_winfo_dedup_table
        = curr_ctx->get_showninfo_winfo_dedup_table();
    std::map<uint32_t, uint32_t>& showninfo_user_dedup_table
        = curr_ctx->get_showninfo_user_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_ideaid_dedup_table
        = curr_ctx->get_showninfo_ideaid_dedup_table();
    std::map<std::string, uint32_t>& showninfo_fdmcid_dedup_table
        = curr_ctx->get_showninfo_fdmcid_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_brand_sign_dedup_table
        = curr_ctx->get_showninfo_brand_sign_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_title_sign_dedup_table
        = curr_ctx->get_showninfo_title_sign_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_video_sign_dedup_table
        = curr_ctx->get_showninfo_video_sign_dedup_table();
    std::map<uint64_t, uint32_t>& showninfo_csid_dedup_table
        = curr_ctx->get_showninfo_csid_dedup_table();
    
    //分 cmatch维度的最新时间
    std::map<int, uint64_t> showninfo_last_time_map;
    std::map<int, uint64_t>& showninfo_last_cpm_map = TD(q_ctx)._showninfo_last_cpm_map;

    CDEBUG_LOG("process shown_info json[%s] start", aspreq_data.shown_info.c_str());
    if (aspreq_data.shown_info.empty()) { // 空串会抛异常
        CDEBUG_LOG("aspreq get empty shown_info");
        return 0;
    }

    try {
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& ivar = jd.deserialize(aspreq_data.shown_info.c_str());
        if (ivar.is_null() || ivar["pv"].is_null()) {
            CDEBUG_LOG("process shown_info json[%s] fail for null json or null pv",
                    aspreq_data.shown_info.c_str());
            return 0;
        }
        bsl::var::IVar& pv_ivar = ivar["pv"];

        bsl::string &showninfo_freq_data = TD(q_ctx).showninfo_freq_data; 
        for (uint32_t pv_index = 0; pv_index < pv_ivar.size(); ++pv_index) {
            bsl::var::IVar& t_ivar = pv_ivar[pv_index]["t"];
            if (t_ivar.is_null()) {
                continue;
            }
            uint64_t pv_time = t_ivar.to_uint64();

            if ((time(NULL) - t_ivar.to_uint64()) > curr_ctx->get_showninfo_time_interval()) {
                CDEBUG_LOG("process pv_index[%u] fail for : cur[%lu], pv[%lu], ti[%u]",
                        pv_index, time(NULL), (uint64_t)t_ivar.to_uint64(), curr_ctx->get_showninfo_time_interval());
                continue;
            }

            // wdid uid
            bsl::var::IVar& ad_ivar = pv_ivar[pv_index]["ad"];
            if (ad_ivar.is_null()) {
                CDEBUG_LOG("process pv_index[%u] json[%s] fail for null ad",
                        pv_index, aspreq_data.shown_info.c_str());
                continue;
            }

            for (uint32_t ad_index = 0; ad_index < ad_ivar.size(); ++ad_index) {
                bsl::var::IVar& ad = ad_ivar[ad_index];
                ShownAdInfo adinfo;
                bool is_use_chain_time_freq_control = true;
                if (!ad["wdid"].is_null()) {
                    uint64_t winfoid = ad["wdid"].to_uint64();
                    adinfo.winfo_id = winfoid;
                    uint32_t winfo_dedup_freq = curr_ctx->get_showninfo_winfo_dedup_freq();
                    showninfo_winfo_dedup_table[winfoid]++;
                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] winfo_id[%lu] count[%u]",
                        pv_index, ad_index, winfoid, showninfo_winfo_dedup_table[winfoid]);
                    uint32_t showninfo_winfo_freq_time_interval
                        = curr_ctx->get_showninfo_winfo_freq_time_interval();
                    bool is_showninfo_winfo_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_winfo_freq_time_interval);
                    if (showninfo_winfo_dedup_table[winfoid] >= winfo_dedup_freq
                            && is_showninfo_winfo_in_freq_interval) {
                        showninfo_winfo_dedup_set.insert(winfoid);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert winfo_id[%lu] "
                            "is in time interval[%d]",
                            pv_index, ad_index, winfoid, is_showninfo_winfo_in_freq_interval);
                    }

                }
                if (!ad["uid"].is_null() && is_use_chain_time_freq_control) {
                    uint32_t userid = ad["uid"].to_uint32();
                    adinfo.user_id = userid;
                    uint32_t user_dedup_freq = curr_ctx->get_showninfo_user_dedup_freq();
                    showninfo_user_dedup_table[userid]++;
                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] user_id[%u] count[%u]",
                        pv_index, ad_index, userid, showninfo_user_dedup_table[userid]);
                    uint32_t showninfo_user_freq_time_interval
                        = curr_ctx->get_showninfo_user_freq_time_interval();
                    bool is_showninfo_user_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_user_freq_time_interval);
                    if (showninfo_user_dedup_table[userid] >= user_dedup_freq
                            && is_showninfo_user_in_freq_interval) {
                        showninfo_user_dedup_set.insert(ad["uid"].to_uint32());
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert user_id[%u] "
                            "is in time interval[%d]",
                            pv_index, ad_index, userid, is_showninfo_user_in_freq_interval);
                    }

                    uint32_t trade2 = get_trade2(userid);
                    uint32_t trade2_dedup_freq 
                            = curr_ctx->get_showninfo_trade2_dedup_freq();
                    uint32_t trade2_time_interval
                            = curr_ctx->get_showninfo_trade2_freq_time_interval();
                    bool is_in_time_interval 
                            = ((time(NULL) - pv_time) < trade2_time_interval);
                    if (is_in_time_interval) {
                        showninfo_trade2_dedup_table[trade2]++;
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] trade2[%u] count[%u]", 
                                pv_index, ad_index, trade2, showninfo_trade2_dedup_table[trade2]);
                    } else {
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] trade2[%u] beyound time", 
                                pv_index, ad_index, trade2);
                    }
                    bool is_in_control_trade2 = freq_control_trade2_set.find(trade2) 
                            != freq_control_trade2_set.end();
                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] " 
                            "trade2[%u] is in control trade[%d]", 
                            pv_index, ad_index, trade2, is_in_control_trade2);
                    if (showninfo_trade2_dedup_table[trade2] >= trade2_dedup_freq
                            && is_in_control_trade2) {
                        showninfo_trade2_dedup_set.insert(trade2);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert trade2[%u]",
                                pv_index, ad_index, trade2);
                    }

                    if (g_switches_on(trade_freq_control) && !ad["idid"].is_null()) {
                        uint64_t ideaid = ad["idid"].to_uint64();
                        TD(q_ctx)._trade_freq_control_advs.push_back(TradeFreqControlAdv(ideaid, userid, pv_time));
                        CDEBUG_LOG("trade_freqcontrol pv_index[%u] ad_index[%u] insert userid[%u]",
                            pv_index, ad_index, userid);
                    }
                }

                if (!ad["idid"].is_null()) {
                    uint64_t ideaid = ad["idid"].to_uint64();
                    adinfo.idea_id = ideaid;
                    uint32_t ideaid_dedup_freq = curr_ctx->get_showninfo_ideaid_dedup_freq();
                    showninfo_ideaid_dedup_table[ideaid]++;
                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] idea_id[%lu] count[%u]",
                        pv_index, ad_index, ideaid, showninfo_ideaid_dedup_table[ideaid]);
                    uint32_t showninfo_ideaid_freq_time_interval
                        = curr_ctx->get_showninfo_ideaid_freq_time_interval();
                    bool is_showninfo_ideaid_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_ideaid_freq_time_interval);
                    if (showninfo_ideaid_dedup_table[ideaid] >= ideaid_dedup_freq
                            && is_showninfo_ideaid_in_freq_interval) {
                        showninfo_ideaid_dedup_set.insert(ideaid);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert idea_id[%lu] "
                            "is in time interval[%d]",
                            pv_index, ad_index, ideaid, is_showninfo_ideaid_in_freq_interval);
                    }

                }
                if (!ad["fmid"].is_null()) {
                    bsl::var::IVar& fdmcid_ivar = ad["fmid"];
                    const char* fdmcid = fdmcid_ivar.c_str();
                    uint32_t fdmcid_dedup_freq = curr_ctx->get_showninfo_fdmcid_dedup_freq();
                    showninfo_fdmcid_dedup_table[fdmcid]++;
                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] fdmc_id[%s] count[%u]",
                        pv_index, ad_index, fdmcid, showninfo_fdmcid_dedup_table[fdmcid]);
                    if (showninfo_fdmcid_dedup_table[fdmcid] >= fdmcid_dedup_freq) {
                        showninfo_fdmcid_dedup_set.insert(fdmcid_ivar.c_str());
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert fdmc_id[%s]",
                        pv_index, ad_index, fdmcid_ivar.c_str());
                    }
                }
                
                if (g_switches_on(showninfo_freq_title_sign) && !ad["ts"].is_null()) {
                    uint64_t title_sign = ad["ts"].to_uint64();
                    uint32_t title_sign_dedup_freq = curr_ctx->get_showninfo_title_sign_dedup_freq();
                    showninfo_title_sign_dedup_table[title_sign]++;
                    uint32_t showninfo_title_sign_freq_time_interval
                        = curr_ctx->get_showninfo_title_sign_freq_time_interval();
                    bool is_showninfo_title_sign_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_title_sign_freq_time_interval);

                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] title_sign[%lu] count[%u]",
                        pv_index, ad_index, title_sign, showninfo_title_sign_dedup_table[title_sign]);
                    if (showninfo_title_sign_dedup_table[title_sign] >= title_sign_dedup_freq
                            && is_showninfo_title_sign_in_freq_interval) {
                        showninfo_title_sign_dedup_set.insert(title_sign);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert title_sign[%lu]",
                        pv_index, ad_index, title_sign);
                    }
                }

                if (g_switches_on(showninfo_freq_brand_sign) && !ad["bs"].is_null()) {
                    uint64_t brand_sign = ad["bs"].to_uint64();
                    uint32_t brand_sign_dedup_freq = curr_ctx->get_showninfo_brand_sign_dedup_freq();
                    showninfo_brand_sign_dedup_table[brand_sign]++;
                    uint32_t showninfo_brand_sign_freq_time_interval
                        = curr_ctx->get_showninfo_brand_sign_freq_time_interval();
                    bool is_showninfo_brand_sign_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_brand_sign_freq_time_interval);

                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] brand_sign[%lu] count[%u]",
                        pv_index, ad_index, brand_sign, showninfo_brand_sign_dedup_table[brand_sign]);
                    if (showninfo_brand_sign_dedup_table[brand_sign] >= brand_sign_dedup_freq
                               && is_showninfo_brand_sign_in_freq_interval) {
                        showninfo_brand_sign_dedup_set.insert(brand_sign);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert brand_sign[%lu]",
                        pv_index, ad_index, brand_sign);
                    }
                }

                if (g_switches_on(showninfo_product_list) && !ad["plist"].is_null()) {
                    bsl::var::IVar& plist_ivar = ad["plist"];
                    const char* plist_str = plist_ivar.c_str();
                    std::vector<std::string> vector_p;
                    boost::split(vector_p, plist_str, boost::is_any_of(","));
                    if (!vector_p.empty()) {
                        for (uint32_t prod_idx = 0; prod_idx < vector_p.size(); ++prod_idx) {
                            uint64_t product_id = 0;
                            if (convert_to_uint64(vector_p[prod_idx].c_str(), &product_id) == 0) {
                                adinfo.product_list.push_back(product_id);
                                CDEBUG_LOG("plist pv_index[%u] ad_index[%u] pro_idx[%u] pid[%lu]",
                                        pv_index, ad_index, prod_idx, product_id);
                            }
                        }
                    }
                }
                
                {
                    adinfo.time = pv_time;
                    if (g_switches_on(enable_pat_clk_product)) {
                        if (ad["clk"].is_null() || ad["clk"].to_uint32() == 0){
                            adinfo.is_click = false;
                            CDEBUG_LOG("req data adinfo is_click is false");
                        } else {
                            adinfo.is_click = true;
                            CDEBUG_LOG("req data adinfo is_click is true");
                        }
                    }
                    curr_ctx->get_shown_adinfo_list().push_back(adinfo);
                }
                if (g_switches_on(showninfo_click_planid_map) && !ad["clk"].is_null() 
                        && ad["clk"].to_uint32() != 0 && !ad["pl"].is_null() && !ad["cm"].is_null()) {
                    std::map<int, std::set<uint64_t> >& showninfo_click_planid_map = TD(q_ctx)._showninfo_click_planid_map;
                    int cmatch = ad["cm"].to_int32();
                    std::map<int, std::set<uint64_t> >::iterator showninfo_click_planid_set_iter = showninfo_click_planid_map.find(cmatch);
                    if (showninfo_click_planid_set_iter != showninfo_click_planid_map.end()) {
                        showninfo_click_planid_set_iter->second.insert(ad["pl"].to_uint64());
                        CDEBUG_LOG("showninfo_click_planid_set append cmatch[%d] planid[%lu]", cmatch, ad["pl"].to_uint64());
                    } else {
                        std::set<uint64_t> showninfo_click_planid_set;
                        showninfo_click_planid_set.insert(ad["pl"].to_uint64());
                        showninfo_click_planid_map.insert(std::pair<int, std::set<uint64_t> >(cmatch, showninfo_click_planid_set));
                        CDEBUG_LOG("insert showninfo_click_planid_set with cmatch[%d] planid[%lu]", cmatch, ad["pl"].to_uint64());
                    }
                }

                if (g_switches_on(shown_info_last_cpm) && !ad["cpm"].is_null() && ad["cpm"].to_uint64() != 0 && !ad["cm"].is_null()) {
                    int cmatch = ad["cm"].to_int32();
                    uint64_t cpm = ad["cpm"].to_uint64();
                    std::map<int, uint64_t>::iterator showninfo_time_iter = showninfo_last_time_map.find(cmatch);
                    std::map<int, uint64_t>::iterator showninfo_last_cpm_iter = showninfo_last_cpm_map.find(cmatch);
                    if (showninfo_time_iter != showninfo_last_time_map.end() && showninfo_last_cpm_iter != showninfo_last_cpm_map.end()) {
                        if (showninfo_time_iter->second <= pv_time) {
                            showninfo_time_iter->second = pv_time;
                            showninfo_last_cpm_iter->second = cpm;
                            CDEBUG_LOG("update showninfo_last_map with cmatch[%d] pv_time[%lu] cpm[%lu]", cmatch, pv_time, cpm);    
                        }
                    } else {
                        showninfo_last_time_map.insert(std::pair<int, uint64_t>(cmatch, pv_time));
                        showninfo_last_cpm_map.insert(std::pair<int, uint64_t>(cmatch, cpm));
                        CDEBUG_LOG("insert showninfo_last_map with cmatch[%d] pv_time[%lu] cpm[%lu]", cmatch, pv_time, cpm);
                    }
                }

                if (!ad["vs"].is_null() && ad["vs"].c_str()[0] != '\0' && ad["vs"].to_uint64() != 0) {
                    uint64_t video_sign = ad["vs"].to_uint64();
                    uint32_t video_sign_dedup_freq = curr_ctx->get_showninfo_video_sign_dedup_freq();
                    showninfo_video_sign_dedup_table[video_sign]++;
                    uint32_t showninfo_video_sign_freq_time_interval
                        = curr_ctx->get_showninfo_video_sign_freq_time_interval();
                    bool is_showninfo_video_sign_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_video_sign_freq_time_interval);

                    CDEBUG_LOG("process pv_index[%u] ad_index[%u] video_sign[%lu] count[%u]",
                        pv_index, ad_index, video_sign, showninfo_video_sign_dedup_table[video_sign]);
                    if (showninfo_video_sign_dedup_table[video_sign] >= video_sign_dedup_freq
                            && is_showninfo_video_sign_in_freq_interval) {
                        showninfo_video_sign_dedup_set.insert(video_sign);
                        CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert video_sign[%lu]",
                        pv_index, ad_index, video_sign);
                    }
                }

                if (!ad["csid"].is_null() && ad["csid"].c_str()[0] != '\0') {
                    uint32_t csid_dedup_freq = curr_ctx->get_showninfo_csid_dedup_freq();
                    uint32_t showninfo_csid_freq_time_interval
                        = curr_ctx->get_showninfo_csid_freq_time_interval();
                    bool is_showninfo_csid_in_freq_interval
                        = ((time(NULL) - pv_time) < showninfo_csid_freq_time_interval);
        
                    const char* csid_str = ad["csid"].c_str();
                    uint64_t csid = 0;
                    for (base::StringSplitter s(csid_str, ','); s; ++s) {
                        std::string cur_str(s.field(), s.length());
                        csid = boost::lexical_cast<uint64_t>(cur_str.c_str());
                        if (csid != 0) {
                            showninfo_csid_dedup_table[csid]++;
                            CDEBUG_LOG("process pv_index[%u] ad_index[%u] csid[%lu] count[%u]",
                                pv_index, ad_index, csid, showninfo_csid_dedup_table[csid]);
                            if (showninfo_csid_dedup_table[csid] >= csid_dedup_freq
                                    && is_showninfo_csid_in_freq_interval) {
                                showninfo_csid_dedup_set.insert(csid);
                                CDEBUG_LOG("process pv_index[%u] ad_index[%u] insert csid[%lu]",
                                    pv_index, ad_index, csid);
                            }
                        }
                    }
                }
            }
        }
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process shown_info json[%s] fail.", aspreq_data.shown_info.c_str());
        return -1;
    } catch (...) {
        CWARNING_LOG("process shown_info json[%s] fail for sth except happened",
                aspreq_data.shown_info.c_str());
        return -1;
    }
    return 0;
}

int ReqProcessModule::parse_new_user(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, IS_NEW_USER,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.is_new_user);
            CDEBUG_LOG("is new user info :[%u]", aspreq_data.is_new_user);
        }
    }
    if (aspreq_data.is_new_user == 2) { //表示上游没得到是否新用户信息
        CDEBUG_LOG("no is new user info.");
    }
    return 0;
}

int ReqProcessModule::parse_first_click_time(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FIRST_CLICK_TIME,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.first_click_time);
            CDEBUG_LOG("new user first_click_time info :[%u]", aspreq_data.first_click_time);
        }
    }
    return 0;
}

int ReqProcessModule::parse_feed_active_day(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_ACTIVE_DAY,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.feed_active_day);
            CDEBUG_LOG("new user feed_active_day info :[%u]", aspreq_data.feed_active_day);
        }
    }
    return 0;
}

int ReqProcessModule::parse_last_active_time(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        std::vector<im::trans_data::Pair>  general_trans_list;
        general_trans_list.clear();
        if (get_general_trans_list(aspreq_data.general_trans_list_map,
                    FEED_LAST_ACTIVE_TIME, general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                uint32_t click_time = 0;
                convert_to_uint32(pair.value().c_str(), &(click_time));
                if (click_time > 0) {
                    aspreq_data.feed_last_active_time.push_back(click_time);
                    CDEBUG_LOG("aspreq get click_time[%u]", click_time);
                }
            }
        }
        if (aspreq_data.feed_last_active_time.empty()) {
            CDEBUG_LOG("parse feed_last_active_time res is empty");
        }
    }
    return 0;
}


void ReqProcessModule::parse_ronghe_multi_query(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair>  general_trans_list;
    general_trans_list.clear();
    std::string ronghe_srcids = PD()->global_params_conf->ronghe_huichuan_srcids();
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        if (is_src_in_config(ronghe_srcids, aspreq_data.src_id[src_idx]) &&
                get_general_trans_list(aspreq_data.general_trans_list_map,
                    RONGHE_MULTI_QUERY, general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                const std::string& ronghe_query = pair.value();
                if (!ronghe_query.empty()) {
                    if (g_switches_on(enable_ronghe_multi_query_list_limit) && 
                        PD()->global_params_conf->has_ronghe_multi_query_list_limit()) {
                        uint32_t ronghe_multi_query_list_limit = PD()->global_params_conf->ronghe_multi_query_list_limit();
                        if (ronghe_multi_query_list_limit > 0 && ronghe_multi_query_list_limit < pidx+1) {
                            CDEBUG_LOG("ronghe_multi_query_list_limit[%u]", ronghe_multi_query_list_limit);
                            break;
                        }
                    }
                    if (g_switches_on(enable_ronghe_multi_query_list_togbk)) {
                        char trans_buf[FEED_MAX_QUERY_LEN] = {0};
                        if (ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), ronghe_query.c_str()) < 0) {
                            CWARNING_LOG("ronghe_multi_query[%s] ul_utf8_to_gbk fail", ronghe_query.c_str());
                            continue;
                        }
                        const std::string& query_buf = trans_buf;
                        aspreq_data.ronghe_multi_query_list.emplace_back(query_buf);
                        CDEBUG_LOG("aspreq get ronghe_multi_query_list_to_gbk is query:[%s]", query_buf.c_str());
                        continue;
                    }
                    aspreq_data.ronghe_multi_query_list.push_back(ronghe_query);
                    CDEBUG_LOG("aspreq get ronghe_multi_query_list is query:[%s]",
                            ronghe_query.c_str());
                }
            }
        }
    }
}

int ReqProcessModule::parse_feed_async_ad(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, IS_FEED_ASYNC_AD,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.is_feed_async_ad);
            CDEBUG_LOG("is feed async ad :[%u]", aspreq_data.is_feed_async_ad);
        }
    }
    if (aspreq_data.is_feed_async_ad == 0) { //表示上游没得到是否新用户信息
        CDEBUG_LOG("no is feed async ad.");
    }
    return 0;
}

int ReqProcessModule::parse_motion_scene(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf1[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MOTION_SCENE,
                    tmp_buf1, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf1, &aspreq_data.motion_scene);
            CDEBUG_LOG("pv level motion_scene is :[%u]", aspreq_data.motion_scene);
        }
        char tmp_buf2[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MOTION_TS,
                    tmp_buf2, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf2,  &aspreq_data.motion_ts);
            CDEBUG_LOG("pv level motion_ts is :[%lu]", aspreq_data.motion_ts);
        }
        char tmp_buf3[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MOTION_MODEL_VER,
                    tmp_buf3, NORMAL_BUFFER_LEN)) {
            aspreq_data.motion_model_ver = std::string(tmp_buf3);
            CDEBUG_LOG("pv level motion_model_ver is :[%s]", aspreq_data.motion_model_ver.c_str());
        }
    }
    return 0;
}

int ReqProcessModule::parse_user_dislike_ad(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char user_dislike_ad[MAX_USER_DISLIKE_AD_LEN];
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    int parse_suc = 0;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_DISLIKE_AD,
                user_dislike_ad, sizeof(user_dislike_ad))) {
        CDEBUG_LOG("aspreq get user_dislike_ad from general_trans_data");
        aspreq_data.user_dislike_ad.assign(user_dislike_ad);
        parse_suc += 1;
    }

    if (aspreq_data.user_dislike_ad.empty()) {
        CDEBUG_LOG("aspreq get empty user_dislike_ad");
        TD(q_ctx).is_user_dislike_info_empty = 1;
        return -1;
    }

    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx);
    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
    std::set<uint64_t>& user_dislike_idea_dedup_set = curr_ctx->get_user_dislike_idea_dedup_set();
    std::set<uint32_t>& user_dislike_userid_dedup_set = curr_ctx->get_user_dislike_userid_dedup_set();
    std::map<std::string, std::vector<uint32_t> >& user_dislike_high_trade_table = curr_ctx->get_user_dislike_high_trade_table();
    uint32_t dislike_freq = curr_ctx->get_user_dislike_freq();
    std::vector<DislikeAdvItem>& user_dislike_advlist = curr_ctx->get_user_dislike_advlist();
    std::vector<uint64_t>& user_dislike_time_vector = curr_ctx->get_user_dislike_time_vector();
    std::map<uint32_t, DislikeTrade1Item>& user_dislike_trade1_table = curr_ctx->get_user_dislike_trade1_table();
    std::map<uint32_t, DislikeTrade1Item>& user_dislike_meg_trade1_table = curr_ctx->get_user_dislike_meg_trade1_table();
    CDEBUG_LOG("process user_dislike_ad json[%s] start", aspreq_data.user_dislike_ad.c_str());

    try {
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& ivar = jd.deserialize(aspreq_data.user_dislike_ad.c_str());
        if (ivar.is_null() || ivar["ad"].is_null()) {
            CDEBUG_LOG("process user_dislike_ad json[%s] fail for null json or null ad",
                    aspreq_data.user_dislike_ad.c_str());
            return 0;
        }
        bsl::var::IVar& ad_ivar = ivar["ad"];
        for (uint32_t ad_index = 0; ad_index < ad_ivar.size(); ++ad_index) {
            bsl::var::IVar& ad = ad_ivar[ad_index];

            if (g_switches_on(ignore_video_dislike) && !ad["cmatch"].is_null()) {
                uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
                const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
                if (src_info) {
                    uint32_t req_cmatch = aspreq_data.is_inner ?
                        src_info->inner_cmatch() : src_info->outer_cmatch();
                    uint32_t dislike_cmatch = ad["cmatch"].to_uint32();
                    std::string ignore_video_dislike_cmatch = 
                        PD()->global_params_conf->ignore_video_dislike_cmatch();
                    if (is_src_in_config(ignore_video_dislike_cmatch, req_cmatch)
                            && is_src_in_config(ignore_video_dislike_cmatch, dislike_cmatch)) {
                        CDEBUG_LOG("ignore video dislike[%u] cmatch[%u] in req_cmatch[%u]", 
                            ad_index, dislike_cmatch, req_cmatch);
                        continue;
                    }
                } else {
                    CWARNING_LOG("ignore_video_dislike: src_id[%d] not in src_info_conf", src_id);
                }
            }
            if (g_switches_on(disable_dislike_cmatch_data) && !ad["cmatch"].is_null()) {
                uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
                const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
                if (src_info) {
                    uint32_t req_cmatch = aspreq_data.is_inner ?
                        src_info->inner_cmatch() : src_info->outer_cmatch();
                    uint32_t dislike_cmatch = ad["cmatch"].to_uint32();
                    const std::string& ignore_dislike_cmatch = 
                        PD()->global_params_conf->ignore_dislike_cmatch();
                    if (is_src_in_config(ignore_dislike_cmatch, dislike_cmatch)) {
                        CDEBUG_LOG("ignore dislike cmatch[%u] in ignore_dislike_cmatch[%s]", 
                                dislike_cmatch, ignore_dislike_cmatch.c_str()); 
                        continue;
                    }
                }
            }

            if (!ad["idid"].is_null()) {
                user_dislike_idea_dedup_set.insert(ad["idid"].to_uint64());
                CDEBUG_LOG("process ad_index[%u] insert idea_id[%lu]", ad_index, (uint64_t)ad["idid"].to_uint64());
            }

            if (!ad["idid"].is_null() && !ad["ts"].is_null()) {
                DislikeAdvItem item;
                item.ideaid = ad["idid"].to_uint64();
                item.timestamp = ad["ts"].to_uint64();

                if (!ad["rs"].is_null()) {
                    if (!ad["rs"]["feed_ad_entity_tag"].is_null()) {
                        std::vector<bsl::string> entity_name_vec;
                        uint32_t max_dislike_entity_len = PD()->global_params_conf->max_dislike_entity_len(); 
                        entity_name_vec.reserve(max_dislike_entity_len);
                        bsl::string entity_name_str = ad["rs"]["feed_ad_entity_tag"].to_string();
                        const std::string& dislike_special_entity_list = PD()->global_params_conf->dislike_special_entity_list();

                        for (base::StringSplitter s(entity_name_str.c_str(), ','); s; ++s) {
                            bsl::string entity_var(s.field(), s.length());
                            if (!is_string_in_config(dislike_special_entity_list, entity_var.c_str())) {
                                entity_name_vec.emplace_back(entity_var);
                            }
                        }
                        item.entity_names = entity_name_vec;
                    }

                    if (!ad["rs"]["trade1_meg"].is_null()) {
                        item.trade1_name = ad["rs"]["trade1_meg"].to_string();
                    }

                    CDEBUG_LOG("dislike ad, entity_name size[%u], trade1_name[%s]", 
                                item.entity_names.size(), item.trade1_name.c_str());
                }
  
                user_dislike_advlist.emplace_back(item);
                CDEBUG_LOG("user_dislike_advlist push item with ideaid[%lu], timestamp[%lu]",
                         item.ideaid, item.timestamp);
            }

            if (g_switches_on(using_dislike_clk_count)
                    && !ad["idid"].is_null()
                    && !ad["ts"].is_null()) {
                uint64_t timestamp = ad["ts"].to_uint64();
                user_dislike_time_vector.push_back(timestamp);
                CDEBUG_LOG("user_dislike_time_vector push timestamp[%lu]", timestamp);
            }

            if (g_switches_on(using_user_dislike_trade1_filter)
                    && !ad["ts"].is_null()
                    && !ad["uid"].is_null()) {
                uint32_t userid = ad["uid"].to_uint32();
                uint64_t dislike_time = ad["ts"].to_uint64();
                if (g_switches_on(update_dislike_ssg_trade_to_meg_trade)) {

                    const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(userid);
                    if (trade_dict != NULL) {
                        uint32_t trade1 = trade_dict->trade1();

                        if (user_dislike_meg_trade1_table.find(trade1) == user_dislike_meg_trade1_table.end()) {
                            DislikeTrade1Item item(1, dislike_time);
                            user_dislike_meg_trade1_table[trade1] = item;
                            CDEBUG_LOG("add user_dislike_meg_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                userid, trade1, 1, dislike_time);
                        } else {
                            DislikeTrade1Item item = user_dislike_meg_trade1_table[trade1];
                            item.dislike_count += 1;
                            item.dislike_time = item.dislike_time > dislike_time ? item.dislike_time : dislike_time;
                            user_dislike_meg_trade1_table[trade1] = item;
                            CDEBUG_LOG("update user_dislike_meg_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                userid, trade1, item.dislike_count, item.dislike_time);
                        }
                    }
                }
                const new_dict::z::UserTrade::V* res_trade = NULL;
                if (res_trade = UserTrade::seek(userid)) {
                    uint32_t trade1 = res_trade->trade1();
                    if (user_dislike_trade1_table.find(trade1) == user_dislike_trade1_table.end()) {
                        DislikeTrade1Item item(1, dislike_time);
                        user_dislike_trade1_table[trade1] = item;
                        CDEBUG_LOG("add user_dislike_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                            userid, trade1, 1, dislike_time);
                    } else {
                        DislikeTrade1Item item = user_dislike_trade1_table[trade1];
                        item.dislike_count += 1;
                        item.dislike_time = item.dislike_time > dislike_time ? item.dislike_time : dislike_time;
                        user_dislike_trade1_table[trade1] = item;
                        CDEBUG_LOG("update user_dislike_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                            userid, trade1, item.dislike_count, item.dislike_time);
                    }

                }
            }

 
 
            if (!ad["ts"].is_null() && !ad["uid"].is_null()) {
                uint64_t ad_time = ad["ts"].to_uint64();
                uint32_t userid = ad["uid"].to_uint32();
                struct tm *p;
                time_t t = (time_t)ad_time;
                p = gmtime(&t);
                char s[100];
                strftime(s, sizeof(s), "%Y-%m-%d", p);
                std::string date_key = s;
                if (user_dislike_high_trade_table.find(date_key) == user_dislike_high_trade_table.end()) {
                    std::vector<uint32_t> dislike_userid;
                    user_dislike_high_trade_table[date_key] = dislike_userid;        
                }
                user_dislike_high_trade_table[date_key].push_back(userid);
                CDEBUG_LOG("process user_dislike_high_trade_table[%s] insert user_id[%u] size[%u]",
                    date_key.c_str(), userid, user_dislike_high_trade_table[date_key].size());
            }

            if (!ad["ts"].is_null() && !ad["uid"].is_null()) {
                uint64_t ad_time = ad["ts"].to_uint64();
                uint64_t dislike_freq_time_interval = PD()->global_params_conf->dislike_freq_time_interval();
                uint64_t cur_time = time(NULL);
                if (FLAGS_bda_test) {
                    cur_time = 1556007566;
                    CDEBUG_LOG("bda nodiff cur_time[%lu] for high_freq_dislike", cur_time);
                }
                int64_t time_delay = cur_time - ad_time;
                if (time_delay < dislike_freq_time_interval) {
                    dislike_freq += 1;
                }
                CDEBUG_LOG("dislike freq[%u] in limited time", dislike_freq);
            }

            if (!ad["ts"].is_null()) {
                uint64_t ad_time = ad["ts"].to_uint64();
                uint32_t dislike_time_interval = PD()->global_params_conf->dislike_time_interval();

                if (!ad["re"].is_null()) {
                    uint32_t is_re = ad["re"].to_uint32();
                    CDEBUG_LOG("ad[%lu] re[%d]", (uint64_t)ad["idid"].to_uint64(), is_re);
                    if (is_re == 1) {
                        dislike_time_interval = PD()->global_params_conf->report_time_interval();
                        CDEBUG_LOG("ad[%lu] re[%d] time interval changed[%d]",
                                (uint64_t)ad["idid"].to_uint64(), is_re, dislike_time_interval);
                    }
                }
                if ((time(NULL) - ad_time) > dislike_time_interval) {
                    CDEBUG_LOG("dislike ad[%lu] fail for : time_interval[%u]",
                        (uint64_t)ad["idid"].to_uint64(),  dislike_time_interval);
                    continue;
                }
            }

            if (!ad["uid"].is_null()) {
                uint32_t userid = ad["uid"].to_uint32();
                user_dislike_userid_dedup_set.insert(userid);
                CDEBUG_LOG("process ad_index[%u] insert uid[%u]", ad_index, userid);  
        	}
		}
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        return -1;
    } catch (...) {
        CWARNING_LOG("process user_dislike_ad json[%s] fail for sth except happened",
                aspreq_data.user_dislike_ad.c_str());
        return -1;
    }
    curr_ctx->set_user_dislike_freq(dislike_freq);
    return 0;
}

int ReqProcessModule::set_ignore_proxymodule(im::remix::QueryContext* q_ctx, 
        const IgnoreProxymoduleParams& ig_p_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (ig_p_params.ignore_pamixer() == 1) {
        if (g_switches_on(jingdong_dpa_switch)) {
            // 不请求闪投情况下，限制level=97安装指定app-京东捞回访问dpa
            const std::string& dianshang_lite_bes_level = PD()->global_params_conf->dianshang_lite_bes_level();
            std::set<int> dianshang_bes_level_set;
            bool flag = true;
            // 限制beslevel
            parse_string_into_int_set(dianshang_lite_bes_level, dianshang_bes_level_set);
            if (dianshang_bes_level_set.find(aspreq_data.bes_stra.bes_level) != dianshang_bes_level_set.end()) {
                const std::string& dianshang_bes_level_applist = PD()->global_params_conf->dianshang_bes_level_applist();
                std::vector<uint32_t> act_applist;
                parse_string_into_int_vector(dianshang_bes_level_applist, act_applist);
                for (uint32_t index = 0; index < act_applist.size(); ++index) {
                    uint32_t appbit = act_applist[index];
                    uint32_t appbit_index = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                    CDEBUG_LOG("appbit[%u] appbit_index[%u] bit_idx[%u]", appbit, appbit_index, bit_idx);             
                    if (appbit_index < td.aspreq_data.iad_ex_list.size()) {
                        if ((aspreq_data.iad_ex_list[appbit_index] & 1ul) == 0) {
                            continue;
                        } else if (aspreq_data.iad_ex_list[appbit_index] & 1ul << bit_idx) {
                            flag = true;
                            CDEBUG_LOG("is_dianshang_dpa_suc[%u] for jingdong_dpa", appbit);
                            break;
                        }
                    }  
                }
                if (flag) {
                    // 若安装指定app则捞回
                    aspreq_data.kaiwu_client_id = ig_p_params.kaiwu_client_id();
                } else {
                    if (g_switches_on(fix_ignore_proxy_module)) {
                        aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_PAMIXER;
                    } else {
                        aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_PAMIXER;
                    }
                    aspreq_data.kaiwu_client_id = ig_p_params.kaiwu_client_id();                    
                }           
            } else {
                if (g_switches_on(fix_ignore_proxy_module)) {
                    aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_PAMIXER;
                } else {
                    aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_PAMIXER;
                }
                aspreq_data.kaiwu_client_id = ig_p_params.kaiwu_client_id();
            }
        } else {
            if (g_switches_on(fix_ignore_proxy_module)) {
                aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_PAMIXER;
            } else {
                aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_PAMIXER;
            }
            //不请求闪投即不向kaiwu获取闪投特征
            aspreq_data.kaiwu_client_id = ig_p_params.kaiwu_client_id();
        }
    } else {
        aspreq_data.kaiwu_client_id = ig_p_params.kaiwu_client_id();
    }
    if (ig_p_params.ignore_feedbs() == 1) {
        if (g_switches_on(fix_ignore_proxy_module)) {
            aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_FEEDBS;
        } else {
            aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_FEEDBS;
        }
    }
    if (ig_p_params.ignore_pafeedbs() == 1) {
        if (g_switches_on(fix_ignore_proxy_module)) {
            aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_PAFEEDBS;
        } else {
            aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_PAFEEDBS;
        }
    }
    if (ig_p_params.ignore_gd() == 1) {
        if (g_switches_on(fix_ignore_proxy_module)) {
            aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_GEED;
        } else {
            aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_GEED;
        }
    }
    if (g_switches_on(ignore_feedadplus_and_feedas_module)) {
        if (ig_p_params.ignore_feedadplus() == 1) {
            if (g_switches_on(fix_ignore_proxy_module)) {
                aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_FEEDADPLUS;
            } else {
                aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_FEEDADPLUS;
            }
        }
    }
    CDEBUG_LOG("set ignore_proxy_module[%u], kaiwu_client_id[%u]",
            aspreq_data.bes_stra.ignore_proxy_module, 
            aspreq_data.kaiwu_client_id);
    return 0;
}

int ReqProcessModule::set_ignore_downstream(im::remix::QueryContext* q_ctx, 
        const IgnoreDownstreamParams& ig_d_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (ig_d_params.ignore_feedannq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_FEEDANNQ;
    }
    if (ig_d_params.ignore_feedwconvq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_FEEDWCONVQ;
    }
    if (ig_d_params.ignore_feedbesq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_FEEDBESQ;
    }
    if (ig_d_params.ignore_feedbeslq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_FEEDBESLQ;
    }
    if (g_switches_on(stra_arch_merge_dnnbesq) && ig_d_params.ignore_feeddnnbesq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_FEEDDNNBESQ;
    }
    if (g_switches_on(enable_besannq) && ig_d_params.ignore_besannq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_BESANNQ;
    }

    if (g_switches_on(enable_besctcvruserq) && ig_d_params.ignore_besctcvruserq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_BESCTCVRUSERQ;
    }

    if (g_switches_on(enable_besscvrannq) && ig_d_params.ignore_besscvrannq() == 1) {
        aspreq_data.bes_stra.ignore_downstream |= TU_IGNORE_BESSCVRANNQ;
    }

    // 增加设置ignore_feedas_module，让其他bes_level也可以忽略feedas部分模块
    if (g_switches_on(ignore_feedadplus_and_feedas_module)) {
        if (ig_d_params.ignore_feedas_module() != 0) {
            aspreq_data.bes_stra.ignore_feedas_module = ig_d_params.ignore_feedas_module();
            CDEBUG_LOG("set ignore_feedas_module[%u]", aspreq_data.bes_stra.ignore_feedas_module);
        }
    }
    CDEBUG_LOG("set ignore_downstream[%u]", aspreq_data.bes_stra.ignore_downstream);
    return 0;
}

int ReqProcessModule::set_config_params(im::remix::QueryContext* q_ctx, 
        const ConfigParams& conf_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (conf_params.strategy_gid() != 0) {
        aspreq_data.bes_stra.strategy_gid = conf_params.strategy_gid();
        td.gid = aspreq_data.bes_stra.strategy_gid;
        CDEBUG_LOG("set strategy_gid[%u]", td.gid);
    }
    return 0;
}

int ReqProcessModule::set_ignore_bs_trigger_params(im::remix::QueryContext* q_ctx, 
        const IgnoreBsTriggerParams& ig_bt_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (ig_bt_params.ignore_match_type_lbs() == 1) {
        aspreq_data.bes_stra.ignore_bs_trigger |= TU_IGNORE_MATCH_TYPE_LBS;
    }
    if (ig_bt_params.ignore_match_type_looklike() == 1) {
        aspreq_data.bes_stra.ignore_bs_trigger |= TU_IGNORE_MATCH_TYPE_LOOKLIKE;
    }
    if (ig_bt_params.ignore_match_type_search_keywords() == 1) {
        aspreq_data.bes_stra.ignore_bs_trigger |= TU_IGNORE_MATCH_TYPE_SEARCH_KEYWORDS;
    }
    CDEBUG_LOG("set ignore_bs_trigger[%u]", aspreq_data.bes_stra.ignore_bs_trigger);
    return 0;
}

int ReqProcessModule::set_module_timeout_params(im::remix::QueryContext* q_ctx, 
        const ModuleTimeoutParams& md_to_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (md_to_params.tu_uas_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("UasProcessModule", md_to_params.tu_uas_timeout()));
    }
    if (md_to_params.tu_usercenter_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("UserCenterProcessModule", md_to_params.tu_usercenter_timeout()));
    }
    if (md_to_params.tu_upin_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("UpinProcessModule", md_to_params.tu_upin_timeout()));
    }
    if (md_to_params.tu_kaiwu_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("KaiwuProcessModule", md_to_params.tu_kaiwu_timeout()));
    }
    if (md_to_params.tu_ums_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("UmsProcessModule", md_to_params.tu_ums_timeout()));
    }
    if (md_to_params.tu_feedproxy_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("FeedProxyProcessModule", md_to_params.tu_feedproxy_timeout()));
    }
    if (md_to_params.tu_adrest_timeout() != 0) {
        aspreq_data.bes_stra.module_timeout_map.insert(std::pair<std::string, uint32_t>
                ("AdrestProcessModule", md_to_params.tu_adrest_timeout()));
    }
    CDEBUG_LOG("set module_timeout[%s]", aspreq_data.bes_stra.print_module_timeout().c_str());
    return 0;
}

int ReqProcessModule::set_strategy_gid_params(im::remix::QueryContext* q_ctx, 
        const StrategyGidParams& stra_gid_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    uint32_t group_size = stra_gid_params.strategy_group_size();
    for (int group_index = 0; group_index < group_size; group_index++) {
        const StrategyGroup& stra_group = stra_gid_params.strategy_group(group_index);
        std::string srcid_list = stra_group.srcid_list();
        if (is_src_in_config(srcid_list, src_id)) {
            if (stra_group.gid() != 0) {
                aspreq_data.bes_stra.strategy_gid = stra_group.gid();
                td.gid = aspreq_data.bes_stra.strategy_gid;
                CDEBUG_LOG("set src_id[%d]:gid[%u]", src_id, td.gid);
            }
            break;
        }
    }
    return 0;
}

int ReqProcessModule::parse_strategy_tag(im::remix::QueryContext* q_ctx, uint32_t bes_level) { 
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;


    if (g_switches_on(tu_ignore_feedas_module) && (bes_level == AFD_IGNORE_TU
                || bes_level == PD()->global_params_conf->ignore_feedas_bes_level())) {
        aspreq_data.bes_stra.ignore_feedas_module = IGNORE_FEEDAS_MODULE_COUNT - 1;
        CDEBUG_LOG("bes_level[%u] ignore feedas", bes_level);
        return 0;
    }

    uint32_t bes_level_stra_desc_size = PD()->bes_level_strategy_conf->bes_level_stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < bes_level_stra_desc_size; stra_index++) {
        const BesLevelStrategyDescription& bes_level_stra = PD()->bes_level_strategy_conf->bes_level_stra_desc(stra_index);
        CDEBUG_LOG("begin stra desc[%u]", bes_level_stra.strategy_tag());
        if (is_src_in_config(bes_level_stra.cond_bes_level(), bes_level)) {
            IgnoreProxymoduleParams ig_p_params;
            IgnoreDownstreamParams ig_d_params;
            ConfigParams conf_params;
            if (bes_level_stra.has_ignore_proxymodule_params()) {
                ig_p_params.CopyFrom(bes_level_stra.ignore_proxymodule_params());
                set_ignore_proxymodule(q_ctx, ig_p_params);
            }
            if (bes_level_stra.has_ignore_downstream_params()) {
                ig_d_params.CopyFrom(bes_level_stra.ignore_downstream_params());
                set_ignore_downstream(q_ctx, ig_d_params);
            }
            if (bes_level_stra.has_conf_params()) {
                conf_params.CopyFrom(bes_level_stra.conf_params());
                set_config_params(q_ctx, conf_params);
            }
            if (bes_level_stra.has_ignore_bs_trigger_params()) {
                IgnoreBsTriggerParams ig_bt_params;
                ig_bt_params.CopyFrom(bes_level_stra.ignore_bs_trigger_params());
                set_ignore_bs_trigger_params(q_ctx, ig_bt_params);
            }
            if (bes_level_stra.has_strategy_gid_params()) {
                StrategyGidParams stra_gid_params;
                stra_gid_params.CopyFrom(bes_level_stra.strategy_gid_params());
                set_strategy_gid_params(q_ctx, stra_gid_params);
            }
            CDEBUG_LOG("bes_level[%u] found in strategy_tag[%u]", bes_level, stra_index);
            return 0;
        }
    }
    CWARNING_LOG("bes_level[%u] not found in bes_level_strategy_conf", bes_level);
    return 0;
}

int ReqProcessModule::parse_quality_level(im::remix::QueryContext* q_ctx, uint32_t bes_level) { 
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const QualityLevel& quality_level_desc = PD()->bes_level_strategy_conf->quality_level_desc();
    std::string low_quality_level = quality_level_desc.low_quality_level();
    if (is_src_in_config(low_quality_level, bes_level)) {
        aspreq_data.bes_stra.quality_level = LOW_QUALITY_LEVEL;
        CDEBUG_LOG("bes_level[%u] in quality_level[%u]", bes_level,
                aspreq_data.bes_stra.quality_level);
        return 0;
    }
    std::string medium_quality_level = quality_level_desc.medium_quality_level();
    if (is_src_in_config(medium_quality_level, bes_level)) {
        aspreq_data.bes_stra.quality_level = MEDIUM_QUALITY_LEVEL;
        CDEBUG_LOG("bes_level[%u] in quality_level[%u]", bes_level,
                aspreq_data.bes_stra.quality_level);
        return 0;
    }
    std::string high_quality_level = quality_level_desc.high_quality_level();
    if (is_src_in_config(high_quality_level, bes_level)) {
        aspreq_data.bes_stra.quality_level = HIGH_QUALITY_LEVEL;
        CDEBUG_LOG("bes_level[%u] in quality_level[%u]", bes_level,
                aspreq_data.bes_stra.quality_level);
        return 0;
    }
    return -1;
}
int ReqProcessModule::parse_tu_bes_level_dict(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (FLAGS_is_besas && g_switches_on(ignore_cal_beslevel)) {
        aspreq_data.bes_stra.bes_level = aspreq_data.bes_stra.trans_bes_level;
    } else {
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (aspreq_data.chargelog[i].tu == NULL || aspreq_data.chargelog[i].tu[0] == '\0') {
            CDEBUG_LOG("tu is empty, continue");
            continue;
        }
        // AFD 打分为1，为AFD丢弃流量下发的反向对照，不再进行打分，而是沿用
        if (aspreq_data.bes_stra.bes_level == AFD_IGNORE_TU) {
            CDEBUG_LOG("bes_level is [%u], no need tu_bes_level dict", aspreq_data.bes_stra.bes_level);
            break;
        }       
        // AFD 未打分时，查询词典进行策略分级
        const feed::feedas::new_dict::z::TuBesLevelDict::V* res_ptr = NULL;
        if ((res_ptr = TuBesLevelDict::seek(aspreq_data.chargelog[i].tu)) != NULL) {
            CDEBUG_LOG("tu[%s] found in dict, bes_level[%u]", aspreq_data.chargelog[i].tu, res_ptr->bes_level());
            aspreq_data.bes_stra.bes_level = res_ptr->bes_level();
            // 以第一个tu打分为准
            break;
        }
    }

    if (aspreq_data.bes_stra.bes_level == DEFAULT_BES_LEVEL) {
        if (g_switches_on(bes_level_global_params_control)) {
            if (PD()->global_params_conf->has_conf_bes_level()) {
                uint32_t bes_level = PD()->global_params_conf->conf_bes_level();
                aspreq_data.bes_stra.bes_level = bes_level;
                CDEBUG_LOG("feedas: get conf_bes_level[%u] from global_params", bes_level);
            } else {
                aspreq_data.bes_stra.bes_level = MEDIUM_BES_LEVEL;
                CDEBUG_LOG("feedas: conf_bes_level is null, bes_level give medium");
            }
            CDEBUG_LOG("feedas: adjust bes_level from[%d] to[%d]", DEFAULT_BES_LEVEL, aspreq_data.bes_stra.bes_level);
        } else {
            aspreq_data.bes_stra.bes_level = MEDIUM_BES_LEVEL;
            CDEBUG_LOG("adjust bes_level from[%d] to[%d]", DEFAULT_BES_LEVEL, MEDIUM_BES_LEVEL);
        }
    }

    // 根据epvq调整bes_level，配置为0表示不更新，更新时和原来的bes_level取min
    if (!g_switches_on(enable_cmatch_beslevel)) {
        if (g_switches_on(adjust_bes_level) && PD()->global_params_conf->has_adjust_bes_level_by_epvq_level()) {
            uint32_t bes_level = PD()->global_params_conf->adjust_bes_level_by_epvq_level();
            if (bes_level != DEFAULT_BES_LEVEL && bes_level < aspreq_data.bes_stra.bes_level) {
                int src_id = aspreq_data.src_id[0];
                CDEBUG_LOG("update bes_level from[%u] to[%u] since epvq_level[%d] srcid[%d]",
                        aspreq_data.bes_stra.bes_level, bes_level, aspreq_data.epvq_level, src_id);
                aspreq_data.bes_stra.original_bes_level = aspreq_data.bes_stra.bes_level;
                aspreq_data.bes_stra.bes_level = bes_level;
            }
        }
    } else { 
        if (g_switches_on(adjust_bes_level) && PD()->global_params_conf->adjust_bes_level_for_cmatch_size() > 0) {
            int src_id = aspreq_data.src_id[0];
            uint32_t bes_level = 0;
            for (int sid_i = 0; sid_i < PD()->global_params_conf->adjust_bes_level_for_cmatch_size(); ++sid_i) {
                if (src_id == PD()->global_params_conf->adjust_bes_level_for_cmatch(sid_i).src_id()) {
                    bes_level = PD()->global_params_conf->adjust_bes_level_for_cmatch(sid_i).bes_level();
                }
            }
            if (bes_level != DEFAULT_BES_LEVEL && bes_level < aspreq_data.bes_stra.bes_level) {
                CDEBUG_LOG("update bes_level from[%u] to[%u] since epvq_level[%d] srcid[%d]",
                        aspreq_data.bes_stra.bes_level, bes_level, aspreq_data.epvq_level, src_id);
                aspreq_data.bes_stra.original_bes_level = aspreq_data.bes_stra.bes_level;
                aspreq_data.bes_stra.bes_level = bes_level;
            }
        }
    }

    if (g_switches_on(lite_bes_level)){
        const std::string& lite_bes_level_upstream = PD()->global_params_conf->lite_bes_level_upstream();
        std::set<uint32_t> lite_bes_level_upstream_set;
        lite_bes_level_upstream_set.clear();
        parse_string_into_uint_set(lite_bes_level_upstream, lite_bes_level_upstream_set);
        CDEBUG_LOG("lite_bes_level_upstream_set[%u]", lite_bes_level_upstream_set.size());
        if (lite_bes_level_upstream_set.find(aspreq_data.bes_stra.lite_bes_level) != lite_bes_level_upstream_set.end()) {
            aspreq_data.bes_stra.bes_level = aspreq_data.bes_stra.lite_bes_level;
            CDEBUG_LOG("bes_level changed by lite_bes_level[%u]", aspreq_data.bes_stra.bes_level);
        }
    }

    //活动日dpa捞回
    if (g_switches_on(trans_activity_bes_level)) {
        //applist check
        bool applist_check_flag = false;
        const std::string& trans_activity_bes_level_applist = PD()->global_params_conf->trans_activity_bes_level_applist();
        std::vector<uint32_t> act_applist;
        parse_string_into_int_vector(trans_activity_bes_level_applist, act_applist);
        for (uint32_t index = 0; index < act_applist.size(); ++index) {
            uint32_t appbit = act_applist[index];
            uint32_t appbit_index = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
            uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
            if (appbit_index < td.aspreq_data.iad_ex_list.size()) {
                if ((aspreq_data.iad_ex_list[appbit_index] & 1ul) == 0) {
                    continue;
                } else if (aspreq_data.iad_ex_list[appbit_index] & 1ul << bit_idx) {
                    applist_check_flag = true;
                    CDEBUG_LOG("get applist[%u] for activity", appbit);
                    break;
                }
            }
        }
        //媒体黑名单词表
        bool is_appsid_tu_blacklist = false;
        //const feed::feedas::new_dict::z::TransActBesLevelBlacklist::V* res_ptr = NULL;
        if ((TransActBesLevelBlacklist::seek(aspreq_data.chargelog[0].app_sid)) != NULL) {
            is_appsid_tu_blacklist = true;
            CDEBUG_LOG("app_sid[%s] hit blacklist", aspreq_data.chargelog[0].app_sid);
        } else if ((TransActBesLevelBlacklist::seek(aspreq_data.chargelog[0].tu)) != NULL) {
            is_appsid_tu_blacklist = true;
            CDEBUG_LOG("tu[%s] hit blacklist", aspreq_data.chargelog[0].tu);
        }
        //召回比例
        bool enable_trans_avtivity_bes_level = false;
        const uint32_t& trans_activity_bes_level_ratio = PD()->global_params_conf->trans_activity_bes_level_ratio();
        if (trans_activity_bes_level_ratio >= BES_RANDOM_RATIO_MAX || FLAGS_bda_test) {
            enable_trans_avtivity_bes_level = true;
        } else if (trans_activity_bes_level_ratio == 0) {
            enable_trans_avtivity_bes_level = false;
        } else {
            uint32_t rand_num = std::rand() % BES_RANDOM_RATIO_MAX;
            enable_trans_avtivity_bes_level = rand_num < trans_activity_bes_level_ratio;
        }
        //bes level
        const std::string& trans_activity_bes_level = PD()->global_params_conf->trans_activity_bes_level();
        std::set<int> act_bes_level_set;
        parse_string_into_int_set(trans_activity_bes_level, act_bes_level_set);
        if (act_bes_level_set.find(aspreq_data.bes_stra.bes_level) != act_bes_level_set.end() &&
                applist_check_flag && !is_appsid_tu_blacklist && enable_trans_avtivity_bes_level) {
            if (g_switches_on(enable_adjust_bes_level_hack)) {
                // 开关打开时调整到全局变量值--默认为5
                aspreq_data.bes_stra.bes_level = PD()->global_params_conf->high_bes_level_default_value();
                CDEBUG_LOG("trans bes_level[%u] for activity", aspreq_data.bes_stra.bes_level);
            } else {
                aspreq_data.bes_stra.bes_level = HIGH_BES_LEVEL;
                CDEBUG_LOG("trans bes_level[%u] for activity", aspreq_data.bes_stra.bes_level);
            }
        }
        
    }

    //修复纯净流量
    if (g_switches_on(enable_bes_level_hack) && strcmp(aspreq_data.router_tag, HACK_ROUTER_TAG) == 0) {
        if (g_switches_on(enable_adjust_bes_level_hack)) {
        // 开关打开时调整到全局变量值--默认为5
            aspreq_data.bes_stra.bes_level = PD()->global_params_conf->high_bes_level_default_value();
            CDEBUG_LOG("fix router_tag[%s] bes_level[%u]", aspreq_data.router_tag, aspreq_data.bes_stra.bes_level);
        } else {
            aspreq_data.bes_stra.bes_level = HIGH_BES_LEVEL;
            CDEBUG_LOG("fix router_tag[%s] bes_level[%u]", aspreq_data.router_tag, aspreq_data.bes_stra.bes_level);
        }
    }

    } // UNKNOWNUSER_BES_LEVEL not be moved to afdbes縮o as need do it

    //未知用户识别
    if (g_switches_on(unknown_user_level) && aspreq_data.bes_stra.is_unknown_user_level_req) {
        if (aspreq_data.mob_cuid[0] == '\0' && aspreq_data.baidu_id[0] == '\0' && aspreq_data.device_id[0] =='\0' && aspreq_data.oaid[0] == '\0') {
            aspreq_data.bes_stra.bes_level = UNKNOWNUSER_BES_LEVEL;
            CDEBUG_LOG("bes_level is [%u], unknown user level", aspreq_data.bes_stra.bes_level); 
        }
    }
    parse_strategy_tag(q_ctx, aspreq_data.bes_stra.bes_level);

    if (parse_quality_level(q_ctx, aspreq_data.bes_stra.bes_level) < 0) {
        CWARNING_LOG("bes_level[%u] not found in quality_level", aspreq_data.bes_stra.bes_level);
    }

    return 0;
}

int ReqProcessModule::parse_flow_level(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    uint32_t stra_size = PD()->flow_level_strategy_conf->flow_level_stra_size();
    for (uint32_t stra_index = 0; stra_index < stra_size; stra_index++) {
        const FlowLevelStrategy& flow_level_stra = PD()->flow_level_strategy_conf->flow_level_stra(stra_index);
        // 入口的src_id
        std::string srcids = flow_level_stra.srcids();
        if (is_src_in_config(srcids, src_id)) {
            // flow_level_tag作为srcids的一个标识
            aspreq_data.bes_stra.flow_level_tag = flow_level_stra.flow_level_tag();
            if (flow_level_stra.is_level_from_conf() == 1) {
                set_flow_level(q_ctx, flow_level_stra.flow_level_tag(), flow_level_stra.flow_level_conf());
            } else {
                set_flow_level(q_ctx, flow_level_stra.flow_level_tag());
            }
            // 加载策略配置
            uint32_t desc_size = flow_level_stra.flow_level_stra_desc_size();
            for (uint32_t desc_index = 0; desc_index < desc_size; desc_index++) {
                const FlowLevelStrategyDescription& flow_level_stra_desc = flow_level_stra.flow_level_stra_desc(desc_index);
                if (is_src_in_config(flow_level_stra_desc.cond_flow_level(), aspreq_data.bes_stra.bes_level)) {
                    set_ignore_params(q_ctx, flow_level_stra_desc.ignore_params());
                    // 以下两个函数复用之前加载配置函数
                    set_module_timeout_params(q_ctx, flow_level_stra_desc.module_timeout_params());
                    set_strategy_gid_params(q_ctx, flow_level_stra_desc.strategy_gid_params());
                    break;
                }
            }
            break;
        }// if src_id in srcids
    }
    return 0;
}

int ReqProcessModule::set_flow_level(im::remix::QueryContext* q_ctx, uint32_t flow_level_tag, 
        const FlowLevelConf& flow_level_conf) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t key = 0;
    if (!g_switches_on(async_pv_flow_level)) {
        switch (flow_level_tag) {
            case FEED_ASYNC_AD_LEVEL: {
                key = aspreq_data.is_feed_async_ad;
                break;
            }
            default: 
                break;
        } 
    } else {
        switch (flow_level_tag) {
            case FEED_ASYNC_AD_LEVEL: {
                key = aspreq_data.high_quality_async_pv_level;
                break;
            }
            case PAY_NOVEL_LEVEL: {
                uint32_t os_id = TD(q_ctx).aspreq_data.os_id;
                uint64_t chapter_price = aspreq_data.chapter_price;
                uint64_t ios_chapter_price_thr = PD()->global_params_conf->ios_chapter_price_thr();
                uint64_t android_chapter_price_thr = PD()->global_params_conf->android_chapter_price_thr();
                if ((os_id == MOB_OS_ID_IPHONE && ios_chapter_price_thr > 0 && chapter_price > ios_chapter_price_thr)
                        || (os_id == MOB_OS_ID_ANDROID  && android_chapter_price_thr > 0 && chapter_price > android_chapter_price_thr)){
                    key = FEEDAS_IGNORE_TU;
                    CDEBUG_LOG("chapter_price is greater than the threshold, os_id=[%u], chapter_price=[%lu], "
                            "ios_chapter_price_thr=[%lu], android_chapter_price_thr=[%lu]",
                          os_id,chapter_price,ios_chapter_price_thr,android_chapter_price_thr); 
                }
                break;
            }
            default:
                break;
        }
    }
    uint32_t group_size = flow_level_conf.flow_level_group_size();
    for (int group_index = 0; group_index < group_size; group_index++) {
        const FlowLevelGroup& flow_level_group = flow_level_conf.flow_level_group(group_index);
        if (key == flow_level_group.key()) {
            aspreq_data.bes_stra.bes_level = flow_level_group.flow_level();
            CDEBUG_LOG("key[%u] set flow_level[%u] from conf", key, aspreq_data.bes_stra.bes_level);
            break;
        }
    }
    return 0;
}

char HUICHUAN_LEVEL_DICT[] = "huichuan_level_dict";
char ENCOURAGE_LEVEL_DICT[] = "encourage_level_dict";
int ReqProcessModule::set_flow_level(im::remix::QueryContext* q_ctx, uint32_t flow_level_tag) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    // 多数据源时以第一个tu为准（且当前线上不存在一个PV多数据源情况）
    switch (flow_level_tag) {
        case HUICHUAN_LEVEL: {
            // 汇川的tu只针对在aspreq_data.chargelog[0].tu的1416、1417
            if (aspreq_data.chargelog[0].tu == NULL || aspreq_data.chargelog[0].tu[0] == '\0') {
                CDEBUG_LOG("tu is empty, skip seek dict");
            } else {
                const feed::feedas::new_dict::z::HuichuanLevelDict::V* huichuan_level_ptr = NULL;
                if ((huichuan_level_ptr = HuichuanLevelDict::seek(aspreq_data.chargelog[0].tu)) != NULL) {
                    aspreq_data.bes_stra.bes_level = huichuan_level_ptr->flow_level();
                    CDEBUG_LOG("tu[%s] found in dict, flow_level[%u]", aspreq_data.chargelog[0].tu, aspreq_data.bes_stra.bes_level);
                }
            }
            break;
        }    
        case ENCOURAGE_LEVEL: {
            // 激励视频内部流量的tu在aspreq_data.tu
            char tu[NORMAL_BUFFER_LEN] = {0};
            std::string encourage_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
            if (is_src_in_config(encourage_srcids, src_id)) {
                snprintf(tu, NORMAL_BUFFER_LEN, "%s", aspreq_data.tu);
                CDEBUG_LOG("tu[%s] from aspreq_data.tu", tu);
            } else {
                snprintf(tu, NORMAL_BUFFER_LEN, "%s", aspreq_data.chargelog[0].tu);
                CDEBUG_LOG("tu[%s] from aspreq_data.chargelog[0].tu", tu);
            }
            if (tu == NULL || tu[0] == '\0') {
                CDEBUG_LOG("tu is empty, skip seek dict");
            } else {
                const feed::feedas::new_dict::z::EncourageLevelDict::V* encourage_level_ptr = NULL;
                if ((encourage_level_ptr = EncourageLevelDict::seek(tu)) != NULL) {
                    aspreq_data.bes_stra.bes_level = encourage_level_ptr->flow_level();
                    CDEBUG_LOG("tu[%s] found in dict, flow_level[%u]", tu, aspreq_data.bes_stra.bes_level);
                }
            }
            break;
        }
        default:
            break;
    }

    if (g_switches_on(encourage_video_budget_control_level))  {
        if (parse_quality_level(q_ctx, aspreq_data.bes_stra.bes_level) < 0) {
            CWARNING_LOG("bes_level[%u] not found in quality_level", aspreq_data.bes_stra.bes_level);
        }
    }
    return 0;
}
            
int ReqProcessModule::set_ignore_params(im::remix::QueryContext* q_ctx, 
        const IgnoreParams& ig_params) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (ig_params.ignore_feedas_module() != 0) {
        aspreq_data.bes_stra.ignore_feedas_module = ig_params.ignore_feedas_module();
        CDEBUG_LOG("set ignore_feedas_module[%u]", aspreq_data.bes_stra.ignore_feedas_module);
    }
    if (ig_params.ignore_proxy_module() != 0) {
        aspreq_data.bes_stra.ignore_proxy_module = ig_params.ignore_proxy_module();
        CDEBUG_LOG("set ignore_proxy_module[%u]", aspreq_data.bes_stra.ignore_proxy_module);
    }
    if (ig_params.ignore_downstream() != 0) {
        aspreq_data.bes_stra.ignore_downstream = ig_params.ignore_downstream();
        CDEBUG_LOG("set ignore_downstream[%u]", aspreq_data.bes_stra.ignore_downstream);
    }
    if (ig_params.ignore_bs_trigger() != 0) {
        aspreq_data.bes_stra.ignore_bs_trigger = ig_params.ignore_bs_trigger();
        CDEBUG_LOG("set ignore_bs_trigger[%u]", aspreq_data.bes_stra.ignore_bs_trigger);
    }
    if (ig_params.kaiwu_client_id() != 0) {
        aspreq_data.kaiwu_client_id = ig_params.kaiwu_client_id();
        CDEBUG_LOG("set kaiwu_client_id[%u]", aspreq_data.kaiwu_client_id);
    }
    return 0;
}

char BES_MEDIA_PACKAGE_USE_MEDIAID_DICT[] = "bes_media_package_use_media_id_dict";
int ReqProcessModule::parse_media_package_tag_version_use_mediaid(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (aspreq_data.chargelog[i].tu == NULL || aspreq_data.chargelog[i].tu[0] == '\0') {
            CDEBUG_LOG("tu is empty, continue");
            continue;
        }
        if (aspreq_data.media_id != 0) {
            char mediaPackageKey[NORMAL_BUFFER_LEN] = {0};
            CDEBUG_LOG("use mediaid[%lu] as media package key", aspreq_data.media_id);
            snprintf(mediaPackageKey, sizeof(mediaPackageKey), "%lu", aspreq_data.media_id);
            const feed::feedas::new_dict::z::BesMediaPackageDict::V* bes_media_package_use_id_res_ptr = NULL;
            if ((bes_media_package_use_id_res_ptr = BesMediaPackageUseMediaDict::seek(mediaPackageKey)) != NULL) {
                CDEBUG_LOG("key:[%s] res:[%s] tu_media_tag_limit[%u]",
                        mediaPackageKey, bes_media_package_use_id_res_ptr->tag_version().c_str(),
                        PD()->global_params_conf->tu_media_tag_limit());
                if (bes_media_package_use_id_res_ptr->tag_version().length() != 0) {
                    std::vector<std::string> tu_tag_versions;
                    //boost::split(tu_tag_versions, bes_media_package_use_id_res.tag_version(), boost::is_any_of(","));
                    const char* the_string_to_split = bes_media_package_use_id_res_ptr->tag_version().c_str();
                    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
                        std::string tag_ver(s.field(), s.length());
                        tu_tag_versions.push_back(tag_ver);
                    }

                    uint32_t tu_media_tag_num = 0;
                    for (std::vector<std::string>::iterator it = tu_tag_versions.begin();
                            it != tu_tag_versions.end() && tu_media_tag_num < PD()->global_params_conf->tu_media_tag_limit();
                            it++, tu_media_tag_num++) {
                        std::vector<std::string> tag_version;
                        //boost::split(tag_version, *it, boost::is_any_of("|"));
                        const char* split_string = (*it).c_str();
                        for (base::StringSplitter s(split_string, '|'); s; ++s) {
                            std::string tag_ver(s.field(), s.length());
                            tag_version.push_back(tag_ver);
                        }
                        if (tag_version.size() == 2){
                            try {
                                uint64_t media_package_tag = boost::lexical_cast<uint64_t>(tag_version[0].c_str());
                                uint32_t media_package_version = boost::lexical_cast<uint32_t>(tag_version[1].c_str());
                                td.bes_media_package_tag_version.push_back(std::pair<uint64_t, uint32_t>
                                        (media_package_tag, media_package_version));
                                CDEBUG_LOG("media_package_tag[%lu] media_package_version[%u]",
                                        media_package_tag, media_package_version);
                            } catch (const boost::bad_lexical_cast &e) {
                                CFATAL_LOG("exception:%s", e.what());
                                continue;
                            } 
                        } else {
                            CDEBUG_LOG("tag_version's size not equal 2.");
                        }
                    } 
                } else {
                    CDEBUG_LOG("key:[%s] tagid and version is empty.", mediaPackageKey);
                }
            } else {
                CDEBUG_LOG("key:[%s] not in bes_media_package_dict", mediaPackageKey);
            }
        } else {
            CDEBUG_LOG("media id is 0");
        }
    }
    return 0;
}

char BES_MEDIA_PACKAGE_DICT[] = "bes_media_package_dict";
int ReqProcessModule::parse_media_package_tag_version(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (aspreq_data.chargelog[i].tu == NULL || aspreq_data.chargelog[i].tu[0] == '\0') {
            CDEBUG_LOG("tu is empty, continue");
            continue;
        }
        CDEBUG_LOG("use tu[%s] as media package key", aspreq_data.chargelog[i].tu);
        const feed::feedas::new_dict::z::BesMediaPackageDict::V* bes_media_package_res_ptr = NULL;
        if ((bes_media_package_res_ptr = BesMediaPackageDict::seek(aspreq_data.chargelog[i].tu)) != NULL) {
            CDEBUG_LOG("tu:[%s] res:[%s] tu_media_tag_limit[%u]",
                    aspreq_data.chargelog[i].tu, bes_media_package_res_ptr->tag_version().c_str(),
                    PD()->global_params_conf->tu_media_tag_limit());
            if (strlen(bes_media_package_res_ptr->tag_version().c_str()) != 0) {
                std::vector<std::string> tu_tag_versions;
                const char* tmp_tag_version = bes_media_package_res_ptr->tag_version().c_str();
                boost::split(tu_tag_versions, tmp_tag_version, boost::is_any_of(","));
                uint32_t tu_media_tag_num = 0;
                for (std::vector<std::string>::iterator it = tu_tag_versions.begin();
                        it != tu_tag_versions.end() && tu_media_tag_num < PD()->global_params_conf->tu_media_tag_limit();
                        it++, tu_media_tag_num++) {
                    std::vector<std::string> tag_version;
                    boost::split(tag_version, *it, boost::is_any_of("|"));
                    if (tag_version.size() == 2){
                        try {
                            uint64_t media_package_tag = boost::lexical_cast<uint64_t>(tag_version[0].c_str());
                            uint32_t media_package_version = boost::lexical_cast<uint32_t>(tag_version[1].c_str());
                            td.bes_media_package_tag_version.push_back(std::pair<uint64_t, uint32_t>
                                    (media_package_tag, media_package_version));
                            CDEBUG_LOG("media_package_tag[%lu] media_package_version[%u]",
                                    media_package_tag, media_package_version);
                        } catch (const boost::bad_lexical_cast &e) {
                            CDEBUG_LOG("exception:%s", e.what());
                            continue;
                        }
                    } else {
                        CDEBUG_LOG("tag_version's size not equal 2.");
                    }
                }
            } else {
                CDEBUG_LOG("tu:[%s] tagid and version is empty.", aspreq_data.chargelog[i].tu);
            }
        } else {
            CDEBUG_LOG("tu:[%s] not in bes_media_package_dict", aspreq_data.chargelog[i].tu);
        }
    }
    return 0;
}

bool adv_cmp(advt_data_t* const & left, advt_data_t* const & right) {
    return left->winfo_id < right->winfo_id;
}

int ReqProcessModule::wise_parse_req_print(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    char print[USER_AGENT_SIZE] = {0}; //print最大为4096
    if (aspreq_data.req_print[0] == '-') {
        CWARNING_LOG("req_print=%p", aspreq_data.req_print);
    } else {
        CDEBUG_LOG("req_print=%s", aspreq_data.req_print);

        snprintf(print, sizeof(print), "%s", aspreq_data.req_print);
        char* buf = print;
        char* token = NULL;
        char* ptr = NULL;
        token = strtok_r(buf, WISE_PRINT_DELIM, &ptr);
        while (token != NULL) {
            char* q = NULL;
            q = strstr(token, WISE_PRINT_DELIM_KV);
            if (q == NULL) {
                CWARNING_LOG("<key,value> isn't correct format in req print buff");
            } else {
                *q = '\0';
                const char* vptr = q + 1;
                char* endptr = NULL;
                if (strcmp(token, WISE_OS_ID_KEY) == 0) {
                    aspreq_data.os_id = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_PT_ID_KEY) == 0) {
                    aspreq_data.pt_id = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_NETTYPE_KEY) == 0) {
                    aspreq_data.nettype = strtol(vptr, &endptr, 10);
                    //剔除默认值
                    if (aspreq_data.nettype != 0) {
                        ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d",
                            MOD_NAME, ubmonitor::NET_TYPE_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
                    } else {
                        ubmonitor::add_monitor_item(0, "%s.%s.HHTAGSsrcid.%d",
                                MOD_NAME, ubmonitor::NET_TYPE_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
                    }
                } else if (strcmp(token, WISE_GPS_KEY) == 0) {
                    snprintf(aspreq_data.encoded_gps, sizeof(aspreq_data.encoded_gps), "%s", vptr);
                } else if (strcmp(token, WISE_CUID_KEY) == 0) {
                    snprintf(aspreq_data.mob_cuid, sizeof(aspreq_data.mob_cuid), "%s", vptr);
                    if (g_switches_on(enable_bes_req_dump)) {
                        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = td.bes_req_dump->add_req();
                        add_req_id->set_stage(AS_ENTRY);
                        add_req_id->set_id_type(DUMP_CUID);
                        char dump_cuid[USER_AGENT_SIZE];
                        snprintf(dump_cuid, USER_AGENT_SIZE, "%s", vptr);
                        add_req_id->set_id_value(dump_cuid);
                        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                    }
                } else if (strcmp(token, WISE_GPSTAG_KEY) == 0) {
                    aspreq_data.wgpstag = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_PBT) == 0) {
                    aspreq_data.mob_pbt = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_UA_KEY) == 0) {
                    snprintf(aspreq_data.encoded_ua, sizeof(aspreq_data.encoded_ua), "%s", vptr);
                } else if (strcmp(token, WISE_BROWSER_ID_KEY) == 0) {
                    aspreq_data.browser_id = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_USER_ID_KEY) == 0) {
                    snprintf(aspreq_data.mob_uid, sizeof(aspreq_data.mob_uid), "%s", vptr);
                } else if (strcmp(token, WISE_BROWSER_VER_KEY) == 0) {
                    snprintf(aspreq_data.browser_version, sizeof(aspreq_data.browser_version), "%s", vptr);
                } else if (strcmp(token, WISE_PHONE_ID_KEY) == 0) {
                    aspreq_data.phone_id = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_MOB_SPEED_KEY) == 0) {
                    aspreq_data.mob_speed = strtol(vptr, &endptr, 10);
                } else if (strcmp(token, WISE_PHONE_NUM_KEY) == 0) {
                    snprintf(aspreq_data.phone_num, sizeof(aspreq_data.phone_num), "%s", vptr);
                } else if (strcmp(token, WISE_OS_VERSION_KEY) == 0) {
                    snprintf(aspreq_data.os_version, sizeof(aspreq_data.os_version), "%s", vptr);
                }
                if (strcmp(token, WISE_SCREEN_HEIGHT) == 0) {
                    aspreq_data.screen_height = strtol(vptr, &endptr, 10);
                    CDEBUG_LOG("parse screen height : [%d]", aspreq_data.screen_height);
                } else if (strcmp(token, WISE_SCREEN_WIDTH) == 0) {
                    aspreq_data.screen_width = strtol(vptr, &endptr, 10);
                    CDEBUG_LOG("parse screen width : [%d]", aspreq_data.screen_width);
                }
                if (aspreq_data.screen_height != 0 && aspreq_data.screen_width != 0) {
                    aspreq_data.screen_width_height.appendf("%d_%d", aspreq_data.screen_width, aspreq_data.screen_height);
                }
            }
            token = strtok_r(NULL, WISE_PRINT_DELIM, &ptr);
        }
    }

    if (parse_mob_gps(aspreq_data) < 0) {
        CWARNING_LOG("parse mob gps[%s] failed.", aspreq_data.encoded_gps);
    }

    // 为避免影响asp日志，ua在前端进行了一次编码操作
    if (im_url_decode(aspreq_data.mob_ua,
                sizeof(aspreq_data.mob_ua),
                aspreq_data.encoded_ua) == NULL) {
        CWARNING_LOG("decode mob_ua(%s) failed.", aspreq_data.encoded_ua);
        aspreq_data.mob_ua[0] = '\0';
    }

    // os_version不存在时，从mob_ua中解析操作系统版本
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    if(g_switches_on(parse_os_version_from_ua) && is_src_in_config(PD()->global_params_conf->parse_os_version_from_ua_srcids(), src_id)){
        if ((aspreq_data.os_version[0] == '\0' || aspreq_data.os_version[0] == '-') && aspreq_data.mob_ua[0] != '\0'){
            std::string mob_ua_str = aspreq_data.mob_ua;
            std::string os_version = "";
            boost::smatch match_results;
            boost::regex pattern_android(PATTERN_ANDROID_OV);
            boost::regex pattern_iphone_ipad(PATTERN_IPHONE_IPAD_OV);
            if ((boost::regex_search(mob_ua_str, match_results, pattern_android) || 
                    boost::regex_search(mob_ua_str, match_results, pattern_iphone_ipad)) 
                    && match_results.size() > 2 && match_results[2].matched){
                os_version = match_results[2].str();
                CDEBUG_LOG("os_version from mob_ua before formated[%s]", os_version.c_str());
                size_t os_version_len = os_version.length();
                int dot_num = 0;  // 系统版本应为a.b.c，因此若解析为a.b，则需补.0
                for (size_t i = 0; i < os_version_len; ++i) {
                    if (os_version[i] == '.') {
                        ++dot_num;
                    } else if (os_version[i] == '_') {  // iphone ipad的系统版本是以下划线分割的，需替换成.
                        os_version[i] = '.';
                        ++dot_num;
                    }
                }
                if (os_version_len > 0) {
                    while (dot_num < DEFAULT_OV_DOT_NUM) {
                        os_version.append(".0");
                        ++dot_num;
                    }
                }
                snprintf(aspreq_data.os_version, sizeof(aspreq_data.os_version), "%s", os_version.c_str());
                CDEBUG_LOG("os_version from mob_ua after formated[%s]", aspreq_data.os_version);
            }
        }
        if ((aspreq_data.android_version[0] == '\0' || aspreq_data.android_version[0] == '-') && 
                (aspreq_data.os_version[0] != '\0' && aspreq_data.os_version[0] != '-')){
            snprintf(aspreq_data.android_version, sizeof(aspreq_data.android_version), "%s", aspreq_data.os_version);
            CDEBUG_LOG("android_version from mob_ua after formated[%s]", aspreq_data.android_version);
        }
    }

    /// 打印相关的debug日志
    CDEBUG_LOG("os_id=%d", aspreq_data.os_id);
    CDEBUG_LOG("pt_id=%d", aspreq_data.pt_id);
    CDEBUG_LOG("nettype=[%u]", aspreq_data.nettype);
    CDEBUG_LOG("encoded_cuid=[%s]", aspreq_data.mob_cuid);
    CDEBUG_LOG("encoded_gps=[%s]", aspreq_data.encoded_gps);
    CDEBUG_LOG("decoded_gps=[%s]", aspreq_data.decoded_gps);
    CDEBUG_LOG("wgpstag=%u", aspreq_data.wgpstag);
    CDEBUG_LOG("mob_pbt=%d", aspreq_data.mob_pbt);
    CDEBUG_LOG("encoded_ua=%s", aspreq_data.encoded_ua);
    CDEBUG_LOG("mob_ua=%s", aspreq_data.mob_ua);
    CDEBUG_LOG("browser_id=%u", aspreq_data.browser_id);
    CDEBUG_LOG("mob_uid=%s", aspreq_data.mob_uid);
    CDEBUG_LOG("phone_id=%u", aspreq_data.phone_id);
    CDEBUG_LOG("mob_speed=%u", aspreq_data.mob_speed);
    CDEBUG_LOG("phone_num=%s", aspreq_data.phone_num);
    CDEBUG_LOG("os_version=%s", aspreq_data.os_version);
    CDEBUG_LOG("encoded_ua_new=%s", aspreq_data.encoded_ua_new);
    return 0;
}


int ReqProcessModule::parse_mob_gps(aspreq_data_t& aspreq_data) {
    if (GPS_SOURCE_MOPLUS == aspreq_data.wgpstag) {
        return parse_mob_moplus_gps(aspreq_data);
    } else {
        return parse_mob_json_gps(aspreq_data);
    }
}

int ReqProcessModule::parse_mob_moplus_gps(aspreq_data_t& aspreq_data) {
    // gps format:"X_Y_R_C_T"
    // 墨卡托坐标系的X, 墨卡托坐标系的Y, 精度R, Citycode, 时间戳T
    // crd 取 "X_Y_R"
    char gps_buf[USER_AGENT_SIZE] = {0};
    char gps_time[USER_AGENT_SIZE] = {0};
    uint64_t gps_timestamp = 0 ;
    if (0 > snprintf(gps_buf, sizeof(gps_buf), "%s", aspreq_data.encoded_gps)) {
        CWARNING_LOG("get mob_gps failed, skip parse.");
        return -1;
    }

    uint32_t buf_len = strlen(gps_buf);
    uint32_t idx = 0;
    uint32_t token_count = 0;
    for (; idx < buf_len; ++idx) {
        if ('_' == gps_buf[idx]) {
            ++token_count;
        }

        if (3 == token_count) {
            gps_buf[idx] = '\0';  // 取坐标信息
        }

        if (4 == token_count) {
            char* p_time = gps_buf + (idx + 1);
            snprintf(gps_time, sizeof(gps_time), "%s", p_time); //取时间戳信息
            break;
        }
    }

    //token not match or length too short: "__", ect.
    if (4 != token_count || 3 > strlen(gps_buf) ) {
        gps_buf[0] = '\0';
        gps_timestamp = 0;
    } else {
        //  timestamp not right
        if (convert_to_uint64(gps_time, &gps_timestamp) < 0) {
            gps_buf[0] = '\0';
            gps_timestamp = 0;
        } else {
            gps_timestamp = gps_timestamp / 1000 ;  // js时间转unix时间
        }
    }

    snprintf(aspreq_data.mob_coordinate, sizeof(aspreq_data.mob_coordinate), "%s", gps_buf);
    aspreq_data.mob_gps_timestamp = gps_timestamp;
    // 该gps格式下午街道地址addr
    aspreq_data.mob_addr[0] = 0;
    return 0;
}

int ReqProcessModule::parse_mob_json_gps(aspreq_data_t& aspreq_data) {
    //空串与仅有编码后的"{}"处理为无gps数据
    //仅处理标准格式gps数据，与展现视图日志处理一致
    int gps_len = strlen(aspreq_data.encoded_gps);
    if (gps_len <= 6) {
        CDEBUG_LOG("mob_gps is blank, skip parse. ");
        return 0;
    }

    char gps[USER_AGENT_SIZE] = {0};
    char gps_time[USER_AGENT_SIZE] = {0};
    if (0 > snprintf(gps, sizeof(gps), "%s", aspreq_data.encoded_gps)) {
        CWARNING_LOG("mob_gps is blank, skip parse. ");
        return -1;
    }

    char *buf = gps;
    //去除前后"%7B"与"%7D"
    *(buf + gps_len - 3) = '\0';
    char *str_begin = buf + 3;

    while (NULL != str_begin) {
        char *token = get_token_str(str_begin, WISE_GPS_DELIM);
        if (NULL == token) {
            return -1;
        }
        char *key = get_token_str(token, WISE_GPS_DELIM_KV);
        //对于有多个第二分隔符的，只取第一个分隔符前的value
        //对value存在多分隔符情况，能正确处理的为格式"key":"valu1":"value2"
        //非如上格式可能会出现多截断两个字符的情况，此处严格与视图日志处理
        //保持一致，不对异常情况做修正兼容
        char *value = get_token_str(token, WISE_GPS_DELIM_KV);
        if (NULL == key || NULL == value) {
            continue;
        }
        int value_len = strlen(value);
        if (value_len <= 6) {
            continue;
        }
        //跳过昂'%22'
        *(value + value_len -3) = '\0';
        value += 3;
        if (!strcmp(key, WISE_GPS_CRD_KEY)) {
            snprintf(aspreq_data.mob_coordinate, sizeof(aspreq_data.mob_coordinate), "%s", value);
        } else if (!strcmp(key, WISE_GPS_ADDR_KEY)) {
            snprintf(aspreq_data.mob_addr, sizeof(aspreq_data.mob_addr), "%s", value);
        } else if (!strcmp(key, WISE_GPS_TIMESTAMP)) {
            uint64_t gps_timestamp = 0;
            snprintf(gps_time, sizeof(gps_time), "%s", value);
            if (convert_to_uint64(gps_time, &gps_timestamp) < 0) {
                gps_timestamp = 0;
            } else {
                gps_timestamp = gps_timestamp / 1000 ;  // js时间转unix时间
            }

            aspreq_data.mob_gps_timestamp = gps_timestamp;
        }
    }

    return 0;
}

int ReqProcessModule::decode_mob_cuid(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;


    char encoded_cuid[USER_AGENT_SIZE] = {0};
    if (snprintf(encoded_cuid, sizeof(encoded_cuid), "%s", aspreq_data.mob_cuid) < 0) {
        CWARNING_LOG("get mob_cuid failed, cuid:%s.",
                aspreq_data.mob_cuid);
        return -1;
    }

    // 解码
    char cuid_first[USER_AGENT_SIZE] = {0};
    if (im_url_decode(cuid_first, sizeof(cuid_first), encoded_cuid) == NULL) {
        CWARNING_LOG("decode first [cuid:%s] failed.", encoded_cuid);
        cuid_first[0] = '\0';
    }

    // 解密2次，上游存在多次编码情况
    char cuid[USER_AGENT_SIZE] = {0};
    if (im_url_decode(cuid, sizeof(cuid), cuid_first) == NULL) {
        CWARNING_LOG("decode second [cuid:%s] [org_cuid:%s] failed.",
                cuid_first, encoded_cuid);
        cuid[0] = '\0';
    }

    if (cuid[0] == '\0') {
        aspreq_data.mob_ecrypted_cuid[0] = '\0';
        return 0;
    }

    // 上游部分cuid加密，使用upin提供的解密方式统一解密
    char *use_cuid = NULL;
    char decrypted_cuid[USER_AGENT_SIZE] = {0};
    int decrypted_len = 0;

    int ret = upin::B64_Decode_Cuid(cuid, 0, sizeof(decrypted_cuid),
                    decrypted_cuid, decrypted_len);
    if (ret == 0 && decrypted_len > 0) {
        // 解密成功
        use_cuid = decrypted_cuid;
    } else if (ret == 1){
        // 表示cuid未加密，使用原cuid即可
        use_cuid = cuid;
    } else {
        // 解密失败，用原cuid
        use_cuid = cuid;
        CDEBUG_LOG("decrypted_cuid failed, ret:%d cuid:%s .", ret, cuid);
    }

    if (use_cuid == NULL) {
        use_cuid = "";
    }

    snprintf(aspreq_data.mob_ecrypted_cuid, USER_AGENT_SIZE, "%s", use_cuid);

    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = td.bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);
        add_req_id->set_id_type(DUMP_ECRYPTED_CUID);
        add_req_id->set_id_value(aspreq_data.mob_ecrypted_cuid);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

    return 0;
}

int ReqProcessModule::parse_tieba_transfer_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();

    // 贴吧数据源解析general_trans_data
    if (0 == aspreq_data.general_trans_data.data_type().compare(TIEBA_GENERAL_KEY)) {
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_ID_KEY,
                aspreq_data.tieba_info.forum_id, sizeof(aspreq_data.tieba_info.forum_id));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_NAME_KEY,
                aspreq_data.tieba_info.forum_name, sizeof(aspreq_data.tieba_info.forum_name));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_DIR_KEY,
                aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_SECOND_DIR_KEY,
                aspreq_data.tieba_info.forum_second_dir, sizeof(aspreq_data.tieba_info.forum_second_dir));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_PAGE_NAME_KEY,
                aspreq_data.tieba_info.page_name, sizeof(aspreq_data.tieba_info.page_name));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_THREAD_TITLE_KEY,
                aspreq_data.tieba_info.thread_title, sizeof(aspreq_data.tieba_info.thread_title));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_IDFA_KEY,
                aspreq_data.tieba_info.idfa, sizeof(aspreq_data.tieba_info.idfa));
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_SDK_VERSION_KEY,
                aspreq_data.tieba_info.sdk_version, sizeof(aspreq_data.tieba_info.sdk_version));
        if (g_switches_on(process_idea_exp) &&
                get_general_trans_value(aspreq_data.general_trans_value_map, TIEBA_APP_VERSION_KEY,
                    aspreq_data.tieba_info.app_version, sizeof(aspreq_data.tieba_info.app_version))) {
            CDEBUG_LOG("app version is [%s]", aspreq_data.tieba_info.app_version);
        }
        get_general_trans_value(aspreq_data.general_trans_value_map, FORUM_IMEI_KEY,
                aspreq_data.tieba_info.imei, sizeof(aspreq_data.tieba_info.imei));
        get_general_trans_value(aspreq_data.general_trans_value_map, CLIENT_IDFA_KEY,
                aspreq_data.tieba_info.idfa, sizeof(aspreq_data.tieba_info.idfa));
        if (g_switches_on(enable_parse_tiebainfo)) {
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_TID, 
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_tid);                
                }
                general_trans_list.clear();
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_TITLE,
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_title);
                }
                general_trans_list.clear();
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_FNAME,
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_fname);
                }
                general_trans_list.clear();
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_ABSTRACT,
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_abstract);
                }
                general_trans_list.clear();
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_VIDEO,
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_video_duration);
                }
                general_trans_list.clear();
                if (get_general_trans_list(aspreq_data.general_trans_list_map,TIEBA_CONTEXT_AUTHOR,
                        general_trans_list)) {
                    parse_tieba_context(general_trans_list,aspreq_data.tieba_context_authorid);
                }
        }
    }
    CDEBUG_LOG("tieba_transer_info --> forum_id[%s], forum_name[%s], "
            "forum_dir[%s], forum_second_dir[%s], page_name[%s], thread_title[%s],"
            "sdk_version[%s], tieba_imei[%s], tieba_idfa[%s]",
    aspreq_data.tieba_info.forum_id,
    aspreq_data.tieba_info.forum_name,
    aspreq_data.tieba_info.forum_dir,
    aspreq_data.tieba_info.forum_second_dir,
    aspreq_data.tieba_info.page_name,
    aspreq_data.tieba_info.thread_title,
    aspreq_data.tieba_info.sdk_version,
    aspreq_data.tieba_info.imei,
    aspreq_data.tieba_info.idfa);
    return 0;
}

int ReqProcessModule::parse_openscreen_transfer_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    // parse openscreen material_id
    get_general_trans_value(aspreq_data.general_trans_value_map, OPENSCREEN_MATERIAL_ID,
            aspreq_data.openscreen_material_id, sizeof(aspreq_data.openscreen_material_id));
    CDEBUG_LOG("aspreq_data.openscreen_material_id [%s]", aspreq_data.openscreen_material_id);
    std::string material_id = td.aspreq_data.openscreen_material_id;
    if (!material_id.empty()) {
        string_split(aspreq_data.openscreen_material_list, material_id.c_str(), ',');
    }
    return 0;
}

//从general_trans_value_map中通过key获取value
bool ReqProcessModule::get_general_trans_value(
        const bsl::hashmap<bsl::string, bsl::string> &general_trans_value_map,
        const char* key,
        char* value,
        size_t max_len) {
    bsl::string tmp_value;
    if (!general_trans_value_map.is_created() ||
            general_trans_value_map.size() == 0 ||
            !key) {
        return false;
    }
    if (bsl::HASH_EXIST == general_trans_value_map.get(bsl::string(key), &tmp_value)) {
        if (tmp_value.length() < max_len) {
            snprintf(value, max_len, "%s", tmp_value.c_str());
            return true;
        }
    }
    return false;
}

//从general_trans_list_map中通过key获取value_list
bool ReqProcessModule::get_general_trans_list(
        const bsl::hashmap<bsl::string, std::vector<im::trans_data::Pair> > &general_trans_list_map,
        const char* key,
        std::vector<im::trans_data::Pair> &value_list) {
    if (!general_trans_list_map.is_created() ||
            general_trans_list_map.size() == 0 ||
            !key) {
        return false;
    }
    if (bsl::HASH_EXIST == general_trans_list_map.get(bsl::string(key), &value_list)) {
        if (value_list.size() > 0) {
            return true;
        }
    }
    return false;
}

int ReqProcessModule::parse_general_trans_data(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    CHECK_WARNING_RETURN(asp_ui_req);

    try {
        if (asp_ui_req->has_general_trans_data()) {
            unsigned int general_trans_data_size = 0;
            const char* general_trans_data_ptr =
                (const char*)(asp_ui_req->general_trans_data(&general_trans_data_size));
            if (general_trans_data_ptr == NULL || general_trans_data_size == 0) {
                CWARNING_LOG("parse asp general_trans_data size ptr failed");
                return -1;
            }
            if (!aspreq_data.general_trans_data.ParseFromArray(general_trans_data_ptr,
                        general_trans_data_size)) {
                aspreq_data.general_trans_data.Clear();
                CWARNING_LOG("parse asp general_trans_data failed");
                return -1;
            }
            CDEBUG_LOG("asp general_trans_data:%s",
                    aspreq_data.general_trans_data.DebugString().c_str());
        } else {
            CDEBUG_LOG("there is no general_trans_data key in asp_ui_req");
            return -1;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

//解析general_trans_data并存到两个map中，以后不用再重复解析，只解析一遍
int ReqProcessModule::parse_general_trans_data_map(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (parse_general_trans_data(q_ctx) == -1) {
        return -1;
    };
    if (0 != aspreq_data.general_trans_value_map.create(GENERAL_TRANS_MAP_SIZE) ||
            0 != aspreq_data.general_trans_list_map.create(GENERAL_TRANS_MAP_SIZE)) {
        CFATAL_LOG("general_trans_value_map create fail");
        return -1;
    }
    for (int idx = 0; idx < aspreq_data.general_trans_data.trans_info_list_size(); ++idx) {
        const im::trans_data::GeneralTransInfo& info =
            aspreq_data.general_trans_data.trans_info_list(idx);
        if (!info.has_key()) {
            CDEBUG_LOG("cur GeneralTransInfo has no key");
            continue;
        }    
        if (info.has_value()) {
            if (-1 == aspreq_data.general_trans_value_map.set(bsl::string(info.key().c_str()),
                    bsl::string(info.value().c_str()))) {
                CFATAL_LOG("set general_trans_value_map key[%s] value[%s] fail",
                        info.key().c_str(), info.value().c_str());
                return -1;
            }
        }
        if (info.value_list_size() > 0) {
            std::vector<im::trans_data::Pair> tmp_pair_list;
            for (int pidx = 0; pidx < info.value_list_size(); ++pidx) {
                tmp_pair_list.push_back(info.value_list(pidx));
            }
            if (-1 == aspreq_data.general_trans_list_map.set(bsl::string(info.key().c_str()),
                    tmp_pair_list)) {
                CFATAL_LOG("set general_trans_list_map key[%s] fail", info.key().c_str());
                return -1;
            }
        }
    }
    return 0;
}

// 解析 media_back_info
void ReqProcessModule::parse_media_back_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // 从general_trans_data字段中取到媒体回传的字段
    char tmp_qmtimeonce[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, QMTIMEONCE,
                tmp_qmtimeonce, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_qmtimeonce, &aspreq_data.qmtimeonce);
        CDEBUG_LOG("aspreq_data.qmtimeonce =[%lu] from general_trans_data", aspreq_data.qmtimeonce);
    }

    char tmp_qmtimeday[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, QMTIMEDAY,
                tmp_qmtimeday, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_qmtimeday, &aspreq_data.qmtimeday);
        CDEBUG_LOG("aspreq_data.qmtimeday =[%lu] from general_trans_data", aspreq_data.qmtimeday);
    }

    char tmp_datime[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, DATIME,
                tmp_datime, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_datime, &aspreq_data.datime);
        CDEBUG_LOG("aspreq_data.datime =[%lu] from general_trans_data", aspreq_data.datime);
    }

    char tmp_astime[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ASTIME,
                tmp_astime, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_astime, &aspreq_data.astime);
        CDEBUG_LOG("aspreq_data.astime =[%lu] from general_trans_data", aspreq_data.astime);
    }

}

// 解析 bes_device_id_info，并做md5。
int ReqProcessModule::parse_bes_device_id_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    CHECK_WARNING_RETURN(asp_ui_req);

    if (! asp_ui_req->has_bes_device_id_list()) {
        CDEBUG_LOG("there is no bes_device_id_list key in asp_ui_req");
        return -1;
    }
    std::string id;
    for (size_t devid_idx = 0; devid_idx < asp_ui_req->bes_device_id_list_size(); ++devid_idx) {
        const feedas_feed::BesDeviceId& bes_device_id_src = asp_ui_req->bes_device_id_list(devid_idx);
        id.clear();
        if (bes_device_id_src.has_id()) {
            unsigned int id_size = 0;
            const char* id_ptr = (const char*)(bes_device_id_src.id(&id_size));
            if (id_size == 0 || id_ptr == nullptr) {
                CWARNING_LOG("id is empty, IdType[%d]", bes_device_id_src.type());
                continue;
            }
            id.append(id_ptr, id_size);
        } else {
            CWARNING_LOG("id is null, IdType[%d]", bes_device_id_src.type());
            continue;
        }
        
        feed::BesDeviceId* bes_device_id_dest = nullptr;
        switch (bes_device_id_src.type()) {
            case feedas_feed::IDTYPE_NONE:
                break;
            case feedas_feed::IDTYPE_DEVICE_ID :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_device_id();
                break;
            case feedas_feed::IDTYPE_OAID :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_oaid();
                break;
            case feedas_feed::IDTYPE_IMEI :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_imei();
                break;
            case feedas_feed::IDTYPE_IMEI2 :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_imei2();
                break;
            case feedas_feed::IDTYPE_IDFA :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_idfa();
                break;
            case feedas_feed::IDTYPE_CAID :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_caid();
                break;
            case feedas_feed::IDTYPE_CUID :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_cuid();
                break;
            case feedas_feed::IDTYPE_BAIDU_ID :
                bes_device_id_dest = aspreq_data.bes_device_id_info.mutable_baidu_id();
                break;
            default :
                break;
        }
        if (bes_device_id_dest == nullptr) {
            CWARNING_LOG("unknown IdType[%d], id[%s], crypo[%d], source[%d]", 
                bes_device_id_src.type(), id.c_str(), bes_device_id_src.crypto(), bes_device_id_src.source());
            continue;
        }
        bes_device_id_dest->set_id(id);
        if (g_switches_on(enable_device_id_ori_type) && bes_device_id_src.type() == feedas_feed::IDTYPE_DEVICE_ID) {
            bes_device_id_dest->set_type((feed::BesDeviceId_IdType)(bes_device_id_src.ori_type()));
            CDEBUG_LOG("set device_id.type:%ld", bes_device_id_dest->type());
        } else {
            bes_device_id_dest->set_type((feed::BesDeviceId_IdType)(bes_device_id_src.type()));
        }
        bes_device_id_dest->set_crypto((feed::BesDeviceId_IdCryptoType)(bes_device_id_src.crypto()));
        bes_device_id_dest->set_source((feed::BesDeviceId_IdSource)(bes_device_id_src.source()));
        if (bes_device_id_src.crypto() == feedas_feed::IDCRYPTOTYPE_MD5) {
            bes_device_id_dest->set_id_md5(id);
        } else {
            char id_md5_buffer[NORMAL_BUFFER_LEN];
            MDString(id_md5_buffer, const_cast<char*>(id.c_str()));
            bes_device_id_dest->set_id_md5(id_md5_buffer);
        }
    }
    CDEBUG_LOG("bes_device_id_info:%s",
        aspreq_data.bes_device_id_info.ShortDebugString().c_str());
    return 0;
}

// 解析安卓设备oaid
void ReqProcessModule::parse_android_oaid(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // 从透传字段中取到oaid
    if (get_general_trans_value(aspreq_data.general_trans_value_map, OAID_V,
                aspreq_data.oaid, sizeof(aspreq_data.oaid))) {
        // 若取到oaid则md5
        if (aspreq_data.oaid[0] != 0) { 
        MDString(aspreq_data.oaid_md5, aspreq_data.oaid);   
        CDEBUG_LOG("aspreq_data.oaid =[%s] from general_trans_data, oaid_md5 =[%s]",
                aspreq_data.oaid, aspreq_data.oaid_md5);
        }
    }
    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);
        add_req_id->set_id_type(DUMP_OAID);
        char dump_oaid[MAX_DEVICE_MAC_LEN];
        get_general_trans_value(aspreq_data.general_trans_value_map, OAID_V,
                dump_oaid, MAX_DEVICE_MAC_LEN);
        add_req_id->set_id_value(dump_oaid);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

    if (g_switches_on(bes_adapt_honor_oaid)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, IDM_OAID_V, 
                    aspreq_data.oaid_r, sizeof(aspreq_data.oaid_r))) {
            if (aspreq_data.oaid_r[0] != 0) {
                MDString(aspreq_data.oaid_r_md5, aspreq_data.oaid_r); 
                CDEBUG_LOG("aspreq_data.oaid_r =[%s] from general_trans_data, oaid_r_md5 =[%s]",
                        aspreq_data.oaid_r, aspreq_data.oaid_r_md5);
            }
        }
    }
}

void ReqProcessModule::parse_caid_in_bes(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();

    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();

    // 按照vendor聚合
    bsl::var::Array& ivar = p_resource_pool->create<bsl::var::Array>();
    bsl::var::Array& aaid_ivar = p_resource_pool->create<bsl::var::Array>();
    std::vector<int> caid_vendors;
    bool is_aaid = false;
    int ivar_idx = 0;
    for (int i = 0; i < mobile.id_size(); ++i) {
        const cm::Mobile::MobileID& mobile_id = mobile.id(i);
        if (mobile_id.type() != cm::Mobile::MobileID::CAID) {
            continue;
        }

        int repeated_vendor_idx = -1;
        std::string vendor = std::to_string(mobile_id.vendor());
        // 找到重复vendor的下标
        for (int j = 0; j < aspreq_data.caid_company_group.size(); j++) {
            if (vendor != aspreq_data.caid_company_group[j].vendor) {
                continue;
            }
            repeated_vendor_idx = j;
            break;
        }
        if (g_switches_on(bes_add_aaid)){
            is_aaid = (AAID_VENDOR == mobile_id.vendor());
            // 未找到重复vendor则创建一个新的
            if (repeated_vendor_idx == -1) {
                repeated_vendor_idx = aspreq_data.caid_company_group.size();
		    }
            caid_company_group_t tmp_caid_company_group;
            tmp_caid_company_group.vendor = vendor;
            tmp_caid_company_group.generateTime = std::to_string(mobile_id.generate_timestamp());
            aspreq_data.caid_company_group.emplace_back(tmp_caid_company_group);
            if (is_aaid) {
                if (aaid_ivar.size() == 0) {
                    aaid_ivar[0] = p_resource_pool->create<bsl::var::Dict>();
                    aaid_ivar[0]["vendor"] =
                        p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.vendor.c_str());
                    aaid_ivar[0]["generateTime"] =
                        p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.generateTime.c_str());
                    aaid_ivar[0]["caid"] = p_resource_pool->create<bsl::var::Array>();
                    aaid_ivar[0]["caid"].clear();
                }
            } else {
                ivar_idx = -1;
                for (int j = 0; j < caid_vendors.size(); j++) {
                    if (mobile_id.vendor() != caid_vendors[j]) {
                        continue;
                    }
                    ivar_idx = j;
                    break;
                }
                if (ivar_idx == -1) {
                    ivar_idx = caid_vendors.size();
                    caid_vendors.emplace_back(mobile_id.vendor());
                    ivar[ivar_idx] = p_resource_pool->create<bsl::var::Dict>();
                    ivar[ivar_idx]["vendor"] =
                        p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.vendor.c_str());
                    ivar[ivar_idx]["generateTime"] =
                        p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.generateTime.c_str());
                    ivar[ivar_idx]["caid"] = p_resource_pool->create<bsl::var::Array>();
                    ivar[ivar_idx]["caid"].clear();
                }
            }
        } else {
            // 未找到重复vendor则创建一个新的
            if (repeated_vendor_idx == -1) {
                repeated_vendor_idx = aspreq_data.caid_company_group.size();

                caid_company_group_t tmp_caid_company_group;
                tmp_caid_company_group.vendor = vendor;
                tmp_caid_company_group.generateTime = std::to_string(mobile_id.generate_timestamp());

                ivar[repeated_vendor_idx] = p_resource_pool->create<bsl::var::Dict>();
                ivar[repeated_vendor_idx]["vendor"] =
                    p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.vendor.c_str());
                ivar[repeated_vendor_idx]["generateTime"] =
                    p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.generateTime.c_str());
                ivar[repeated_vendor_idx]["caid"] = p_resource_pool->create<bsl::var::Array>();
                ivar[repeated_vendor_idx]["caid"].clear();

                aspreq_data.caid_company_group.emplace_back(tmp_caid_company_group);
            }
        }
        std::vector<std::string> caid_version_vec;
        parse_string_into_string_vector(PD()->global_params_conf->caid_versions(), caid_version_vec);
        if (g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut) && aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if ((mobile_id.vendor() == CAID_VENDOR)) {
                for (int k = 0; k < caid_version_vec.size(); k++) {
                    if (mobile_id.version() == caid_version_vec[k]) {
                        td.caid_vec.emplace_back(std::pair<std::string, std::string>(mobile_id.version(), mobile_id.id()));
                        CDEBUG_LOG("besrta get ios caid:[%s] version:[%s]", mobile_id.id().c_str(), mobile_id.version().c_str());
                    }
                }
            }
            if ((mobile_id.vendor() == AAID_VENDOR) && (mobile_id.version() == AAID_VERSION_STR)) {
                std::string& rta_ios_aaid = TD(q_ctx).rta_ios_aaid;
                rta_ios_aaid = mobile_id.id();
                CDEBUG_LOG("besrta get ios aaid:[%s]", rta_ios_aaid.c_str());
            }
        }
        // 对于同一个vendor，添加不同的version
        caid_version_group_t tmp_caid_version_group;
        tmp_caid_version_group.version = mobile_id.version();
        tmp_caid_version_group.caid = mobile_id.id();
        aspreq_data.caid_company_group[repeated_vendor_idx].caid_version_group_vec.emplace_back(
                tmp_caid_version_group);

        bsl::var::Dict& version_group = p_resource_pool->create<bsl::var::Dict>();
        version_group["version"] =
            p_resource_pool->create<bsl::var::String>(mobile_id.version().c_str());
        version_group["caid"] =
            p_resource_pool->create<bsl::var::String>(mobile_id.id().c_str());

        int sz = aspreq_data.caid_company_group[repeated_vendor_idx].caid_version_group_vec.size() - 1;
        if (g_switches_on(bes_add_aaid)){
            if (is_aaid) {
                aaid_ivar[0]["caid"][sz] = version_group;
            } else {
                ivar[ivar_idx]["caid"][sz] = version_group;
            }
        } else {
            ivar[repeated_vendor_idx]["caid"][sz] = version_group;
        }
    }

    bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
    p_buf->clear();
    bsl::var::JsonSerializer js;
    js.set_input_encoding(bsl::var::JsonSerializer::GBK);
    js.serialize(ivar, *p_buf);

    snprintf(aspreq_data.caid_json, sizeof(aspreq_data.caid_json), "%s", p_buf->c_str());
    CDEBUG_LOG("aspreq_data.caid_json =[%s] from general_trans_data in bes_req", aspreq_data.caid_json);
    if (g_switches_on(bes_add_aaid)){
        p_buf->clear();
        js.serialize(aaid_ivar, *p_buf);
        snprintf(aspreq_data.aaid_json, sizeof(aspreq_data.aaid_json), "%s", p_buf->c_str());
        CDEBUG_LOG("aspreq_data.aaid_json =[%s] from general_trans_data in bes_req", aspreq_data.aaid_json);

    }
}

void ReqProcessModule::parse_paid(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();
    if (g_switches_on(pdd_paid_update)) {
        bool is_need_send_paid = false;
        char boot_sec_time[NORMAL_BUFFER_LEN];
        char sys_update_time[NORMAL_BUFFER_LEN];
        if (mobile.has_platform() && mobile.platform() == cm::Mobile::IOS) {
            if (g_switches_on(parse_mobile_paid) && mobile.has_paid()) {
                base::string_printf(&(td.paid), "%s", mobile.paid().c_str());
                CDEBUG_LOG("parse_mobile_paid paid[%s]", td.paid.c_str());
            } else {
                if (mobile.has_boost_time() && mobile.boost_time().has_sec()) {
                    snprintf(boot_sec_time, NORMAL_BUFFER_LEN, "%llu", mobile.boost_time().sec());
                    is_need_send_paid = true;
                } else {
                    snprintf(boot_sec_time, NORMAL_BUFFER_LEN, "%s", "null");
                }
                if (g_switches_on(bes_ios_ut_update)) {
                    if(get_general_trans_value(aspreq_data.general_trans_value_map, FB_TIME,
                                            td.file_boot_time, NORMAL_BUFFER_LEN)){
                        replace_char_str(td.file_boot_time, ',', '.');
                        is_need_send_paid = true;
                        CDEBUG_LOG("bes_ios_ut_update file_boot_time[%s]", td.file_boot_time);
                    } else {
                        snprintf(td.file_boot_time, NORMAL_BUFFER_LEN, "%s", "null");
                    }
                    if(get_general_trans_value(aspreq_data.general_trans_value_map, UT_TIME,
                                            sys_update_time, NORMAL_BUFFER_LEN)){
                        replace_char_str(sys_update_time, ',', '.');
                        is_need_send_paid = true;
                        CDEBUG_LOG("bes_ios_ut_update sys_update_time[%s]", sys_update_time);
                    } else {
                        snprintf(sys_update_time, NORMAL_BUFFER_LEN, "%s", "null");
                    }
                } else {
                    if (mobile.has_file_boot_time() && mobile.file_boot_time().has_sec() && mobile.file_boot_time().has_nsec()) {
                        snprintf(td.file_boot_time, NORMAL_BUFFER_LEN, "%llu.%llu",
                                mobile.file_boot_time().sec(), mobile.file_boot_time().nsec());
                        is_need_send_paid = true;
                    } else {
                        snprintf(td.file_boot_time, NORMAL_BUFFER_LEN, "%s", "null");
                    }
                    if (mobile.has_sys_update_time() && mobile.sys_update_time().has_sec() && mobile.sys_update_time().has_nsec()) {
                        snprintf(sys_update_time, NORMAL_BUFFER_LEN, "%llu.%llu",
                                mobile.sys_update_time().sec(), mobile.sys_update_time().nsec());
                        is_need_send_paid = true;
                    } else {
                        snprintf(sys_update_time, NORMAL_BUFFER_LEN, "%s", "null");
                    }
                }
            }
        }
        if (is_need_send_paid) {
            char file_boot_time_md5[NORMAL_BUFFER_LEN];
            MDString(file_boot_time_md5, td.file_boot_time);
            char boot_sec_time_md5[NORMAL_BUFFER_LEN];
            MDString(boot_sec_time_md5, boot_sec_time);
            char sys_update_time_md5[NORMAL_BUFFER_LEN];
            MDString(sys_update_time_md5, sys_update_time);
            base::string_printf(&(td.paid), "%s-%s-%s", file_boot_time_md5, sys_update_time_md5, boot_sec_time_md5);
            CDEBUG_LOG("file_boot_time[%s] sys_update_time[%s] boot_sec_time[%s] paid[%s]", 
                        td.file_boot_time, sys_update_time, boot_sec_time, td.paid.c_str());
        }
    } else if (mobile.has_platform() && mobile.platform() == cm::Mobile::IOS &&
        mobile.has_boost_time() && mobile.boost_time().has_sec() &&
        mobile.has_sys_update_time() && mobile.sys_update_time().has_sec() && mobile.sys_update_time().has_nsec() &&
        mobile.has_file_boot_time() && mobile.file_boot_time().has_sec() && mobile.file_boot_time().has_nsec()) {
        snprintf(td.file_boot_time, NORMAL_BUFFER_LEN, "%s.%s",
                    std::to_string(mobile.file_boot_time().sec()).c_str(),
                    std::to_string(mobile.file_boot_time().nsec()).c_str());
        char file_boot_time_md5[NORMAL_BUFFER_LEN];
        MDString(file_boot_time_md5, td.file_boot_time);
        char boot_sec_time[NORMAL_BUFFER_LEN];
        snprintf(boot_sec_time, NORMAL_BUFFER_LEN, "%s",
                    std::to_string(mobile.boost_time().sec()).c_str());
        char boot_sec_time_md5[NORMAL_BUFFER_LEN];
        MDString(boot_sec_time_md5, boot_sec_time);
        char sys_update_time[NORMAL_BUFFER_LEN];
        snprintf(sys_update_time, NORMAL_BUFFER_LEN, "%s.%s",
                    std::to_string(mobile.sys_update_time().sec()).c_str(),
                    std::to_string(mobile.sys_update_time().nsec()).c_str());
        char sys_update_time_md5[NORMAL_BUFFER_LEN];
        MDString(sys_update_time_md5, sys_update_time);
        base::string_printf(&(td.paid), "%s-%s-%s", file_boot_time_md5, sys_update_time_md5, boot_sec_time_md5);
        CDEBUG_LOG("file_boot_time[%s] sys_update_time[%s] boot_sec_time[%s] paid[%s]", 
                        td.file_boot_time, sys_update_time, boot_sec_time, td.paid.c_str());
    }
}

void ReqProcessModule::parse_caid(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    if ((g_switches_on(enable_rta_ios_fix_caid_aaid) || 
        (aspreq_data.bes_stra.is_bes_level_req || aspreq_data.is_xiaochengxu_req))
            && g_switches_on(parse_caid_in_bes)
            && aspreq_data.adx_trans_req.has_mobile()) {
        try {
            parse_caid_in_bes(q_ctx);
        } catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
            CWARNING_LOG("parse caid data fail.");
        } catch (...) {
            CWARNING_LOG("parse caid fail for sth except happened");
            return;
        }
        return;
    }

    // 从透传字段中取到caid
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CAID_JSON,
                aspreq_data.caid_json, sizeof(aspreq_data.caid_json))) {
        CDEBUG_LOG("aspreq_data.caid_json =[%s] from general_trans_data",
                aspreq_data.caid_json);

/* caid_json demo
[
    {
        "vendor":"0",
            "generateTime":"1605515747",
            "caid":[
            {
                "version":"01",
                "caid":"BFB405DC6C3B16E8B1BA40B CD3A7C7C4"
            },
            {
                "version":"00",
                "caid":" 00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A"
            }
        ]
    },
    {
        "vendor":"1",
        "generateTime":"1605515747",
        "caid":[
        {
            "version":"20200901",
            "caid":"f949f306494646edfee0f939698e1fb8"
        },
        {
            "version":"20200101",
            "caid":"f949f306494646edfee0f939698e1fb8"
        }
        ]
    }
]
*/ 
        try {
            ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
            CHECK_NULL_VOID(curr_ctx);
            bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(aspreq_data.caid_json);
            if (ivar.is_null()) {
                CWARNING_LOG("caid_json deserialize is null");
                return;
            }
            bool is_aaid = false;
            int caid_idx = 0;
            int aaid_idx = 0;
            bsl::var::Array& aaid_ivar = p_resource_pool->create<bsl::var::Array>();
            bsl::var::Array& caid_ivar = p_resource_pool->create<bsl::var::Array>();
            for (int i = 0; i < ivar.size(); ++i) {
                caid_company_group_t tmp_caid_company_group;
                if (!ivar[i]["vendor"].is_null()) {
                    tmp_caid_company_group.vendor = ivar[i]["vendor"].c_str();
                } else {
                    CFATAL_LOG("parse_caid vendor is null[%s]", aspreq_data.caid_json);
                    continue;
                }
                if (!ivar[i]["generateTime"].is_null()) {
                    tmp_caid_company_group.generateTime = ivar[i]["generateTime"].c_str();
                } else {
                    CFATAL_LOG("parse_caid generateTime is null[%s]", aspreq_data.caid_json);
                    continue;
                }
                if (ivar[i]["caid"].is_null()) {
                    CFATAL_LOG("parse_caid caid list is null[%s]", aspreq_data.caid_json);
                    continue;
                }
                if (g_switches_on(add_aaid)) {
                    is_aaid = (tmp_caid_company_group.vendor == AAID_VENDOR_STR);
                    if (is_aaid) {
                        if (aaid_idx < 1) {
                            aaid_ivar[aaid_idx] = p_resource_pool->create<bsl::var::Dict>();
                            aaid_ivar[aaid_idx]["vendor"] =
                                p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.vendor.c_str());
                            aaid_ivar[aaid_idx]["generateTime"] =
                                p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.generateTime.c_str());
                            aaid_ivar[aaid_idx]["caid"] = p_resource_pool->create<bsl::var::Array>();
                            aaid_ivar[aaid_idx]["caid"].clear();
                            ++aaid_idx;
                        }
                    } else {
                        caid_ivar[caid_idx] = p_resource_pool->create<bsl::var::Dict>();
                        caid_ivar[caid_idx]["vendor"] =
                            p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.vendor.c_str());
                        caid_ivar[caid_idx]["generateTime"] =
                            p_resource_pool->create<bsl::var::String>(tmp_caid_company_group.generateTime.c_str());
                        caid_ivar[caid_idx]["caid"] = p_resource_pool->create<bsl::var::Array>();
                        caid_ivar[caid_idx]["caid"].clear();
                        ++caid_idx;
                    }
                }
                for (int j = 0; j < ivar[i]["caid"].size(); ++j) {
                    caid_version_group_t tmp_caid_version_group;
                    if (!ivar[i]["caid"][j]["version"].is_null()) {
                        tmp_caid_version_group.version = ivar[i]["caid"][j]["version"].c_str();
                    } else {
                        CFATAL_LOG("parse_caid version is null[%s]", aspreq_data.caid_json);
                        continue;
                    }
                    if (!ivar[i]["caid"][j]["caid"].is_null()) {
                        tmp_caid_version_group.caid = ivar[i]["caid"][j]["caid"].c_str();
                    } else {
                        CFATAL_LOG("parse_caid caid is null[%s]", aspreq_data.caid_json);
                        continue;
                    }
                    tmp_caid_company_group.caid_version_group_vec.emplace_back(tmp_caid_version_group);
                    if (g_switches_on(add_aaid)){
                        bsl::var::Dict& version_group = p_resource_pool->create<bsl::var::Dict>();
                        version_group["version"] =
                            p_resource_pool->create<bsl::var::String>(tmp_caid_version_group.version.c_str());
                        version_group["caid"] =
                            p_resource_pool->create<bsl::var::String>(tmp_caid_version_group.caid.c_str());
                        int sz = tmp_caid_company_group.caid_version_group_vec.size() - 1;
                        if (is_aaid) {
                            if (aaid_idx == 1) {
                               aaid_ivar[0]["caid"][sz] = version_group;
                            }
                        } else {
                            caid_ivar[caid_idx - 1]["caid"][sz] = version_group;
                        }
                    }
                }
                aspreq_data.caid_company_group.emplace_back(tmp_caid_company_group);
                tmp_caid_company_group.debug_print();
            }
            if (g_switches_on(add_aaid)) {
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer js;
                js.set_input_encoding(bsl::var::JsonSerializer::GBK);
                js.serialize(caid_ivar, *p_buf);
            
                snprintf(aspreq_data.caid_json, sizeof(aspreq_data.caid_json), "%s", p_buf->c_str());
                CDEBUG_LOG("aspreq_data.caid_json =[%s] from general_trans_data in req", aspreq_data.caid_json);
                p_buf->clear();
                js.serialize(aaid_ivar, *p_buf);
                snprintf(aspreq_data.aaid_json, sizeof(aspreq_data.aaid_json), "%s", p_buf->c_str());
                CDEBUG_LOG("aspreq_data.aaid_json =[%s] from general_trans_data in req", aspreq_data.aaid_json);
            }
            if (g_switches_on(enable_bes_req_dump)) {
                for (int i = 0; i < TD(q_ctx).aspreq_data.caid_company_group.size(); ++i) {
                    const caid_company_group_t& caid_company_group = TD(q_ctx).aspreq_data.caid_company_group[i];
                    for (int j = 0; j < caid_company_group.caid_version_group_vec.size(); ++j) {
                        const caid_version_group_t& caid_version_group = caid_company_group.caid_version_group_vec[j];
                        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                        add_req_id->set_stage(AS_ENTRY);
                        add_req_id->set_id_type(DUMP_CAID);
                        char dump_caid[NORMAL_BUFFER_LEN];
                        add_req_id->set_id_value(caid_version_group.caid);
                        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                   }
                }
            }

        } catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
            CWARNING_LOG("parse caid data fail.");
            return;
        } catch (...) {
            CWARNING_LOG("parse caid fail for sth except happened");
            return;
        }
    }
    return;
}

void ReqProcessModule::parse_user_device_mac(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_DEVICE_MAC,
                aspreq_data.mac, sizeof(aspreq_data.mac))) {
        if (g_switches_on(add_new_mac_format)) {
            // mac地址转大写
            if (toupper(aspreq_data.mac) < 0) {
                CFATAL_LOG("mac to upper faild");
            }
        }
        if (strlen(aspreq_data.mac) > 0) {
            MDString(aspreq_data.mac_md5, aspreq_data.mac);
        }
        CDEBUG_LOG("aspreq_data.mac =[%s] from general_trans_data, mac_md5 =[%s]",
                aspreq_data.mac, aspreq_data.mac_md5);
    }
    // 新增无冒号的mac格式
    if (g_switches_on(add_new_mac_format)) {
        //去除mac地址中的冒号
        int mac_len = strlen(aspreq_data.mac);
        if (mac_len == 0) {
            return;
        }
        aspreq_data.mac_nocolon = "";
        for (int i = 0; i < mac_len; ++i) {
            if (aspreq_data.mac[i] != ':') {
               aspreq_data.mac_nocolon += aspreq_data.mac[i];
            }
        }
        MDString(aspreq_data.mac_nocolon_md5, const_cast<char*>(aspreq_data.mac_nocolon.c_str()));
        CDEBUG_LOG("mac_nocolon_md5 =[%s] from mac_nocolon = [%s]", 
                aspreq_data.mac_nocolon_md5, aspreq_data.mac_nocolon.c_str());
    }

    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);
        add_req_id->set_id_type(DUMP_MAC);
        char dump_mac[MAX_DEVICE_MAC_LEN];
        get_general_trans_value(aspreq_data.general_trans_value_map, USER_DEVICE_MAC,
                dump_mac, MAX_DEVICE_MAC_LEN);
        add_req_id->set_id_value(dump_mac);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

}

void ReqProcessModule::parse_anti_ck_flag(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CPC_ANTI_CK,
                aspreq_data.is_add_anti_ck, sizeof(aspreq_data.is_add_anti_ck))) {
        CDEBUG_LOG("aspreq_data.is_add_anti_ck =[%s] from general_trans_data",
                aspreq_data.is_add_anti_ck);
    } 
}

int ReqProcessModule::parse_idfa_and_imei(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_ENCRYPT_TYPE,
                aspreq_data.device_id_encrypt_type, sizeof(aspreq_data.device_id_encrypt_type))) {
        CDEBUG_LOG("aspreq_data.device_id_encrypt_type =%s from general_trans_data",
                aspreq_data.device_id_encrypt_type);
    }
    char tmp_device_id_type[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_TYPE,
                tmp_device_id_type, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_device_id_type, &aspreq_data.device_id_type);
        CDEBUG_LOG("aspreq_data.device_id_type =%u from general_trans_data", aspreq_data.device_id_type);
    }
    if (g_switches_on(add_id_source_type) && aspreq_data.adx_trans_req.has_mobile()) {
        for (int i = 0; i < aspreq_data.adx_trans_req.mobile().id_size(); i++) {
            const cm::Mobile::MobileID& user_basic_tag =  aspreq_data.adx_trans_req.mobile().id(i);
            if (user_basic_tag.type() == cm::Mobile::MobileID::IMEI) {
                aspreq_data.imei_src_type = user_basic_tag.source();
                CDEBUG_LOG("imei source id is %d", aspreq_data.imei_src_type);
            } else if (user_basic_tag.type() == cm::Mobile::MobileID::OAID) {
                aspreq_data.oaid_src_type = user_basic_tag.source();
                CDEBUG_LOG("oaid source id is %d", aspreq_data.oaid_src_type);
            } else if (user_basic_tag.type() == cm::Mobile::MobileID::IDFA) {
                aspreq_data.idfa_src_type = user_basic_tag.source();
                CDEBUG_LOG("idfa source id is %d", aspreq_data.idfa_src_type);
            } else if (user_basic_tag.type() == cm::Mobile::MobileID::CUID) {
                aspreq_data.cuid_src_type = user_basic_tag.source();
                CDEBUG_LOG("cuid source id is %d", aspreq_data.cuid_src_type);
            }
        }
    }

    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (strlen(aspreq_data.device_id) > 0) {
            if (g_switches_on(enable_idfa_v2)) {
	        const feed::BesDeviceIdInfo& bes_device_id_info_src = aspreq_data.bes_device_id_info;
	        if (bes_device_id_info_src.has_idfa() && bes_device_id_info_src.idfa().has_id()
		    && bes_device_id_info_src.idfa().id().length() > 0) {
		    std::string idfa_v2 = bes_device_id_info_src.idfa().id();
		    CDEBUG_LOG("set aspreq_data.idfa with v2: [%s]", idfa_v2.c_str());
		    snprintf(aspreq_data.idfa, sizeof(aspreq_data.idfa), "%s", idfa_v2.c_str());
	        }
            } else {
                snprintf(aspreq_data.idfa, sizeof(aspreq_data.idfa), "%s", aspreq_data.device_id);
            }
            CDEBUG_LOG("shoubai ios[%s]", aspreq_data.idfa);
        } else if (strlen(aspreq_data.tieba_info.idfa) > 0) {
            snprintf(aspreq_data.idfa, sizeof(aspreq_data.idfa), "%s", aspreq_data.tieba_info.idfa);
            CDEBUG_LOG("tieba ios[%s]", aspreq_data.idfa);
        } else {
            CDEBUG_LOG("aspreq_data.idfa is null");
        }
        if (g_switches_on(add_id_source_type)) {
            aspreq_data.deviceid_src_type = aspreq_data.idfa_src_type;
        }

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_ENTRY);

            char encrypt_type[NORMAL_BUFFER_LEN];
            snprintf(encrypt_type, NORMAL_BUFFER_LEN, "%u", cm::Mobile::MobileID::PLAIN);
            get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_ENCRYPT_TYPE,
                    encrypt_type, NORMAL_BUFFER_LEN);
            if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::MD5) {
                add_req_id->set_id_type(DUMP_IDFA_MD5);
            } else if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::PLAIN) {
                add_req_id->set_id_type(DUMP_IDFA);
            }

            char dump_idfa[NORMAL_BUFFER_LEN];
            get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID,
                    dump_idfa, NORMAL_BUFFER_LEN);
            add_req_id->set_id_value(dump_idfa);
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (strlen(aspreq_data.device_id) > 0 && (!g_switches_on(fix_deviceid_to_imei)
                || (aspreq_data.device_id_type == DEVICEID_TYPE_IMEI))) {
            snprintf(aspreq_data.imei, sizeof(aspreq_data.imei), "%s", aspreq_data.device_id);
            CDEBUG_LOG("device_id_type = 1 use deviceid [%s]", aspreq_data.imei);
        }
        else if (strlen(aspreq_data.tieba_info.imei) > 0){
            snprintf(aspreq_data.imei, sizeof(aspreq_data.imei), "%s", aspreq_data.tieba_info.imei);
            CDEBUG_LOG("tieba android[%s]", aspreq_data.imei);
        } else {
            CDEBUG_LOG("aspreq_data.imei is null");
        }
        
        if (strlen(aspreq_data.imei) > 0) {
            if (strlen(aspreq_data.device_id_encrypt_type)) {
                if (aspreq_data.device_id_encrypt_type[0] == '0') {
                    MDString(aspreq_data.imei_md5, aspreq_data.imei);
                    CDEBUG_LOG("device_id_encrypt_type = 0, encrypt imei MD5");
                } else {
                    snprintf(aspreq_data.imei_md5, sizeof(aspreq_data.imei_md5), "%s", aspreq_data.imei);
                    CDEBUG_LOG("device_id_encrypt_type = %s, just copy", aspreq_data.device_id_encrypt_type);
                }
            } else {
                MDString(aspreq_data.imei_md5, aspreq_data.imei); 
            }
        }
        CDEBUG_LOG("imei[%s] and its corresponding md5[%s]", aspreq_data.imei, aspreq_data.imei_md5);
        if (g_switches_on(add_id_source_type)) {
            aspreq_data.deviceid_src_type = aspreq_data.imei_src_type;
        }

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_ENTRY);

            char encrypt_type[NORMAL_BUFFER_LEN];
            snprintf(encrypt_type, NORMAL_BUFFER_LEN, "%u", cm::Mobile::MobileID::PLAIN);
            get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_ENCRYPT_TYPE,
                    encrypt_type, NORMAL_BUFFER_LEN);
            if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::MD5) {
                add_req_id->set_id_type(DUMP_IMEI_MD5);
            } else if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::PLAIN) {
                add_req_id->set_id_type(DUMP_IMEI);
            }

            char dump_imei[NORMAL_BUFFER_LEN];
            get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID,
                    dump_imei, NORMAL_BUFFER_LEN);
            add_req_id->set_id_value(dump_imei);
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }

    // parse original mobile id, bes used
    int src_id = aspreq_data.src_id[0];
    const std::string& bes_use_raw_mobileid_srcids = PD()->global_params_conf->bes_use_raw_mobileid_srcids();
    if (g_switches_on(parse_original_mobileid) && 
            is_src_in_config(bes_use_raw_mobileid_srcids, src_id) &&
            aspreq_data.adx_trans_req.has_mobile()) {
        const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();
        for (size_t i = 0; i < mobile.id_size(); ++i) {
            const cm::Mobile::MobileID& mobile_id = mobile.id(i);

            if(mobile_id.source() != cm::Mobile::MobileID::UPSTREAM) {
                CDEBUG_LOG("mobile not UPSTREAM, "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], need pass !!!", 
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source());
                continue;
            }

            /********* 对于Android流量 *********/
            // 只存储原始字段source() == cm::Mobile::MobileID::UPSTREA
            // 优先级: imei_md5 > md5(imei) > oaid > oaid_md5
            
            // imei加密
            if ((mobile_id.type() == cm::Mobile::MobileID::IMEI) && 
                    (mobile_id.crypto() == cm::Mobile::MobileID::MD5)) {

                snprintf(aspreq_data.raw_imei_md5, sizeof(aspreq_data.raw_imei_md5), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->imei_md5: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_imei_md5[%s]", 
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(), 
                        aspreq_data.raw_imei_md5);

                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_IMEI_MD5);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }

            // imei明文
            if ((mobile_id.type() == cm::Mobile::MobileID::IMEI) && 
                    (mobile_id.crypto() == cm::Mobile::MobileID::PLAIN)) {
                
                snprintf(aspreq_data.raw_imei, sizeof(aspreq_data.raw_imei), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->imei: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_imei[%s]",
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(),
                        aspreq_data.raw_imei);
                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_IMEI);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }

            // oaid明文
            if ((mobile_id.type() == cm::Mobile::MobileID::OAID) &&
                    (mobile_id.crypto() == cm::Mobile::MobileID::PLAIN)) {
                
                snprintf(aspreq_data.raw_oaid, sizeof(aspreq_data.raw_oaid), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->oaid: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_oaid[%s]",
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(),
                        aspreq_data.raw_oaid);
                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_OAID);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }

            // oaid加密
            if ((mobile_id.type() == cm::Mobile::MobileID::OAID) && 
                    (mobile_id.crypto() == cm::Mobile::MobileID::MD5)) {
                
                snprintf(aspreq_data.raw_oaid_md5, sizeof(aspreq_data.raw_oaid_md5), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->oaid_md5: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_oaid_md5[%s]",
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(),
                        aspreq_data.raw_oaid_md5);
                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_OAID_MD5);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }

            /********* 对于Android流量 *********/

            /********* 对于IOS流量 *********/
            // 只存储原始字段source() == cm::Mobile::MobileID::UPSTREA
            // idfa > idfa_md5 

            // idfa明文
            if ((mobile_id.type() == cm::Mobile::MobileID::IDFA) && 
                    (mobile_id.crypto() == cm::Mobile::MobileID::PLAIN)) {
                
                snprintf(aspreq_data.raw_idfa, sizeof(aspreq_data.raw_idfa), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->raw_idfa: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_idfa[%s]",
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(),
                        aspreq_data.raw_idfa);
                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_IDFA);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }

            // idfa加密
            if ((mobile_id.type() == cm::Mobile::MobileID::IDFA) && 
                    (mobile_id.crypto() == cm::Mobile::MobileID::MD5)) {
                
                snprintf(aspreq_data.raw_idfa_md5, sizeof(aspreq_data.raw_idfa_md5), "%s", mobile_id.id().c_str());
                CDEBUG_LOG("mobile->raw_idfa_md5: "
                        "mobile_id->id[%s] type[%u] crypto[%u] source[%u], raw_idfa_md5[%s]",
                        mobile_id.id().c_str(), mobile_id.type(), mobile_id.crypto(), mobile_id.source(), 
                        aspreq_data.raw_idfa_md5);
                if (g_switches_on(enable_bes_req_dump)) {
                    baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                    add_req_id->set_stage(AS_ENTRY);
                    add_req_id->set_id_type(DUMP_RAW_IDFA_MD5);
                    add_req_id->set_id_value(mobile_id.id().c_str());
                    CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
                }
            }
            /********* 对于IOS流量 *********/
        }

        // 如果有raw_imei, 但无raw_imei_md5, 可以用MD5(raw_imei)->raw_imei_md5
        if (aspreq_data.raw_imei[0] != '\0' && aspreq_data.raw_imei_md5[0] == '\0') {
            CDEBUG_LOG("raw_imei_md5[%s] = null", aspreq_data.raw_imei_md5);
            MDString(aspreq_data.raw_imei_md5, aspreq_data.raw_imei);
            CDEBUG_LOG("raw_imei[%s] != null, raw_imei_md5[%s]=MD5(raw_imei)",
                    aspreq_data.raw_imei, aspreq_data.raw_imei_md5);
        }

        // 如果有raw_oaid, 但无raw_oaid_md5, 可以用MD5(raw_oaid)->raw_oaid_md5
        if (aspreq_data.raw_oaid[0] != '\0' && aspreq_data.raw_oaid_md5[0] == '\0') {
            CDEBUG_LOG("raw_oaid_md5[%s] = null", aspreq_data.raw_oaid_md5);
            MDString(aspreq_data.raw_oaid_md5, aspreq_data.raw_oaid);
            CDEBUG_LOG("raw_oaid[%s] != null, raw_oaid_md5[%s]=MD5(raw_oaid)",
                    aspreq_data.raw_oaid, aspreq_data.raw_oaid_md5);
        }
    }

    if (g_switches_on(parse_device_id_is_use_oaid)) {
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID && aspreq_data.device_id[0] != '\0') {
            if (get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_IS_USE_OAID,
                    aspreq_data.device_id_is_use_oaid, sizeof(aspreq_data.device_id_is_use_oaid))) {
                CDEBUG_LOG("aspreq_data.device_id_is_use_oaid =%s from general_trans_data",
                    aspreq_data.device_id_is_use_oaid);
            }
            if (strcmp(aspreq_data.device_id_is_use_oaid, "true") == 0) {
                TD(q_ctx).pa_is_use_oaid = true;
                CDEBUG_LOG("device_id_is_use_oaid[%s] and pa_is_use_oaid[%d]",
                    aspreq_data.device_id_is_use_oaid, TD(q_ctx).pa_is_use_oaid);
            }
        }
    }

    return 0;
}

int ReqProcessModule::parse_shoubai_device_id(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // parse device_id2
    if (g_switches_on(device_id2)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID2,
                    aspreq_data.device_id2, sizeof(aspreq_data.device_id2))) {
            CDEBUG_LOG("aspreq_data.device_id2 =%s from general_trans_data",
                    aspreq_data.device_id2);
        }
    }

    // shoubai device_id
    if (get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID,
                aspreq_data.device_id, sizeof(aspreq_data.device_id))) {
        CDEBUG_LOG("aspreq_data.device_id =%s from general_trans_data",
                aspreq_data.device_id);
        //剔除默认值
        ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d",
            MOD_NAME, ubmonitor::DEVICE_TYPE_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);

        if (strlen(aspreq_data.device_id) > 0
                && aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            aspreq_data.client_idfa.assign("idfa_");
            aspreq_data.client_idfa.append(aspreq_data.device_id);
        }
    }
    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);

        char encrypt_type[NORMAL_BUFFER_LEN];
        snprintf(encrypt_type, NORMAL_BUFFER_LEN, "%u", cm::Mobile::MobileID::PLAIN);
        get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID_ENCRYPT_TYPE,
                encrypt_type, NORMAL_BUFFER_LEN);
        if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::MD5) {
            add_req_id->set_id_type(DUMP_DEVICE_ID_MD5);
        } else if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::PLAIN) {
            add_req_id->set_id_type(DUMP_DEVICE_ID);
        }

        char dump_device_id[NORMAL_BUFFER_LEN];
        get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_ID,
                dump_device_id, NORMAL_BUFFER_LEN);
        add_req_id->set_id_value(dump_device_id);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    std::string get_imei_from_cuid_srcids = PD()->global_params_conf->get_imei_from_cuid_srcids();
    if (is_src_in_config(get_imei_from_cuid_srcids, src_id)
            && strlen(aspreq_data.device_id) <= 1 
            && aspreq_data.os_id == MOB_OS_ID_ANDROID
            && strlen(aspreq_data.mob_cuid) > 10) {
        std::vector<std::string> mob_cuid_vector;
        boost::split(mob_cuid_vector, aspreq_data.mob_cuid, boost::is_any_of("|"));
        if (mob_cuid_vector.size() == 2 && mob_cuid_vector[1] != "0") {
            std::reverse(mob_cuid_vector[1].begin(), mob_cuid_vector[1].end());
            snprintf(aspreq_data.device_id, sizeof(aspreq_data.device_id), "%s", mob_cuid_vector[1].c_str());
            CDEBUG_LOG("get device_id[%s] from cuid[%s]", aspreq_data.device_id, aspreq_data.mob_cuid);
        }
    }
    if (aspreq_data.client_idfa.empty()) {
        ubmonitor::add_monitor_item(0, "%s.%s.HHTAGSsrcid.%d",
                MOD_NAME, ubmonitor::DEVICE_TYPE_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);

        aspreq_data.client_idfa.assign("none");
    }
    return 0;
}

char MEDIA_SECOND_CPM_CALI[] = "media_second_cpm_cali";
int ReqProcessModule::parse_client_idfa(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char client_idfa_buf[MAX_CLIENT_IDFA_LEN] = {0};
    // tieba idfa
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CLIENT_IDFA,
                client_idfa_buf, sizeof(client_idfa_buf))) {
        CDEBUG_LOG("aspreq get client_idfa_buf=%s from general_trans_data", client_idfa_buf);
        if (strlen(client_idfa_buf) > 0) {
            aspreq_data.client_idfa.assign("idfa_");
            aspreq_data.client_idfa.append(client_idfa_buf);
        }
    }
    if (aspreq_data.client_idfa.empty()) {
        aspreq_data.client_idfa.assign("none");
    }
    return 0;
}

int ReqProcessModule::parse_competition_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    uint32_t src_id = aspreq_data.src_id[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;

    
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (g_switches_on(bes_mvp_trade_new)) {
        tmp_buf[0] = '\0';
        if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_SECOND_CPM,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.compet_second_cpm);
            CDEBUG_LOG("compet_second_cpm[%u] from general_trans_data", aspreq_data.compet_second_cpm);

            std::tuple<uint32_t, const char*> keys[] = {
                {src_id, app_sid},
                {0, app_sid},
            };

            // 部分媒体回传的竞胜二价存在单位对不齐的情况，在这里进行归一化调控
            MediaSecondCpmCali::seek_any(keys, [&](const auto* item) {
                if (item->ratio() > 1e-6) {
                    aspreq_data.compet_second_cpm = aspreq_data.compet_second_cpm * 
                        item->ratio() + item->delta();
                    return true;
                }
                return false;
            });

            CDEBUG_LOG("after cali, compet_second_cpm[%u] from general_trans_data", 
                    aspreq_data.compet_second_cpm);
        }
    }
    
    if (g_switches_on(bes_change_winlose_source) && aspreq_data.compet_log == 1) {
        CDEBUG_LOG("compet_ecpm[%llu] and compet_dsp[%u] already get from bes_win_lose "
                "and set compet_log[%u].", aspreq_data.compet_ecpm, aspreq_data.compet_dsp,
                aspreq_data.compet_log);
        return 0;
    }

    if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_DSP,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.compet_dsp);
        CDEBUG_LOG("compet_dsp[%u] from general_trans_data", aspreq_data.compet_dsp);
    }

    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_ECPM,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        //convert_to_uint64(tmp_buf, &aspreq_data.compet_ecpm); //该函数不兼容小数
        char* endptr = NULL;
        aspreq_data.compet_ecpm = strtoul(tmp_buf, &endptr, 10);
        CDEBUG_LOG("compet_ecpm[%llu] from general_trans_data", aspreq_data.compet_ecpm);
    }

    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_TYPE,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.compet_type);
        CDEBUG_LOG("compet_type[%u] from general_trans_data", aspreq_data.compet_type);
    }

    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_STATUS,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.compet_status);
        CDEBUG_LOG("compet_status[%u] from general_trans_data", aspreq_data.compet_status);
    }

    if (g_switches_on(parse_competition_info_supplement)) {
        tmp_buf[0] = '\0';
        if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_BRAND,
                tmp_buf, NORMAL_BUFFER_LEN)) {
            aspreq_data.compet_brand.assign(tmp_buf);
            CDEBUG_LOG("compet_brand[%s] from general_trans_data", aspreq_data.compet_brand.c_str());
        }  

        tmp_buf[0] = '\0';
        if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_TITLE,
                tmp_buf, NORMAL_BUFFER_LEN)) {
            aspreq_data.compet_title.assign(tmp_buf);
            CDEBUG_LOG("compet_title[%s] from general_trans_data", aspreq_data.compet_title.c_str());
        } 
    }

    return 0;
}

int ReqProcessModule::parse_mobads_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN_MOBADS] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, MOBADS_ST,
                tmp_buf, NORMAL_BUFFER_LEN_MOBADS)) {
        if ((tmp_buf != NULL) && (tmp_buf[0] != '\0')) {
            try {
                for (base::StringSplitter s(tmp_buf, ';'); s; ++s) {
                    std::string tmp_info(s.field(), s.length());
                    aspreq_data.mobads_info_vec.emplace_back(tmp_info);
                }
            } catch (const std::exception &cre) {
                CWARNING_LOG("std except msg:%s", cre.what());
                return -1;
            } catch (...) {
                CWARNING_LOG("other except");
                return -1;
            }
            CDEBUG_LOG("mobads_info_size[%u] from general_trans_data", aspreq_data.mobads_info_vec.size());
        }
    }

    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, COMPET_ST,
                tmp_buf, NORMAL_BUFFER_LEN_MOBADS)) {
        if ((tmp_buf != NULL) && (tmp_buf[0] != '\0')) {
            try {
                for (base::StringSplitter s(tmp_buf, ';'); s; ++s) {
                    std::string tmp_info(s.field(), s.length());
                    aspreq_data.compet_info_vec.emplace_back(tmp_info);
                }
            } catch (const std::exception &cre) {
                CWARNING_LOG("std except msg:%s", cre.what());
                return -1;
            } catch (...) {
                CWARNING_LOG("other except");
                return -1;
            }
            CDEBUG_LOG("compet_info_size[%u] from general_trans_data", aspreq_data.compet_info_vec.size());
        }
    }

    if g_switches_on(parse_persuit_info) {
        if(!aspreq_data.mobads_info_vec.empty()) {
            for (std::vector<std::string>::iterator it = aspreq_data.mobads_info_vec.begin();
                    it != aspreq_data.mobads_info_vec.end(); it++) {
                pursuit_mobads_info_t pursuit_mobads_info;
                std::vector<std::string> mobads_info;
                int err = str_to_str_array(*it, ',', mobads_info);
                if (err == -1) {
                    CDEBUG_LOG("str_to_str_array failed");
                } else {
                    if (mobads_info.size() == 5){
                        try {
                            pursuit_mobads_info.mobads_pkg_name = mobads_info[0];
                            pursuit_mobads_info.mobads_searchid = mobads_info[1];
                            pursuit_mobads_info.mobads_ideaid = boost::lexical_cast<uint64_t>(mobads_info[2]);
                            pursuit_mobads_info.mobads_timestamp = boost::lexical_cast<uint64_t>(mobads_info[3]);
                            // mobads_status only fetch last 3 substr
                            std::string mobads_status = mobads_info[4];
                            if (mobads_status.length() < 3) {
                                continue;
                            }
                            mobads_status = mobads_status.substr(mobads_status.length() - 3);
                            pursuit_mobads_info.mobads_status = mobads_status;
                            aspreq_data.pursuit_mobads_vec.emplace_back(pursuit_mobads_info);
                        } catch (const boost::bad_lexical_cast &e) {
                            CDEBUG_LOG("exception:%s", e.what());
                            continue;
                        }
                    } else {
                        CDEBUG_LOG("mobads_info's size not equal 5.");
                    }
                }
            }
            CDEBUG_LOG("pursuit_mobads_vec size is[%lu]", aspreq_data.pursuit_mobads_vec.size());
        }

        if(!aspreq_data.compet_info_vec.empty()) {
            for (std::vector<std::string>::iterator it = aspreq_data.compet_info_vec.begin();
                    it != aspreq_data.compet_info_vec.end(); it++) {
                pursuit_compet_info_t pursuit_compet_info;
                std::vector<std::string> compet_info;
                int err = str_to_str_array(*it, ',', compet_info);
                if (err == -1) {
                    CDEBUG_LOG("str_to_str_array failed");
                } else {
                    if (compet_info.size() == 4){
                        try {
                            pursuit_compet_info.compet_pkg_name = compet_info[0];
                            pursuit_compet_info.compet_timestamp = boost::lexical_cast<uint64_t>(compet_info[1]);
                            pursuit_compet_info.compet_is_install = boost::lexical_cast<int32_t>(compet_info[2]);
                            pursuit_compet_info.compet_dsp = boost::lexical_cast<int32_t>(compet_info[3]);
                            aspreq_data.pursuit_compet_vec.emplace_back(pursuit_compet_info);
                        } catch (const boost::bad_lexical_cast &e) {
                            CDEBUG_LOG("exception:%s", e.what());
                            continue;
                        }
                    } else {
                        CDEBUG_LOG("compet_info's size not equal 4.");
                    }
                }
            }
            CDEBUG_LOG("pursuit_compet_vec size is[%lu]", aspreq_data.pursuit_compet_vec.size());
        }
    }
    return 0;
}

int ReqProcessModule::parse_sonar_trace_context(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    CHECK_WARNING_RETURN(asp_ui_req);

    try {
        if (asp_ui_req->has_sonar_context()) {
            unsigned int sonar_context_size = 0;
            const char* sonar_context_data_ptr =
                (const char*)(asp_ui_req->sonar_context(&sonar_context_size));
            if (sonar_context_data_ptr == NULL || sonar_context_size == 0) {
                CWARNING_LOG("parse sonar context failed");
                return -1;
            }
            if (!aspreq_data.sonar_context.ParseFromArray(sonar_context_data_ptr,
                        sonar_context_size)) {
                aspreq_data.sonar_context.Clear();
                CWARNING_LOG("parse sonar context failed");
                return -1;
            }
            CDEBUG_LOG("sonar context:%s",
                    aspreq_data.sonar_context.DebugString().c_str());
        }
    } AS_EXCEPT_CATCH(-1)
    return 0;
}

int ReqProcessModule::parse_ori_fc_ratio(im::remix::QueryContext* q_ctx) {
    
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ORI_FC_RATIO,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_float(tmp_buf, &aspreq_data.ori_fc_ratio);
        CDEBUG_LOG("ori_fc_ratio[%.6f] from general_trans_data", aspreq_data.ori_fc_ratio);
    }

    if (g_switches_on(parse_adx_ee_fc_label)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, EE_FC_LABEL,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.ee_fc_label);
            CDEBUG_LOG("ee_fc_label[%u] from general_trans_data", aspreq_data.ee_fc_label);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, EE_RATIO,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_float(tmp_buf, &aspreq_data.ee_ratio);
            CDEBUG_LOG("ee_ratio[%.6f] from general_trans_data", aspreq_data.ee_ratio);
        }
    }
    
    return 0;
}


void ReqProcessModule::parse_user_refresh_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, REFRESH_STATE,
            aspreq_data.refresh_state, sizeof(aspreq_data.refresh_state));
    get_general_trans_value(aspreq_data.general_trans_value_map, REFRESH_COUNT,
            aspreq_data.refresh_count, sizeof(aspreq_data.refresh_count));
    if (g_switches_on(mincpm_adjust_by_refresh_count)) {
        get_general_trans_value(aspreq_data.general_trans_value_map, SESSION_REFRESH_NUM,
                aspreq_data.session_refresh_num, sizeof(aspreq_data.session_refresh_num));
    }
    get_general_trans_value(aspreq_data.general_trans_value_map, REFRESH_REQ_NUM,
            aspreq_data.refresh_req_num, sizeof(aspreq_data.refresh_req_num));
    if (aspreq_data.refresh_state[0] == 0) {
        snprintf(aspreq_data.refresh_state, sizeof(aspreq_data.refresh_state),
                "%s", "-");
    }
    if (aspreq_data.refresh_count[0] == 0) {
        snprintf(aspreq_data.refresh_count, sizeof(aspreq_data.refresh_count),
                "%s", "-");
    }
    if (g_switches_on(mincpm_adjust_by_refresh_count)) {
        if (aspreq_data.session_refresh_num[0] == 0) {
            snprintf(aspreq_data.session_refresh_num, sizeof(aspreq_data.session_refresh_num),
                    "%s", "-");
        }
    }
    if (aspreq_data.refresh_req_num[0] == 0) {
        snprintf(aspreq_data.refresh_req_num, sizeof(aspreq_data.refresh_req_num), "%s", "-");
        CDEBUG_LOG("refresh_req_num[%s]", aspreq_data.refresh_req_num);
    }
    CDEBUG_LOG("refresh_state[%s] refresh_count[%s]",
            aspreq_data.refresh_state, aspreq_data.refresh_count);
    CDEBUG_LOG("session_refresh_num[%s]", aspreq_data.session_refresh_num);
}

void ReqProcessModule::parse_user_refresh_ceiling_state(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    // 一期先通过刷新方式映射的方式(在指定刷新方式列表中就是吸顶态)，得到吸顶状态（存在一定diff）
    // 后续通过上游透传的方式得到准确的吸顶状态
    std::string ceiling_refresh_state_list = PD()->global_params_conf->ceiling_refresh_state_list();
    if (is_string_in_config(ceiling_refresh_state_list, aspreq_data.refresh_state)) {
        aspreq_data.refresh_ceiling_state = true;
    }
    CDEBUG_LOG("ceiling_refresh_state_list[%s] refresh_state[%s] ceiling_state[%d]", 
            ceiling_refresh_state_list.c_str(), aspreq_data.refresh_state, aspreq_data.refresh_ceiling_state);
}
 
void ReqProcessModule::parse_liveroom_showlist(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    char showlist[SHOWLIST_MAX_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, 
                LIVEROOM_SHOWLIST, showlist, sizeof(showlist))) {
        try {
            ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
            bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(showlist);
            if (ivar.is_null()) {
                CDEBUG_LOG("showlist is null");
                return;
            }
         
            bsl::var::IVar& pv_ivar = ivar[LIVEROOM_SHOWLIST_KEY];
            for (uint32_t pv_index = 0; pv_index < pv_ivar.size(); ++pv_index) {
                bsl::var::IVar& room_ivar = pv_ivar[pv_index][LIVEROOM_SHOWLIST_ROOMID];
                if (room_ivar.is_null()) {
                    continue;
                }
                uint64_t roomid = room_ivar.to_uint64();
                bsl::var::IVar& uid_ivar = pv_ivar[pv_index][LIVEROOM_SHOWLIST_UID];
                if (uid_ivar.is_null()) {
                    continue;
                }
                
                uint64_t uid = uid_ivar.to_uint64();
                bsl::var::IVar& tm_ivar = pv_ivar[pv_index][LIVEROOM_SHOWLIST_TS];
                if (tm_ivar.is_null()) {
                    continue;
                }

                uint64_t ts = tm_ivar.to_uint64();
                aspreq_data.uid2ts[uid] = ts;
                aspreq_data.room2ts[roomid] = ts;
                CDEBUG_LOG("add liveroom showlist[%lu|%lu|%lu]. ",
                        uid, roomid, ts);
            }
        } catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
        } catch (...) {
            CWARNING_LOG("process liveroom data fail for sth except happened");
        }
    }

    CDEBUG_LOG("liveroom_showlist. size[%d|%d]. ", 
            aspreq_data.uid2ts.size(), aspreq_data.room2ts.size());
}
 
void ReqProcessModule::parse_iqiyi_url_sign_filter(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    if (NULL == q_ctx) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();

    std::set<uint64_t>& iqiyi_url_sign_freq_control_set = curr_ctx->get_iqiyi_url_sign_freq_control_set();

    if (!get_general_trans_list(aspreq_data.general_trans_list_map,
        BLOCKED_CREATIVE_IDS_FILTER, general_trans_list)) {
        CDEBUG_LOG("BLOCKED_CREATIVE_IDS_FILTER not found in general_trans_list_map");
        return;
    }
    for (int idx = 0; idx < general_trans_list.size(); ++idx) {
        const im::trans_data::Pair& pair = general_trans_list[idx];
        uint64_t url_sign = 0;
        CDEBUG_LOG("BLOCKED_CREATIVE_IDS_FILTER data:[%s]", pair.value().c_str());
        convert_to_uint64(pair.value().c_str(), &(url_sign));
        //url_sign = std::strtoull(pair.value().c_str(), NULL, 0); 
        CDEBUG_LOG("aspreq get iqiyi url sign:[%lu]", url_sign);
        iqiyi_url_sign_freq_control_set.insert(url_sign);
    }
}


char SESSION_ADS_ID_TO_USER_ID_DICT[] = "session_ads_id_to_user_id_dict";
void ReqProcessModule::parse_blocked_ads_ids_filter(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    if (NULL == q_ctx) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();

    std::set<uint64_t>& userid_freq_control_set = curr_ctx->get_userid_freq_control_set();

    if (!get_general_trans_list(aspreq_data.general_trans_list_map,
        BLOCKED_ADS_IDS_FILTER, general_trans_list)) {
        CDEBUG_LOG("BLOCKED_ADS_IDS_FILTER not found in general_trans_list_map");
        return;
    }
    for (int idx = 0; idx < general_trans_list.size(); ++idx) {
        const im::trans_data::Pair& pair = general_trans_list[idx];
        uint32_t ads_id = 0;
        convert_to_uint32(pair.value().c_str(), &(ads_id));
        CDEBUG_LOG("aspreq get blocked ads id:[%u]", ads_id);
        if (0 == ads_id) {
            continue;
        }
            // get userid by dict
        const feed::feedas::new_dict::z::SessionAdsIdToUserIdDict::V* ads_to_user_ptr = NULL;
        if ((ads_to_user_ptr = SessionAdsIdToUserIdDict::seek(ads_id)) == NULL) {
            CDEBUG_LOG("blocked ads id %u not find in dict", ads_id); 
            continue;
        }
        for (int i=0; i < ads_to_user_ptr->user_id_size(); i++) {
            uint64_t user_id = ads_to_user_ptr->user_id(i);
            userid_freq_control_set.insert(user_id);
            CDEBUG_LOG("aspreq get blocked ads id %u to user id %u", ads_id, user_id); 
        }
    }
}

void ReqProcessModule::parse_iqiyi_data(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    if (NULL == q_ctx) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
    char iqiyi_video_data[10 * NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, IQIYI_VIDEO_DATA,
                iqiyi_video_data, 10 * NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("iqiyi video data:%s", iqiyi_video_data);
        // parse for iqiyi data json
        try {
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(iqiyi_video_data);
            if (ivar.is_null()) {
                CDEBUG_LOG("iqiyi video is null");
                return;
            }
            if (!ivar["album_id"].is_null()) {
                aspreq_data.iqiyi_album_id = ivar["album_id"].to_uint64();
                CDEBUG_LOG("iqiyi video album_id:%lu", aspreq_data.iqiyi_album_id);   
            }
            if (!ivar["channel_id"].is_null()) {
                aspreq_data.iqiyi_channel_id = ivar["channel_id"].to_uint64();
                CDEBUG_LOG("iqiyi video channel_id:%lu", aspreq_data.iqiyi_channel_id);
            }
            if (!ivar["len"].is_null()) {
                aspreq_data.iqiyi_video_len = ivar["len"].to_uint64();
                CDEBUG_LOG("iqiyi video video_len:%lu", aspreq_data.iqiyi_video_len);
            }
        } catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
            CWARNING_LOG("process iqiyi video data fail.");
        } catch (...) {
            CWARNING_LOG("process iqiyi video data fail for sth except happened");
        }
  
    } else {
        CDEBUG_LOG("iqiyi video dat can not be found");
    }
}

void ReqProcessModule::parse_mt_filter(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();
    if (g_switches_on(component_mt) &&
            get_general_trans_list(aspreq_data.general_trans_list_map,
                MT_FILTER_NEW, general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            const std::string& mt_str = pair.value();
            if (!mt_str.empty() && 
                (!g_switches_on(remove_prog_mt_black_list) || !is_contain_prog_mt(mt_str))) {
                aspreq_data.mt_filter_list_new.emplace_back(mt_str);
                CDEBUG_LOG("aspreq get real component mt filter id:[%s]",
                        mt_str.c_str());
            }
        }
    }
}

//阅后推橱窗解析触发橱窗的点击广告信息
int ReqProcessModule::parse_clicked_adv_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    int src_id = aspreq_data.src_id[0];
    char tmp_buff[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map,
                CLICKED_ADV_INFO, tmp_buff, NORMAL_BUFFER_LEN)) {

        if (tmp_buff[0] == '\0') {
            return -1;  
        }
        CDEBUG_LOG("parse clicked_adv info[%s]", tmp_buff);
        try {
            ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
            if (NULL == curr_ctx) {
                return -1;
            }
            bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
            if (NULL == p_resource_pool) {
                return -1;
            }
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& json_dict = jd.deserialize(tmp_buff);
            if (json_dict.is_null()) {
                return -1;        
            }
            if (!json_dict["title"].is_null()) {
                snprintf(aspreq_data.clicked_adv_title, FEED_MAX_QUERY_LEN,
                    "%s", json_dict["title"].to_string().c_str());
                CDEBUG_LOG("aspreq get clicked_adv_title[%s]", aspreq_data.clicked_adv_title);
            }
            
        } catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
            return -1;
        } catch (...) {
            CWARNING_LOG("process json[%s] fail for sth except happened", tmp_buff);
            return -1;
        }
    }
    
    std::string clicked_adv_title_to_query_srcid = PD()->global_params_conf->clicked_adv_title_to_query_srcids();    
    if (is_src_in_config(clicked_adv_title_to_query_srcid, src_id)) {
        snprintf(aspreq_data.befor_minning_original_query, FEED_MAX_QUERY_LEN,
                     "%s", aspreq_data.clicked_adv_title);
        CDEBUG_LOG("src_id[%u] set clicked_adv_title to befor_minning_original_query[%s]", src_id, aspreq_data.befor_minning_original_query);
    }
    return 0;
}

//query trade list 混排下发的行业id列表
void ReqProcessModule::parse_query_trade_list(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();
    if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                QUERY_TRADE_LIST, general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            uint32_t trade_id = 0;
            convert_to_uint32(pair.value().c_str(), &(trade_id));
            if (trade_id != 0) {
                aspreq_data.query_trade_list.push_back(trade_id);
                CDEBUG_LOG("aspreq get real query trade_id id:[%u]", trade_id);
            }
        }
    }
}

void ReqProcessModule::parse_mt_whitelist(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();
    if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                MT_WHITELIST_FILTER, general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            uint32_t mt_id = 0;
            convert_to_uint32(pair.value().c_str(), &(mt_id));
            if (mt_id != 0) {
                aspreq_data.mt_whitelist.push_back(mt_id);
                CDEBUG_LOG("aspreq get real mt whitelist id:[%u]", mt_id);
            }
        }
    }
    general_trans_list.clear();
    if (g_switches_on(component_mt) && 
            get_general_trans_list(aspreq_data.general_trans_list_map, 
                MT_WHITELIST_FILTER_NEW, general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            const std::string& mt_str = pair.value();
            if (!mt_str.empty()) {
                aspreq_data.mt_whitelist_new.push_back(mt_str);
                CDEBUG_LOG("aspreq get real component mt whitelist id:[%s]",
                        mt_str.c_str());
            }
        }
    }
}

// 计算版本号是否命中前缀
bool ReqProcessModule::hit_os_version_prefix(std::string os_version, std::string os_version_prefix) {
    bool hit_prefix = false;
    base::StringSplitter prefix(os_version_prefix.c_str(), ',');
    while (prefix) {
        std::string cur_prefix(prefix.field(), prefix.length());
        if (os_version.compare(0, cur_prefix.size(), cur_prefix) == 0) {
            hit_prefix = true;
            CDEBUG_LOG("cur_prefix[%s] hit os_version_prefix[%s]", 
                    cur_prefix.c_str(), os_version_prefix.c_str());
            break;
        }
        ++prefix;
    }
    return hit_prefix;
}

void ReqProcessModule::parse_os_version_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string os_version_prefix = PD()->global_params_conf->os_version_prefix();
    std::string os_version = aspreq_data.android_version;
    CDEBUG_LOG("os_version is [%s]", os_version.c_str());
    // 12.2.3
    boost::regex ver_reg("^[0-9]+(\\.[0-9]+){0,2}$");
    bool match_flag = boost::regex_match(os_version, ver_reg);
    std::string ov_str;
    if (match_flag) {
        // 直接匹配
        ov_str = os_version;
        CDEBUG_LOG("hit direct match ov_str[%s]", ov_str.c_str());
    } else if (hit_os_version_prefix(os_version, os_version_prefix)) {
        // iOS 或 Android 或 android 开头 split 空格第二位
        base::StringSplitter os_ver_iter(os_version.c_str(), ' ');
        os_ver_iter++;
        if (os_ver_iter != NULL) {
            std::string os_ver(os_ver_iter.field(), os_ver_iter.length());
            ov_str = os_ver;
            CDEBUG_LOG("hit split space ov_str[%s]", ov_str.c_str());
        }
    } else if (os_version.find("_") != std::string::npos) {
        // 存在 "_" split _第二位
        base::StringSplitter os_ver_iter(os_version.c_str(), '_');
        os_ver_iter++;
        if (os_ver_iter != NULL) {
            std::string os_ver(os_ver_iter.field(), os_ver_iter.length());
            ov_str = os_ver;
            CDEBUG_LOG("hit split _ ov_str[%s]", ov_str.c_str());
        }
        // ov 再次与版本校验
        match_flag = boost::regex_match(ov_str, ver_reg);
        if (!match_flag) {
            // 如果不匹配进行 _12.4
            boost::regex fnl_reg("_([0-9\\.]+)[^0-9]");
            boost::smatch os_ver_match;
            bool ver_matched = boost::regex_search(os_version, os_ver_match, fnl_reg);
            if (ver_matched && os_ver_match.size() >= 2) {
                ov_str = os_ver_match[1];
                CDEBUG_LOG("hit _x regex ov_str[%s]", ov_str.c_str());
            }
        }
    }
    
    // ov 最后与版本校验
    match_flag = boost::regex_match(ov_str, ver_reg);
    if (!match_flag) {
        ov_str = "-";
    }
    TD(q_ctx)._os_version = ov_str;
    CDEBUG_LOG("finally ov_str[%s]", TD(q_ctx)._os_version.c_str());
}

void ReqProcessModule::parse_shoubai_coordinate(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char shoubai_longitude[NORMAL_BUFFER_LEN] = {0};
    char shoubai_latitude[NORMAL_BUFFER_LEN] = {0}; 
    char shoubai_coordinate_type[NORMAL_BUFFER_LEN] = {};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SHOUBAI_LONGITUDE,
                shoubai_longitude, NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("shoubai coordinate longitude: %s", shoubai_longitude);
        convert_to_float(shoubai_longitude, &(aspreq_data.shoubai_longitude));
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SHOUBAI_LATITUDE,
                shoubai_latitude, NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("shoubai coordinate latitude: %s", shoubai_latitude);
        convert_to_float(shoubai_latitude, &(aspreq_data.shoubai_latitude));
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SHOUBAI_COORDINATE_TYPE,
                shoubai_coordinate_type, NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("shoubai coordinate type: %s", shoubai_coordinate_type);
        if (strcmp(shoubai_coordinate_type, COORDINATE_TYPE_BD_09) == 0) {
            aspreq_data.coordinate_type = cm::Geo_Coordinate_Standard_BD_09_LL;
        } else if (strcmp(shoubai_coordinate_type, COORDINATE_TYPE_WGS_84) == 0) {
            aspreq_data.coordinate_type = cm::Geo_Coordinate_Standard_WGS_84;
        } else {
            aspreq_data.coordinate_type = cm::Geo_Coordinate_Standard_WGS_84;
        }
    }
    // feedas从上游获取用户坐标时, 若采用经纬度表示法, 则经度和纬度需要交换
    if (aspreq_data.coordinate_type == cm::Geo_Coordinate_Standard_WGS_84) {
        CDEBUG_LOG("coordinate_type: %d, before longitude and latitude exchange, "
                "longitude: %f, latitude: %f", aspreq_data.coordinate_type,
                aspreq_data.shoubai_longitude, aspreq_data.shoubai_latitude);
        float shoubai_longitude_latitude_swap = aspreq_data.shoubai_longitude;
        aspreq_data.shoubai_longitude = aspreq_data.shoubai_latitude;
        aspreq_data.shoubai_latitude = shoubai_longitude_latitude_swap;
        CDEBUG_LOG("coordinate_type: %d, after longitude and latitude exchange, "
                "longitude: %f, latitude: %f", aspreq_data.coordinate_type,
                aspreq_data.shoubai_longitude, aspreq_data.shoubai_latitude);
    }

    CDEBUG_LOG("shoubai coordinate info --> longitude[%.5f], latitude[%.5f], coordinate_type[%d]",
               aspreq_data.shoubai_longitude,
               aspreq_data.shoubai_latitude,
               aspreq_data.coordinate_type);
}

void ReqProcessModule::parse_deeplink_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY) || (FLAGS_enable_geed && g_switches_on(enable_geed)
                && 0 == aspreq_data.general_trans_data.data_type().compare(TIEBA_GENERAL_KEY))) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, APP_PKG_NAME,
                aspreq_data.app_pkg_name, sizeof(aspreq_data.app_pkg_name));
        get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_VERSION,
                aspreq_data.android_version, sizeof(aspreq_data.android_version));
        get_general_trans_value(aspreq_data.general_trans_value_map, APP_VERSION,
                aspreq_data.app_version, sizeof(aspreq_data.app_version));
    }
    CDEBUG_LOG("pa deeplink info --> app_pkg_name[%s], android_version[%s], app_version[%s]",
            aspreq_data.app_pkg_name, aspreq_data.android_version, aspreq_data.app_version);

    if (g_switches_on(parse_app_ver)
            && 0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        get_general_trans_value(aspreq_data.general_trans_value_map, APP_VER,
                aspreq_data.app_ver, sizeof(aspreq_data.app_ver));
        CDEBUG_LOG("parse app_ver[%s]", aspreq_data.app_ver);
    }
}

void ReqProcessModule::parse_pa_content_page_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ARTICLE_ID_KEY,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.article_id);
            CDEBUG_LOG("aspreq get article id:[%lu]", aspreq_data.article_id);
        }
        char tmp_buf2[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, AUTHOR_ID_KEY,
                    tmp_buf2, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf2, &aspreq_data.author_id);
            CDEBUG_LOG("aspreq get author id:[%lu]", aspreq_data.author_id);
        }
        std::vector<im::trans_data::Pair> general_trans_list;
        general_trans_list.clear();
        if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                    PA_PRODUCT_LIST_KEY, general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                uint64_t product_id = 0;
                convert_to_uint64(pair.value().c_str(), &product_id);
                if (product_id != 0) {
                    aspreq_data.pa_product_list.push_back(product_id);
                    CDEBUG_LOG("aspreq get pa product id:[%lu]", product_id);
                }
            }
        }
    }
}

void ReqProcessModule::parse_mod_and_operator(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, MOBILE_MODEL_KEY,
                aspreq_data.mobile_model, sizeof(aspreq_data.mobile_model))) {
        CDEBUG_LOG("aspreq get mobile model:[%s]", aspreq_data.mobile_model);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, OPERATOR_TYPE_KEY,
                aspreq_data.operator_type, sizeof(aspreq_data.operator_type))) {
        CDEBUG_LOG("aspreq get operator type:[%s]", aspreq_data.operator_type);
    }
}

void ReqProcessModule::parse_app_deeplink(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buff[NORMAL_BUFFER_LEN] = {0};
    
    if (g_switches_on(fix_iad_ex)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_IAD_EX_KEY,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            if (parse_common_str_into_uint64_vector(tmp_buff, aspreq_data.iad_ex_list)) {
                CDEBUG_LOG("aspreq get real query iad_id id:[%u]", aspreq_data.iad_ex_list.size());
            }
        }
    
    } else {
        if (g_switches_on(add_iad_ex)) {
            std::vector<im::trans_data::Pair> general_trans_list;
            general_trans_list.clear();
            if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                        APP_IAD_EX_KEY, general_trans_list)) {
                for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                    const im::trans_data::Pair& pair = general_trans_list[pidx];
                    uint64_t iad_id = 0;
                    convert_to_uint64(pair.value().c_str(), &(iad_id));
                    aspreq_data.iad_ex_list.push_back(iad_id);
                    CDEBUG_LOG("aspreq get real query iad_id id:[%lu]", iad_id);
                }
            }
        }
    }

    if (g_switches_on(parse_iad_ex_effective)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_IAD_EX_EFFECTIVE_KEY,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            aspreq_data.iad_ex_effective = tmp_buff;
        }
    }

    // fix tieba xiutan iad_id, reuse close iad_id logic, but use only for tieba_src 
    std::string fix_xiutan_iad_id_srcids = PD()->global_params_conf->fix_xiutan_iad_id_srcids();
    int src_id = aspreq_data.src_id[0];
    if (is_src_in_config(fix_xiutan_iad_id_srcids, src_id)) {
        if (aspreq_data.iad_ex_list.size() > 0) {
            aspreq_data.iad_id = aspreq_data.iad_ex_list[0];
            CDEBUG_LOG("aspreq get real replace query iad_id id:[%lu]", aspreq_data.iad_id);
        }
    } else {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_IAD_KEY,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            if (g_switches_on(iad_id_fix)) {
                if (tmp_buff == NULL) {
                    CWARNING_LOG("tmp_buff[%p] is null", tmp_buff);
                } else if (strcmp(tmp_buff, NEGATIVEONE_TO_UINT64) == 0) {  //负数
                    CDEBUG_LOG("iad_id is negative number");
                    tmp_buff[0] = '\0'; // fix iad_id
                }
            }
            convert_to_uint64(tmp_buff, &aspreq_data.iad_id);
            CDEBUG_LOG("aspreq get app iad_id:[%lu]", aspreq_data.iad_id);
        }
    }
    if (g_switches_on(parse_app_deeplink_for_model)) {
        bool is_open = (aspreq_data.iad_id & 1);
        if (!is_open) {
            aspreq_data.iad_applist="-";
        } else { 
            aspreq_data.iad_applist.clear();
            std::vector<std::string> ios_appname_vec(64, "");
            std::vector<std::string> android_appname_vec(64, "");
            yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf; 
            for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
                const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
                uint32_t appbit = iad_app_conf.appbit(); 
                if (appbit < 64 && iad_app_conf.has_ios_appname()) {
                    ios_appname_vec[appbit] = iad_app_conf.ios_appname();
                }
                if (appbit < 64 && iad_app_conf.has_android_appname()) {
                    android_appname_vec[appbit] = iad_app_conf.android_appname();
                }
            }
            for (int i = 1; i < 64; ++i) {
                bool is_install = (aspreq_data.iad_id >> i) & 1;
                if (!is_install) {
                    continue;
                }
                if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                    if (ios_appname_vec[i].size() > 0) {
                        if (aspreq_data.iad_applist.size() > 0) {
                            aspreq_data.iad_applist.append("#");
                        }
                        aspreq_data.iad_applist.append(ios_appname_vec[i]);
                    }
                } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                    if (android_appname_vec[i].size() > 0) {
                        if (aspreq_data.iad_applist.size() > 0) {
                            aspreq_data.iad_applist.append("#");
                        }
                        aspreq_data.iad_applist.append(android_appname_vec[i]);
                    }
                }
            }
        } 
        CDEBUG_LOG("iad applist:[%s]", aspreq_data.iad_applist.c_str());
    }
    
    if (g_switches_on(parse_iadid_ex_for_besroiq_model)) {
        std::vector<uint64_t> tmp_iad_ex_list;
        if (aspreq_data.iad_ex_list.size() == 0){
            tmp_iad_ex_list.emplace_back(aspreq_data.iad_id);
        } else {
            tmp_iad_ex_list = aspreq_data.iad_ex_list;
        }
        int iad_ex_list_size = tmp_iad_ex_list.size();
        int vector_size = iad_ex_list_size * 64;
        std::vector<bool> iad_is_open_vec(iad_ex_list_size, false);
        for (int i = 0; i < iad_ex_list_size; ++i) {
            iad_is_open_vec[i] = ((tmp_iad_ex_list[i] & 1) == 1);
        }
        yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
        for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
            const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
            uint32_t appbit = iad_app_conf.appbit();
            if (appbit >= vector_size) {
                break;
            }
            uint64_t app_id = 0;
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE && iad_app_conf.has_ios_app_id()) {
                app_id = iad_app_conf.ios_app_id();
            } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID && iad_app_conf.has_android_app_id()) {
                app_id = iad_app_conf.android_app_id();
            } else {
                continue;
            }
            aspreq_data.iad_applist_appid_all.insert(app_id);

            int index_of_iad_ex = appbit / 64;
            int index_of_iad_bit = appbit % 64;
            bool is_install = ((tmp_iad_ex_list[index_of_iad_ex] >> index_of_iad_bit & 1) == 1);
            if (iad_is_open_vec[index_of_iad_ex] && is_install) {
                aspreq_data.iad_applist_appid.insert(app_id);
            }
        }
        CDEBUG_LOG("iad applist appid all size:[%d], iad applist appid :[%d]", aspreq_data.iad_applist_appid_all.size(),aspreq_data.iad_applist_appid.size());
    }

    ThreadData& td = TD(q_ctx);
    bool is_open = (aspreq_data.iad_id & 1);
    if (!is_open) {
        td.xiutan_app_name = "-";
        td.xiutan_app_trade = "-";
    } else { 
        td.xiutan_app_name.clear();
        td.xiutan_app_trade.clear();
        std::vector<std::string> ios_appname_vec(64, "");
        std::vector<std::string> android_appname_vec(64, "");
        std::vector<std::string> ios_apptrade_vec(64, "");
        std::vector<std::string> android_apptrade_vec(64, "");
        yacl::YaclConfPtr<IadAppTradeListConf>& iad_app_trade_list_conf = PD()->iad_app_trade_list_conf; 
        for (int i = 0; i < iad_app_trade_list_conf->iad_app_trade_conf_size(); ++i) {
            const IadAppTradeConf& iad_app_trade_conf = iad_app_trade_list_conf->iad_app_trade_conf(i);
            uint32_t appbit = iad_app_trade_conf.appbit(); 
            if (appbit < 64 && iad_app_trade_conf.has_ios_appname()) {
                ios_appname_vec[appbit] = iad_app_trade_conf.ios_appname();
            }
            if (appbit < 64 && iad_app_trade_conf.has_ios_apptrade()) {
                ios_apptrade_vec[appbit] = iad_app_trade_conf.ios_apptrade();
            }

            if (appbit < 64 && iad_app_trade_conf.has_android_appname()) {
                android_appname_vec[appbit] = iad_app_trade_conf.android_appname();
            }
            if (appbit < 64 && iad_app_trade_conf.has_android_apptrade()) {
                android_apptrade_vec[appbit] = iad_app_trade_conf.android_apptrade();
            }
        }

        for (int i = 1; i < 64; ++i) {
            bool is_install = (aspreq_data.iad_id >> i) & 1;
            if (!is_install) {
                continue;
            }
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                if (ios_appname_vec[i].size() > 0) {
                    if (td.xiutan_app_name.size() > 0) {
                        td.xiutan_app_name.append("#");
                    }
                    td.xiutan_app_name.append(ios_appname_vec[i]);
                }
                if (ios_apptrade_vec[i].size() > 0) {
                    if (td.xiutan_app_trade.size() > 0) {
                        td.xiutan_app_trade.append("#");
                    }
                    td.xiutan_app_trade.append(ios_apptrade_vec[i]);
                }
            
            } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                if (android_appname_vec[i].size() > 0) {
                    if (td.xiutan_app_name.size() > 0) {
                        td.xiutan_app_name.append("#");
                    }
                    td.xiutan_app_name.append(android_appname_vec[i]);
                }
                if (android_apptrade_vec[i].size() > 0) {
                    if (td.xiutan_app_trade.size() > 0) {
                        td.xiutan_app_trade.append("#");
                    }
                    td.xiutan_app_trade.append(android_apptrade_vec[i]);
                }
            }
        }
    }
    if (td.xiutan_app_name.size() <= 0) td.xiutan_app_name = "-";
    if (td.xiutan_app_trade.size() <= 0) td.xiutan_app_trade = "-";
    CDEBUG_LOG("parse_xiutan success: xiutan_app_name[%s], xiutan_app_trade[%s]", td.xiutan_app_name.c_str(), td.xiutan_app_trade.c_str());
}


void ReqProcessModule::parse_charge_monitor_field(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, CP_ID,
            aspreq_data.cp_id, sizeof(aspreq_data.cp_id));
    get_general_trans_value(aspreq_data.general_trans_value_map, PLACE_ID,
            aspreq_data.place_id, sizeof(aspreq_data.place_id));
    get_general_trans_value(aspreq_data.general_trans_value_map, CHANNEL_ID,
            aspreq_data.channel_id, sizeof(aspreq_data.channel_id));
    get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_ID_ENCRYPT_TYPE,
            aspreq_data.android_id_encrypt_type, sizeof(aspreq_data.android_id_encrypt_type));
    CDEBUG_LOG("get android_id_encrypt_type[%s]", aspreq_data.android_id_encrypt_type);
    if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_VERSION,
            aspreq_data.app_version, sizeof(aspreq_data.app_version))) {
        CDEBUG_LOG("get app_version[%s]", aspreq_data.app_version);
    }
    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
        add_req_id->set_stage(AS_ENTRY);

        char encrypt_type[NORMAL_BUFFER_LEN];
        snprintf(encrypt_type, NORMAL_BUFFER_LEN, "%u", cm::Mobile::MobileID::PLAIN);
        get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_ID_ENCRYPT_TYPE,
                encrypt_type, NORMAL_BUFFER_LEN);
        if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::MD5) {
            add_req_id->set_id_type(DUMP_ANDROID_ID_MD5);
        } else if (atoi((const char*)encrypt_type) == cm::Mobile::MobileID::PLAIN) {
            add_req_id->set_id_type(DUMP_ANDROID_ID);
        }

        char dump_android_id[NORMAL_BUFFER_LEN];
        get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_ID,
                dump_android_id, NORMAL_BUFFER_LEN);
        add_req_id->set_id_value(dump_android_id);
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_ID,
                aspreq_data.android_id, sizeof(aspreq_data.android_id))) {
        CDEBUG_LOG("get android_id[%s]", aspreq_data.android_id);
        if (strlen(aspreq_data.android_id) > 0) {
            MDString(aspreq_data.android_id_md5, aspreq_data.android_id);
            CDEBUG_LOG("android_id[%s] and its corresponding md5[%s]",
                    aspreq_data.android_id, aspreq_data.android_id_md5);
            if (strlen(aspreq_data.android_id_encrypt_type) > 0 &&
                    aspreq_data.android_id_encrypt_type[0] != '0') {
                snprintf(aspreq_data.android_id_md5, sizeof(aspreq_data.android_id_md5), "%s", aspreq_data.android_id);
                CDEBUG_LOG("android_id no need encrypt, android_id_md5 is[%s]", aspreq_data.android_id_md5);
            }
        }
        if (g_switches_on(android_id_encode) && strlen(aspreq_data.android_id) > 0) {
            if (!im_url_encode(aspreq_data.android_id_encode,
                        sizeof(aspreq_data.android_id_encode), aspreq_data.android_id)) {
                CWARNING_LOG("android_id[%s] im_url_encode fail", aspreq_data.android_id);
            }
        }
    }
    if (g_switches_on(add_bes_related_field)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ACCT,
                    aspreq_data.acct, sizeof(aspreq_data.acct))) {
            CDEBUG_LOG("get acct[%s]", aspreq_data.acct);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, DC_CUID,
                    aspreq_data.dc_cuid, sizeof(aspreq_data.dc_cuid))) {
            CDEBUG_LOG("get dc_cuid[%s]", aspreq_data.dc_cuid);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, DC_REQ_PKG,
                    aspreq_data.dc_req_pkg, sizeof(aspreq_data.dc_req_pkg))) {
            CDEBUG_LOG("get dc_req_pkg[%s]", aspreq_data.dc_req_pkg);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, DEV_TP,
                    aspreq_data.dev_tp, sizeof(aspreq_data.dev_tp))) {
            CDEBUG_LOG("get dev_tp[%s]", aspreq_data.dev_tp);
        }
        if (g_switches_on(update_xiaomi_deeplink_url)) {
            const string& xiaomi_device_list = PD()->global_params_conf->xiaomi_dev_type();
            std::string dev_tp = aspreq_data.dev_tp;
            for (base::StringSplitter s(xiaomi_device_list.c_str(), ','); s; ++s) {
                std::string dev(s.field(), s.length());
                if (dev_tp.find(dev.c_str()) != std::string::npos) {
                    TD(q_ctx)._use_xiaomi_mobile = true;
                    CDEBUG_LOG("find xiaomi dev[%s] in aspreq_data dev_tp[%s]",
                            dev.c_str(), dev_tp.c_str());
                    break;
                } else {
                    CDEBUG_LOG("no find dev[%s] in aspreq_data dev_tp[%s]",
                            dev.c_str(), dev_tp.c_str());
                }
            }
            CDEBUG_LOG("parse is xiaomi devicei[%d]", TD(q_ctx)._use_xiaomi_mobile);
        }
        if (g_switches_on(add_bes_field)) {
            if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_TRADE1,
                        aspreq_data.app_trade1, sizeof(aspreq_data.app_trade1))) {
                CDEBUG_LOG("get app_trade1[%s]", aspreq_data.app_trade1);
            }
            if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_TRADE2,
                        aspreq_data.app_trade2, sizeof(aspreq_data.app_trade2))) {
                CDEBUG_LOG("get app_trade2[%s]", aspreq_data.app_trade2);
            }
            if (get_general_trans_value(aspreq_data.general_trans_value_map, SITE_TRADE,
                        aspreq_data.site_trade, sizeof(aspreq_data.site_trade))) {
                CDEBUG_LOG("get site_trade[%s]", aspreq_data.site_trade);
            }
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SN,
                    aspreq_data.sn, sizeof(aspreq_data.sn))) {
            CDEBUG_LOG("get sn[%s]", aspreq_data.sn);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, PROD,
                    aspreq_data.prod, sizeof(aspreq_data.prod))) {
            CDEBUG_LOG("get prod[%s]", aspreq_data.prod);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, OS_ID_BES,
                    aspreq_data.os_id_bes, sizeof(aspreq_data.os_id_bes))) {
            CDEBUG_LOG("get os_id_bes[%s]", aspreq_data.os_id_bes);
        }
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ENCODED_UA_NEW,
                aspreq_data.encoded_ua_new, sizeof(aspreq_data.encoded_ua_new))) {
        CDEBUG_LOG("get encoded_ua_new[%s]", aspreq_data.encoded_ua_new);
    }

    if (g_switches_on(small_app_judge)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FRAMEWORK_VER,
                    aspreq_data.framework_ver, sizeof(aspreq_data.framework_ver))) {
            CDEBUG_LOG("get framework_ver[%s]", aspreq_data.framework_ver);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SWAN_GAME_VER,
                    aspreq_data.swan_game_ver, sizeof(aspreq_data.swan_game_ver))) {
            CDEBUG_LOG("get swan_game_ver[%s]", aspreq_data.swan_game_ver);
        }
        //从encoded_ua_new里取sdk_ver,从SP-engine里边获取,正则匹配
        std::string encoded_ua_new = aspreq_data.encoded_ua_new;
        CDEBUG_LOG("encoded_ua_new is [%s]", encoded_ua_new.c_str());
        boost::regex reg(".*SP-engine%2F(\\d+\\.\\d+\\.\\d+).*");
        boost::smatch sdk_ver_match;
        bool sdk_ver_matched = boost::regex_match(encoded_ua_new, sdk_ver_match, reg);
        CDEBUG_LOG("sdk_ver_match size is[%u] matched is[%d]", sdk_ver_match.size(), sdk_ver_matched);
        if (sdk_ver_matched && sdk_ver_match.size() == 2) {
            aspreq_data.sdk_ver = sdk_ver_match[1];
            CDEBUG_LOG("sdk_ver got from encoded_ua_new is[%s]", aspreq_data.sdk_ver.c_str());
        }
    }
    CDEBUG_LOG("charge log add field info --> cp_id[%s], place_id[%s], channel_id[%s]",
            aspreq_data.cp_id, aspreq_data.place_id, aspreq_data.channel_id);
}

void ReqProcessModule::parse_shoubai_news_content(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_TITLE,
                    aspreq_data.content_title, sizeof(aspreq_data.content_title))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.content_title);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_CATEGORY,
                    aspreq_data.news_category, sizeof(aspreq_data.news_category))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.news_category);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_SUB_CATEGORY,
                    aspreq_data.news_sub_category, sizeof(aspreq_data.news_sub_category))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.news_sub_category);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_ATTENTION,
                    aspreq_data.news_attention, sizeof(aspreq_data.news_attention))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.news_attention);
            try {
                ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                if (curr_ctx != NULL) {
                    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                    if (p_resource_pool != NULL) {
                        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                        bsl::var::IVar& json_dict = jd.deserialize(aspreq_data.news_attention);
                        if (json_dict.is_null()) {
                            CDEBUG_LOG("process page attention json[%s] fail for null json",
                                    aspreq_data.news_attention);
                        }
                        bsl::var::IVar::dict_iterator iter = json_dict.dict_begin();
                        aspreq_data.news_attention_list.clear();
                        for (; iter != json_dict.dict_end(); ++iter) {
                            bsl::string attention_tag = iter->key();
                            uint32_t attention_weight = iter->value().to_int32();
                        
                            news_attention_item attention_item;
                            snprintf(attention_item.item, FEED_MAX_QUERY_LEN, "%s", attention_tag.c_str());
                            attention_item.weight = attention_weight;
                            aspreq_data.news_attention_list.push_back(attention_item);
                            CDEBUG_LOG("attention tag[%s] weight[%u]", attention_item.item, attention_item.weight);
                        }
                    }
                }
            } catch (const bsl::Exception& cre) {
                CWARNING_LOG("except:%s", cre.what());
                CWARNING_LOG("except:%s", cre.stack());
                CWARNING_LOG("process page attention json[%s] fail.",
                        aspreq_data.news_attention);
            } catch (...) {
                CWARNING_LOG("process page attention json[%s] fail for sth except happened",
                        aspreq_data.news_attention);
            }
        }
    }
    CDEBUG_LOG("news title[%s], news category[%s], news sub category[%s], news attention[%s]",
            aspreq_data.content_title, aspreq_data.news_category, aspreq_data.news_sub_category,
            aspreq_data.news_attention);
}

void ReqProcessModule::parse_shoubai_video_content(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_TITLE,
                aspreq_data.video_title, sizeof(aspreq_data.video_title));
        get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_FIRST_LEVEL_TRADE,
                aspreq_data.video_first_level_trade, sizeof(aspreq_data.video_first_level_trade));
        get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_SECOND_LEVEL_TRADE,
                aspreq_data.video_second_level_trade, sizeof(aspreq_data.video_second_level_trade));
        char trans_buf[FEED_MAX_QUERY_LEN] = {0};
        TRANS_STR_TO_GBK(trans_buf, aspreq_data.video_title);
        TRANS_STR_TO_GBK(trans_buf, aspreq_data.video_first_level_trade);
        TRANS_STR_TO_GBK(trans_buf, aspreq_data.video_second_level_trade);
    }
    CDEBUG_LOG("video title[%s], video first level trade[%s], video second level trade[%s]",
            aspreq_data.video_title, aspreq_data.video_first_level_trade,
            aspreq_data.video_second_level_trade);
}

void ReqProcessModule::parse_shoubai_video_detailed_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_VID,
                aspreq_data.video_vid, sizeof(aspreq_data.video_vid));
        get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_TIME_LENGTH,
                aspreq_data.video_time_length, sizeof(aspreq_data.video_time_length));
    }
    CDEBUG_LOG("video vid[%s], video time length[%s]", aspreq_data.video_vid, aspreq_data.video_time_length);
}


void ReqProcessModule::parse_encourage_video_structured(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    std::string encourage_video_structured_srcids = 
        PD()->global_params_conf->encourage_video_structured_srcids();
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (is_src_in_config(encourage_video_structured_srcids, src_id)) {
        const feed::feedas::new_dict::z::EncourageVideoVerticalInfoDict::V* encourage_video_structured_info_res_ptr = NULL;
        ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
        if (NULL == cur_ctx) {
            return;
        }
        std::string encourage_in_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
        char app_sid[NORMAL_BUFFER_LEN] = {0};
        if (is_src_in_config(encourage_in_srcids, src_id)) {
            snprintf(app_sid, NORMAL_BUFFER_LEN, "%s", aspreq_data.app_sid);
        } else {
            snprintf(app_sid, NORMAL_BUFFER_LEN, "%s", aspreq_data.chargelog[0].app_sid);
        }
        CDEBUG_LOG("encourage_video_structured appsid[%s]", app_sid);
        std::vector<vertical_info_t> vertical_info_vector;
        if ((encourage_video_structured_info_res_ptr = EncourageVideoVerticalInfoDict::seek(app_sid)) != NULL) {
            CDEBUG_LOG("app_sid[%s] is found in encourage_video_structured_dict", app_sid);
            int num = encourage_video_structured_info_res_ptr->huichuan_game_query_info_size();
            for (int i=0; i < num; i++) {
                vertical_info_t vertical_info_t;
                vertical_info_t.query = encourage_video_structured_info_res_ptr->huichuan_game_query_info(i).query().c_str();
                vertical_info_t.query_sign = encourage_video_structured_info_res_ptr->huichuan_game_query_info(i).sign();
                vertical_info_t.branch = encourage_video_structured_info_res_ptr->huichuan_game_query_info(i).type();
                vertical_info_t.print();
                vertical_info_vector.push_back(vertical_info_t);
            }

            for (int i=0; i < vertical_info_vector.size(); i++) {
                cur_ctx->get_vertical_info_vec().push_back(vertical_info_vector[i]);
            }
        } else {
            CWARNING_LOG("app_sid[%s] is not found in encourage_video_structured_dict", app_sid);
        }
    }
}

int utf8_to_unicode(const char* utf8_str, char* unicode_str, uint32_t size)
{
    if (utf8_str == NULL || unicode_str == NULL) {
        return -1;
    }
    uint32_t utf8_strlen = strlen(utf8_str);
    if (utf8_strlen == 0) {
        return -1;
    }
    std::ostringstream ostr;
    for (uint32_t i = 0; i < utf8_strlen; ) {
        uint32_t unicode = 0;
        uint8_t first_byte = (uint8_t)utf8_str[i];
        uint8_t len = 
        (first_byte >> 7) == 0 ? 1 :
        (first_byte & 0xf0) == 0xf0 ? 4 :
        (first_byte & 0xe0) == 0xe0 ? 3 :
        (first_byte & 0xc0) == 0xc0 ? 2 : 0
        ;
        if (len == 0) {
            return 3;
        }
        unicode |= ((uint8_t)(first_byte << len) >> len);
        for (uint32_t j = i + 1; j < i + len; ++j) {
            if (j >= utf8_strlen) {
                return 1;
            }
            unicode <<= 6;
            unicode |= (utf8_str[j] & 0x3f);
        }      
        i += len;
        ostr << "\\u" << std::hex << unicode;
    }
    const std::string& ostr_str_tmp = ostr.str();
    const char* ostr_str = ostr_str_tmp.c_str();
    if (size < strlen(ostr_str)) {
        return 2;
    }
    snprintf(unicode_str, size, "%s", ostr_str);
    return 0;
}


void ReqProcessModule::parse_encourage_video(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char ios_idfa_md5[NORMAL_BUFFER_LEN] = {0};
        char android_imei_md5[NORMAL_BUFFER_LEN] = {0};
        char screen_direction[NORMAL_BUFFER_LEN] = {0};
        char screen_type[NORMAL_BUFFER_LEN] = {0};
        int src_id = aspreq_data.src_id[0];
        const std::string& screen_type_srcids = PD()->global_params_conf->screen_type_srcids();
        if (is_src_in_config(screen_type_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in screen_type_srcids[%s], upgrade switch", src_id, screen_type_srcids.c_str());
            if (get_general_trans_value(aspreq_data.general_trans_value_map, SCREEN_TYPE,
                    screen_type, NORMAL_BUFFER_LEN)) {
                CDEBUG_LOG("haokan shoubai set screen_type into screen_direction: [%s]", screen_type);
                // 0: vertical  1: horizontal
                if (strcmp(screen_type, "0") == 0 || strcmp(screen_type, "1") == 0) {
                    // here screen_type value set into screen_direction
                    convert_to_uint32(screen_type, &(aspreq_data.screen_direction));
                }
            }
        }
        else if (get_general_trans_value(aspreq_data.general_trans_value_map, SCREEN_DIRECTION,
                    screen_direction, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("encourage_video screen_direction: %s", screen_direction);
            convert_to_uint32(screen_direction, &(aspreq_data.screen_direction));
        }
        
        /**
         * 在接入激励视频的过程中,afd帮忙计算了两个字段imei_md5和idfa_md5，
         * afd现在要求把这两个字段的计算逻辑迁入feedas，让feedas收拢逻辑
         * add by hengleike,2019-06-17
         *
         * 1.afd的京川确认，只有device_id有数值的时候，才会计算和下发imei_md5和idfa_md5两个字段，
         * 才会向tianlu下发这两个字段，所以在原有afd下发imei_md5和idfa_md5的逻辑必须建立在device_id有值得前提下
         *
         * 2.原有的逻辑是通过snprintf写入ios_idfa_md5和 android_imei_md5, 所以新逻辑照旧，使用MDString直接写入
         */
        if (g_switches_on(imei_idfa_md5_calculate_by_as) && strlen(aspreq_data.device_id) > 0){
            
            CDEBUG_LOG("switch imei_idfa_md5_calculate_by_as execute");
 
            /**
             * 在parse_idfa_and_imei代码中，直接使用MDString(aspreq_data.imei_md5, aspreq_data.imei)进行md5的计算和赋值，
             * 在parse_encourage_video函数中也直接使用这个方法
             */
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                MDString(aspreq_data.ios_idfa_md5, aspreq_data.device_id);
                CDEBUG_LOG("idfa_md5 calculate by as is:[%s]", aspreq_data.ios_idfa_md5);
            }
            else if (aspreq_data.os_id == MOB_OS_ID_ANDROID){
                MDString(aspreq_data.android_imei_md5, aspreq_data.device_id);
                CDEBUG_LOG("imei_md5 calculate by as is:[%s]", aspreq_data.android_imei_md5);
            }
        
        } // if (g_switches_on(imei_idfa_md5_calculate_by_as)) end 
        else {
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE && 
                get_general_trans_value(aspreq_data.general_trans_value_map, IOS_IDFA_MD5,
                    ios_idfa_md5, NORMAL_BUFFER_LEN)) {
                CDEBUG_LOG("encourage_video ios_idfa_md5: %s", ios_idfa_md5);
                snprintf(aspreq_data.ios_idfa_md5, NORMAL_BUFFER_LEN, "%s", ios_idfa_md5);
            } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID && 
                get_general_trans_value(aspreq_data.general_trans_value_map, ANDROID_IMEI_MD5,
                    android_imei_md5, NORMAL_BUFFER_LEN)) {
                CDEBUG_LOG("encourage_video android_imei_md5: %s", android_imei_md5);
                snprintf(aspreq_data.android_imei_md5, NORMAL_BUFFER_LEN, "%s", android_imei_md5);
            }
        }
    } // if (FEEDAS_GENERAL_KEY) end 
}

void ReqProcessModule::parse_encourage_video_duration(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char max_video_duration[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MAX_VIDEO_DURATION,
                    max_video_duration, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("encourage_video max_duration: %s", max_video_duration);
            convert_to_uint32(max_video_duration, &(aspreq_data.max_video_duration));
        }
    }
}

void ReqProcessModule::parse_encourage_video_file_size(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char video_file_size[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_FILE_SIZE,
                    video_file_size, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("encourage_video video_file_size: %s", video_file_size);
            convert_to_uint32(video_file_size, &(aspreq_data.video_file_size));
        }
    }
}

char ENCOURAGE_VIDEO_DURATION_FILE_DICT[] = "encourage_video_duration_file_dict";
void ReqProcessModule::parse_encourage_video_duration_file_dict(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    int src_id = aspreq_data.src_id[0];
    const feed::feedas::new_dict::z::EncourageVideoDurationFileDict::V* duration_file_res_ptr = NULL;
    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(cur_ctx);
    std::string encourage_in_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
    char app_sid[NORMAL_BUFFER_LEN] = {0};
    if (is_src_in_config(encourage_in_srcids, src_id)) {
        snprintf(app_sid, NORMAL_BUFFER_LEN, "%s", aspreq_data.app_sid);
    } else {
        snprintf(app_sid, NORMAL_BUFFER_LEN, "%s", aspreq_data.chargelog[0].app_sid);
    }
    CDEBUG_LOG("get src_id[%d], appsid[%s] ", src_id, app_sid);
    if ((duration_file_res_ptr = EncourageVideoDurationFileDict::seek(src_id, app_sid)) != NULL) {
        CDEBUG_LOG("hit encourage_video_duration_file_dict appsid[%s], src_id[%d], "
                "duration[%d], file_size[%d]", app_sid, src_id, 
                duration_file_res_ptr->max_video_duration(),
                duration_file_res_ptr->video_file_size());
        if (duration_file_res_ptr->max_video_duration() != 0) {
            aspreq_data.max_video_duration = duration_file_res_ptr->max_video_duration();
            CDEBUG_LOG("max_video_duration override is %d", aspreq_data.max_video_duration);
        }
        if (duration_file_res_ptr->video_file_size() != 0 ) {
            aspreq_data.video_file_size = duration_file_res_ptr->video_file_size();
            CDEBUG_LOG("video_file_size override is %d", aspreq_data.video_file_size);
        }
    } else {
        CDEBUG_LOG("not hit encourage_video_duration_file_dict");
    }
}

void ReqProcessModule::parse_feed_video_tag(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_TAG,
                    aspreq_data.video_tag, sizeof(aspreq_data.video_tag))) {
            if (g_switches_on(page_attention_add_video_tag)) {
                try {
                    std::vector<std::string> video_tag_list;
                    boost::split(video_tag_list, aspreq_data.video_tag, boost::is_any_of(" "));
                    char unicode_tag[FEED_MAX_QUERY_LEN];
                    BOOST_FOREACH(const std::string& item, video_tag_list) {
                        int ret = utf8_to_unicode(item.c_str(), unicode_tag, FEED_MAX_QUERY_LEN);
                        if (0 == ret) {
                            news_attention_item video_tag_item;
                            snprintf(video_tag_item.item, FEED_MAX_QUERY_LEN, "%s", unicode_tag);
                            aspreq_data.video_tag_list.push_back(video_tag_item);
                            if (g_switches_on(add_video_tag_to_attention)) {
                                aspreq_data.news_attention_list.push_back(video_tag_item);
                                CDEBUG_LOG("add video tag to news attendion", item.c_str(), ret);
                            }
                        }
                        else {
                            CDEBUG_LOG("convert string[%s] from utf8 to unicode fail[%d]", item.c_str(), ret);
                        }
                    }
                } catch (bsl::Exception& cre) {
                    CWARNING_LOG("parse feed vodeo tag ERROR, error:%s", cre.what());
                    return;
                } catch (...) {
                    CWARNING_LOG("parse feed vodeo tag ERROR");
                    return;
                }
            }
            char trans_buf[NORMAL_BUFFER_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.video_tag);
        }
        if (g_switches_on(video_lp_charge_mts)) {
            char video_lp_charge_flag[NORMAL_BUFFER_LEN] = {0};
            if (get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_LP_CHARGE_FLAG,
                        video_lp_charge_flag, sizeof(video_lp_charge_flag))) {
                CDEBUG_LOG("video_lp_charge_flag[%s]", video_lp_charge_flag);
                convert_to_uint32(video_lp_charge_flag, &(aspreq_data.video_lp_charge_flag));
            }
        }
    }
    CDEBUG_LOG("video tag[%s]", aspreq_data.video_tag);
}

void ReqProcessModule::parse_feed_category_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_CATEGORY_TAG,
                    aspreq_data.news_category_tag, sizeof(aspreq_data.news_category_tag))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.news_category_tag);
            CDEBUG_LOG("news_category_tag[%s]", aspreq_data.news_category_tag);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, NEWS_CATEGORY_ID,
                    aspreq_data.news_category_id, sizeof(aspreq_data.news_category_id))) {
            CDEBUG_LOG("news_category_id[%s]", aspreq_data.news_category_id);
        }
    }
}

void ReqProcessModule::parse_ssp_protection(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        std::vector<im::trans_data::Pair> general_trans_list;
        general_trans_list.clear();
        if (get_general_trans_list(aspreq_data.general_trans_list_map, 
                    SSP_PROTECTION_SETTING, general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                uint32_t setting_id = 0;
                convert_to_uint32(pair.value().c_str(), &(setting_id));
                if (setting_id != 0) {
                    aspreq_data.ssp_setting_list.push_back(setting_id);
                    CDEBUG_LOG("aspreq get ssp protection setting id:[%u]", setting_id);
                }
            }
        }
    }
}

void ReqProcessModule::parse_chapter_price_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, CHAPTER_PRICE,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.chapter_price);
            CDEBUG_LOG("aspreq get chapter_price[%lu]", aspreq_data.chapter_price);
        }
    }
    CDEBUG_LOG("asp get chapter_price[%lu]", aspreq_data.chapter_price);
}

void ReqProcessModule::parse_gr_logid_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, LOG_ID,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.logid);
            CDEBUG_LOG("aspreq get log id:[%lu]", aspreq_data.logid);
        }
    }
    CDEBUG_LOG("asp get gr logid[%lu]", aspreq_data.logid);
}

void ReqProcessModule::parse_mini_app_hostid_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MINI_APP_HOSTID,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.mini_app_hostid);
            CDEBUG_LOG("aspreq get miniAPPHostId[%lu]", aspreq_data.mini_app_hostid);
        }
    }
    CDEBUG_LOG("asp get miniAPPHostId[%lu]", aspreq_data.mini_app_hostid);
}

void ReqProcessModule::parse_zhidao_field_analysis(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        get_general_trans_value(aspreq_data.general_trans_value_map, ZHIDAO_TAG, aspreq_data.tieba_info.forum_id, sizeof(aspreq_data.tieba_info.forum_id));
        get_general_trans_value(aspreq_data.general_trans_value_map, ZHIDAO_KEY_WORD, aspreq_data.tieba_info.forum_name, sizeof(aspreq_data.tieba_info.forum_name));
        get_general_trans_value(aspreq_data.general_trans_value_map, ZHIDAO_PAGE_TRADE_ONE, aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir));
        get_general_trans_value(aspreq_data.general_trans_value_map, ZHIDAO_PAGE_TRADE_TWO, aspreq_data.tieba_info.forum_second_dir, sizeof(aspreq_data.tieba_info.forum_second_dir));
        get_general_trans_value(aspreq_data.general_trans_value_map, ZHIDAO_PRE_QUERY, aspreq_data.tieba_info.thread_title, sizeof(aspreq_data.tieba_info.thread_title));
    }
    CDEBUG_LOG("tag->forum_id[%s], keyword->forum_name[%s], page_trade1->forum_dir[%s], page_trade2->forum_second_dir[%s], pre_query->thread_title[%s]", aspreq_data.tieba_info.forum_id, aspreq_data.tieba_info.forum_name, aspreq_data.tieba_info.forum_dir, aspreq_data.tieba_info.forum_second_dir, aspreq_data.tieba_info.thread_title);
}

char Aiqiyi_TagId_To_Tag_Dict[] = "aiqiyi_tagid_to_tag_dict";
void ReqProcessModule::parse_video_aiqiyi_tag_list(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        get_general_trans_list(aspreq_data.general_trans_list_map, INTEREST_TAG, general_trans_list);
    } else {
        return;
    }
    std::string all_tag = "";
    bsl::hashset<uint32_t> tag_ids;
    //最大只存储128个id,因为词表里只有这么多
    if (tag_ids.create(128) != 0) {
        CFATAL_LOG("failed creat hash set");
        return;
    }
    for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
        const im::trans_data::Pair& pair = general_trans_list[pidx];
        const std::string& tmp_interest_url = pair.value();
        std::vector<std::string> tmp_tag_list;
        int err = str_to_str_array(tmp_interest_url, '&', tmp_tag_list);
        if (err != -1) {
            for (uint32_t idx = 0; idx < tmp_tag_list.size(); idx++) {
                std::vector<std::string> tmp_tag;
                int err_tag = str_to_str_array(tmp_tag_list[idx], '-', tmp_tag);
                if (err_tag != -1 && tmp_tag.size() > 1) {
                    std::vector<std::string> tmp_tag_wight;
                    int err_tag_weight = str_to_str_array(tmp_tag[0], '=', tmp_tag_wight);
                    if (err_tag_weight != -1 && tmp_tag_wight.size() == 2) {
                        uint32_t tagid = 0;
                        if (convert_to_uint32(tmp_tag_wight[0].c_str(), &(tagid)) == 0) {
                            const feed::feedas::new_dict::z::AiqiyiTagIdToTagDict::V* tagid_to_tag_res_ptr = NULL;
                            if ((tagid_to_tag_res_ptr = AiqiyiTagIdToTagDict::seek(tagid)) != NULL) {
                                if (tag_ids.get(tagid) == bsl::HASH_EXIST) {
                                    continue;
                                }
                                //tag明文+权重
                                std::string tmp_tag = tagid_to_tag_res_ptr->tag().c_str();
                                std::string tag = tmp_tag + ":" + tmp_tag_wight[1];
                                all_tag += tag + "&";
                                tag_ids.set(tagid);
                            }
                        }
                    }
                }
            }
        }
    }
    tag_ids.destroy();
    snprintf(aspreq_data.tieba_info.forum_name, sizeof(aspreq_data.tieba_info.forum_name), "%s", all_tag.c_str());
    CDEBUG_LOG("aiqiyi interest tag->forum_name[%s]", aspreq_data.tieba_info.forum_name);
    if (g_switches_on(enable_aiqiyi_video_tag)) {
        std::vector<im::trans_data::Pair> general_trans_list;
        if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
            get_general_trans_list(aspreq_data.general_trans_list_map, AQIYI_VIDEO_TAG, general_trans_list);
        } else {
            return;
        }
        std::string all_tag = "";
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            const std::string& video_id_str = pair.value();
            uint32_t video_id = 0;
            if (convert_to_uint32(video_id_str.c_str(), &(video_id)) == 0) {
                const feed::feedas::new_dict::z::AiqiyiTagIdToTagDict::V* tagid_to_tag_res_ptr = NULL;
                if ((tagid_to_tag_res_ptr = AiqiyiTagIdToTagDict::seek(video_id)) != NULL) {
                    std::string tag = tagid_to_tag_res_ptr->tag().c_str();
                    all_tag += tag + "&";
                }
            }
        }
        snprintf(aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir), "%s", all_tag.c_str());
        CDEBUG_LOG("aiqiyi video tag->forum_dir[%s]", aspreq_data.tieba_info.forum_dir);
    }
}

void ReqProcessModule::parse_translate_field_analysis(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string translate_field_analysis_srcids = PD()->global_params_conf->translate_field_analysis_srcids();
    if (is_src_in_config(translate_field_analysis_srcids, aspreq_data.src_id[0])) {
        if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
            get_general_trans_value(aspreq_data.general_trans_value_map, TRANSLATE_TAG, aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir));
        }
        CDEBUG_LOG("translate cmatch tag->forum_dir[%s]", aspreq_data.tieba_info.forum_dir);
        CDEBUG_LOG("translate tag->forum_dir[%s]", aspreq_data.tieba_info.forum_dir);
    }
}

void ReqProcessModule::parse_nov_chapter_analysis(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (aspreq_data.is_noval_profile) {
        if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
            get_general_trans_value(aspreq_data.general_trans_value_map, CHAPTER_NO, aspreq_data.chapter_info.cno, sizeof(aspreq_data.chapter_info.cno));
            get_general_trans_value(aspreq_data.general_trans_value_map, CHAPTER_TITLE, aspreq_data.chapter_info.chapter_title, sizeof(aspreq_data.chapter_info.chapter_title));
            get_general_trans_value(aspreq_data.general_trans_value_map, CHAPTER_SIZE, aspreq_data.chapter_info.fontsize, sizeof(aspreq_data.chapter_info.fontsize));
            get_general_trans_value(aspreq_data.general_trans_value_map, CHAPTER_SPEED, aspreq_data.chapter_info.pagespeed, sizeof(aspreq_data.chapter_info.pagespeed));
            if (g_switches_on(enable_parse_novel_info)) {
                char fontsize_level[NORMAL_BUFFER_LEN] = {0};
                char novel_brightLevel[NORMAL_BUFFER_LEN] = {0};
                get_general_trans_value(aspreq_data.general_trans_value_map, FONTSIZE_LEVEL, fontsize_level, NORMAL_BUFFER_LEN);
                get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_READBG, aspreq_data.chapter_info.novel_readBg, sizeof(aspreq_data.chapter_info.novel_readBg));
                get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_BRIGHT_LEVEL, novel_brightLevel, NORMAL_BUFFER_LEN);
                get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_LINESPACE, aspreq_data.chapter_info.novel_lineSpace, sizeof(aspreq_data.chapter_info.novel_lineSpace));
                get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_FLIPSTYLE, aspreq_data.chapter_info.novel_flipStyle, sizeof(aspreq_data.chapter_info.novel_flipStyle));
                try {
                    convert_to_uint32(fontsize_level, &(aspreq_data.chapter_info.fontsize_level));
                    convert_to_uint32(novel_brightLevel, &(aspreq_data.chapter_info.novel_brightLevel));
                } catch(...) {
                    aspreq_data.chapter_info.fontsize_level = 0;
                    aspreq_data.chapter_info.novel_brightLevel = 0;
                }
                CDEBUG_LOG("nov info fontsize_level[%d], readbg is[%s], bright_level is [%d], linespace is [%s], flipstyle is[%s]", aspreq_data.chapter_info.fontsize_level, aspreq_data.chapter_info.novel_readBg, aspreq_data.chapter_info.novel_brightLevel, aspreq_data.chapter_info.novel_lineSpace, aspreq_data.chapter_info.novel_flipStyle);
                if (g_switches_on(add_novel_source_id_pv_again_to_asp)) {
                    char pv_again[NORMAL_BUFFER_LEN] = {0};
                    get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_SOURCEID, aspreq_data.chapter_info.novel_sourceId, sizeof(aspreq_data.chapter_info.novel_sourceId));
                    get_general_trans_value(aspreq_data.general_trans_value_map, PV_AGAIN, pv_again, sizeof(aspreq_data.chapter_info.pv_again));  
                    try {
                        convert_to_uint32(pv_again, &(aspreq_data.chapter_info.pv_again));
                    } catch(...) {
                        aspreq_data.chapter_info.pv_again = 0;
                    }
                    CDEBUG_LOG("nov info novel_sourceId is [%s],pv_again is [%u]", aspreq_data.chapter_info.novel_sourceId, aspreq_data.chapter_info.pv_again);
                }
                if (g_switches_on(enable_add_novel_important_key_to_asp)) {
                    char novel_duration[NORMAL_BUFFER_LEN] = {0};
                    char rfmtype[NORMAL_BUFFER_LEN] = {0};
                    get_general_trans_value(aspreq_data.general_trans_value_map, NOVEL_DURATION, novel_duration, NORMAL_BUFFER_LEN);  
                    get_general_trans_value(aspreq_data.general_trans_value_map, RFMTYPE, rfmtype, sizeof(aspreq_data.chapter_info.rfmtype));  
                    get_general_trans_value(aspreq_data.general_trans_value_map, NEW_CHAPTER_ID, aspreq_data.chapter_info.new_chapter_id, sizeof(aspreq_data.chapter_info.new_chapter_id));
                    if (convert_to_uint32(novel_duration, &(aspreq_data.chapter_info.novel_duration)) != 0) {
                        aspreq_data.chapter_info.novel_duration = 0;
                        CDEBUG_LOG("novel_duration convert_to_unit32 fail");
                    }
                    if (convert_to_uint32(rfmtype, &(aspreq_data.chapter_info.rfmtype)) != 0) {
                        aspreq_data.chapter_info.rfmtype = 0;
                        CDEBUG_LOG("rfmtype convert_to_unit32 fail");
                    }
                    CDEBUG_LOG("nov info novel_duration is [%u],rfmtype is [%u],new_chapter_id is [%s]", 
                            aspreq_data.chapter_info.novel_duration, aspreq_data.chapter_info.rfmtype, aspreq_data.chapter_info.new_chapter_id);
                }
            }
        }
        CDEBUG_LOG("nov chapter no is[%s], title is[%s], size is[%s], speed is[%s]", aspreq_data.chapter_info.cno, aspreq_data.chapter_info.chapter_title, aspreq_data.chapter_info.fontsize, aspreq_data.chapter_info.pagespeed);
    }
}

void ReqProcessModule::parse_mini_name_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MINI_NAME,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            aspreq_data.mini_name = std::string(tmp_buf);
        }
    }
    CDEBUG_LOG("asp get mini_name[%s]", aspreq_data.mini_name.c_str());
}

void ReqProcessModule::parse_passport_user_id_ums(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, PASSPORT_USER_ID_UMS,
            tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.passport_user_id_ums);
            CDEBUG_LOG("aspreq get ums passport user id:[%lu]", aspreq_data.passport_user_id_ums);
        }
    }
    CDEBUG_LOG("asp get ums passport user id[%lu]", aspreq_data.passport_user_id_ums);
}

void ReqProcessModule::parse_vertical_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    ReqProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (NULL == cur_ctx) {
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, VERTICAL_SEARCH,
                    aspreq_data.vertical_search, sizeof(aspreq_data.vertical_search))) {
            CDEBUG_LOG("get vertical_search[%s]", aspreq_data.vertical_search);
        }
    }

    if (aspreq_data.vertical_search[0] == '\0') {
        CDEBUG_LOG("aspreq get empty vertical_search");
        return;
        }

    std::vector<std::string> vertical_search_vector;
    std::vector<vertical_info_t> vertical_info_vector;
    boost::split(vertical_search_vector, aspreq_data.vertical_search, boost::is_any_of(","));
   
    if (vertical_search_vector.size() == 3) {
        
        if (vertical_search_vector[0] != "-") {        
            std::vector<std::string> vertical_query;
            boost::split(vertical_query, vertical_search_vector[0], boost::is_any_of("|"));
    
            for (int i = 0; i < vertical_query.size(); i++) {
                std::vector<std::string> vertical_query_t;
                boost::split(vertical_query_t, vertical_query[i], boost::is_any_of("^"));
                vertical_info_t vertical_info_t;
                if(vertical_query_t.size() == 2) {
                    uint64_t query_sign = 0;
                    if (0 == convert_to_uint64(vertical_query_t[1].c_str(), &query_sign)) {
                        CDEBUG_LOG("convert query_sign[%d] success", query_sign);
                        vertical_info_t.query_sign = query_sign;
                    }
                    vertical_info_t.query = vertical_query_t[0];
                    vertical_info_t.branch = 1;
                    vertical_info_vector.push_back(vertical_info_t);
                }
            }
        }

        if (vertical_search_vector[1] != "-") {
            std::vector<std::string> vertical_category;
            boost::split(vertical_category, vertical_search_vector[1], boost::is_any_of("|"));
            for (int i = 0; i < vertical_category.size(); i++) {   
                std::vector<std::string> vertical_category_t;
                boost::split(vertical_category_t, vertical_category[i], boost::is_any_of("^"));
                vertical_info_t vertical_info_t;
                if (vertical_category_t.size() == 2) {
                    uint64_t category_sign = 0;
                    if (0 == convert_to_uint64(vertical_category_t[1].c_str(), &category_sign)) {
                        CDEBUG_LOG("convert category_sign[%d] success", category_sign);
                        vertical_info_t.query_sign = category_sign;
                    }
                    vertical_info_t.query = vertical_category_t[0];
                    vertical_info_t.branch = 2;
                    vertical_info_vector.push_back(vertical_info_t);
                }
            }
        }
        
        if (vertical_search_vector[2] != "-") {
            std::vector<std::string> vertical_subject;
            boost::split(vertical_subject, vertical_search_vector[2], boost::is_any_of("|"));
            for (int i = 0; i < vertical_subject.size(); i++) {
                std::vector<std::string> vertical_subject_t;
                boost::split(vertical_subject_t, vertical_subject[i], boost::is_any_of("^"));
                vertical_info_t vertical_info_t;
                if (vertical_subject_t.size() == 2) {
                    uint64_t subject_sign = 0;
                    if (0 == convert_to_uint64(vertical_subject_t[1].c_str(), &subject_sign)) {
                        CDEBUG_LOG("convert subject_sign[%d] success", subject_sign);
                        vertical_info_t.query_sign = subject_sign;
                    }
                    vertical_info_t.query = vertical_subject_t[0];
                    vertical_info_t.branch = 3;
                    vertical_info_vector.push_back(vertical_info_t);
                }
            }
        }

    }

    for(int i=0; i < vertical_info_vector.size(); i++) {
        cur_ctx->get_vertical_info_vec().push_back(vertical_info_vector[i]);
    }
}

im::remix::remix_ret_t ReqProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::req_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for req_process");

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ReqProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    const ThreadData& td = TD(q_ctx);
    const aspreq_data_t &aspreq = td.aspreq_data;

    // 上游信息
    D_BRIEF("/aspreq/logid", "%s", aspreq.search_id);
    D_BRIEF("/aspreq/timestamp", "%lu", td.time_stamp * 1000);
    im::debugpf::debug_array_t src_arr = D_ARRAY();
    for (int i = 0; i < aspreq.src_num; ++i) {
        im::debugpf::debug_object_t src_obj(src_arr);
        src_obj.put("cmatch", aspreq.cmatch[i]);
        src_obj.put("req_num", aspreq.req_num[i]);
        src_obj.close(); // must be closed in order
    }
    src_arr.close(); // must be closed in order
    D_BRIEF("/aspreq/src", src_arr); 
    D_BRIEF("/aspreq/cuid", "%s", aspreq.mob_cuid);
    return im::remix::REMIX_GO_ON;
}

void ReqProcessModule::config_flow_info(
        im::remix::QueryContext* q_ctx,
        uint32_t src_id) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    if (!src_info) {
        CWARNING_LOG("src_id[%d] not in src_info_conf", src_id);
        return;
    }

    if (td.src_info == NULL) {
        td.src_info = src_info; 
    }
    // set strategy id
    TD(q_ctx).gid = src_info->gid();
    TD(q_ctx).bs_product_id = src_info->bs_product_id();
    TD(q_ctx).pa_product_id = src_info->pa_product_id();
    std::vector<int>& place_id_list = aspreq_data.place_id_list;
    std::vector<int>& src_id_priority = TD(q_ctx).src_id_priority;
    // add asp request place id
    int place_id = src_info->place_id();
    if (std::find(place_id_list.begin(), place_id_list.end(), place_id)
            == place_id_list.end()) {
        place_id_list.push_back(place_id);
        CDEBUG_LOG("aspreq_data place_id_list add place_id[%d]", place_id);
    }

    if (std::find(src_id_priority.begin(), src_id_priority.end(), place_id)
            == src_id_priority.end()) {
        src_id_priority.push_back(place_id);
        CDEBUG_LOG("aspreq src_id_priority add place_id[%d]", place_id);
    }

    // set flow_type
    switch (src_info->flow_type()) {
        case FLOW_TYPE_APP:
           aspreq_data.is_app_req = true;
           break;
        case FLOW_TYPE_WAP:
           aspreq_data.is_wap_req = true;
           break;
    }

    // set product_type
    // 非贴吧流量避免直接使用product_type作为流量入口,不便于后续新流量复用
    if (g_switches_on(set_as_product_type)) {
        aspreq_data.as_product_type = src_info->product_type();
        CDEBUG_LOG("set as_product_type[%d]", aspreq_data.as_product_type);
    }

    if (g_switches_on(add_video_cdn_params) && src_info->has_video_cdn_product_type()) {
        aspreq_data.video_cdn_product_type = src_info->video_cdn_product_type();
        CDEBUG_LOG("set video_cdn_product_type[%d]", aspreq_data.video_cdn_product_type);
    }

    // set upin profile
    // 后续新接入upin profile需要使用配置化的方式作为入口，避免直接使用srcid
    std::string shoubai_mt_profile_srcids = PD()->global_params_conf->shoubai_mt_profile_srcids();
    if (g_switches_on(enable_profile_extra_srcid)) {
        std::string shoubai_mt_profile_srcids_extra = PD()->global_params_conf->shoubai_mt_profile_srcids_extra();
        if (is_src_in_config(shoubai_mt_profile_srcids, src_id) || 
            is_src_in_config(shoubai_mt_profile_srcids_extra, src_id)) {
            aspreq_data.is_shoubai_mt_profile_req = true;
            CDEBUG_LOG("src_id[%u] enbable shoubai_mt_profile_req", src_id);
        }
    } else {
        if (is_src_in_config(shoubai_mt_profile_srcids, src_id)) {
            aspreq_data.is_shoubai_mt_profile_req = true;
        }
    }

    if (g_switches_on(vc_adv_user_click_control)) {
        const std::string& vc_adv_user_click_control_srcids = PD()->global_params_conf->vc_adv_user_click_control_srcids();
        if (is_src_in_config(vc_adv_user_click_control_srcids, src_id)) {
            aspreq_data.is_feed_vc = true;
            CDEBUG_LOG("src_id[%u] hit vc_adv_user_click_control_srcids", src_id);
        }
    }

    std::string video_profile_srcids = PD()->global_params_conf->video_profile_srcids();
    if (is_src_in_config(video_profile_srcids, src_id)) {
        aspreq_data.is_video_profile_req = true;
    }

    if (g_switches_on(bes_profile_feature)) {
        std::string bes_profile_srcids = PD()->global_params_conf->bes_profile_srcids();
        if (is_src_in_config(bes_profile_srcids, src_id)) {
            aspreq_data.is_bes_profile_req = true;
        }
    }

    const std::string& videoasq_ctrq_eplayq_srcids = PD()->global_params_conf->videoasq_ctrq_eplayq_srcids();
    const std::string& videoasq_smallctrq_eplayq_srcids = PD()->global_params_conf->videoasq_smallctrq_eplayq_srcids();
    if (g_switches_on(enable_set_eplayq_if_needed)) {
        if (is_src_in_config(videoasq_ctrq_eplayq_srcids, src_id) || 
                is_src_in_config(videoasq_smallctrq_eplayq_srcids, src_id)) {
            aspreq_data.set_eplayq_if_needed = true;
            CDEBUG_LOG("set_eplayq_if_needed[%d] src_id[%d]",
                aspreq_data.set_eplayq_if_needed ? 1 : 0, src_id);
        }
    }

    std::string tieba_profile_srcids = PD()->global_params_conf->tieba_profile_srcids();
    if (is_src_in_config(tieba_profile_srcids, src_id)) {
        aspreq_data.is_tieba_profile_req = true;
    }

    std::string tieba_title_individuation_srcids = PD()->global_params_conf->tieba_title_individuation_srcids();
    if (g_switches_on(enable_tieba_title_individuation) && is_src_in_config(tieba_title_individuation_srcids, src_id)) {
        aspreq_data.is_tieba_title_individuation = true;
    }

    std::string tieba_long_title_replace_srcids = PD()->global_params_conf->tieba_long_title_replace_srcids();
     if (g_switches_on(enable_tieba_long_title_replace) && is_src_in_config(tieba_long_title_replace_srcids, src_id)) {
        aspreq_data.is_tieba_long_title_replace = true;
    }

    std::string tieba_have_original_query_srcids = PD()->global_params_conf->tieba_have_original_query_srcids();
    if (g_switches_on(tb_user_search_info) && is_src_in_config(tieba_have_original_query_srcids, src_id)) {
        aspreq_data.is_tieba_have_original_query = true;
    }
    
    std::string noval_profile_srcids = PD()->global_params_conf->noval_profile_srcids();
    if (g_switches_on(enable_noval_forum_info) && is_src_in_config(noval_profile_srcids, src_id)) {
        aspreq_data.is_noval_profile = true;
    }

    std::string bes_novel_profile_srcids = PD()->global_params_conf->bes_novel_profile_srcids();
    if (g_switches_on(enable_bes_novel_forum_info) && is_src_in_config(bes_novel_profile_srcids, src_id)) {
        aspreq_data.is_bes_novel_profile = true;
    }

    std::string translate_tag_srcids = PD()->global_params_conf->translate_field_analysis_srcids();
    if (g_switches_on(enable_ns_to_adplus) && is_src_in_config(translate_tag_srcids, src_id)) {
        aspreq_data.is_translate_tag = true;
    }

    std::string zhidao_qry_srcids = PD()->global_params_conf->zhidao_field_analysis_srcids();
    if (g_switches_on(enable_ns_to_adplus) && is_src_in_config(zhidao_qry_srcids, src_id)) {
        aspreq_data.is_zhidao_page_ori_query = true;
    }

    std::string video_aiqiyi_srcids = PD()->global_params_conf->video_aiqiyi_srcids();
    if (g_switches_on(enable_aiqiyi_tag_parse) && is_src_in_config(video_aiqiyi_srcids, src_id)) {
        aspreq_data.is_video_aiqiyi = true;
    }

    std::string pc_besdmp_srcids = PD()->global_params_conf->pc_bes_dmp_srcids();
    if (g_switches_on(enable_dmp_raw_data_list_parse) && is_src_in_config(pc_besdmp_srcids, src_id)) {
        aspreq_data.is_pc_raw_data_item = true;
    }

    std::string bes_ei_query_srcids = PD()->global_params_conf->bes_ei_query_srcids();
    if (g_switches_on(send_ei_query_to_bs) && is_src_in_config(bes_ei_query_srcids, src_id)) {
        aspreq_data.is_bes_ei_query = true;
    }

    aspreq_data.is_intentservice_idm = is_src_in_config(PD()->global_params_conf->intentservice_idm_srcids(), src_id);

    std::string novel_force_video_srcids = PD()->global_params_conf->novel_force_video_srcids();
    if (g_switches_on(novel_force_video) && is_src_in_config(novel_force_video_srcids, src_id)) {
        aspreq_data.is_force_video_profile = true;
    }

    std::string asplog_session_fp_additional_srcids = PD()->global_params_conf->asplog_session_fp_additional_srcids();
    if (is_src_in_config(asplog_session_fp_additional_srcids, src_id)) {
        aspreq_data.is_asplog_session_fp_req_additional = true;
    }

    std::string xiaochengxu_have_original_query_srcids = PD()->global_params_conf->xiaochengxu_have_original_query_srcids();
    if (is_src_in_config(xiaochengxu_have_original_query_srcids, src_id)) {
        aspreq_data.is_xiaochengxu_have_original_query = true;
    }

    std::string recommendforu_have_original_query_srcids = PD()->global_params_conf->recommendforu_have_original_query_srcids();
    if (is_src_in_config(recommendforu_have_original_query_srcids, src_id)) {
        aspreq_data.is_recommendforu_have_original_query = true;
    }

    std::string shoubai_external_session_srcids = PD()->global_params_conf->shoubai_external_session_srcids();
    if (is_src_in_config(shoubai_external_session_srcids, src_id)) {
        aspreq_data.is_shoubai_external_session_req = true;
    }
    CDEBUG_LOG("is_shoubai_external_session_req[%d] src_id[%d]",
            aspreq_data.is_shoubai_external_session_req ? 1 : 0, src_id);

    // set interact
    std::string no_kaiwu_srcids = PD()->global_params_conf->no_kaiwu_srcids();
    if (is_src_in_config(no_kaiwu_srcids, src_id)) {
        aspreq_data.is_no_kaiwu_req = true;
    }

    if (is_src_in_config(PD()->global_params_conf->usercenter_srcids(), src_id)) {
        aspreq_data.is_usercenter_req = true;
    }

    if (g_switches_on(set_no_upin_srcids)) {
        std::string no_upin_srcids = PD()->global_params_conf->no_upin_srcids();
        if (is_src_in_config(no_upin_srcids, src_id)) {
            aspreq_data.is_no_upin_req = true;
        }
    }
    
    std::string ums_srcids = PD()->global_params_conf->ums_srcids();
    if (is_src_in_config(ums_srcids, src_id)) {
        CDEBUG_LOG("src_id[%d] ums_srcids[%s] true", src_id, ums_srcids.c_str());
        aspreq_data.is_ums_req = true;
    }

    std::string pa_srcids = PD()->global_params_conf->pa_srcids();
    if (is_src_in_config(pa_srcids, src_id)) {
        aspreq_data.is_pa_req = true;
    }
    if (g_switches_on(reject_src_to_pat)) {
        std::string not_req_pat = PD()->global_params_conf->no_feedpat_src_ids();
        if (is_src_in_config(not_req_pat, src_id)) {
            td.not_request_feedpat = true;
        }
    }

    std::string shoubai_mt_srcids = PD()->global_params_conf->shoubai_mt_srcids();
    if (is_src_in_config(shoubai_mt_srcids, src_id)) {
        aspreq_data.is_shoubai_mt_req = true;
    }

    aspreq_data.upin_plugin_id = src_info->src_params().upin_plugin_id();
    aspreq_data.kaiwu_client_id = src_info->src_params().kaiwu_client_id();
    aspreq_data.kaiwu_sdk_version = src_info->src_params().kaiwu_sdk_version();
    aspreq_data.pa_flow_type = src_info->src_params().pa_flow_type();
    aspreq_data.pa_feature_from_kaiwu4nad = src_info->src_params().pa_feature_from_kaiwu4nad();
    CDEBUG_LOG("new aspreq_data.pa_feature_from_kaiwu4nad %d",
            aspreq_data.pa_feature_from_kaiwu4nad);
    aspreq_data.as_truncate_num = src_info->src_params().as_truncate_num();

    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        aspreq_data.gd_flow_type = src_info->src_params().gd_flow_type();    
    }

    if (g_switches_on(filter_cache_info) && src_info->src_params().has_cache_type()) {
        td.cache_type = src_info->src_params().cache_type();
    }

    if (g_switches_on(upin_lbs_degrade)) {
        std::string upin_lbs_degrade_plugin_ids =
            PD()->global_params_conf->upin_lbs_degrade_plugin_ids();
        if (is_src_in_config(upin_lbs_degrade_plugin_ids, (int)aspreq_data.upin_plugin_id)) {
            TD(q_ctx).is_use_default_region_wildcard = true;
            CDEBUG_LOG("upin plugin_id[%u] hit lbs degrade list",
                    aspreq_data.upin_plugin_id);
        }
    }
  
    if (is_src_in_config(PD()->global_params_conf->bes_level_frame_srcids(),
                src_id)) {
        aspreq_data.bes_stra.is_bes_level_req = true;
    }
    if (FLAGS_flow_level_frame_v1 && g_switches_on(flow_level_frame_v1)) {
        if (is_src_in_config(PD()->flow_level_strategy_conf->flow_level_frame_srcids(),
                    src_id)) {
            aspreq_data.bes_stra.is_flow_level_req = true;
        }
    }
    if (g_switches_on(unknown_user_level) &&
            is_src_in_config(PD()->global_params_conf->bes_unknown_user_lite_frame_srcids(),
                src_id)) {
        aspreq_data.bes_stra.is_unknown_user_level_req = true;
    }

    if (is_src_in_config(PD()->global_params_conf->xiaochengxu_req_srcids(), src_id)) {
        aspreq_data.is_xiaochengxu_req = true;
        CDEBUG_LOG("src_id[%d] is xiaochengxu req", src_id);
    }
        
    if (g_switches_on(video_cdn_restrict_by_src)) {
        if (src_info->has_enable_video_cdn_restrict()) {
            td.enable_video_cdn_restrict = src_info->enable_video_cdn_restrict();
        }
        if (src_info->has_video_speed_control_download_times()) {
            td.video_speed_control_download_times = src_info->video_speed_control_download_times();
        }
        if (src_info->has_video_speed_control_split_second()) {
            td.video_speed_control_split_second = src_info->video_speed_control_split_second();
        }
        CDEBUG_LOG("get enable_video_cdn_restrict[%d] video_speed_control_download_times[%f] "
                "video_speed_control_split_second[%f]", 
                td.enable_video_cdn_restrict, td.video_speed_control_download_times,
                td.video_speed_control_split_second);
    }

    // 判断是否为播放归因请求去重的指定数据源
    if (g_switches_on(set_eplay_callback_time_interval)) {
        if (is_src_in_config(PD()->global_params_conf->eplay_callback_dedup_srcids(), src_id)) {
            aspreq_data.is_eplay_callback_dedup_src = true;
            CDEBUG_LOG("src_id[%u] hit eplay_callback_dedup_srcids", src_id); 
        }
    }

    if (g_switches_on(enable_src_program_transform)) {
        td.enable_program_transform = src_info->src_params().enable_program_transform();
        parse_string_into_uint_unordered_set(src_info->src_params().program_transform_ftype_list(), td.program_transform_ftype_set);
        CDEBUG_LOG("src_id[%u] enable_program_transform[%d] ftype_set_size[%u]", 
            src_id, td.enable_program_transform, td.program_transform_ftype_set.size());
    }
}

uint32_t ReqProcessModule::get_trade2(uint32_t userid) {
    const new_dict::z::UserTrade::V* res_trade = NULL;
    if (g_switches_on(use_user_trade_precise)) {
        if ((res_trade = UserTrade::seek(userid)) == NULL) {
            return 0;
        }
    }
    
    return res_trade->trade2();
}

// get dislike_no_dsp from afd
void ReqProcessModule::parse_dislike_no_dsp_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, DISLIKE_NO_DSP,
            aspreq_data.dislike_no_dsp, sizeof(aspreq_data.dislike_no_dsp));
    CDEBUG_LOG("dislike_no_dsp from afd: [%s]", aspreq_data.dislike_no_dsp);
}

// get dislike_info_go_personalized from afd
void ReqProcessModule::parse_dislike_info_go_personalized(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, DISLIKE_NO_PERSONALIZED_AD,
            aspreq_data.dislike_info_go_personalized, sizeof(aspreq_data.dislike_info_go_personalized));
    CDEBUG_LOG("dislike_info_go_personalized from afd: [%s]", aspreq_data.dislike_info_go_personalized);
}

// get location from afd
void ReqProcessModule::parse_afd_location_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    get_general_trans_value(aspreq_data.general_trans_value_map, LOCATION,
            aspreq_data.location, sizeof(aspreq_data.location));
    CDEBUG_LOG("location from afd: [%s]", aspreq_data.location);
    if (aspreq_data.location[0] == '\0') {
        CDEBUG_LOG("empty location from afd");
        return;
    }
    std::vector<std::string> afd_location_vector;
    boost::split(afd_location_vector, aspreq_data.location, boost::is_any_of("_"));
    if (afd_location_vector.size() == 3) {
        uint32_t tmp_afd_pid;
        uint32_t tmp_afd_cid;
        uint32_t tmp_afd_location_type;
        convert_to_uint32(afd_location_vector[0].c_str(), &tmp_afd_pid);
        convert_to_uint32(afd_location_vector[1].c_str(), &tmp_afd_cid);
        convert_to_uint32(afd_location_vector[2].c_str(), &tmp_afd_location_type);
        TD(q_ctx).afd_pid = (int)tmp_afd_pid;
        TD(q_ctx).afd_cid = (int)tmp_afd_cid;
        TD(q_ctx).afd_location_type = (int)tmp_afd_location_type;
        CDEBUG_LOG("get afd_pid[%d], afd_cid[%d], afd_location_type[%d]", TD(q_ctx).afd_pid, TD(q_ctx).afd_cid, TD(q_ctx).afd_location_type);
    } else {
        CDEBUG_LOG("illegal location from afd");
    }
}

// get raw_sid
void ReqProcessModule::parse_raw_sid_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, RAW_SID,
                aspreq_data.raw_sid, sizeof(aspreq_data.raw_sid));
    }
    CDEBUG_LOG("raw_sid: [%s]", aspreq_data.raw_sid);
}

// get parse_bes_req_size
void ReqProcessModule::parse_bes_req_size(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, BES_PIC_WIDTH,
                aspreq_data.bes_pic_width, sizeof(aspreq_data.bes_pic_width));
        get_general_trans_value(aspreq_data.general_trans_value_map, BES_PIC_HEIGHT,
                aspreq_data.bes_pic_height, sizeof(aspreq_data.bes_pic_height));
    }
    CDEBUG_LOG("bes_pic_height: %s", aspreq_data.bes_pic_height);
    CDEBUG_LOG("bes_pic_width: %s", aspreq_data.bes_pic_width);
}

void ReqProcessModule::parse_bes_media_level(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char bes_media_level[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_MEDIA_LEVEL,
                bes_media_level, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(bes_media_level, &(aspreq_data.bes_media_level));
        }
    }
    CDEBUG_LOG("bes media level[%u]", aspreq_data.bes_media_level);
}

// get baidulite
void ReqProcessModule::parse_baidulite(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char baidulite[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BAIDULITE,
                    baidulite, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(baidulite, &(aspreq_data.baidulite));
        }
    }
    CDEBUG_LOG("baidulite[%u]", aspreq_data.baidulite);
}

// get itc_limit_app
void ReqProcessModule::parse_itc_limit_miniapp(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char itc_limit_miniapp[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ITC_LIMIT_MINIAPP,
                    itc_limit_miniapp, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(itc_limit_miniapp, &(aspreq_data.itc_limit_miniapp));
        }
    }
    CDEBUG_LOG("itc_limit_miniapp[%u]", aspreq_data.itc_limit_miniapp);
}

// parse  beid
void ReqProcessModule::parse_beid(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BEID,
                    aspreq_data.beid, NORMAL_BEID_LEN)) {
    		CDEBUG_LOG("beid[%s]", aspreq_data.beid);
        }
    }
}
// parse  location_type
void ReqProcessModule::parse_location_type(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, LOCATION_TYPE,
                    aspreq_data.location_type, NORMAL_LOCATION_TYPE_LEN)) {
    		CDEBUG_LOG("location_type[%s]", aspreq_data.location_type);
        }
    }
}
// parse  sensitive package
void ReqProcessModule::parse_sensitive_package(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SENSITIVE_PACKAGE,
                    aspreq_data.sensitive_package, NORMAL_SENSITIVE_PACKAGE_LEN)) {
    		CDEBUG_LOG("sensitive_package[%s]", aspreq_data.sensitive_package);
        }
    }
}


// judge is_request_lite_kaiwu by src
void ReqProcessModule::judge_is_request_lite_kaiwu_by_src(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    int src_id = aspreq_data.src_id[0];
    const std::string& lite_kaiwu_srcids = PD()->global_params_conf->lite_kaiwu_srcids();
    if (is_src_in_config(lite_kaiwu_srcids, src_id)){
        aspreq_data.is_request_lite_kaiwu = true;
        CDEBUG_LOG("src_id[%d] in lite_kaiwu_srcids[%s] true", src_id, lite_kaiwu_srcids.c_str()); 
    }

}
char LITE_KAIWU_TU[] = "lite_kaiwu_tu_dict";
// judge is_request_lite_kaiwu by src
void ReqProcessModule::judge_is_request_lite_kaiwu_by_tu(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (xbuiltin::RESULT_FOUND == Dict::seek<LITE_KAIWU_TU, dict::LiteKaiwuTuDict>
                (aspreq_data.chargelog[i].tu)) {
            aspreq_data.is_request_lite_kaiwu = true;
            CDEBUG_LOG("tu[%s] in lite_kaiwu_tu true", aspreq_data.chargelog[i].tu); 
        }
    }

}

// parse  adx jifang
void ReqProcessModule::parse_adx_jifang(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ADX_JIFANG,
                    aspreq_data.adx_jifang, NORMAL_ADX_JIFANG_LEN)) {
    		CDEBUG_LOG("adx_jifang[%s]", aspreq_data.adx_jifang);
        }
    }
}

// 针对七猫流量的tu如果命中字典，则获取其优先级等信息
char BES_TU_PRIORITY_DICT[] = "bes_tu_priority_dict";
extern char BES_INSURE_CPM_THR_DICT[];
void ReqProcessModule::get_qimao_tu_info(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::TuPriorityDict::V* res_ptr = NULL;
    if ((res_ptr = TuPriorityDict::seek(cmatch, tu)) != NULL) {
        CDEBUG_LOG("tu[%s] found in bes_tu_priority_dict", tu);
        td._ls_cache_info.cache_priority = res_ptr->priority();
        td._ls_cache_info.tu_group = res_ptr->tu_group().c_str();
        td._ls_cache_info.prefix = res_ptr->prefix().c_str();
    }
    
}
//读词表，通过mt_id , height，weight 查询对应的image_type
char PC_BES_TRANSFORM_MT_W_H_DICT[] = "pc_bes_transform_mt_w_h";
bool ReqProcessModule::judge_bes_pc_pic_transform_image_type(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mt_group_list.empty()) {
        CDEBUG_LOG("aspreq_data.mt_group_list.size[%u] no need transform", aspreq_data.mt_group_list.size());
        return false;
    }
    uint32_t src_id = aspreq_data.src_id[0];
    for (size_t i = 0; i < td.aspreq_data.mt_group_list.size(); ++i) {
        mt_style_info mt_style_info_t = td.aspreq_data.mt_group_list[i];
        uint32_t mt_id = 0;
        if (convert_to_uint32(mt_style_info_t.mt_id.c_str(), &(mt_id)) == 0) {
            uint32_t aspect_ratio = 0;
            if (mt_style_info_t.height > 0) {
                aspect_ratio = (mt_style_info_t.width * 100) / mt_style_info_t.height;
            }
            const feed::feedas::new_dict::z::PcBesTransformMtWH::V* pc_bes_transform_res_ptr = NULL;
            if ((pc_bes_transform_res_ptr = PcBesTransformMtWH::seek(src_id, mt_id, aspect_ratio)) != NULL) {
                uint32_t image_type = pc_bes_transform_res_ptr->image_type();
                td.bes_pic_image_type_list.push_back(image_type);
                CDEBUG_LOG("set bes_pc_transform mt[%d] ratio[%d] image_type[%d]", mt_id, aspect_ratio, image_type);
                return true;
            }
        }
    }
    return false;
}
// 针对联盟缓存，命中白名单才访问缓存
char TU_BLACKLIST_DICT[] = "tu_cache_blacklist";
void ReqProcessModule::judge_hit_cache(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];

    if (FLAGS_enable_cache_pa && g_switches_on(enable_cache_pa)) {
        const std::string& pa_cache_srcids = PD()->global_params_conf->pa_cache_srcids();
        if (is_src_in_config(pa_cache_srcids, src_id)) {
            set_bit(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA);
            CDEBUG_LOG("src_id[%d] in pa_cache_srcids[%s] true", src_id, pa_cache_srcids.c_str());
        }
    }

    const std::string& bes_cache_srcids = PD()->global_params_conf->bes_cache_srcids();
    if (is_src_in_config(bes_cache_srcids, src_id)) {
        set_bit(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED);
        CDEBUG_LOG("src_id[%d] in bes_cache_srcids[%s] true", src_id, bes_cache_srcids.c_str());
    }

    if (FLAGS_enable_cache_pa_common && g_switches_on(enable_cache_pa_common)) {
        const std::string& pa_common_cache_srcids = PD()->global_params_conf->pa_common_cache_srcids();
        if (is_src_in_config(pa_common_cache_srcids, src_id)) {
            set_bit(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA_COMMON);
            CDEBUG_LOG("src_id[%d] in pa_common_cache_srcids[%s] true", src_id, pa_common_cache_srcids.c_str());
        }
    }

    if (td._ls_cache_info.cache_product == 0) {
        CDEBUG_LOG("this src[%d] do not cache in any product line.", src_id);
        return;
    }

    if (CacheBlackList::seek(aspreq_data.chargelog[0].tu) == NULL) {
        td._ls_cache_info.cache_priority = BES_CACHE_PRIORITY; 
        CDEBUG_LOG("tu[%s] not in cache_blacklist true", aspreq_data.chargelog[0].tu); 
    }

    CDEBUG_LOG("cache_product[%u], cache priority[%u]",
            td._ls_cache_info.cache_product, td._ls_cache_info.cache_priority);
}

void ReqProcessModule::judge_tu_hit_bes_cache_dict(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];

    const std::string& bes_cache_srcids = PD()->global_params_conf->bes_cache_srcids();
    if (is_src_in_config(bes_cache_srcids, src_id)){
        CDEBUG_LOG("src_id[%d] in bes_cache_srcids[%s] true", src_id, bes_cache_srcids.c_str());
        if (CacheBlackList::seek(aspreq_data.chargelog[0].tu) == NULL) {
            td._ls_cache_info.cache_priority = BES_CACHE_PRIORITY; 
            CDEBUG_LOG("tu[%s] not in cache_blacklist true", aspreq_data.chargelog[0].tu); 
        }
    }

}

// 针对联盟缓存，在src_id列表才访问缓存
void ReqProcessModule::judge_in_cache_srcid_list(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0]; 
    const std::string& bes_cache_srcids = PD()->global_params_conf->bes_cache_srcids();
    if (is_src_in_config(bes_cache_srcids, src_id)){
        CDEBUG_LOG("src_id[%d] in bes_cache_srcids[%s] true", src_id, bes_cache_srcids.c_str());
        const std::string& allow_bes_levels = PD()->cache_type_strategy_conf->allow_bes_levels();
        if (is_src_in_config(allow_bes_levels, aspreq_data.bes_stra.bes_level)){
            td._ls_cache_info.cache_priority = BES_CACHE_PRIORITY; 
            CDEBUG_LOG("bes_level[%d] in allow_bes_levels[%s] true", aspreq_data.bes_stra.bes_level, allow_bes_levels.c_str());
        } 
    }

}

char TU_PAMIXER_FILTER_DICT[] = "tu_pamixer_filter_dict";
void ReqProcessModule::vivo_flow_pamixer_filter(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (TuPamixerFilterDict::seek(aspreq_data.chargelog[i].tu) != NULL) {
            if (!(aspreq_data.bes_stra.ignore_proxy_module & feed::feedproxy::IGNORE_MODULE_PAMIXER)) {
                if (g_switches_on(fix_ignore_proxy_module)) {
                    aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_PAMIXER;
                } else {
                    aspreq_data.bes_stra.ignore_proxy_module += feed::feedproxy::IGNORE_MODULE_PAMIXER;
                }
                CDEBUG_LOG("tu[%s] found in tu_pamixer_filter_dict", aspreq_data.chargelog[i].tu);
                break;
            }
        }
    }
}

char BES_THIRD_ADX_ADCPM_RATIO[] = "bes_third_adx_adcpm_ratio";
void ReqProcessModule::get_bes_third_adx_adcpm_ratio(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    const feed::feedas::new_dict::z::BesThirdAdxAdcpmRatio::V* res_ptr = NULL;
    if ((res_ptr = BesThirdAdxAdcpmRatio::seek(app_sid, tu)) != NULL) {
        CDEBUG_LOG("get tu[%s] app_sid[%s] for ad_cpm_ratio[%.2f]", 
                tu, app_sid, res_ptr->ad_cpm_ratio());
        td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio();
        
        if (g_switches_on(enable_adcpm_flow_type)) {
            td.bes_adcpm_flow_type = BES_ADX_FLOW;
            CDEBUG_LOG("app_sid[%s] tu[%s] flow_type[%u]", app_sid, tu, 
                    td.bes_adcpm_flow_type);
        }
    } else if ((res_ptr = BesThirdAdxAdcpmRatio::seek(app_sid, "*")) != NULL) {
        CDEBUG_LOG("get tu[*] app_sid[%s] for ad_cpm_ratio[%.2f]", app_sid, res_ptr->ad_cpm_ratio());
        td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio(); 
        
        if (g_switches_on(enable_adcpm_flow_type)) {
            td.bes_adcpm_flow_type = BES_ADX_FLOW;
            CDEBUG_LOG("app_sid[%s] flow_type[%u]", app_sid, td.bes_adcpm_flow_type);
        }
    } 
}

char ESHOW_MEDIA_GROUPID_DICT[] = "eshow_media_groupid_dict";
void ReqProcessModule::get_eshow_media_groupid(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;

    std::tuple<uint32_t, const char*, const char*> keys[] =
    {
        {cmatch, app_sid, tu},
        {cmatch, app_sid, "*"},
        {cmatch, "*", "*"},
    };

    if (EshowMediaGroupidDict::seek_any(keys, [&](const auto* item) {
        td.media_groupid = item->media_groupid().c_str();
        return true;
        })
    ) {
        CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] hit dict, media_groupid[%s]", 
            cmatch, app_sid, tu, td.media_groupid.c_str());
    } else {
        CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] not hit dict", 
            cmatch, app_sid, tu);
    }
    
}

char REALTIME_MT_COMP_DICT[] = "realtime_mt_comp_dict";
int32_t ReqProcessModule::realtime_redis_data_prepare(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);

    if (td.bes_adcpm_flow_type == BES_ADX_FLOW) {
        CDEBUG_LOG("adx media disable request redis");
        return 0;
    }
    std::string redis_name = PD()->global_params_conf->realtime_control_redis_client_name();
    const RealtimeRedisMeta* log_conf = PD()->get_realtime_redis_conf(redis_name);

    if (log_conf == nullptr) {
        CWARNING_LOG("cannot find redis_name[%s]", redis_name.c_str());
        return -1;
    }

    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t realtime_control_label = aspreq_data.realtime_control_label;

    if (realtime_control_label == 0) {
        td.realtime_mt_comp_strategy_id = EXIT_BY_EMPTY_RCL;
        CDEBUG_LOG("realtime_mt_comp_redis realtime_control_label is 0");
        return -1;
    }

    const feed::feedas::new_dict::z::RealtimeMtCompDict::V* realtime_mt_comp_dict_ptr = 
                RealtimeMtCompDict::seek(realtime_control_label, app_sid, tu);
    CDEBUG_LOG("seek realtime_control_label[%u] appsid[%s] tu[%s] -> hit[%u]", 
            realtime_control_label, app_sid, tu, realtime_mt_comp_dict_ptr != nullptr);
    if (realtime_mt_comp_dict_ptr == nullptr) {
        td.realtime_mt_comp_strategy_id = EXIT_BY_DICT_MISS;
        return -1;
    }

    td.realtime_mt_comp_bid = realtime_mt_comp_dict_ptr->default_bid();
    td.realtime_mt_comp_ectr = realtime_mt_comp_dict_ptr->target_ctr();
    CDEBUG_LOG("set default bid[%u]", td.realtime_mt_comp_bid);

    uint32_t cur_time = static_cast<uint32_t>(time(nullptr));

    if (FLAGS_bda_test) {
        cur_time = PD()->global_params_conf->realtime_redis_virtual_time();
    }

    uint32_t valid_time_left = log_conf->valid_time_left();
    uint32_t valid_time_right = log_conf->valid_time_right();
        
    uint32_t cur_seconds = (cur_time + UTC_BJ_FIX) % ONE_DAY_SECONDS;

    // 凌晨和傍晚时段退场，避免波动
    if (cur_seconds <= valid_time_left || cur_seconds >= valid_time_right) {
        td.realtime_mt_comp_strategy_id = EXIT_BY_TIME;
        CDEBUG_LOG("exit by time[%u]", cur_seconds);
        return 0;
    }

    td.realtime_mt_comp_meta[MT_COMP_LOCAL].eshow = realtime_mt_comp_dict_ptr->local_eshow();
    td.realtime_mt_comp_meta[MT_COMP_LOCAL].click = realtime_mt_comp_dict_ptr->local_click();
    td.realtime_mt_comp_meta[MT_COMP_LOCAL].bid = realtime_mt_comp_dict_ptr->local_bid();
    td.realtime_mt_comp_meta[MT_COMP_LOCAL].timestamp = realtime_mt_comp_dict_ptr->local_timestamp();

    td.mt_comp_redis.set_status(true);
    td.mt_comp_redis.initialize();

    bsl::string tmp_key;
    tmp_key.appendf("%u_%s_%s", realtime_control_label, app_sid, tu);
    td.mt_comp_redis.load_redis_key(tmp_key);
    CDEBUG_LOG("realtime_mt_comp_redis add request key[%s]", tmp_key.c_str());

    return td.mt_comp_redis.redis_keys_new.size();
}

// Separate the tu affected by bidding separately
char BES_ADV_ADCPM_RATIO[] = "bes_adv_adcpm_ratio";
void ReqProcessModule::get_bes_adv_adcpm_ratio(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const float EPSILON = 1e-6;

    if (g_switches_on(bidding_adcpm_ratio)) {
        //优先上游下发的bidding_adcpm_ratio
        if (aspreq_data.enable_bidding_adcpm && aspreq_data.bidding_adcpm_ratio > EPSILON) {
            CDEBUG_LOG("get bidding tu[%s] app_sid[%s] for ad_cpm_ratio[%.2f]",
                    tu, app_sid, aspreq_data.bidding_adcpm_ratio);
            td.bes_third_adx_adcpm_ratio = aspreq_data.bidding_adcpm_ratio;
            if (g_switches_on(enable_adcpm_flow_type)) {
                td.bes_adcpm_flow_type = BES_BIDDING_FLOW;
                CDEBUG_LOG("app_sid[%s] tu[%s] flow_type[%u]", app_sid, tu, 
                        td.bes_adcpm_flow_type);
            }
        } else {
            const feed::feedas::new_dict::z::BesAdvAdcpmRatio::V* res_ptr = NULL;
            if ((res_ptr = BesAdvAdcpmRatio::seek(app_sid, tu)) != NULL) {
                CDEBUG_LOG("get bidding tu[%s] app_sid[%s] for ad_cpm_ratio[%.2f]",
                        tu, app_sid, res_ptr->ad_cpm_ratio());
                td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio();
                
                if (g_switches_on(enable_adcpm_flow_type)) {
                    td.bes_adcpm_flow_type = BES_BIDDING_FLOW;
                    CDEBUG_LOG("app_sid[%s] tu[%s] flow_type[%u]", app_sid, tu, 
                            td.bes_adcpm_flow_type);
                }
            } else if ((res_ptr = BesAdvAdcpmRatio::seek(app_sid, "*")) != NULL) {
                CDEBUG_LOG("get bidding tu[*] app_sid[%s] for ad_cpm_ratio[%.2f]", 
                        app_sid, res_ptr->ad_cpm_ratio());
                td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio();
                
                if (g_switches_on(enable_adcpm_flow_type)) {
                    td.bes_adcpm_flow_type = BES_BIDDING_FLOW;
                    CDEBUG_LOG("app_sid[%s] flow_type[%u]", app_sid, td.bes_adcpm_flow_type);
                }
            }
        }
    } else {
        const feed::feedas::new_dict::z::BesAdvAdcpmRatio::V* res_ptr = NULL;
        if ((res_ptr = BesAdvAdcpmRatio::seek(app_sid, tu)) != NULL) {
            CDEBUG_LOG("get bidding tu[%s] app_sid[%s] for ad_cpm_ratio[%.2f]",
                    tu, app_sid, res_ptr->ad_cpm_ratio());
            td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio();
            
            if (g_switches_on(enable_adcpm_flow_type)) {
                td.bes_adcpm_flow_type = BES_BIDDING_FLOW;
                CDEBUG_LOG("app_sid[%s] tu[%s] flow_type[%u]", app_sid, tu, 
                        td.bes_adcpm_flow_type);
            }
        } else if ((res_ptr = BesAdvAdcpmRatio::seek(app_sid, "*")) != NULL) {
            CDEBUG_LOG("get bidding tu[*] app_sid[%s] for ad_cpm_ratio[%.2f]", 
                    app_sid, res_ptr->ad_cpm_ratio());
            td.bes_third_adx_adcpm_ratio = res_ptr->ad_cpm_ratio();
            
            if (g_switches_on(enable_adcpm_flow_type)) {
                td.bes_adcpm_flow_type = BES_BIDDING_FLOW;
                CDEBUG_LOG("app_sid[%s] flow_type[%u]", app_sid, td.bes_adcpm_flow_type);
            }
        }
    }
}

void ReqProcessModule::parse_timeout_conf(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (g_switches_on(kaiwu_set_read_timeout)) {
        const SrcAppTimeoutDesc* kaiwu_timeout = PD()->get_src_app_timeout("kaiwu", aspreq_data.src_id[0],
                aspreq_data.chargelog[0].app_sid);
        if (kaiwu_timeout) {
            aspreq_data.kaiwu_read_timeout = kaiwu_timeout->timeout();
            CDEBUG_LOG("get kaiwu timeout config is %d", aspreq_data.kaiwu_read_timeout);
        }
    }

    if (g_switches_on(feedas_add_timeout)) {
        const SrcAppTimeoutDesc* feedproxy_timeout = PD()->get_src_app_timeout("feedproxy", aspreq_data.src_id[0],
                aspreq_data.chargelog[0].app_sid, aspreq_data.chargelog[0].tu);
        if (g_switches_on(timeout_support_isp)) {
            const char* cur_isp = PD()->self_isp();
            feedproxy_timeout = PD()->get_src_app_timeout("feedproxy", aspreq_data.src_id[0],
                    aspreq_data.chargelog[0].app_sid, aspreq_data.chargelog[0].tu, cur_isp);
        }
        if (feedproxy_timeout) {
            aspreq_data.feedproxy_read_timeout = feedproxy_timeout->timeout();
            CDEBUG_LOG("get feedproxy timeout config is %d", aspreq_data.feedproxy_read_timeout);

        }
        if (aspreq_data.refresh_state[0] != '-') {
            const SrcConditionTimeoutDesc* tmp_feedproxy_timeout = 
                PD()->get_src_condition_timeout("feedproxy", aspreq_data.src_id[0], aspreq_data.refresh_state);
            if (tmp_feedproxy_timeout) {
                aspreq_data.feedproxy_read_timeout = tmp_feedproxy_timeout->timeout();
                CDEBUG_LOG("get feedproxy timeout config is %d", aspreq_data.feedproxy_read_timeout);
            }
        }
    }
    if (g_switches_on(feedas_add_timeout_v2)) {
        const SrcAppTimeoutDesc* usercenter_timeout = PD()->get_src_app_timeout("usercenter", aspreq_data.src_id[0],
                aspreq_data.chargelog[0].app_sid, aspreq_data.chargelog[0].tu);
        if (usercenter_timeout) {
            aspreq_data.usercenter_read_timeout = usercenter_timeout->timeout();
            CDEBUG_LOG("get usercenter timeout config is %d", aspreq_data.usercenter_read_timeout);
        }
    }
    if (g_switches_on(intentservice_set_read_timeout)) {
        const char* cur_isp = PD()->self_isp();
        const SrcAppTimeoutDesc* intentservice_timeout = PD()->get_src_app_timeout("intentservice", aspreq_data.src_id[0],
                aspreq_data.chargelog[0].app_sid, aspreq_data.chargelog[0].tu, cur_isp);
        if (intentservice_timeout) {
            aspreq_data.intentservice_read_timeout = intentservice_timeout->timeout();
            CDEBUG_LOG("get intentservice timeout config is %d", aspreq_data.intentservice_read_timeout);
        }
    }
}

// get action_type
void ReqProcessModule::parse_action_type(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char action_type[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ACTION_TYPE,
                    action_type, NORMAL_BUFFER_LEN)) {
            aspreq_data.action_type = atoi(action_type);
        } else {
            aspreq_data.action_type = -1;
        }
    }
    CDEBUG_LOG("action_type[%d]", aspreq_data.action_type);
}

char AIGC_STYLE_SCORE_DICT[] = "aigc_style_score_dict";
void ReqProcessModule::parse_bes_article_content(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_TITLE,
                    aspreq_data.bes_arti_title, sizeof(aspreq_data.bes_arti_title))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.bes_arti_title);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_CATEGORY,
                    aspreq_data.bes_arti_category, sizeof(aspreq_data.bes_arti_category))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.bes_arti_category);
        }
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_LABEL,
                    aspreq_data.bes_arti_label, sizeof(aspreq_data.bes_arti_label))) {
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.bes_arti_label);
        }
    }
    CDEBUG_LOG("parse bes article content");
    CDEBUG_LOG("bes title[%s], bes category[%s], bes label[%s]",
            aspreq_data.bes_arti_title, aspreq_data.bes_arti_category, aspreq_data.bes_arti_label);


    int src_id = aspreq_data.src_id[0];
    const std::string& aigc_title_srcids = PD()->global_params_conf->aigc_title_srcids();
    if (g_switches_on(enable_aigc_title) && is_src_in_config(aigc_title_srcids, src_id)
            && strlen(aspreq_data.bes_arti_category) > 0) {
        std::vector<std::string> category_vector;
        string_split(category_vector, aspreq_data.bes_arti_category, ',', false);

        std::vector<std::pair<std::string, uint32_t>> aigc_style_vec;
        std::unordered_set<std::string> dedup_style_set;
        for (const auto& category : category_vector) {
            CDEBUG_LOG("category[%s]", category.c_str());
            const feed::feedas::new_dict::z::AigcStyleScoreDict::V* result_ptr = nullptr;
            if ((result_ptr = AigcStyleScoreDict::seek(category.c_str())) == nullptr) {
                continue;
            }

            if (dedup_style_set.find(result_ptr->style().c_str()) != dedup_style_set.end()) {
                continue;
            }

            dedup_style_set.emplace(result_ptr->style().c_str());
            aigc_style_vec.emplace_back(std::make_pair(result_ptr->style().c_str(), result_ptr->score()));
            CDEBUG_LOG("category[%s] style[%s] score[%u]", 
                category.c_str(), result_ptr->style().c_str(), result_ptr->score());
        }

        if (aigc_style_vec.empty()) {
            return;
        }

        // 按照词表中给出的score排序，后续请求xbox的时候使用第一个style
        if (g_switches_on(aigc_title_style_sort) && aigc_style_vec.size() > 1) {
            auto result = std::max_element(aigc_style_vec.begin(), aigc_style_vec.end(), 
                [](std::pair<std::string, uint32_t> a, std::pair<std::string, uint32_t> b)
                {
                    return a.second < b.second;
                });
            aspreq_data.aigc_style = result->first;
        } else {
            aspreq_data.aigc_style = aigc_style_vec[0].first;
        }

        CDEBUG_LOG("select aigc_style[%s]", aspreq_data.aigc_style.c_str());
    }
}

void ReqProcessModule::parse_bes_arti_fields(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_ID, 
                aspreq_data.bes_arti_id, sizeof(aspreq_data.bes_arti_id))) {
        CDEBUG_LOG("get bes bes_arti_id[%s]", aspreq_data.bes_arti_id);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_AUTHOR_ID, 
                aspreq_data.bes_arti_author_id, sizeof(aspreq_data.bes_arti_author_id))) {
        CDEBUG_LOG("get bes bes_arti_author_id[%s]", aspreq_data.bes_arti_author_id);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_SOURCE, 
                aspreq_data.bes_arti_source, sizeof(aspreq_data.bes_arti_source))) {
        CDEBUG_LOG("get bes bes_arti_source[%s]", aspreq_data.bes_arti_source);
    }

    if (g_switches_on(parse_sdk_fields_to_asplog)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_CTNTS_L1, 
                    aspreq_data.bes_arti_ctnts_l1, sizeof(aspreq_data.bes_arti_ctnts_l1))) {
            CDEBUG_LOG("get bes bes_arti_ctnts_l1[%s]", aspreq_data.bes_arti_ctnts_l1);
        }

        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_CTNTS_L2, 
                    aspreq_data.bes_arti_ctnts_l2, sizeof(aspreq_data.bes_arti_ctnts_l2))) {
            CDEBUG_LOG("get bes bes_arti_ctnts_l2[%s]", aspreq_data.bes_arti_ctnts_l2);
        }

        char tmp_buf[FEED_MAX_QUERY_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_CHPTR_NUM, 
                    tmp_buf, FEED_MAX_QUERY_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.bes_arti_chptr_num);
            CDEBUG_LOG("get bes bes_arti_chptr_num[%lu]", aspreq_data.bes_arti_chptr_num);
        }

        tmp_buf[0] = '\0';
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_ARTI_SERIES_STAT, 
                    tmp_buf, FEED_MAX_QUERY_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.bes_arti_series_stat);
            CDEBUG_LOG("get bes bes_arti_series_stat[%u]", aspreq_data.bes_arti_series_stat);
        }

        tmp_buf[0] = '\0';
        if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_INFO_GENDER, 
                    tmp_buf, FEED_MAX_QUERY_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.user_info_gender);
            CDEBUG_LOG("get bes user_info_gender[%u]", aspreq_data.user_info_gender);
        }

        if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_INFO_FAV_BOOK, 
                    aspreq_data.user_info_fav_book, sizeof(aspreq_data.user_info_fav_book))) {
            CDEBUG_LOG("get bes user_info_fav_book[%s]", aspreq_data.user_info_fav_book);
        }
    }
}

char BES_TU_TO_MIN_CPM_DICT[] = "bes_tu_to_min_cpm_dict";
char BES_MINCPM_ADJUST_RATIO_DICT[] = "bes_mincpm_adjust_ratio_dict";
char MIN_CPM_CHECK_DICT[] = "min_cpm_check_dict";
void ReqProcessModule::parse_min_cpm(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char min_cpm[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MIN_CPM,
                    min_cpm, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(min_cpm, &(aspreq_data.min_cpm));
        }
    }
    if g_switches_on(bes_set_asplog_mincpm) {
        aspreq_data.media_min_cpm = aspreq_data.min_cpm;
        CDEBUG_LOG("feedas: media_min_cpm[%lu]", aspreq_data.media_min_cpm);
    }
    // 针对部分联盟tu没有设置 adcpm 门槛，在这块可以通过字典配置，进行tu的保价(ecpm)
    const feed::feedas::new_dict::z::BesTuToMinCpmDict::V* bes_tu_to_min_cpm_dict_ptr = NULL;
    const char* tu = aspreq_data.chargelog[0].tu;
    if (tu == NULL || tu[0] == '\0') {
        return;
    }
    bool hit_pd_mincpm = false;
    if (g_switches_on(bes_pd_tu_adjust_mincpm_prority)) {
        if (aspreq_data.enable_expected_cpm) {
            aspreq_data.min_cpm = aspreq_data.expected_min_cpm;
            hit_pd_mincpm = true;
            td._bes_pd_tu_mincpm_strategy = 1;
            CDEBUG_LOG("tu[%s] enable_expected_cpm[%u] corresponding expected_min_cpm[%llu] "
                "min_cpm[%llu], bes_pd_tu_mincpm_strategy[%u]", tu, aspreq_data.enable_expected_cpm, aspreq_data.expected_min_cpm,
                aspreq_data.min_cpm, td._bes_pd_tu_mincpm_strategy);
        } else if ((bes_tu_to_min_cpm_dict_ptr = BesTuToMinCpmDict::seek(tu)) != NULL) {
            aspreq_data.min_cpm = bes_tu_to_min_cpm_dict_ptr->min_cpm();
            hit_pd_mincpm = true;
            td._bes_pd_tu_mincpm_strategy = 2;
            CDEBUG_LOG("tu[%s] seek bes_tu_to_min_cpm_dict dict_min_cpm[%llu] to min_cpm[%llu] "
                "bes_pd_tu_mincpm_strategy[%u]", tu, bes_tu_to_min_cpm_dict_ptr->min_cpm(), aspreq_data.min_cpm);
        }

        if (g_switches_on(bes_mvp_update_v5) && hit_pd_mincpm) {
            td._bes_flow_adcpm_type = BES_FLOW_MINCPM_OFFLINE;
            CDEBUG_LOG("tu[%s] mincpm[%lu] bes_flow_adcpm_type[%lu]", 
                    tu, aspreq_data.min_cpm, td._bes_flow_adcpm_type);
        }

        // bes_tu_type pd asp_log
        if (g_switches_on(enable_bes_tu_type_asp_log) && hit_pd_mincpm) {
            td.bes_adcpm_flow_type = BES_PD_FLOW;
            CDEBUG_LOG("tu[%s] corresponding flow_type[%u]", tu, td.bes_adcpm_flow_type);
        }
    } else {
        if ((bes_tu_to_min_cpm_dict_ptr = BesTuToMinCpmDict::seek(tu)) != NULL) {
            aspreq_data.min_cpm = bes_tu_to_min_cpm_dict_ptr->min_cpm();
            CDEBUG_LOG("bes_tu_to_min_cpm_dict->min_cpm[%lu]", aspreq_data.min_cpm);

            if (g_switches_on(bes_mvp_update_v5)) {
                td._bes_flow_adcpm_type = BES_FLOW_MINCPM_OFFLINE;
                CDEBUG_LOG("tu[%s] mincpm[%lu] bes_flow_adcpm_type[%lu]", 
                        tu, aspreq_data.min_cpm, td._bes_flow_adcpm_type);
            }

            // bes_tu_type pd asp_log
            if (g_switches_on(enable_bes_tu_type_asp_log)) {
                td.bes_adcpm_flow_type = BES_PD_FLOW;
                CDEBUG_LOG("tu[%s] corresponding flow_type[%u]", tu, td.bes_adcpm_flow_type);
            }
        }
    }
    if g_switches_on(bes_set_asplog_mincpm) {
        aspreq_data.strategy_min_cpm = aspreq_data.min_cpm;
        CDEBUG_LOG("feedas: strategy_min_cpm[%lu]", aspreq_data.strategy_min_cpm);
    }

    // cpm 单位分
    // strategy_min_cpm 查词表拿到的底价
    // media_min_cpm 媒体希望的底价 一般是非pd tu有值 默认2
    // expected_min_cpm pd tu底价
    if (g_switches_on(min_cpm_check)) {
        if (g_switches_on(bes_pd_tu_adjust_mincpm_prority) && hit_pd_mincpm) {
            CDEBUG_LOG("pd tu[%s] hit dict logic[%u], skip protect tecpm", tu, hit_pd_mincpm);
            return;
        }
        uint64_t max_adcpm = std::floor(PD()->global_params_conf->max_adcpm() / 1000);
        uint64_t tecpm = std::min(max_adcpm, std::max(aspreq_data.media_min_cpm, aspreq_data.expected_min_cpm));
        uint32_t layer = std::floor(tecpm / 10000); // 将ecpm按100分桶 由max_adcpm保证最多20个分桶
        
        
        const feed::feedas::new_dict::z::MinCpmCheckDict::V* res_ptr = MinCpmCheckDict::seek(layer);
        bool if_hit = res_ptr != nullptr;
        uint32_t mode = if_hit ? res_ptr->mode() : 1; // 是否根据tecpm对min_cpm做限制, 默认是
        float ratio = if_hit ? res_ptr->ratio() : 0.5; // max(tecpm*ratio, min_cpm)

        if (mode == 1) {
            aspreq_data.min_cpm = std::max(static_cast<uint64_t>(tecpm * ratio), aspreq_data.min_cpm);
        } 
        CDEBUG_LOG("tu[%s] strategy_min_cpm[%ld] media_min_cpm[%ld] expected_min_cpm[%ld] "
                "if_hit[%d] mode[%d] ratio[%.2f] -> min_cpm[%ld]",
                tu, aspreq_data.strategy_min_cpm, aspreq_data.media_min_cpm, aspreq_data.expected_min_cpm,
                if_hit, mode, ratio, aspreq_data.min_cpm);

    }
    if (g_switches_on(enable_bes_min_cpm_ratio)) {
        CDEBUG_LOG("bes_min_cpm_ratio");
        const feed::feedas::new_dict::z::BesMincpmAdjustRatioDict::V* bes_mincpm_adjust_ratio_dict_ptr = NULL;
        const char* tu = aspreq_data.chargelog[0].tu;
        if (tu == NULL || tu[0] == '\0') {
            return;
        }

        if ((bes_mincpm_adjust_ratio_dict_ptr = BesMincpmAdjustRatioDict::seek(tu)) != NULL) {
            aspreq_data.min_cpm = bes_mincpm_adjust_ratio_dict_ptr->min_cpm_ratio() * aspreq_data.min_cpm;
            CDEBUG_LOG("bes_mincpm_adjust_ratio_dict_ptr->min_cpm[%lu]", aspreq_data.min_cpm);
        }

    }

    CDEBUG_LOG("min_cpm[%lu]", aspreq_data.min_cpm);
}

void ReqProcessModule::parse_device_type(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char device_type[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_DEVICE_TYPE,
                    device_type, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("raw device type[%s]", device_type);
            convert_to_uint32(device_type, &(aspreq_data.bes_device_type));
        }
    }
    CDEBUG_LOG("device type[%u]", aspreq_data.bes_device_type);
}

void ReqProcessModule::parse_gd_request_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    CDEBUG_LOG("parse gd request info is on");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char go_gd[NORMAL_BUFFER_LEN] = {0}; 
    char gd_extra_info[FEEDAS_MAX_LINE_SIZE * 2 + NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, GO_GD,
            go_gd, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(go_gd, &(aspreq_data.go_gd));
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, GD_EXTRA_INFO,
                gd_extra_info, FEEDAS_MAX_LINE_SIZE * 2 + NORMAL_BUFFER_LEN)) {
        try {
            rapidjson::Document json_gd_extra_info;
            json_gd_extra_info.Parse<0>(gd_extra_info);
            if (json_gd_extra_info.HasParseError()) {
                CWARNING_LOG("gd_extra_info json parse failed");
                return;
            }
            if (json_gd_extra_info.IsObject() 
                     && json_gd_extra_info.HasMember("gd_order_freq") && json_gd_extra_info["gd_order_freq"].IsString()) {
                if (snprintf(aspreq_data.gd_order_freq, sizeof(aspreq_data.gd_order_freq), "%s", json_gd_extra_info["gd_order_freq"].GetString()) < 0) {
                    CWARNING_LOG("snprintf gd_order_freq error");
                    return;
                }
            }
            if (json_gd_extra_info.IsObject() 
                    && json_gd_extra_info.HasMember("gd_trade_freq") && json_gd_extra_info["gd_trade_freq"].IsString()) {
                if (snprintf(aspreq_data.gd_trade_freq, sizeof(aspreq_data.gd_trade_freq), "%s", json_gd_extra_info["gd_trade_freq"].GetString()) < 0) {
                    CWARNING_LOG("snprintf gd_trade_freq error");
                    return;
                }
            }
            if (g_switches_on(add_geed_ext_info)) {
                if (json_gd_extra_info.IsObject()
                        && json_gd_extra_info.HasMember("ext_info") && json_gd_extra_info["ext_info"].IsString()) {
                    if (snprintf(aspreq_data.gd_ext_info, sizeof(aspreq_data.gd_ext_info), "%s", json_gd_extra_info["ext_info"].GetString()) < 0) {
                        CWARNING_LOG("snprintf ext_info error");
                        return;
                    }
                    if (g_switches_on(enable_ipdx_support_other_pidcid)) {
                        rapidjson::Document json_ext_info;
                        json_ext_info.Parse<0>(json_gd_extra_info["ext_info"].GetString());
                        CDEBUG_LOG("json_ext_info Parse[%s]", json_gd_extra_info["ext_info"].GetString());
                        if (json_ext_info.IsObject()
                        && json_ext_info.HasMember("ipdx") && json_ext_info["ipdx"].IsString()) {
                            CDEBUG_LOG("json_ext_info ipdx Parse[%s]", json_ext_info["ipdx"].GetString());
                            rapidjson::Document json_ipdx;
                            json_ipdx.Parse<0>(json_ext_info["ipdx"].GetString());
                            if (json_ipdx.IsObject()
                                && json_ipdx.HasMember("ip") && json_ipdx["ip"].IsString()) { 
                                CDEBUG_LOG("json_ext_info ip Parse[%s]", json_ipdx["ip"].GetString());
                                std::string str_ipdx_ip = json_ipdx["ip"].GetString();
                                std::replace(str_ipdx_ip.begin(), str_ipdx_ip.end(), 'X', '.');
                                uint32_t ip_int = 0;
                                CDEBUG_LOG("json_ext_info str_ipdx_ip[%s]", str_ipdx_ip.c_str());
                                if (inet_pton(AF_INET, str_ipdx_ip.c_str(), &ip_int) <= 0) {
                                    CWARNING_LOG("trans ip error,%s",str_ipdx_ip.c_str());
                                    return;
                                }
                                aspreq_data.ipdx_ip = ip_int;
                                CDEBUG_LOG("json_ext_info int_ip[%u]", aspreq_data.ipdx_ip);
                            }
                        }
                    }
                    
                }
                CDEBUG_LOG("json_gd_extra_info get gd_ext_info[%s]", aspreq_data.gd_ext_info);
            }
            
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            return;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            return;
        } catch (...) {
            CWARNING_LOG("other except");
            return;
        }
    }
    //go_gd 为0表示不需要请求 GD，这种情况下将 ignore_module 加8，用于 feedproxy 不请求 GD
    if (aspreq_data.go_gd == 0) {
        // 8 是在 feedproxy_proto 中定义的常量
        if (g_switches_on(fix_ignore_proxy_module)) {
            aspreq_data.bes_stra.ignore_proxy_module |= 8;
        } else {
            aspreq_data.bes_stra.ignore_proxy_module += 8;
        }
    }

    //parse bdapp query
    if (g_switches_on(geed_add_bdapp_query)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BDAPP_QUERY,
                aspreq_data.bdapp_query, sizeof(aspreq_data.bdapp_query))) {
            CDEBUG_LOG("get bdapp_query[%s]", aspreq_data.bdapp_query);
        }
    }

    CDEBUG_LOG("go_gd[%d] ignore_module[%d]", aspreq_data.go_gd, aspreq_data.bes_stra.ignore_proxy_module);
    CDEBUG_LOG("gd_order_freq[%s] gd_trade_freq[%s] gd_ext_info[%s]", aspreq_data.gd_order_freq, aspreq_data.gd_trade_freq, aspreq_data.gd_ext_info);
}

void ReqProcessModule::parse_feed_upload_list(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_UPLOAD_LIST,
                    aspreq_data.feed_upload_list, sizeof(aspreq_data.feed_upload_list))) {
            char trans_buf[FEED_UPLOAD_LIST_MAX_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.feed_upload_list);
            CDEBUG_LOG("aspreq get feed_upload_list:[%s]", aspreq_data.feed_upload_list);
            //parse feed_upload_list
            if (aspreq_data.feed_upload_list[0] != 0) {
                try {
                    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                    if (NULL == curr_ctx) {
                        return;
                    }
                    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                    if (NULL == p_resource_pool) {
                        return;
                    }
                    std::vector<bsl::string>& metainfo_id_vec = curr_ctx->get_metainfo_id_vec();
                    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                    bsl::var::IVar& json_dict = jd.deserialize(aspreq_data.feed_upload_list);
                    for (size_t i = 0; i < json_dict.size(); ++i) {
                        if (aspreq_data.feed_upload_news_id.empty()) {
                            aspreq_data.feed_upload_news_id.appendf("%s", json_dict[i]["a"].to_string().c_str());
                            aspreq_data.feed_upload_clk.appendf("%s", json_dict[i]["h"].to_string().c_str());
                            aspreq_data.feed_upload_news_mt.appendf("%s", json_dict[i]["i"].to_string().c_str());
                            aspreq_data.feed_upload_show_ts.appendf("%s", json_dict[i]["j"].to_string().c_str());
                            aspreq_data.feed_upload_clk_ts.appendf("%s", json_dict[i]["k"].to_string().c_str());
                        } else {
                            aspreq_data.feed_upload_news_id.appendf("#%s", json_dict[i]["a"].to_string().c_str());
                            aspreq_data.feed_upload_clk.appendf("#%s", json_dict[i]["h"].to_string().c_str());
                            aspreq_data.feed_upload_news_mt.appendf("#%s", json_dict[i]["i"].to_string().c_str());
                            aspreq_data.feed_upload_show_ts.appendf("#%s", json_dict[i]["j"].to_string().c_str());
                            aspreq_data.feed_upload_clk_ts.appendf("#%s", json_dict[i]["k"].to_string().c_str());
                        }
                        metainfo_id_vec.push_back(json_dict[i]["a"].to_string().c_str());
                    }
                    CDEBUG_LOG("feed_upload_news_id[%s] feed_upload_title[%s] feed_upload_category[%s] feed_upload_category_2[%s] "\
                            "feed_upload_src[%s] feed_upload_author_id[%s] feed_upload_tag[%s] feed_upload_clk[%s] feed_upload_news_mt[%s] "\
                            "feed_upload_show_ts[%s] feed_upload_clk_ts[%s]", 
                            aspreq_data.feed_upload_news_id.c_str(), aspreq_data.feed_upload_title.c_str(), 
                            aspreq_data.feed_upload_category.c_str(), aspreq_data.feed_upload_category_2.c_str(), 
                            aspreq_data.feed_upload_src.c_str(), aspreq_data.feed_upload_author_id.c_str(), aspreq_data.feed_upload_tag.c_str(), 
                            aspreq_data.feed_upload_clk.c_str(), aspreq_data.feed_upload_news_mt.c_str(), aspreq_data.feed_upload_show_ts.c_str(), 
                            aspreq_data.feed_upload_clk_ts.c_str());
                } catch (const bsl::Exception& cre) {
                    CWARNING_LOG("except:%s", cre.what());
                    CWARNING_LOG("except:%s", cre.stack());
                    CWARNING_LOG("process feed_upload_list[%s] fail.",
                            aspreq_data.feed_upload_list);
                } catch (...) {
                    CWARNING_LOG("process feed_upload_list[%s] fail for sth except happened",
                            aspreq_data.feed_upload_list);
                }
            }
        }
    }
}

void ReqProcessModule::parse_feed_upload_list_async(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_UPLOAD_LIST_ASYNC,
                    aspreq_data.feed_upload_list_async, sizeof(aspreq_data.feed_upload_list_async))) {
            char trans_buf[FEED_UPLOAD_LIST_MAX_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, aspreq_data.feed_upload_list_async);
            CDEBUG_LOG("aspreq get feed_upload_list_async:[%s]", aspreq_data.feed_upload_list_async);
            //parse feed_upload_list_async
            if (aspreq_data.feed_upload_list_async[0] != 0) {
                try {
                    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                    if (NULL == curr_ctx) {
                        return;
                    }
                    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                    if (NULL == p_resource_pool) {
                        return;
                    }
                    std::vector<bsl::string>& metainfo_id_vec = curr_ctx->get_metainfo_id_vec();
                    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                    bsl::var::IVar& json_dict = jd.deserialize(aspreq_data.feed_upload_list_async);
                    for (size_t i = 0; i < json_dict.size(); ++i) {
                        if (aspreq_data.feed_upload_news_id.empty()) {
                            aspreq_data.feed_upload_news_id.appendf("%s", json_dict[i]["a"].to_string().c_str());
                            aspreq_data.feed_upload_clk.appendf("%s", json_dict[i]["h"].to_string().c_str());
                            aspreq_data.feed_upload_news_mt.appendf("%s", json_dict[i]["i"].to_string().c_str());
                            aspreq_data.feed_upload_show_ts.appendf("%s", json_dict[i]["j"].to_string().c_str());
                            aspreq_data.feed_upload_clk_ts.appendf("%s", json_dict[i]["k"].to_string().c_str());
                            aspreq_data.feed_upload_refresh_count.appendf("%s",
                                    json_dict[i]["l"].to_string().c_str());
                        } else {
                            aspreq_data.feed_upload_news_id.appendf("#%s", json_dict[i]["a"].to_string().c_str());
                            aspreq_data.feed_upload_clk.appendf("#%s", json_dict[i]["h"].to_string().c_str());
                            aspreq_data.feed_upload_news_mt.appendf("#%s", json_dict[i]["i"].to_string().c_str());
                            aspreq_data.feed_upload_show_ts.appendf("#%s", json_dict[i]["j"].to_string().c_str());
                            aspreq_data.feed_upload_clk_ts.appendf("#%s", json_dict[i]["k"].to_string().c_str());
                            aspreq_data.feed_upload_refresh_count.appendf("#%s",
                                    json_dict[i]["l"].to_string().c_str());
                        }
                        metainfo_id_vec.push_back(json_dict[i]["a"].to_string().c_str());
                    }
                    CDEBUG_LOG("async feed_upload_news_id[%s] feed_upload_title[%s] feed_upload_category[%s] feed_upload_category_2[%s] "\
                            "feed_upload_src[%s] feed_upload_author_id[%s] feed_upload_tag[%s] feed_upload_clk[%s] feed_upload_news_mt[%s] "\
                            "feed_upload_show_ts[%s] feed_upload_clk_ts[%s] feed_upload_refresh_count[%s]", 
                            aspreq_data.feed_upload_news_id.c_str(), aspreq_data.feed_upload_title.c_str(), 
                            aspreq_data.feed_upload_category.c_str(), aspreq_data.feed_upload_category_2.c_str(), 
                            aspreq_data.feed_upload_src.c_str(), aspreq_data.feed_upload_author_id.c_str(), aspreq_data.feed_upload_tag.c_str(), 
                            aspreq_data.feed_upload_clk.c_str(), aspreq_data.feed_upload_news_mt.c_str(), aspreq_data.feed_upload_show_ts.c_str(), 
                            aspreq_data.feed_upload_clk_ts.c_str(), aspreq_data.feed_upload_refresh_count.c_str());
                } catch (const bsl::Exception& cre) {
                    CWARNING_LOG("except:%s", cre.what());
                    CWARNING_LOG("except:%s", cre.stack());
                    CWARNING_LOG("process feed_upload_list_async[%s] fail.",
                            aspreq_data.feed_upload_list);
                } catch (...) {
                    CWARNING_LOG("process feed_upload_list_async[%s] fail for sth except happened",
                            aspreq_data.feed_upload_list);
                }
            }
        }
    }
}

void ReqProcessModule::parse_news_show_clk(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (g_switches_on(flt_wise_news_show_clk) && aspreq_data.src_id[0] == 1093) {
        CDEBUG_LOG("parse_news_show_clk flt src_id[1093]");
        return;    
    }
    try {
        if (aspreq_data.feed_upload_news_id.empty()) {
            CDEBUG_LOG("feed_upload_list empty");
            return;
        }
        char value_buf[FEEDAS_LINE_SIZE] = {'\0'};
        int value_cnt = 0;
        std::vector<std::string> news_id_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_news_id.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_news_id size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_id_vec, value_buf, boost::is_any_of("#"));
        std::vector<std::string> news_cate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_cate_vec, value_buf, boost::is_any_of("#"));
        std::vector<std::string> news_subcate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category_2.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category_2 size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_subcate_vec, value_buf, boost::is_any_of("#"));
        std::vector<std::string> news_clk_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_clk.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_clk_vec, value_buf, boost::is_any_of("#"));
        std::vector<std::string> news_refresh_count_vec;
        if (g_switches_on(flt_async_news_show_clk)) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_refresh_count.c_str());
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("aspreq_data.feed_upload_refresh_count size more than[%d]", FEEDAS_LINE_SIZE);
            }
            boost::split(news_refresh_count_vec, value_buf, boost::is_any_of("#"));
        }
        uint32_t last_refresh_count_num = 0;
        char last_refresh_count[NORMAL_BUFFER_LEN] = {'\0'};
        sscanf(aspreq_data.refresh_count, "%u", &last_refresh_count_num);
        last_refresh_count_num -= 1;
        value_cnt = snprintf(last_refresh_count, NORMAL_BUFFER_LEN, "%u", last_refresh_count_num);
        if (value_cnt >= NORMAL_BUFFER_LEN || value_cnt < 0) {
            CWARNING_LOG("refresh_count size more than[%d]", NORMAL_BUFFER_LEN);
        }
        uint32_t news_len = news_clk_vec.size();
        if (news_id_vec.size() != news_len or news_cate_vec.size() != news_len 
                or news_subcate_vec.size() != news_len) {
            CDEBUG_LOG("news_len diff");
            return;
        }
        std::map<std::string, uint32_t> news_type_show_map;
        std::map<std::string, uint32_t> news_type_clk_map;
        std::map<std::string, uint32_t> news_cate_show_map;
        std::map<std::string, uint32_t> news_cate_clk_map;
        std::map<std::string, uint32_t> news_subcate_show_map;
        std::map<std::string, uint32_t> news_subcate_clk_map;
        uint32_t news_show_len = 0;
        uint32_t news_clk_len = 0;
        for (size_t i = 0; i < news_len; ++i) {
            if (g_switches_on(flt_async_news_show_clk) && aspreq_data.is_feed_async_ad == 2 
                    && news_refresh_count_vec.size() == news_len && news_refresh_count_vec[i] != last_refresh_count) {
                continue;
            }
            uint32_t news_clk_sign = 0;
            if (news_clk_vec[i] == "1") {
                news_clk_sign = 1;
            } else if (news_clk_vec[i] == "0") {
                news_clk_sign = 0;
            } else {
                continue;
            }
            news_show_len += 1;
            news_clk_len += news_clk_sign;

            std::vector<std::string> news_type_id_vec;
            boost::split(news_type_id_vec, news_id_vec[i], boost::is_any_of("_"));
            std::string news_type = news_type_id_vec[0];
            if (!news_type.empty()) {
                if (news_type_show_map.find(news_type) != news_type_show_map.end()) {
                    news_type_show_map[news_type] += 1;
                    news_type_clk_map[news_type] += news_clk_sign;
                } else {
                    news_type_show_map[news_type] = 1;
                    news_type_clk_map[news_type] = news_clk_sign;
                }
            }
            if (!news_cate_vec[i].empty()) {
                if (news_cate_show_map.find(news_cate_vec[i]) != news_cate_show_map.end()) {
                    news_cate_show_map[news_cate_vec[i]] += 1;
                    news_cate_clk_map[news_cate_vec[i]] += news_clk_sign;
                } else {
                    news_cate_show_map[news_cate_vec[i]] = 1;
                    news_cate_clk_map[news_cate_vec[i]] = news_clk_sign;
                }
            }
            if (!news_subcate_vec[i].empty()) {
                if (news_subcate_show_map.find(news_subcate_vec[i]) != news_subcate_show_map.end()) {
                    news_subcate_show_map[news_subcate_vec[i]] += 1;
                    news_subcate_clk_map[news_subcate_vec[i]] += news_clk_sign;
                } else {
                    news_subcate_show_map[news_subcate_vec[i]] = 1;
                    news_subcate_clk_map[news_subcate_vec[i]] = news_clk_sign;
                }
            }
        }

        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%u_%u", news_show_len, news_clk_len);
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("news_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        aspreq_data.news_show_clk = value_buf;

        for (std::map<std::string, uint32_t>::iterator iter = news_type_show_map.begin(); iter != news_type_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_type_show_map[iter->first], news_type_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_type_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_type_show_clk.empty()) {
                aspreq_data.news_type_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_type_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_type_clk_map[iter->first] > 0) {
                if (aspreq_data.news_type_clked.empty()) {
                    aspreq_data.news_type_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_type_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_cate_show_map.begin(); iter != news_cate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_cate_show_map[iter->first], news_cate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_cate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_cate_show_clk.empty()) {
                aspreq_data.news_cate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_cate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_cate_clk_map[iter->first] > 0) {
                if (aspreq_data.news_cate_clked.empty()) {
                    aspreq_data.news_cate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_cate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_subcate_show_map.begin(); iter != news_subcate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_subcate_show_map[iter->first], news_subcate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_subcate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_subcate_show_clk.empty()) {
                aspreq_data.news_subcate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_subcate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_subcate_clk_map[iter->first] > 0) {
                if (aspreq_data.news_subcate_clked.empty()) {
                    aspreq_data.news_subcate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_subcate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }
        CDEBUG_LOG("news_show_clk[%s] news_type_show_clk[%s] news_cate_show_clk[%s] news_subcate_show_clk[%s]", aspreq_data.news_show_clk.c_str(), 
                aspreq_data.news_type_show_clk.c_str(), aspreq_data.news_cate_show_clk.c_str(), aspreq_data.news_subcate_show_clk.c_str());
        CDEBUG_LOG("news_type_clked[%s] news_cate_clked[%s] news_subcate_clked[%s]", aspreq_data.news_type_clked.c_str(), 
                aspreq_data.news_cate_clked.c_str(), aspreq_data.news_subcate_clked.c_str()); 
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process news_show_clk fail.");
    } catch (...) {
        CWARNING_LOG("process news_show_clk fail for sth except happened");
    }
}

void ReqProcessModule::parse_async_next_req(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (g_switches_on(lightweight_retrieval_framework)){
        std::string lightweight_retrieval_pv_type = PD()->global_params_conf->lightweight_retrieval_pv_type();
        if (is_src_in_config(lightweight_retrieval_pv_type, aspreq_data.is_feed_async_ad)) {
            aspreq_data.high_quality_async_pv_level = 1;
            return;
        }
    }
    
    std::string lightweight_retrieval_graded_pv_type = PD()->global_params_conf->lightweight_retrieval_graded_pv_type();
    if (!is_src_in_config(lightweight_retrieval_graded_pv_type, aspreq_data.is_feed_async_ad)) {
        CDEBUG_LOG("no need to graded async_pv type[%u] , use full retrieval framework", aspreq_data.is_feed_async_ad);
        return;
    }
    CDEBUG_LOG("async_pv_type[%u] need to graded", aspreq_data.is_feed_async_ad);


    if (g_switches_on(after_read_pv_to_revelent_call)) {
        //is_feed_async_ad = 6 是阅后推流量
        if (aspreq_data.is_feed_async_ad == 6) {
            aspreq_data.high_quality_async_pv_level = 2;
            CDEBUG_LOG("parse high_quality_async_pv_level[%u]", aspreq_data.high_quality_async_pv_level);
            return;
        }
    }

    try {
        if (aspreq_data.feed_upload_news_id.empty()) {
            CDEBUG_LOG("feed_upload_list empty");
            return;
        }
        std::vector<std::string> news_clk_vec;
        int value_cnt = 0;
        char value_buf[FEEDAS_LINE_SIZE] = {'\0'};
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_clk.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_clk_vec, value_buf, boost::is_any_of("#"));
        std::vector<std::string> news_refresh_count_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_refresh_count.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_refresh_count size more than[%d]", FEEDAS_LINE_SIZE);
        }
        boost::split(news_refresh_count_vec, value_buf, boost::is_any_of("#"));

        uint32_t news_len = news_clk_vec.size();
        if (news_refresh_count_vec.size() != news_len) {
            CDEBUG_LOG("news_len diff");
            return;
        }
        uint32_t news_clk_len = 0;
        for (size_t i = 0; i < news_len && i < news_refresh_count_vec.size(); ++i) {
            if (news_refresh_count_vec[i] != aspreq_data.refresh_count) {
                continue;
            }
            uint32_t news_clk_sign = 0;
            if (news_clk_vec[i] == "1") {
                news_clk_sign = 1;
            } else {
                news_clk_sign = 0;
            }
            news_clk_len += news_clk_sign;

        }
        aspreq_data.async_news_click_len = news_clk_len;
        CDEBUG_LOG("current async_next_req async_news_click_len is [%u]", aspreq_data.async_news_click_len);
        uint32_t heavy_weight_pv_thr = PD()->global_params_conf->heavy_weight_pv_thr();
        CDEBUG_LOG("current async_next_req async_news_click_len is [%u], heavy_weight_pv_thr[%u]", aspreq_data.async_news_click_len, heavy_weight_pv_thr);
        if (aspreq_data.async_news_click_len < heavy_weight_pv_thr) {
           aspreq_data.high_quality_async_pv_level = 1;
           CDEBUG_LOG("current async_next_req is not a high quality pv");
        }
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process async_news_show_clk fail.");
    } catch (...) {
        CWARNING_LOG("process async_news_show_clk fail for sth except happened");
    }
}

// 阅后推异步pv楼层rank信息
int ReqProcessModule::parse_feed_async_rank(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_ASYNC_RANK,
                tmp_buf, sizeof(tmp_buf))) {
            try {
                aspreq_data.feed_async_rank = boost::lexical_cast<int>(tmp_buf);
                if (aspreq_data.feed_async_rank > 50) {
                    aspreq_data.feed_async_rank = -1;
                }
                CDEBUG_LOG("parse feed_async_rank[%s], value[%d]", tmp_buf, aspreq_data.feed_async_rank);
            } catch (...) {
                aspreq_data.feed_async_rank = -1;
                CWARNING_LOG("parse feed_async_rank[%s] failed!", tmp_buf);
            }
        }
    }

    return 0;
}

// 阅后推异步pv楼层rank信息
int ReqProcessModule::parse_feed_async_position_step(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_ASYNC_POSITION_STEP,
                tmp_buf, sizeof(tmp_buf))) {
            try {
                aspreq_data.feed_async_position_step = boost::lexical_cast<int>(tmp_buf);
                if (aspreq_data.feed_async_position_step > 50) {
                    aspreq_data.feed_async_position_step = -1;
                }
                CDEBUG_LOG("parse feed_async_position_step[%s], value[%d]", 
                        tmp_buf, aspreq_data.feed_async_position_step);
            } catch (...) {
                aspreq_data.feed_async_position_step = -1;
                CWARNING_LOG("parse feed_async_position_step[%s] failed!", tmp_buf);
            }
        }
    }

    return 0;
}

// 阅后推异步pv广告上下文自然资讯位置 & 样式信息
int ReqProcessModule::parse_feed_async_layout(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char temp_buf[FEED_ASYNC_LAYOUT_MAX_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_ASYNC_LAYOUT,
                    temp_buf, sizeof(temp_buf))) {
            char trans_buf[FEED_ASYNC_LAYOUT_MAX_LEN] = {0};
            TRANS_STR_TO_GBK(trans_buf, temp_buf);
            CDEBUG_LOG("aspreq get feed_async_layout:[%s]", temp_buf);
            //parse feed_async_layout
            if (temp_buf[0] != 0) {
                try {
                    ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                    if (NULL == curr_ctx) {
                        return -1;
                    }
                    bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                    if (NULL == p_resource_pool) {
                        return -1;
                    }

                    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                    bsl::var::IVar& json_dict = jd.deserialize(temp_buf);
                    for (size_t i = 0; i < json_dict.size(); ++i) {
                        std::string feed_async_layout_news_id = json_dict[i]["id"].to_string().c_str();
                        std::string feed_async_layout_mt = json_dict[i]["layout"].to_string().c_str();
                        int feed_async_pos = boost::lexical_cast<int>(json_dict[i]["pos"].to_string().c_str());
                        
                        aspreq_data.feed_async_pos_newid_map[feed_async_pos] = feed_async_layout_news_id;
                        aspreq_data.feed_async_pos_layout_map[feed_async_pos] = feed_async_layout_mt;
                        aspreq_data.feed_async_pos_max_val = std::max(
                                aspreq_data.feed_async_pos_max_val, feed_async_pos);
                        aspreq_data.feed_async_pos_min_val = std::min(
                                aspreq_data.feed_async_pos_min_val, feed_async_pos);

                        CDEBUG_LOG("feed_async_layout add new id[%s] layout[%s] pos[%d]",
                                feed_async_layout_news_id.c_str(), feed_async_layout_mt.c_str(), feed_async_pos);
                    }

                    CDEBUG_LOG("feed_async_pos_max_val[%d] feed_async_pos_min_val[%d]",
                            aspreq_data.feed_async_pos_max_val, aspreq_data.feed_async_pos_min_val);
                } catch (...) {
                    aspreq_data.feed_async_pos_max_val = 99999;
                    aspreq_data.feed_async_pos_min_val = -99999;
                    CWARNING_LOG("process feed_async_layout[%s] fail for sth except happened",
                            temp_buf);
                }
            }
        }
    }

    return 0;
}

// 主列表页上次pv最后一条广告后的自然资讯条数解析
int ReqProcessModule::parse_feed_prev_fc(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, FEED_PREV_FC,
                tmp_buf, sizeof(NORMAL_BUFFER_LEN))) {
            try {
                aspreq_data.feed_prev_fc = boost::lexical_cast<int>(tmp_buf);
                if (aspreq_data.feed_prev_fc < 0 || aspreq_data.feed_prev_fc > 50) {
                    aspreq_data.feed_prev_fc = -1;
                }
                CDEBUG_LOG("parse feed_prev_fc[%s], value[%d]", tmp_buf, aspreq_data.feed_prev_fc);
            } catch (...) {
                aspreq_data.feed_prev_fc = -1;
                CWARNING_LOG("parse feed_prev_fc[%s] failed!", tmp_buf);
            }
        }
    }

    return 0;
}

// 首屏广告露出高度
int ReqProcessModule::parse_content_area_height(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, CONTENT_AREA_HEIGHT,
                aspreq_data.content_area_height, sizeof(aspreq_data.content_area_height))) {
            CDEBUG_LOG("parse content_area_height[%s]", aspreq_data.content_area_height);
        }
    }

    return 0;
}

// 付费调起用户
int ReqProcessModule::parse_is_external_invoke(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, IS_EXTERNAL_INVOKE,
                aspreq_data.is_external_invoke, sizeof(aspreq_data.is_external_invoke))) {
            CDEBUG_LOG("parse is_external_invoke[%s]", aspreq_data.is_external_invoke);
        }
    }

    return 0;
}

// 用户侧用户分类(沉默用户、敏感用户等)
int ReqProcessModule::parse_feed_gr_user_type(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_TYPE,
                tmp_buf, sizeof(NORMAL_BUFFER_LEN))) {
            try {
                aspreq_data.feed_gr_user_type = boost::lexical_cast<int>(tmp_buf);
                CDEBUG_LOG("parse feed_gr_user_type[%s], value[%d]", 
                        tmp_buf, aspreq_data.feed_gr_user_type);
            } catch (...) {
                aspreq_data.feed_gr_user_type = -1;
                CWARNING_LOG("parse feed_gr_user_type[%s] failed!", tmp_buf);
            }
        }
    }

    // user_type monitor
    bool is_new_user_type = true;
    std::vector<uint32_t> feed_gr_user_type_vec;
    std::string feed_gr_user_type_list_str = PD()->global_params_conf->feed_gr_user_type_list_str();
    parse_string_into_int_vector(feed_gr_user_type_list_str, feed_gr_user_type_vec);

    for (size_t idx = 0; idx < feed_gr_user_type_vec.size(); ++idx) {
        int tmp_user_type = (int)feed_gr_user_type_vec[idx];
        bsl::string monitor_name = "feed_gr_user_type_";
        monitor_name.appendf("%d", tmp_user_type);
        if (tmp_user_type == aspreq_data.feed_gr_user_type) {
            is_new_user_type = false;
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, monitor_name.c_str(),
                    "process_7to5");
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, monitor_name.c_str(),
                    "process_7to5");
        }
    }
    if (is_new_user_type) {
        bsl::string monitor_name = "feed_gr_user_type_";
        monitor_name.appendf("%d", aspreq_data.feed_gr_user_type);
        ubmonitor::monitor_record_general_value(q_ctx, -1.0, monitor_name.c_str(),
                "process_7to5");
    }

    return 0;
}

// 用户侧允许的（列表页首屏）广告最高展现楼层
int ReqProcessModule::parse_feed_gr_highest_allow_pos(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, HIGHEST_ALLOW_POS,
                tmp_buf, sizeof(NORMAL_BUFFER_LEN))) {
            try {
                aspreq_data.feed_gr_highest_allow_pos = boost::lexical_cast<int>(tmp_buf);
                CDEBUG_LOG("parse feed_gr_highest_allow_pos[%s], value[%d]", 
                        tmp_buf, aspreq_data.feed_gr_highest_allow_pos);
            } catch (...) {
                aspreq_data.feed_gr_highest_allow_pos = -1;
                CWARNING_LOG("parse feed_gr_highest_allow_pos[%s] failed!", tmp_buf);
            }
        }
    }

    return 0;
}

// 用户侧是否允许pv内展现广告标识
int ReqProcessModule::parse_feed_gr_allow_ads_flag(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ALLOW_ADS_FLAG,
                tmp_buf, sizeof(NORMAL_BUFFER_LEN))) {
            try {
                aspreq_data.feed_gr_allow_ads_flag = boost::lexical_cast<int>(tmp_buf);
                CDEBUG_LOG("parse feed_gr_allow_ads_flag[%s], value[%d]", 
                        tmp_buf, aspreq_data.feed_gr_allow_ads_flag);
            } catch (...) {
                aspreq_data.feed_gr_allow_ads_flag = -1;
                CWARNING_LOG("parse feed_gr_allow_ads_flag[%s] failed!", tmp_buf);
            }
        }
    }

    return 0;
}

// 主列表页各细分场景的浏览时长
int ReqProcessModule::parse_usa(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, USA,
                tmp_buf, sizeof(tmp_buf))) {
            try {
                int usa_cct = 0;
                for (base::StringSplitter pusa(tmp_buf, '#'); pusa; ++pusa, ++usa_cct) {
                    if (usa_cct == 2) {
                        // 上次pv自然咨询浏览时间数据统计
                        int usa_bt_cct = 0;
                        std::string usa_bt_split_str(pusa.field(), pusa.length());
                        for (base::StringSplitter pb_time(usa_bt_split_str.c_str(), '|'); 
                                pb_time; ++pb_time, ++usa_bt_cct) {
                            if (usa_bt_cct == 0 || usa_bt_cct == 2) {
                                continue;
                            }
                            std::string usa_bt_str(pb_time.field(), pb_time.length());
                            double browsing_time = boost::lexical_cast<double>(usa_bt_str);
                            aspreq_data.usa_browsing_time_last_pv += browsing_time;
                            CDEBUG_LOG("usa split browsing_time[%.2lf], usa_bt_cct[%d]",
                                    browsing_time, usa_bt_cct);
                        }
       
                    } else if (usa_cct == 1) {
                        // session内自然咨询浏览时间数据统计
                        int usa_bt_cct = 0;
                        std::string usa_bt_split_str(pusa.field(), pusa.length());
                        for (base::StringSplitter pb_time(usa_bt_split_str.c_str(), '|'); 
                                pb_time; ++pb_time, ++usa_bt_cct) {
                            if (usa_bt_cct == 0 || usa_bt_cct == 2) {
                                continue;
                            }
                            std::string usa_bt_str(pb_time.field(), pb_time.length());
                            double browsing_time = boost::lexical_cast<double>(usa_bt_str);
                            aspreq_data.usa_browsing_time_session += browsing_time;
                            CDEBUG_LOG("usa split browsing_time[%.2lf], session usa_bt_cct[%d]",
                                    browsing_time, usa_bt_cct);
                        }
                        
                    }
                }
                CDEBUG_LOG("usa[%s], browsing_time session[%.2lf] last_pv[%.2lf]", tmp_buf, 
                        aspreq_data.usa_browsing_time_session, aspreq_data.usa_browsing_time_last_pv);
            } catch (...) {
                aspreq_data.usa_browsing_time_last_pv = 0;
                CWARNING_LOG("parse usa[%s] failed", tmp_buf);
            }
        } else {
            aspreq_data.usa_browsing_time_last_pv = -1;
            aspreq_data.usa_browsing_time_session = -1;
            CDEBUG_LOG("usa is invalid");
        }
    }

    return 0;
}

//解析new_eid，由于 tianlu 对 eid 有16个的长度截断，导致获取的原eid 部分缺失，因此 AFD 新增透传字段 new_eid 表示全量的eid，用于下游处理
void ReqProcessModule::parse_new_eid(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, NEW_EID, 
                aspreq_data.new_eid, sizeof(aspreq_data.new_eid))) {
        //AFD 透传的 new_eid 按照 "_" 分隔，和现eid格式保持一致
        CDEBUG_LOG("get new_eid[%s]", aspreq_data.new_eid);
    }
}


//从prepare module迁移过来
int ReqProcessModule::create_query_sign(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    CHECK_WARNING_RETURN(env);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (aspreq_data.original_query[0] == '\0') {
        CDEBUG_LOG("original_query is empty");
        return 0;
    }
    int create_ret = creat_sign_fs64(
            aspreq_data.original_query, sizeof(aspreq_data.original_query), 
            &aspreq_data.original_query_sign[0], &aspreq_data.original_query_sign[1]);

    if (FLAGS_bda_test) {
        create_ret = creat_sign_fs64(
                aspreq_data.original_query, strlen(aspreq_data.original_query), 
                &aspreq_data.original_query_sign[0], &aspreq_data.original_query_sign[1]);
    }

    CHECK_STAT((create_ret !=0), -1, "failed to creat_sign_fs64 for [%s]",
            aspreq_data.original_query);
    CDEBUG_LOG("original_query[%s] has sign_0[%d], sign_1[%d]",
            aspreq_data.original_query,
            aspreq_data.original_query_sign[0],
            aspreq_data.original_query_sign[1]);
    return 0;
}
//从prepare module迁移过来
int ReqProcessModule::compute_cmatch(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    CHECK_WARNING_RETURN(env);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        // 一开始数据源不会很多，因此遍历可以接受，后续也可以改成dict
        size_t src_info_size = PD()->src_info_conf->src_infos_size();
        bool hit_src_conf = false;
        for (size_t s_idx = 0; s_idx < src_info_size; ++s_idx) {
            const SrcInfoDesc& src_info = PD()->src_info_conf->src_infos(s_idx);
            if (src_info.src_id() != aspreq_data.src_id[i]) {
                continue;
            }
            aspreq_data.cmatch[i] = aspreq_data.is_inner ? 
                src_info.inner_cmatch() : src_info.outer_cmatch();
            aspreq_data.ctr_cmatch[i] = src_info.ctr_cmatch();
            aspreq_data.roiq_cmatch[i] = src_info.roiq_cmatch();
            if (g_switches_on(enable_eshow_convq)) {
                if (src_info.eshow_convq_cmatch()) {
                    aspreq_data.eshow_convq_cmatch[i] = src_info.eshow_convq_cmatch();
                }else{
                    aspreq_data.eshow_convq_cmatch[i] = src_info.inner_cmatch();
                }
            }
            hit_src_conf = true;
        }
        if (hit_src_conf == false) {
            CFATAL_LOG("src_id[%d] not found in src_info_conf", aspreq_data.src_id[i]);
            return -1;
        }
        CDEBUG_LOG("src_info_size[%lu], src[%d], cmatch[%d], ctr_cmatch[%d], roiq_cmatch[%d]",
                src_info_size, aspreq_data.src_id[i],
                aspreq_data.cmatch[i], aspreq_data.ctr_cmatch[i], aspreq_data.roiq_cmatch[i]);
        CDEBUG_LOG("src_info_size[%lu], eshow_convq[%d]", 
                src_info_size, aspreq_data.eshow_convq_cmatch[i]);
    }
    return 0;
}

char BES_PIC_IMAGE_TYPE_DICT[] = "bes_pic_image_type_dict";
char BES_MT_TRANSFORM_TU_BLACK_DICT[] = "bes_mt_transform_tu_black_dict";
char BES_TU_IMAGE_TYPE_DICT[] = "bes_tu_image_type_dict";

int ReqProcessModule::get_bes_pic_image_type_list(im::remix::QueryContext* q_ctx, 
    char* pic_width, 
    char* pic_height) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const feed::feedas::new_dict::z::BesPicImageTypeDict::V* bes_pic_image_type_res_ptr = NULL;
    const feed::feedas::new_dict::z::BesTuImageTypeDict::V* bes_tu_image_type_res_ptr = NULL;
    const char* tu = aspreq_data.chargelog[0].tu;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    if (tu == NULL || tu[0] == '\0') {
        return 0;
    }
    if ((bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(
                tu, pic_width, pic_height)) != NULL) {
        int bes_tu_image_type_size = bes_tu_image_type_res_ptr->image_type_list_size();
        for (int i = 0; i < bes_tu_image_type_size; ++i) {
            uint32_t tmp_image_type = bes_tu_image_type_res_ptr->image_type_list(i);
            TD(q_ctx).bes_pic_image_type_list.emplace_back(tmp_image_type);
            CDEBUG_LOG("pic_width[%s], pic_height[%s], image_type[%u]",
                    pic_width, pic_height, tmp_image_type);
        }
    } else if ((bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(
            "*", pic_width, pic_height)) != NULL) {
        int bes_tu_image_type_size =  bes_tu_image_type_res_ptr->image_type_list_size();
        for (int i = 0; i < bes_tu_image_type_size; ++i) {
            uint32_t tmp_image_type = bes_tu_image_type_res_ptr->image_type_list(i);
            TD(q_ctx).bes_pic_image_type_list.emplace_back(tmp_image_type);
            CDEBUG_LOG("pic_width[%s], pic_height[%s], image_type[%u]",
                    pic_width, pic_height, tmp_image_type);
        }
    } else if ((bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(
                tu, "0", "0")) != NULL) {
        int bes_tu_image_type_size =  bes_tu_image_type_res_ptr->image_type_list_size();
        for (int i = 0; i < bes_tu_image_type_size; ++i) {
            uint32_t tmp_image_type = bes_tu_image_type_res_ptr->image_type_list(i);
            TD(q_ctx).bes_pic_image_type_list.emplace_back(tmp_image_type);
        }
    } else if (g_switches_on(bes_appsid_get_image_type) && app_sid != NULL && app_sid[0] != '\0'
        && (bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(app_sid, "0", "0")) != NULL) {
        int bes_tu_image_type_size =  bes_tu_image_type_res_ptr->image_type_list_size();
        for (int i = 0; i < bes_tu_image_type_size; ++i) {
            uint32_t tmp_image_type = bes_tu_image_type_res_ptr->image_type_list(i);
            TD(q_ctx).bes_pic_image_type_list.emplace_back(tmp_image_type);
            CDEBUG_LOG("feedas: app_sid[%s] get image_type[%u]", app_sid, tmp_image_type);
        }  
    } else if (strlen(pic_width) == 0 &&
            (bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(
                "*", "0", "0")) != NULL) {
        int bes_tu_image_type_size =  bes_tu_image_type_res_ptr->image_type_list_size();
        for (int i = 0; i < bes_tu_image_type_size; ++i) {
            uint32_t tmp_image_type = bes_tu_image_type_res_ptr->image_type_list(i);
            TD(q_ctx).bes_pic_image_type_list.emplace_back(tmp_image_type);
        }
    }
    return 0;
}

int ReqProcessModule::set_bes_mt_transform_dicts(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    //aspreq_data.adapt_pic_width,aspreq_data.adapt_pic_height); 
    const feed::feedas::new_dict::z::BesPicImageTypeDict::V* bes_pic_image_type_res_ptr = NULL;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    if (tu == NULL || tu[0] == '\0') {
        return 0;
    }
    if (g_switches_on(bes_vivo_mt_support)) {
        if (g_switches_on(bes_vivo_interface_upgrade)) {
            static const uint32_t MAX_LEN = 32;
            char upgrade_pic_width[MAX_LEN] = {0};
            char upgrade_pic_height[MAX_LEN] = {0};
            for (size_t idx = 0; idx < aspreq_data.mt_group_list.size(); ++idx) {
                snprintf(upgrade_pic_width, sizeof(upgrade_pic_width), "%u", aspreq_data.mt_group_list[idx].width);
                snprintf(upgrade_pic_height, sizeof(upgrade_pic_height), "%u", aspreq_data.mt_group_list[idx].height);
                CDEBUG_LOG("interface upgrade: pic_width:[%s], pic_height:[%s]",
                     upgrade_pic_width, upgrade_pic_height);
                get_bes_pic_image_type_list(q_ctx, upgrade_pic_width, upgrade_pic_height);
                if (g_switches_on(bes_enable_banner_transform)) {
                    uint32_t mt_id = 0;
                    if (convert_to_uint32(aspreq_data.mt_group_list[idx].mt_id.c_str(), &mt_id) != 0) {
                        CDEBUG_LOG("feedas: convert mt_id fail");
                    }
                    uint32_t req_width = aspreq_data.mt_group_list[idx].width;
                    uint32_t req_height = aspreq_data.mt_group_list[idx].height;
                    if (mt_id != BES_BANNER && mt_id != BES_BANNER_DOWNLOAD 
                        && req_width != 800 && req_height != 120) {
                        td.bes_banner_transform_identify_ziti.insert(mt_id);
                        CDEBUG_LOG("feedas: bes_banner_transform_identify_ziti insert[%u]", mt_id);
                    }
                }
            }
        } else {
            get_bes_pic_image_type_list(q_ctx, aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height);
        }
    } else {
        if ((bes_pic_image_type_res_ptr = BesPicImageTypeDict::seek(
                    aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height)) != NULL) {
            int bes_pic_image_type_res_size = bes_pic_image_type_res_ptr->image_type_list_size();
            for (int i = 0; i < bes_pic_image_type_res_size; ++i) {
                uint32_t tmp_image_type = bes_pic_image_type_res_ptr->image_type_list(i);
                TD(q_ctx).bes_pic_image_type_list.push_back(tmp_image_type);
                CDEBUG_LOG("pic_width[%s], pic_height[%s], image_type[%u]", 
                        aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height, tmp_image_type);
            }
        } else if ((bes_pic_image_type_res_ptr = BesPicImageTypeDict::seek(
                    "0", "0")) != NULL) {
            //for default
            int bes_pic_image_type_res_size = bes_pic_image_type_res_ptr->image_type_list_size();
            for (int i = 0; i < bes_pic_image_type_res_size; ++i) {
                uint32_t tmp_image_type = bes_pic_image_type_res_ptr->image_type_list(i);
                TD(q_ctx).bes_pic_image_type_list.push_back(tmp_image_type);
                CDEBUG_LOG("pic_width[%s], pic_height[%s], image_type[%u]",
                        aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height, tmp_image_type);
            }
        }
    }
    uint32_t cmatch = aspreq_data.cmatch[0];
    const feed::feedas::new_dict::z::BesMtTransformTuBlackDict::V* bes_mt_transform_tu_black_res_ptr = NULL;
    //black_type means MtProductType
    if ((bes_mt_transform_tu_black_res_ptr = BesMtTransformTuBlackDict::seek(cmatch, tu)) != NULL) {
        //for a tu in this cmatch
        int bes_mt_transform_tu_black_res_size = bes_mt_transform_tu_black_res_ptr->black_type_size();
        for (int i = 0; i < bes_mt_transform_tu_black_res_size; ++i) {
            uint32_t tmp_black_type = bes_mt_transform_tu_black_res_ptr->black_type(i);
            TD(q_ctx).bes_mt_transform_black_type.push_back(tmp_black_type);
            CDEBUG_LOG("cmatch[%u], tu[%s], black_type[%u]", cmatch, tu, tmp_black_type);
        }
    } else if (g_switches_on(bes_appsid_transform_black_type) && 
        (bes_mt_transform_tu_black_res_ptr = BesMtTransformTuBlackDict::seek(cmatch, app_sid)) != NULL) {
        int bes_mt_transform_appsid_black_res_size = bes_mt_transform_tu_black_res_ptr->black_type_size();
        for (int i = 0; i < bes_mt_transform_appsid_black_res_size; ++i) {
            uint32_t tmp_black_type = bes_mt_transform_tu_black_res_ptr->black_type(i);
            TD(q_ctx).bes_mt_transform_black_type.emplace_back(tmp_black_type);
            CDEBUG_LOG("feedas: cmatch[%u], appsid[%s], black_type[%u]", cmatch, app_sid, tmp_black_type);
        }
    } else if ((bes_mt_transform_tu_black_res_ptr = BesMtTransformTuBlackDict::seek(cmatch, "0")) != NULL) {
        //for all the tu in this cmatch
        int bes_mt_transform_tu_black_res_size = bes_mt_transform_tu_black_res_ptr->black_type_size();
        for (int i = 0; i < bes_mt_transform_tu_black_res_size; ++i) {
            uint32_t tmp_black_type = bes_mt_transform_tu_black_res_ptr->black_type(i);
            TD(q_ctx).bes_mt_transform_black_type.push_back(tmp_black_type);
            CDEBUG_LOG("cmatch[%u], tu[%s], black_type[%u]", cmatch, tu, tmp_black_type);
        }
    }
    return 0;
}

int ReqProcessModule::set_image_type_by_click_area(im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* tu = aspreq_data.chargelog[0].tu;

    try {
        if (aspreq_data.adx_trans_req.adslot_size() > 0) {
            // 开屏根据点击区域确定image_type, 返回不同模板
            for (size_t i = 0; i < aspreq_data.adx_trans_req.adslot_size(); ++i) {
                uint32_t click_area = aspreq_data.adx_trans_req.adslot(i).click_area();
                if (click_area == FULL_SCREEN) {
                    TD(q_ctx).bes_pic_image_type_list.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1);
                    CDEBUG_LOG("cmatch[%u] tu[%s] click_area[%u] set image_type with button", cmatch, tu, click_area);
                } else if (click_area == FULL_SCREEN_WITH_CLICK_AREA || click_area == PARTIAL_AREA) {
                    TD(q_ctx).bes_pic_image_type_list.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN2);
                    CDEBUG_LOG("cmatch[%u] tu[%s] click_area[%u] set image_type without button", cmatch, tu, click_area);
                } else {
                    TD(q_ctx).bes_pic_image_type_list.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1); // default image_type
                }
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

int ReqProcessModule::set_bes_mt_transform_type(im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("before bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    const feed::feedas::new_dict::z::BesTuImageTypeDict::V* bes_tu_image_type_res_ptr = NULL;
    if (g_switches_on(bes_vivo_mt_support_v2)) {
        if (g_switches_on(bes_vivo_interface_upgrade)) {
            for (std::vector<uint32_t>::iterator iter = TD(q_ctx).bes_pic_image_type_list.begin();
                    iter != TD(q_ctx).bes_pic_image_type_list.end(); ++iter) {
                if (is_mt_in_config(PD()->global_params_conf->vivo_image_type_list(), (*iter))) {
                    TD(q_ctx).skip_splice_open_screen = true;
                    CDEBUG_LOG("interface upgrade: cur_image_type[%u] hit vivo_image_type_list", (*iter));
                    break;
                } 
            } 
        } else {
            const char* tu = aspreq_data.chargelog[0].tu;
            if (tu == NULL || tu[0] == '\0') {
                return 0;
            }
            bes_tu_image_type_res_ptr = BesTuImageTypeDict::seek(
                tu, aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height);
            if (bes_tu_image_type_res_ptr != NULL) {
                TD(q_ctx).skip_splice_open_screen = true;
                CDEBUG_LOG("tu/width/height hit iamge_type_dict, skip_splice_open_screen transform ture(default false)");
            }
        }
    }

    const std::string& adapt_srcids = PD()->global_params_conf->bes_open_screen_size_adapt_v2_srcids();
    if (g_switches_on(bes_open_screen_size_adapt_v2_srcids) && !is_src_in_config(adapt_srcids, aspreq_data.src_id[0])) {
        TD(q_ctx).skip_splice_open_screen = true;
        CDEBUG_LOG("srcid[%d] skip_splice_open_screen", aspreq_data.src_id[0]);
    }
 
    if (g_switches_on(enable_bes_splice_open_screen) && !TD(q_ctx).skip_splice_open_screen) {
        uint64_t tmp_type = 0;
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN)) {
            tmp_type += BES_SPLICE_OPEN_SCREEN;
        }
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN_DOWNLOAD)) {
            tmp_type += BES_SPLICE_OPEN_SCREEN_DOWNLOAD;
        }
        CDEBUG_LOG("set bes_mt_transform_tmp_type[%lu]", tmp_type);
        if (tmp_type > 0 && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_SPLICE_OPEN_SCREEN)) {
            TD(q_ctx).bes_mt_transform_type = tmp_type;
            if (g_switches_on(enable_bes_splice_multi_image_type)) {
                bool has_open_splice_image_type = false;
                for (std::vector<uint32_t>::iterator iter = TD(q_ctx).bes_pic_image_type_list.begin();
                        iter != TD(q_ctx).bes_pic_image_type_list.end(); ++iter) {
                    if (is_mt_in_config(PD()->global_params_conf->bes_open_splice_image_type(), (*iter))) {
                        has_open_splice_image_type = true;
                        break;
                    }
                }
                if (!has_open_splice_image_type) {
                    set_image_type_by_click_area(q_ctx);
                }
            } else {
                if (!is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1)
                        && !is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN2)) {
                    TD(q_ctx).bes_pic_image_type_list.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1); //设置默认image_type
                }
            }
            CDEBUG_LOG("set bes_mt_transform_type[%lu]", tmp_type);
            return 0;
        }
    }

    bool is_hit_video_transform = false;
    if (is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_VIDEO_BIG)
            || g_switches_on(enable_video_to_big_pic)) {
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_VIDEO_STYLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_TRANS_VIDEO_BIG_PIC)) {
            TD(q_ctx).bes_mt_transform_type += BES_MT_VIDEO_TO_LARGE;
            is_hit_video_transform = true;
        }
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_LARGE_PIC_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_TRANS_VIDEO_BIG_PIC_DOWNLOAD)) {
            TD(q_ctx).bes_mt_transform_type += BES_MT_VIDEO_TO_LARGE_DOWNLOAD;
            is_hit_video_transform = true;
        }
        if (is_hit_video_transform
                && is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_SINGLE_PIC_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_MULTI_PIC_STYLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_PIC3_TO_PIC1)) {
            TD(q_ctx).bes_mt_transform_type += BES_MT_PIC3_TO_PIC1;
        }
    }
    CDEBUG_LOG("video_to_big for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    if (is_hit_video_transform) {
        return 0;
    }

    uint64_t tmp_transform_type = 0;  
    if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_SB_VERTICAL_BIG_STYLENO)) {
        tmp_transform_type += BES_MT_TRANS_TO_VERTICAL_BIG;
    } 
    if (is_mt_in_config(aspreq_data.mt_whitelist_new,BES_DOWNLOAD_VERTICAL_BIG_STYLENO)) {
        tmp_transform_type += BES_MT_TRANS_DOWNLOAD_VERTICAL_BIG;
    } 
    CDEBUG_LOG("tmp_transform_type[%lu]", tmp_transform_type);
    if (tmp_transform_type > 0
            && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_TRANS_TO_VERTICAL_BIG_PIC)
            && TD(q_ctx).bes_pic_image_type_list.size() > 0) {
        TD(q_ctx).bes_mt_transform_type = tmp_transform_type;
        CDEBUG_LOG("trans_to_vertical large for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
        return 0;
    }

    if (g_switches_on(bes_vivo_mt_support)) {
        if (g_switches_on(bes_vivo_mt_support_v2)) {
            bool is_vivo_transform_support = false;
            for (std::vector<uint32_t>::iterator iter = TD(q_ctx).bes_pic_image_type_list.begin();
                    iter != TD(q_ctx).bes_pic_image_type_list.end(); ++iter) {
                if (is_mt_in_config(PD()->global_params_conf->vivo_image_type_list(), (*iter))) {
                    is_vivo_transform_support = true;
                    CDEBUG_LOG("cur_image_type[%u] hit vivo_image_type_list", (*iter));
                    break;
                } 
            }
            if (is_vivo_transform_support && 
                !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_TRANS_FOR_VIVO)) {
                TD(q_ctx).bes_mt_transform_type = BES_MT_TRANS_FOR_VIVO; 
                CDEBUG_LOG("trans_for_vivo for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
                return 0; 
            }
        } else {
            if (is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO)
                    && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_TRANS_FOR_VIVO)) {
                TD(q_ctx).bes_mt_transform_type = BES_MT_TRANS_FOR_VIVO;
                CDEBUG_LOG("trans_for_vivo for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
                return 0;
            }
        }    
        if (is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_TRANS_FOR_VIVO)) {
            TD(q_ctx).bes_mt_transform_type = BES_MT_TRANS_FOR_VIVO;
            CDEBUG_LOG("trans_for_vivo for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
            return 0;
        }
        if (g_switches_on(oppo_mt_support)) {
            if ((is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_FOR_OPPO)
                    || is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_NEW_BIG))
                    && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_TRANS_FOR_VIVO)) {
                TD(q_ctx).bes_mt_transform_type = BES_MT_TRANS_FOR_VIVO;
                CDEBUG_LOG("req for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
                return 0;
            }
        }
    }
    if (g_switches_on(enable_bes_pc_trans)) {
        if (judge_bes_pc_pic_transform_image_type(q_ctx) && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_TRANS_FOR_PC)) {
                TD(q_ctx).bes_mt_transform_type = BES_MT_TRANS_FOR_PC;
                CDEBUG_LOG("req for pc_bes_mt_wh_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
                return 0;
        }
    }
    if (g_switches_on(bes_enable_banner_transform)) {
        uint64_t tmp_type = 0;
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_BANNER)) {
            tmp_type |= BES_MT_BANNER;
        }
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_BANNER_DOWNLOAD)) {
            tmp_type |= BES_MT_BANNER_DOWNLOAD;
        }
        CDEBUG_LOG("feedas: set bes_mt_transform_tmp_type[%lu]", tmp_type);
        if (tmp_type > 0 && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_BANNER_TRANSFORM)) {
            TD(q_ctx).bes_mt_transform_type = tmp_type;
            CDEBUG_LOG("feedas: set bes_mt_transform_type[%lu]", tmp_type);
            TD(q_ctx).bes_pic_image_type_list.clear();
            TD(q_ctx).bes_pic_image_type_list.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_FOR_BANNER_800_120);
            CDEBUG_LOG("feedas: bes_banner_transform emplace_back image_type[%u]",
                BES_MT_TRANSFORM_IMAGE_TYPE_FOR_BANNER_800_120);
            return 0;
        }
    }
    // large > banner > sigle
    if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_STYLENO)
        && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_MULTI_PIC_STYLENO)
        && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_PIC3_TO_LARGE)
        && is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_BIG)) {
        TD(q_ctx).bes_mt_transform_type = BES_MT_PIC3_TO_LARGE;
        CDEBUG_LOG("pic3_to_large for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
        return 0;
    }
    if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_BANNER)
        && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_MULTI_PIC_STYLENO)
        && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_PIC_BANNER_TRANSFER)
        && (is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_BANNER1)
            || is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_BANNER2)
            || is_mt_in_config(TD(q_ctx).bes_pic_image_type_list, BES_MT_TRANSFORM_IMAGE_TYPE_BANNER3))) {
        TD(q_ctx).bes_mt_transform_type = BES_MT_PIC3_TO_BANNER;
        CDEBUG_LOG("pic3_to_banner for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
        return 0;
    }
    if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_SINGLE_PIC_STYLENO)
        && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_MULTI_PIC_STYLENO)
        && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_PIC3_TO_PIC1)) {
        TD(q_ctx).bes_mt_transform_type = BES_MT_PIC3_TO_PIC1;
        CDEBUG_LOG("pic3_to_small for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
        return 0;
    } 
    // set default value
    TD(q_ctx).bes_mt_transform_type = BES_DFT_MT_TYPE;
    CDEBUG_LOG("default vaule for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    return 0;
}

// 原来的set_bes_mt_transform_type里面各种逻辑交叉比较凌乱，各个if并不是完全互斥的，会导致交叉部分的流量只能够走到前面的if分支就return。
// 且后面的if分之内很多是直接设置 bes_mt_transform_type 而不是 在原来值的基础上补充，如果完全适配老逻辑会很麻烦。
// 本函数在之前处理的基础上，只针对满足要求的流量新增转置类型，后续增加转置注意不要直接return
int ReqProcessModule::set_bes_mt_transform_type_new(im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("before set_bes_mt_transform_type_new, bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    const std::string& video_vertical_to_horizontal_srcids = PD()->global_params_conf->video_vertical_to_horizontal_srcids();
    if (g_switches_on(video_vertical_to_horizontal) && is_src_in_config(video_vertical_to_horizontal_srcids, src_id)) {

        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_VIDEO_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_SYTLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_VIDEO_VERTICAL_TO_HORIZONTAL)) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_VIDEO_VERTICAL_TO_HORIZONTAL;
        }

        if (is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_DOWNLOAD_STYLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_VIDEO_DOWNLOAD_VERTICAL_TO_HORIZONTAL) ) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_VIDEO_DOWNLOAD_VERTICAL_TO_HORIZONTAL;
        }

        CDEBUG_LOG("video_vertical_to_horizontal for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    }

    const std::string& pic_v2h_srcids = PD()->global_params_conf->pic_v2h_srcids();
    if (g_switches_on(enable_pic_v2h) && is_src_in_config(pic_v2h_srcids, src_id)) {
        // 包含大图链接但不包含开屏竖版链接，且不禁止图文链接竖转横
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, BES_MT_PIC_V2H)) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_PIC_V2H;

            // 标准尺寸曝光下跌
            char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
            if (app_sid != NULL && is_string_in_config(PD()->global_params_conf->pic_v2h_resize_appsids(), app_sid)) {
                TD(q_ctx).pic_v2h_width = 1280;
                TD(q_ctx).pic_v2h_height = 720;
            }
        }

        // 包含大图下载但不包含开屏竖版下载，且不禁止图文下载竖转横
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_LARGE_PIC_STYLENO)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN_DOWNLOAD)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, BES_MT_PIC_DOWNLOAD_V2H) ) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_PIC_DOWNLOAD_V2H;
        }

        CDEBUG_LOG("pic_v2h for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    }

    const std::string& pic2video_mt_check_src_string = PD()->global_params_conf->pic2video_mt_check_src_string();
    const std::string& pic2video_all_src_string = PD()->global_params_conf->pic2video_all_src_string();
    bool is_pic2video_mt_check_src_string = is_src_in_config(pic2video_mt_check_src_string, src_id);
    bool is_pic2video_all_src_string = is_src_in_config(pic2video_all_src_string, src_id);

    if (g_switches_on(enable_pic2video)) {
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_VIDEO_STYLENO) &&
                !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_LARGE_PIC_TO_VIDEO)) {
            if (!is_mt_in_config(aspreq_data.mt_whitelist_new, SB_WAP_BIG_PIC_STYLENO)
                    && is_pic2video_mt_check_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_LARGE_PIC_TO_VIDEO;
            } else if (is_pic2video_all_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_LARGE_PIC_TO_VIDEO;
            }
        }
        
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) && 
            !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_LARGE_PIC_DOWNLOAD_TO_VIDEO)) {
            if (!is_mt_in_config(aspreq_data.mt_whitelist_new, APP_DOWNLOAD_LARGE_PIC_STYLENO)
                    && is_pic2video_mt_check_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_LARGE_PIC_DOWNLOAD_TO_VIDEO;
            } else if (is_pic2video_all_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_LARGE_PIC_DOWNLOAD_TO_VIDEO;
            }
        }
        
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_SYTLENO) &&
            !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_VERTICAL_PIC_TO_VIDEO)) {
            if (!is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN)
                    && is_pic2video_mt_check_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_PIC_TO_VIDEO;
            } else if (is_pic2video_all_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_PIC_TO_VIDEO;
            }
        }
        
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_DOWNLOAD_STYLENO) && 
            !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, MT_PT_BES_VERTICAL_PIC_DOWNLOAD_TO_VIDEO)) {
            if (!is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN_DOWNLOAD)
                    && is_pic2video_mt_check_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_PIC_DOWNLOAD_TO_VIDEO;
            } else if (is_pic2video_all_src_string) {
                TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_PIC_DOWNLOAD_TO_VIDEO;
            }
        }

        CDEBUG_LOG("pic2video for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    }

    // 竖版视频转竖版图
    const std::string& vertical_video2pic_srcids = PD()->global_params_conf->vertical_video2pic_srcids();
    if (g_switches_on(vertical_video2pic) && is_src_in_config(vertical_video2pic_srcids, src_id)) {
        // 包含竖版图（16540）但不包含竖版视频（16532），且不禁止竖版视频转竖版图
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_SYTLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, BES_MT_VERTICAL_VIDEO_TO_PIC)) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_VIDEO_TO_PIC;
        }

        // 包含竖版图下载（16542）但不包含竖版视频下载（16538），且不禁止竖版视频下载转竖版图下载
        if (is_mt_in_config(aspreq_data.mt_whitelist_new, BES_OPEN_SCREEN_DOWNLOAD)
                && !is_mt_in_config(aspreq_data.mt_whitelist_new, SB_ERECT_VIDEO_DOWNLOAD_STYLENO)
                && !is_mt_in_config(TD(q_ctx).bes_mt_transform_black_type, BES_MT_VERTICAL_DOWNLOAD_VIDEO_TO_PIC) ) {
            TD(q_ctx).bes_mt_transform_type |= BES_MT_VERTICAL_DOWNLOAD_VIDEO_TO_PIC;
        }

        CDEBUG_LOG("vertical_video2pic for bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);
    }


    CDEBUG_LOG("after set_bes_mt_transform_type_new, bes_mt_transform_type[%lu]", TD(q_ctx).bes_mt_transform_type);

    return 0;
}

char BES_TU_ASPECT_RATIO_DICT[] = "bes_tu_aspect_ratio_dict";
int ReqProcessModule::get_bes_open_screen_size_id(
        im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesTuAspectRatioDict::V* res_ptr = NULL;
    if ((res_ptr = BesTuAspectRatioDict::seek(src_id, tu)) != NULL) {
        CDEBUG_LOG("src_id[%u] tu[%s] hit size_id dict", src_id, tu);
    } else if ((res_ptr = BesTuAspectRatioDict::seek(src_id, "*")) != NULL) {
        CDEBUG_LOG("src_id[%u] hit size_id dict", src_id);
    } else {
        CDEBUG_LOG("src_id[%u] tu[%s] not hit size_id dict", src_id, tu);
        return -1;
    }

    for (size_t j = 0; j < aspreq_data.mt_group_list.size(); ++j) {
        uint32_t mt_id = 0;
        if (convert_to_uint32(aspreq_data.mt_group_list[j].mt_id.c_str(), &mt_id) != 0) {
            CDEBUG_LOG("convert mt_id fail");
            continue;
        }

        uint32_t req_width = aspreq_data.mt_group_list[j].width;
        uint32_t req_height = aspreq_data.mt_group_list[j].height;
        CDEBUG_LOG("src_id[%u] tu[%s] req_width[%u] req_height[%u]", src_id, tu, req_width, req_height);

        // 智选媒体的mt里面的尺寸不对，需要获取真实尺寸
        uint32_t adapt_pic_width = 0;
        uint32_t adapt_pic_height = 0;

        if (g_switches_on(fix_open_screen_mt_size) && 1 == td._need_adapt_pic_size 
                && 0 == convert_to_uint32(td.aspreq_data.adapt_pic_width, &adapt_pic_width) 
                && 0 == convert_to_uint32(td.aspreq_data.adapt_pic_height, &adapt_pic_height)) {
            req_width = adapt_pic_width;
            req_height = adapt_pic_height;
            CDEBUG_LOG("src_id[%u] tu[%s] get adapt_size req_width[%u] req_height[%u]", src_id, tu, req_width, req_height);
        }

        if (req_height == 0) {
            CDEBUG_LOG("src_id[%u] tu[%s] req_height[%u] no aspect_ratio", src_id, tu, req_height);
            continue;
        }
        uint32_t req_aspect_ratio = (uint32_t)((float)(req_width) / req_height * 1000);
        CDEBUG_LOG("src_id[%u] tu[%s] mt[%u] req_aspect_ratio[%u]", src_id, tu, mt_id, req_aspect_ratio);
        if (req_aspect_ratio == 0) {
            CDEBUG_LOG("src_id[%u] tu[%s] mt[%u] req_aspect_ratio[%u] no size_id", src_id, tu, mt_id, req_aspect_ratio);
            continue;
        }

        for (size_t i = 0; i < res_ptr->size_id_info_size(); ++i) {
            uint32_t lower_limit = res_ptr->size_id_info(i).lower_limit();
            uint32_t higher_limit = res_ptr->size_id_info(i).higher_limit();
            if (req_aspect_ratio >= lower_limit && req_aspect_ratio < higher_limit) {
                td.open_screen_size_id_map[mt_id] = res_ptr->size_id_info(i).size_id();
                CDEBUG_LOG("src_id[%u] tu[%s] get mt[%u] size_id[%u]", src_id, tu, mt_id, td.open_screen_size_id_map[mt_id]);
                break;
            }
        }
    }
    return 0;
}

char NOVEL_FORCE_VIDEO_CUIDS[] = "novel_force_video_cuids";
char SIMULATION_SAMPLE_BY_APPSID_TU[] = "simulation_sample_by_appsid_tu";
char EXPAND_ASN_PARAMS[] = "expand_asn_params";
int ReqProcessModule::req_data_prepare(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (g_switches_on(fix_qimao_cache)){
        get_qimao_tu_info(q_ctx);
    }
    if (g_switches_on(fix_use_intent_pid_cid)) {
        if (g_switches_on(use_intent_pid_cid)) {
            set_pid_and_cid(q_ctx);
        }
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    int src_id = aspreq_data.src_id[0];
    std::string bes_mt_transform_srcids = PD()->global_params_conf->bes_mt_transform_srcids();
    if (is_src_in_config(bes_mt_transform_srcids, src_id)) {
        set_bes_mt_transform_dicts(q_ctx);
        if (g_switches_on(bes_mt_transform_type_flag)) {
            set_bes_mt_transform_type(q_ctx);
            set_bes_mt_transform_type_new(q_ctx);
            if (TD(q_ctx).bes_mt_transform_type == BES_DFT_MT_TYPE) {
                TD(q_ctx).bes_mt_transform_need = 0;
            } else {
                TD(q_ctx).bes_mt_transform_need = 1;
            }
            CDEBUG_LOG("bes_mt_transform_need[%u]", TD(q_ctx).bes_mt_transform_need);
        } else { 
            TD(q_ctx).bes_mt_transform_need = 1;
        }
        CDEBUG_LOG("srcid [%d] need bes_mt_transform", src_id);
    }

    // get bes open screen size_id for xbox
    if (!TD(q_ctx).skip_splice_open_screen &&
        g_switches_on(bes_open_screen_size_adapt) || g_switches_on(bes_open_screen_size_adapt_v2)) {
        get_bes_open_screen_size_id(q_ctx);
    }

    // get bs mtq xbox name
    if (g_switches_on(add_bs_mtq_xbox)) {
        if (g_switches_on(enable_imageuserq_small) && is_src_in_config(PD()->global_params_conf->imageuserq_small_srcids(), src_id)) {
            TD(q_ctx).mtq_xbox_name = PD()->global_params_conf->bs_mtq_small_xbox_name();
            CDEBUG_LOG("src_id[%d] is imageuserq_small_srcids, ad mtq xbox name: %s",
                       src_id, TD(q_ctx).mtq_xbox_name.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserq_srcids(), src_id)) {
            TD(q_ctx).mtq_xbox_name = PD()->global_params_conf->bs_mtq_xbox_name();
            CDEBUG_LOG("src_id[%d] is imageuserq_srcids, ad mtq xbox name: %s",
                       src_id, TD(q_ctx).mtq_xbox_name.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqx_srcids(), src_id)) {
            TD(q_ctx).mtq_xbox_name = PD()->global_params_conf->bs_mtqx_xbox_name();
            CDEBUG_LOG("src_id[%d] is imageuserqx_srcids, ad mtq xbox name: %s",
                       src_id, TD(q_ctx).mtq_xbox_name.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqv_srcids(), src_id)) {
            TD(q_ctx).mtq_xbox_name = PD()->global_params_conf->bs_mtqv_xbox_name();
            CDEBUG_LOG("src_id[%d] is imageuserqv_srcids, ad mtq xbox name: %s",
                       src_id, TD(q_ctx).mtq_xbox_name.c_str());
        } else {
            CDEBUG_LOG("src_id[%d] is not imageuserq_srcids or imageuserqx_srcids or imageuserqv_srcids",
                       src_id);
        }
    }

    // get bs deep mtq xbox name
    if (g_switches_on(add_bs_deep_mtq_xbox)) {
        if (g_switches_on(enable_imageuserq_small) && is_src_in_config(PD()->global_params_conf->imageuserq_small_srcids(), src_id)) {
            TD(q_ctx).deep_mtq_xbox_name = PD()->global_params_conf->bs_deep_mtq_small_xbox_name();
            TD(q_ctx).deep_mtq_uservec_loc = PD()->global_params_conf->bs_deep_mtq_small_uservec_loc();
            CDEBUG_LOG("src_id[%d] is imageuserq_small_srcids, ad deep mtq xbox name: %s, deep mtq uservec_loc: %s",
                       src_id, TD(q_ctx).deep_mtq_xbox_name.c_str(), TD(q_ctx).deep_mtq_uservec_loc.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserq_srcids(), src_id)) {
            TD(q_ctx).deep_mtq_xbox_name= PD()->global_params_conf->bs_deep_mtq_xbox_name();
            TD(q_ctx).deep_mtq_uservec_loc = PD()->global_params_conf->bs_deep_mtq_uservec_loc();
            CDEBUG_LOG("src_id[%d] is imageuserq_srcids, ad deep mtq xbox name: %s, deep mtq uservec_loc: %s",
                       src_id, TD(q_ctx).deep_mtq_xbox_name.c_str(), TD(q_ctx).deep_mtq_uservec_loc.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqx_srcids(), src_id)) {
            TD(q_ctx).deep_mtq_xbox_name = PD()->global_params_conf->bs_deep_mtqx_xbox_name();
            TD(q_ctx).deep_mtq_uservec_loc = PD()->global_params_conf->bs_deep_mtqx_uservec_loc();
            CDEBUG_LOG("src_id[%d] is imageuserqx_srcids, ad deep mtq xbox name: %s, deep mtq uservec_loc: %s",
                       src_id, TD(q_ctx).deep_mtq_xbox_name.c_str(), TD(q_ctx).deep_mtq_uservec_loc.c_str());
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqv_srcids(), src_id)) {
            TD(q_ctx).deep_mtq_xbox_name = PD()->global_params_conf->bs_deep_mtqv_xbox_name();
            TD(q_ctx).deep_mtq_uservec_loc = PD()->global_params_conf->bs_deep_mtqv_uservec_loc();
            CDEBUG_LOG("src_id[%d] is imageuserqv_srcids, ad deep mtq xbox name: %s, deep mtq uservec_loc: %s",
                       src_id, TD(q_ctx).deep_mtq_xbox_name.c_str(), TD(q_ctx).deep_mtq_uservec_loc.c_str());
        } else {
            CDEBUG_LOG("src_id[%d] is not imageuserq_srcids or imageuserqx_srcids or imageuserqv_srcids",
                       src_id);
        }
    }

    if (g_switches_on(whole_log_v5_enable_simplify_text)) {
        td.bes_static_params.init();
    }

    // get primary_mtq_uservec_len
    if (g_switches_on(enable_set_primary_mtq_uservec_len)) {
        if (g_switches_on(enable_imageuserq_small) && is_src_in_config(PD()->global_params_conf->imageuserq_small_srcids(), src_id)) {
            TD(q_ctx).primary_mtq_uservec_len = PD()->global_params_conf->primary_mtq_small_uservec_len();
            CDEBUG_LOG("src_id[%d] is imageuserq_small_srcids, primary_mtq_uservec_len : %u",
                       src_id, TD(q_ctx).primary_mtq_uservec_len);
        } else if (is_src_in_config(PD()->global_params_conf->imageuserq_srcids(), src_id)) {
            TD(q_ctx).primary_mtq_uservec_len = PD()->global_params_conf->primary_mtq_uservec_len();
            CDEBUG_LOG("src_id[%d] is imageuserq_srcids, primary_mtq_uservec_len : %u",
                       src_id, TD(q_ctx).primary_mtq_uservec_len);
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqx_srcids(), src_id)) {
            TD(q_ctx).primary_mtq_uservec_len = PD()->global_params_conf->primary_mtqx_uservec_len();
            CDEBUG_LOG("src_id[%d] is imageuserqx_srcids, primary_mtq_uservec_len : %u",
                       src_id, TD(q_ctx).primary_mtq_uservec_len);
        } else if (is_src_in_config(PD()->global_params_conf->imageuserqv_srcids(), src_id)) {
            TD(q_ctx).primary_mtq_uservec_len = PD()->global_params_conf->primary_mtqv_uservec_len();
            CDEBUG_LOG("src_id[%d] is imageuserqv_srcids, primary_mtq_uservec_len : %u",
                       src_id, TD(q_ctx).primary_mtq_uservec_len);
        } else {
            TD(q_ctx).primary_mtq_uservec_len = PD()->global_params_conf->default_primary_mtq_uservec_len();
            CDEBUG_LOG("src_id[%d] is not imageuserq_srcids, primary_mtq_uservec_len : %u",
                       src_id, TD(q_ctx).primary_mtq_uservec_len);
        }
    }

    if (FLAGS_enable_bs_deeproiq && g_switches_on(enable_bs_deeproiq)) {
        if (is_src_in_config(PD()->global_params_conf->feedbs_deeproiuserq_srcids(), src_id)) {
            TD(q_ctx).bs_deeproiq_xbox_name = PD()->global_params_conf->feedbs_deeproiq_xbox_name();
            CDEBUG_LOG("src_id[%d] is feedbs_deeproiuserq_srcids, ad xbox name: %s",
                       src_id, TD(q_ctx).bs_deeproiq_xbox_name.c_str());
        } else {
            CDEBUG_LOG("src_id[%d] is not feedbs_deeproiuserq_srcids",
                       src_id);
        }
    }

    if (g_switches_on(enable_mtq_eplay)) {
        if (is_src_in_config(PD()->global_params_conf->mtq_eplay_srcids(), src_id)) {
            TD(q_ctx).mtq_eplay_xbox_name = PD()->global_params_conf->mtq_eplay_xbox_name();
            CDEBUG_LOG("src_id[%d] is mtq_eplay_srcids, ad xbox name: %s",
                       src_id, TD(q_ctx).mtq_eplay_xbox_name.c_str());
        } else {
            CDEBUG_LOG("src_id[%d] is not mtq_eplay_srcids",
                       src_id);
        }
    }

    if (g_switches_on(enable_asn_expand)) {
        uint32_t cmatch = aspreq_data.cmatch[0];
        const char* app_sid = aspreq_data.chargelog[0].app_sid;
        const char* tu = aspreq_data.chargelog[0].tu;

        std::tuple<uint32_t, const char*> keys[] = {
            {cmatch, tu},
            {cmatch, app_sid},
            {cmatch, "*"},
        };
        ExpandAsnParams::seek_any(keys, [&td](const auto* item) {
            td.expand_asn_params_ptr = item;
            return true;
        });
        if (td.expand_asn_params_ptr != nullptr) {
            CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] hit asn", cmatch, app_sid, tu);
            for (uint32_t i = 0; i < td.expand_asn_params_ptr->expand_filter_list_size(); i++) {
                td.enable_asn_expand[td.expand_asn_params_ptr->expand_filter_list(i)] = true;
                CDEBUG_LOG("enable hack filter_id[%u]", 
                        td.expand_asn_params_ptr->expand_filter_list(i));
            }
        }
    }

    prepare_program_conf(q_ctx);
    
    prepare_smart_title_conf(q_ctx);
    //视频时长过滤信息
    if (g_switches_on(program_video_length_filter)) {
        get_video_length_filter_thr(q_ctx);
        CDEBUG_LOG("get video length filter thr"); 
    }

    float need_feedas_funnel_info_ratio = PD()->global_params_conf->need_feedas_funnel_info_ratio();
    src_id = TD(q_ctx).aspreq_data.src_id[0];
    float simulation_sample_ratio = 0.0;
    uint32_t is_sample_by_session = 0;
    bool hit_simulation_whitelist = false;
    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        need_feedas_funnel_info_ratio = show_src_exp_conf->funnel_sample_ratio();
        CDEBUG_LOG("get funnel_sample_ratio=[%f] from show_src_exp_conf", need_feedas_funnel_info_ratio);
        simulation_sample_ratio = show_src_exp_conf->simulation_sample_ratio();
        is_sample_by_session = show_src_exp_conf->is_simu_sample_by_sess();    
    }

    CDEBUG_LOG("seek simulation_sample_ratio[%f] for src[%d]",
            simulation_sample_ratio, src_id);

    int rand_num = std::rand();
    if (FLAGS_bda_test) {
        rand_num = 0;
    }
    if (rand_num % FUNNEL_INFO_SAMPLE_MAX_NUM < need_feedas_funnel_info_ratio * FUNNEL_INFO_SAMPLE_MAX_NUM) {
        aspreq_data.need_funnel_info = 1;
    }
    CDEBUG_LOG("get need_funnel_info[%u]", aspreq_data.need_funnel_info);

    if (g_switches_on(enable_mri_second_sample)) {
        float need_mri_trace_ratio = PD()->global_params_conf->need_mri_trace_ratio();
        int sample_rand = std::rand();
        if (FLAGS_bda_test) {
            sample_rand = 0;
        }
        if (sample_rand % MRI_SECOND_SAMPLE_MAX_NUM < need_mri_trace_ratio * MRI_SECOND_SAMPLE_MAX_NUM) {
            TD(q_ctx).mri_need_trace = 1;
        }
    } else {
        TD(q_ctx).mri_need_trace = 1;
    }
    CDEBUG_LOG("get mri_need_trace[%u]", TD(q_ctx).mri_need_trace);

    if (g_switches_on(simulationlog_add_cuid_whitelist)) {
        CDEBUG_LOG("simulationlog_add_cuid_whitelist is on");
        if (SimulationlogCuidWhitelistDict::seek(TD(q_ctx).aspreq_data.mob_cuid) != NULL) {
            is_sample_by_session = 1;
            hit_simulation_whitelist = true;
            TD(q_ctx).simulation_pblog->set_cuid_whitelist_tag("cuidwl");
            CDEBUG_LOG("cuid[%s] found in whitelist, need_simulation_info", TD(q_ctx).aspreq_data.mob_cuid);
        }else {
            float simulationlog_random_add_cuid_whitelist_ratio = PD()->global_params_conf->simulationlog_random_add_cuid_whitelist_ratio();
            int rand_num = std::rand();
            if (FLAGS_bda_test) {
                rand_num = 0;
            }
            if (rand_num % SIMULATIONLOG_RANDOM_ADD_CUID_WHITELIST_NUM < simulationlog_random_add_cuid_whitelist_ratio * SIMULATIONLOG_RANDOM_ADD_CUID_WHITELIST_NUM) {
                is_sample_by_session = 1;
                hit_simulation_whitelist = true;
                TD(q_ctx).simulation_pblog->set_cuid_whitelist_tag("randomwl");
                CDEBUG_LOG("random set cuid whitelist tag");
            }
        }
    }    
    if (SimulationlogImeiWhitelistDict::seek(TD(q_ctx).aspreq_data.device_id) != NULL) {
        is_sample_by_session = 1;
        hit_simulation_whitelist = true;
        TD(q_ctx).simulation_pblog->set_cuid_whitelist_tag("imeiwl");
        CDEBUG_LOG("imei[%s] found in whitelist, need_simulation_info", TD(q_ctx).aspreq_data.device_id);
    }
    if (g_switches_on(simulation_exp_log)) {
        is_sample_by_session = 1;
        hit_simulation_whitelist = true;
        CDEBUG_LOG("simulation_exp_log open");
    }

    if (g_switches_on(simulation_sample_by_appsid_tu)) {
        char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
        const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
        const SimulationSampleByAppsidTu::ValueType* sample_by_appsid_tu_ptr = nullptr;
        if ((sample_by_appsid_tu_ptr = SimulationSampleByAppsidTu::seek(app_sid, tu)) != NULL) {
            simulation_sample_ratio = sample_by_appsid_tu_ptr->ratio();
            CDEBUG_LOG("simulation_sample_ratio from SimulationSampleByAppsidTu is [%f]", simulation_sample_ratio);
        }
    }
    if (rand_num % FLAGS_simulation_sample_max_num < simulation_sample_ratio * FLAGS_simulation_sample_max_num ||
            is_sample_by_session) {
        aspreq_data.need_simulation_info = 1;
    }
    if (hit_simulation_whitelist) {
        aspreq_data.need_simulation_info = 1; // as, proxy, adv
        aspreq_data.need_all_simulation_info = 1; // index
        CDEBUG_LOG("need_simulation_info[%u] need_all_simulation_info[%u]",
                    aspreq_data.need_simulation_info, aspreq_data.need_all_simulation_info);
    }

    float auto_diagnose_sample_ratio = 0.0;
    const ShowSrcExpDesc* show_src_exp_desc_conf = PD()->get_show_control_src_exp_desc(src_id);
    if (show_src_exp_desc_conf) {
        if (g_switches_on(auto_diagnose_pblog)) {
            auto_diagnose_sample_ratio = show_src_exp_desc_conf->auto_diagnose_sample_ratio();
            CDEBUG_LOG("get auto_diagnose_sample_ratio [%f]", auto_diagnose_sample_ratio);
        }
    }

    if (g_switches_on(auto_diagnose_pblog)) {
        int auto_diagnose_rand_num = std::rand();
        if (FLAGS_bda_test) {
            auto_diagnose_rand_num = 0;
        }
        if (auto_diagnose_rand_num % SIMULATION_SAMPLE_MAX_NUM < auto_diagnose_sample_ratio * SIMULATION_SAMPLE_MAX_NUM) {
            aspreq_data.need_auto_diagnose_info = 1;
        }
        CDEBUG_LOG("get need_auto_diagnose_info [%d]", aspreq_data.need_auto_diagnose_info);
    }
    CDEBUG_LOG("get need_simulation_info[%u]", aspreq_data.need_simulation_info);
    
    if (g_switches_on(novel_force_video) && aspreq_data.is_force_video_profile &&
            NovelForceCuidDict::seek(aspreq_data.mob_cuid) != NULL) {
        aspreq_data.is_force_video_cuid = 1;
    }

    if (FLAGS_bda_test) {
        TD(q_ctx).user_qratio_adjust_random_rate = 0; 
    } else {
        std::srand(unsigned(std::time(0)));
        TD(q_ctx).user_qratio_adjust_random_rate = std::rand() % MAX_TRAFFIC_RATE + 1;    
    }
    CDEBUG_LOG("set user_qratio_adjust_random_rate[%u]", TD(q_ctx).user_qratio_adjust_random_rate);

    if (g_switches_on(remove_title_wildcard)) {
        select_remove_title_wildcard_product(q_ctx);
    }    
    fill_aspreq_url_wildcard_map(q_ctx);

    PD()->get_kfield_keys_info_map(TD(q_ctx).kfield_keys_info_map);

    if (g_switches_on(enable_monitor_url_blacklist)) {
        std::set<std::string>& wildcard_set = TD(q_ctx).monitor_exposure_url_black_wildcards;
        auto* res_ptr = MonitorUrlBlackList::seek(MonitorExposureUrlValueType::MONITOR_WILDCARD, MONITOR_EXPOSURE_URL_VALUE_DEFAULT);
        if (res_ptr && !parse_string_into_string_set(res_ptr->addition().c_str(), wildcard_set)) {
            CWARNING_LOG("parse wildcards error");
        }
    }

    // Override bidding with adx
    if (g_switches_on(bes_adv_adcpm_ratio_switch)) {
        CDEBUG_LOG("Entering bes_adv_adcp_ratio");
        get_bes_adv_adcpm_ratio(q_ctx);
    }
    if (g_switches_on(bes_third_adx_adcpm_ratio)) {
        get_bes_third_adx_adcpm_ratio(q_ctx);
    }

    if (g_switches_on(enable_eshow_media_groupid)) {
        get_eshow_media_groupid(q_ctx);
    }

    if (g_switches_on(enable_realtime_redis)) {
        if (realtime_redis_data_prepare(q_ctx) > 0) {
            td.mt_comp_redis.bind_result_ptr(&td.realtime_mt_comp_meta[MT_COMP_REMOTE]);
            td.mt_comp_redis.read_redis();
            CDEBUG_LOG("send redis request");
        }
        CDEBUG_LOG("media set strategy_id[%u]", td.realtime_mt_comp_strategy_id);
    }

    if (g_switches_on(bes_baidu_media_access)) {
        ThreadData& td = TD(q_ctx);
        const char* tu = td.aspreq_data.chargelog[0].tu;
        const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        const std::string& baidu_media_appsid_list = PD()->global_params_conf->baidu_media_appsid_list();
        const std::string& baidu_media_tu_list = PD()->global_params_conf->baidu_media_tu_list();
        if (is_string_in_config(baidu_media_appsid_list, app_sid) || is_string_in_config(baidu_media_tu_list, tu)) {
            td.is_baidu_inter_media = true;
            CDEBUG_LOG("besas: baidu media appsid[%s] tu[%s] access strategy, is_baidu_inter_media[%u]", 
                app_sid, tu, td.is_baidu_inter_media);
        }
    }

    //鹰眼数据采集start，要在获取了searchid和src之后才能进行，start的同时会调用sample_handler计算采样
    //采样复用need_funnel_info这个字段，因此start操作在计算完采样比例后执行。
    //在这之前鹰眼采集数据不会生效。
    if (FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
        im::mri::g_query_context_manager = &(TD(q_ctx).mri_qcm);
        int64_t mri_trace_tag = aspreq_data.mri_trace_tag;
        if (FLAGS_bda_test && FLAGS_open_gst_trace && FLAGS_copy_gst_data) {
            if (mri_trace_tag < 0) {
                mri_trace_tag = 0;
            }
            mri_trace_tag |= 0x27; // bit: 0, 1, 2, and 5
        }
        if (g_switches_on(add_trace_tag) && mri_trace_tag >= 0) {
            TD(q_ctx).mri_qcm.start(TD(q_ctx).aspreq_data.qid_64, mri_trace_tag);
	    } else {
            TD(q_ctx).mri_qcm.start(TD(q_ctx).aspreq_data.qid_64);
		}
    }

    if (g_switches_on(mri_add_besas_tmo)) {
        int64_t revert_tmo_us = std::max((uint32_t)0, 1000 - TD(q_ctx).elastic_manager.feedas_timeout()) * 1000;
        im::mri::trace_latency(BESAS_LATENCY_LIMIT, im::mri::LATENCY_US, revert_tmo_us);
        CDEBUG_LOG("add besas tmo[%lu] to mri", revert_tmo_us);
    }

    if (im::mri::is_trace(im::mri::FieldGroup::BUSINESS) && TD(q_ctx).mri_need_trace != 0) {
        const std::string& online_mining_type_list = PD()->global_params_conf->online_mining_type_list();
        if (!parse_string_into_uint_set(online_mining_type_list, TD(q_ctx).online_list_set)) {
            CWARNING_LOG("parse_string_into_uint_set failed, online_mining_type_list[%s]", online_mining_type_list.c_str());
        }
        CDEBUG_LOG("get online_mining_type_list size[%u]", TD(q_ctx).online_list_set.size());
    }

    if (g_switches_on(enable_rtaserver_random)) {
        uint32_t rtaserver_random = PD()->global_params_conf->rtaserver_random();
        if (rtaserver_random == RTASERVER_RANDOM_MAX) {
            TD(q_ctx).is_request_rtaserver = true;
        } else {
            uint32_t rand_num = std::rand();
            if (FLAGS_bda_test) {
                rand_num = 50;
            }
            TD(q_ctx).is_request_rtaserver = (rand_num % RTASERVER_RANDOM_MAX) < rtaserver_random;
        }
    }

    add_information_to_headers(q_ctx);

    const std::string& video_mmdict_profile_srcid_list = PD()->global_params_conf->video_mmdict_profile_srcid_list();
    if (g_switches_on(enable_video_mmdict_profile) && is_src_in_config(video_mmdict_profile_srcid_list, src_id)) {
        TD(q_ctx).is_need_video_mmdict_profile = true;
    }

    const std::string& feedroi_sortq_srcids = PD()->global_params_conf->feedroi_sortq_srcids();
    if (g_switches_on(proxy_assistq_model) && is_src_in_config(feedroi_sortq_srcids, src_id)) {
        TD(q_ctx).is_need_proxy_assistq = true;
    }

    if (g_switches_on(enable_req_load_assitq_model_conf)) {
        ThreadData& td = TD(q_ctx);

        uint32_t assistq_num = PD()->global_params_conf->assistq_num();
        // load NewAssistQUnionModelDict
        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE && \
            assistq_type < assistq_num; ++assistq_type) {
            
            auto result_ptr = NewAssistQUnionModelDict::seek(assistq_type);
            if (result_ptr != NULL && result_ptr->models_size() > 0) {
                for (size_t model_idx = 0; model_idx < result_ptr->models_size(); ++model_idx) {
                    auto model = result_ptr->models(model_idx);
                    AssistQUnionModelInfo model_info = AssistQUnionModelInfo(assistq_type, model.model_id());
                    td.xbox_model_configs[model_info] = model.is_used();
                    if (model.is_used() == 1) {
                        td.need_request_xbox_models.emplace_back(model_info);
                    }
                    td.modelid_predictor_mapping[model_info] = ASSISTQ_XBOX_CUID_MODELID_QVALUE;
                    CDEBUG_LOG("AssistqUnionModelParallelRequest set_data assistq_type[%u] modelid[%d] is_used[%u]", 
                        assistq_type, model.model_id(), model.is_used());
                }
            }
        }

        // load PvAssistqModelidDict
        const feed::feedas::new_dict::z::PvAssistqModelidDict::V* result_ptr = NULL;
        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE && 
                assistq_type < assistq_num; ++assistq_type) {
            if ((result_ptr = PvAssistqModelidDict::seek(assistq_type)) == NULL) {
                continue;
            }
            const std::string& assistq_modelids = result_ptr->model_ids().c_str();
            std::set<uint32_t> model_ids;
            if (parse_string_into_uint_set(assistq_modelids, model_ids)) {
                for (auto model_id : model_ids) { 
                    // make sure xbox model not request online predictor
                    AssistQUnionModelInfo model_info = AssistQUnionModelInfo(assistq_type, model_id);
                    if (td.xbox_model_configs.find(model_info) != td.xbox_model_configs.end()) {
                        CDEBUG_LOG("continue xbox model assistq_type[%u] model_id[%u]", assistq_type, model_id);
                        continue;
                    }
                    td.pv_assistq_models.emplace(model_info);
                    td.modelid_predictor_mapping[model_info] = ASSISTQ_USER_EMBEDDING_ONLINE_PREDICTOR;
                    CDEBUG_LOG("add assistq_type[%u] model_id[%u]", assistq_type, model_id);
                }
            }
        }
    }

    if (g_switches_on(enable_assist_attention)) {
        ThreadData& td = TD(q_ctx);
        int src_id = td.aspreq_data.src_id[0];
        const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
        if (src_info != nullptr) {
            td._enable_assist_attention = src_info->enable_assist_attention();
            td._assist_attention_weight_coe = src_info->assist_attention_weight_coe();
            td._assist_attention_score_coe = src_info->assist_attention_score_coe();
            td._assist_attention_term_limit = src_info->assist_attention_term_limit();
            CDEBUG_LOG("enable_assist_attention [%u], assist_attention_weight_coe[%.2f], assist_attention_score_coe[%.2f], assist_attention_term_limit[%u]",
                td._enable_assist_attention, td._assist_attention_weight_coe, td._assist_attention_score_coe, 
                td._assist_attention_term_limit);
        }
    }

    set_is_eplay_convq_req(q_ctx);

    CDEBUG_LOG("move_aspreq_url");
    return 0;
}

// 获取本次请求视频时长过滤信息
int ReqProcessModule::get_video_length_filter_thr(im::remix::QueryContext* qctx) {
    if (qctx == NULL) {
        CDEBUG_LOG("qctx is NULL!");
        return -1;
    }
    ThreadData& td = TD(qctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    //多数据源取最严格标准
    for (int k = 0; k < aspreq_data.src_num; ++k) {
        int src_id = aspreq_data.src_id[k];
        const ShowSrcExpDesc* show_src_exp_conf = PD()->get_show_control_src_exp_desc(src_id);
        if (show_src_exp_conf) {
            if (show_src_exp_conf->is_need_video_length_filter() == 1) {
                td.is_need_video_length_filter = 1;
                CDEBUG_LOG("src_id[%d] need_video_length_filter set td.is_need_video_length_filter[%u]",
                    src_id, td.is_need_video_length_filter);
            }
            if (show_src_exp_conf->max_ad_duration() < td.max_ad_duration) {
                CDEBUG_LOG("src_id[%d] update max_ad_duration from [%u] to [%u]", 
                    src_id, td.max_ad_duration, show_src_exp_conf->max_ad_duration());
                td.max_ad_duration = show_src_exp_conf->max_ad_duration();
            }
            if (show_src_exp_conf->min_user_video_length() > td.min_user_video_length) {
                CDEBUG_LOG("src_id[%d] update td.min_user_video_length from [%u] to [%u]", 
                    src_id, td.min_user_video_length, show_src_exp_conf->min_user_video_length());
                td.min_user_video_length = show_src_exp_conf->min_user_video_length();
            }
        }
    }
    //只有视频后贴广告位会进行视频时长过滤，理论上都应该有用户自然资讯时长信息
    uint32_t video_time_length = 0;
    if (td.aspreq_data.video_time_length[0] != '\0' && 
            0 == convert_to_uint32(td.aspreq_data.video_time_length, &video_time_length)) {
        td.news_video_time_length = video_time_length;
        CDEBUG_LOG("get news_video_time_length[%u]", td.news_video_time_length);
    }
    
    CDEBUG_LOG("get is_need_video_length_filter[%d] max_ad_duration[%u] td.min_user_video_length[%u]", 
                            td.is_need_video_length_filter, td.max_ad_duration, td.min_user_video_length);
    return 0;
}

int ReqProcessModule::prepare_smart_title_conf(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (!PD()->global_params_conf->has_smart_title_srcids() || aspreq_data.src_num < 1) {
        return 0;
    }
    int src_id = aspreq_data.src_id[0];
    const std::string& smart_title_srcids = PD()->global_params_conf->smart_title_srcids();
    if (!is_src_in_config(smart_title_srcids, src_id)) {
        return 0;
    }
    TD(q_ctx).is_smart_title_srcid = true;//是动态标题src
    return 0;
}

int ReqProcessModule::prepare_program_conf(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (!PD()->global_params_conf->has_program_idea_srcids() || aspreq_data.src_num < 1) {
        return 0;
    }
    int src_id = aspreq_data.src_id[0];
    std::string program_idea_srcids = PD()->global_params_conf->program_idea_srcids();
    if (!is_src_in_config(program_idea_srcids, src_id)) {
        return 0;
    }
    TD(q_ctx).is_program_idea_srcid = true;//是程序化创意src

    bool get_prog_src_info = false;
    const ProgSrcInfo* prog_src_info = PD()->get_prog_src_info(src_id);
    const ProgramDesc& program_prams = PD()->program_conf->program_params();
    set_program_status_by_multi_src(q_ctx, program_prams);
    if (prog_src_info != NULL) {
        get_prog_src_info = true;
        set_program_status_by_src(q_ctx, prog_src_info, src_id);
        CDEBUG_LOG("get prog_src_info success with srcid[%u]!", src_id);
    } else {
        CDEBUG_LOG("get prog_src_info failed with srcid[%u]!", src_id);
        set_program_status(q_ctx, program_prams, src_id);
    }
    CDEBUG_LOG("srcid[%d] finish prepare_program_conf", src_id);
    return 0;
}

// 获取程序化创意所需参数(多src共用参数)
int ReqProcessModule::set_program_status_by_multi_src(
        im::remix::QueryContext* qctx,
        const ProgramDesc& program_params) {
    CHECK_STAT((qctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(qctx);
    if (program_params.has_mt_revise_multi_srcid_list()) {
        std::string mt_revise_multi_srcid_list_str = program_params.mt_revise_multi_srcid_list();
        const char* split_str = mt_revise_multi_srcid_list_str.c_str();
        for (base::StringSplitter s(split_str, ','); s; ++s) {
            std::string src_id_str(s.field(), s.length());
            try {
                uint32_t srcid = boost::lexical_cast<uint32_t>(src_id_str.c_str());
                td.program_idea_mt_revise_valid_srcid_set.insert(srcid);
                CDEBUG_LOG("prog_valid_srcid_set insert srcid[%u]", srcid);
            } catch (...) {
                CWARNING_LOG("srd_id_str[%s] to int error!", src_id_str.c_str());
            }
        }
    }

    return 0;
}


// 获取程序化创意所需参数
int ReqProcessModule::set_program_status(
        im::remix::QueryContext* qctx,
        const ProgramDesc& program_params,
        int valid_srcid) {
    if (qctx == NULL) {
        CDEBUG_LOG("q_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(qctx);
    if (g_switches_on(prog_super_framework)) {
        if (program_params.has_is_prog_super_framework()) {
            td.is_prog_super_framework = program_params.is_prog_super_framework();
            CDEBUG_LOG("get is_prog_super_framework[%d]", td.is_prog_super_framework);
        }
    }
    if (g_switches_on(enable_prog_lightweight_framework)) {
        if (program_params.has_is_prog_lightweight_framework()) {
            td.is_prog_lightweight_framework = program_params.is_prog_lightweight_framework();
            if (td.is_prog_lightweight_framework) {
                get_prog_flow_level(qctx);
            }
            CDEBUG_LOG("get is_prog_lightweight_framework[%d]", td.is_prog_lightweight_framework);
        }
    }
    if (program_params.has_program_xbox_name()) {
        td.program_xbox_name = program_params.program_xbox_name();
    }
    
    // get mtq xbox name
    if (g_switches_on(trans_mtqusrq_to_bs) && !g_switches_on(add_bs_mtq_xbox)) {
        if (program_params.has_mtq_xbox_name()) {
            td.mtq_xbox_name = program_params.mtq_xbox_name();
            CDEBUG_LOG("get mtq_xbox_name[%s]", td.mtq_xbox_name.c_str());
        }
    }


    if (program_params.has_is_program_req_new_xbox()) {
        td.is_program_req_new_xbox = program_params.is_program_req_new_xbox();
    }
    if (program_params.has_req_xbox_quota_limit()) {
        td.req_xbox_quota_limit = program_params.req_xbox_quota_limit();
    }
    if (program_params.has_generate_first_stage_all()) {
        td.generate_first_stage_all = program_params.generate_first_stage_all();
    }
    CDEBUG_LOG("generate_first_stage_all = [%u]", td.generate_first_stage_all);
    CDEBUG_LOG("program_req_new_xbox = [%d], name = [%s], limit = [%u]", 
            td.is_program_req_new_xbox, td.program_xbox_name.c_str(), td.req_xbox_quota_limit);
    CDEBUG_LOG("get is_program_idea_srcid = [%d]", td.is_program_idea_srcid);
 
    if (program_params.has_best_title_num()) {
        td.best_title_num = program_params.best_title_num();
        CDEBUG_LOG("best_title_num[%u] in ThreadData", td.best_title_num);
    }
    if (program_params.has_title_num_select_based_on_titleq()) {
        td.title_num_select_based_on_titleq = program_params.title_num_select_based_on_titleq();
        CDEBUG_LOG("title_num_select_based_on_titleq[%u] in ThreadData", td.title_num_select_based_on_titleq);
    }
    if (program_params.has_best_pic_num()) {
        td.best_pic_num = program_params.best_pic_num();
        CDEBUG_LOG("best_pic_num[%u] in ThreadData", td.best_pic_num);
    }
    if (program_params.has_pic_num_select_based_on_imageq()) {
        td.pic_num_select_based_on_imageq = program_params.pic_num_select_based_on_imageq();
        CDEBUG_LOG("pic_num_select_based_on_imageq[%u] in ThreadData", td.pic_num_select_based_on_imageq);
    }
    if (program_params.has_best_adv_num()) {
        td.best_adv_num = program_params.best_adv_num();
        CDEBUG_LOG("best_adv_num[%u] in ThreadData", td.best_adv_num);
    }
    if (program_params.has_best_adv_num_select_based_on_ee()) {
        td.best_adv_num_select_based_on_ee = program_params.best_adv_num_select_based_on_ee();
        CDEBUG_LOG("best_adv_num_select_based_on_ee[%u] in ThreadData", td.best_adv_num_select_based_on_ee);
    }
    if (program_params.has_select_set_prob()) {
        td.select_set_prob = program_params.select_set_prob();
        CDEBUG_LOG("select_set_prob[%.3f] in ThreadData", td.select_set_prob);
    }
    if (program_params.has_sec_req_roiq_ctrq_trunc_num()) {
        td.sec_req_roiq_ctrq_trunc_num = program_params.sec_req_roiq_ctrq_trunc_num();
        CDEBUG_LOG("sec_req_roiq_ctrq_trunc_num[%.3f] in ThreadData", td.sec_req_roiq_ctrq_trunc_num);
    }
    if (program_params.has_title_num_mtq()) {
        td.title_num_mtq = program_params.title_num_mtq();
        CDEBUG_LOG("title_num_mtq[%u] in ThreadData and get from program_params", td.title_num_mtq);
    }
    if (program_params.has_pic_num_mtq()) {
        td.pic_num_mtq = program_params.pic_num_mtq();
        CDEBUG_LOG("pic_num_mtq[%u] in ThreadData and get from program_params", td.pic_num_mtq);
    }
    if (program_params.has_comb_num_mtq()) {
        td.comb_num_mtq = program_params.comb_num_mtq();
        CDEBUG_LOG("comb_num_mtq[%u] in ThreadData and get from program_params", td.comb_num_mtq);
    }
    if (program_params.has_title_num_fir_stage()) {
        td.title_num_fir_stage = program_params.title_num_fir_stage();
        CDEBUG_LOG("title_num_fir_stage[%u] in ThreadData and get from program_params", td.title_num_fir_stage);
    }
    if (program_params.has_pic_num_fir_stage()) {
        td.pic_num_fir_stage = program_params.pic_num_fir_stage();
        CDEBUG_LOG("pic_num_fir_stage[%u] in ThreadData and get from program_params", td.pic_num_fir_stage);
    }
    if (program_params.has_comb_num_fir_stage()) {
        td.comb_num_fir_stage = program_params.comb_num_fir_stage();
        CDEBUG_LOG("comb_num_fir_stage[%u] in ThreadData and get from program_params", td.comb_num_fir_stage);
    }
    if (program_params.has_select_fir_stage_prob()) {
        td.select_fir_stage_prob = program_params.select_fir_stage_prob();
        CDEBUG_LOG("select_fir_stage_prob[%.3f] in ThreadData and get from program_params", td.select_fir_stage_prob);
    }
    if (program_params.has_invalid_mtq_mtid()) {
        std::string invalid_mtq_mtid = program_params.invalid_mtq_mtid();
        CDEBUG_LOG("invalid_mtq_mtid[%s] in ThreadData and get from program_params", invalid_mtq_mtid.c_str());
        try {
            boost::split(td.invalid_mtq_mtid, invalid_mtq_mtid, boost::is_any_of(","));
            CDEBUG_LOG("split invalid_mtq_mtid success!");
        } catch (...) {
            CDEBUG_LOG("split invalid_mtq_mtid failed!");
        }
    }

    if (program_params.has_max_program_idea_quota()) {
        td.max_program_idea_quota = program_params.max_program_idea_quota();
        CDEBUG_LOG("max_program_idea_quota[%u] in ThreadData and get from program_params", td.max_program_idea_quota);
    }
    if (program_params.has_program_xbox_version()) {
        td.program_xbox_version = program_params.program_xbox_version();
        CDEBUG_LOG("program_xbox_version[%u] in ThreadData and get from program_params", td.program_xbox_version);
    }
    if (program_params.has_program_strategy()) {
        td.program_strategy = program_params.program_strategy();
        CDEBUG_LOG("program_strategy[%u] in ThreadData and get from program_params", td.program_strategy);
    }
    if (program_params.has_select_big_probability()) {
        td.select_big_prob = program_params.select_big_probability();
        CDEBUG_LOG("select_big_prob[%.3f] in ThreadData and get from program_params", td.select_big_prob);
    }
    if (program_params.has_select_multic_probability()) {
        td.select_multi_prob = program_params.select_multic_probability();
        CDEBUG_LOG("select_multi_prob[%.3f] in ThreadData and get from program_params", td.select_multi_prob);
    }
    if (program_params.has_prog_adv_req_mtq_quota()) {
        td.prog_adv_req_mtq_quota = program_params.prog_adv_req_mtq_quota();
        CDEBUG_LOG("prog_adv_req_mtq_quota[%zu] in ThreadData and get from program_params", td.prog_adv_req_mtq_quota);
    }

    if (program_params.has_batch_explore_quota()) {
        td.batch_explore_quota= program_params.batch_explore_quota();
        CDEBUG_LOG("batch_explore_quota[%u] in ThreadData and get from prog_src_info", td.batch_explore_quota);
    }

    if (program_params.has_insert_adv_to_queue_quota()) {
        td.insert_adv_to_queue_quota = program_params.insert_adv_to_queue_quota();
        CDEBUG_LOG("insert_adv_to_queue_quota[%u] in ThreadData and get from prog_src_info", td.insert_adv_to_queue_quota);
    }

    if (program_params.has_go_mtq_thr_t()) {
        td.go_mtq_thr_t= program_params.go_mtq_thr_t();
        CDEBUG_LOG("go_mtq_thr_t[%f] in ThreadData and get from prog_src_info", td.go_mtq_thr_t);
    }
    if (g_switches_on(program_verti_video_transfer_type)) {
        if (program_params.has_program_poster_replace_type()) {
            td.program_poster_replace_type = program_params.program_poster_replace_type();
            CDEBUG_LOG("program_poster_replace_type[%u] in ThreadData and get from program_params", td.program_poster_replace_type);
        }
    }
    const PhaseParamsDesc* phase_params = PD()->get_phase_params_desc("ee_thompson");
    if (phase_params == NULL ||
            !PD()->program_conf->has_program_params()) {
        CDEBUG_LOG("program_params or phase_params is NULL");
        return NULL;
    }
    if (phase_params->has_confi_eshow()) {
        td.confi_eshow = phase_params->confi_eshow();
        CDEBUG_LOG("confi_eshow[%u] in ThreadData and get from program_params", td.confi_eshow);
    }
    if (phase_params->has_confi_click()) {
        td.confi_click = phase_params->confi_click();
        CDEBUG_LOG("confi_click[%u] in ThreadData and get from program_params", td.confi_click);
    }
    if (phase_params->has_epsilon()) {
        td.epsilon = phase_params->epsilon();
        CDEBUG_LOG("epsilon[%.3f] in ThreadData and get from program_params", td.epsilon);
    }
    if (phase_params->has_confi_ocpc_eshow()) {
        td.confi_ocpc_eshow = phase_params->confi_ocpc_eshow();
        CDEBUG_LOG("confi_ocpc_eshow[%u] in ThreadData and get from program_params", td.confi_ocpc_eshow);
    }
    if (phase_params->has_confi_ocpc_conv()) {
        td.confi_ocpc_conv = phase_params->confi_ocpc_conv();
        CDEBUG_LOG("confi_ocpc_conv[%u] in ThreadData and get from program_params", td.confi_ocpc_conv);
    }
    return 0;
}

// 分数据源获取程序化创意所需参数
int ReqProcessModule::set_program_status_by_src(
        im::remix::QueryContext* qctx,
        const ProgSrcInfo* prog_src_info,
        int valid_srcid) {
    if (qctx == NULL) {
        CDEBUG_LOG("q_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(qctx);
    if (g_switches_on(prog_super_framework)) {
        if (prog_src_info->has_is_prog_super_framework()) {
            td.is_prog_super_framework = prog_src_info->is_prog_super_framework();
            CDEBUG_LOG("src[%u] get is_prog_super_framework[%d]", 
                    td.aspreq_data.src_id[0], td.is_prog_super_framework);
        }
    }
    if (g_switches_on(enable_prog_lightweight_framework)) {
        if (prog_src_info->has_is_prog_lightweight_framework()) {
            td.is_prog_lightweight_framework = prog_src_info->is_prog_lightweight_framework();
            if (td.is_prog_lightweight_framework) {
                get_prog_flow_level(qctx);
            }
            CDEBUG_LOG("src[%u] get is_prog_lightweight_framework[%d]", 
                    td.aspreq_data.src_id[0], td.is_prog_lightweight_framework);
        }
    } 
    // get mtq xbox name
    if (g_switches_on(trans_mtqusrq_to_bs) && !g_switches_on(close_bs_mtq_xbox_by_src)) {
        if (prog_src_info->has_mtq_xbox_name()) {
            td.mtq_xbox_name = prog_src_info->mtq_xbox_name();
            CDEBUG_LOG("src[%u] get mtq_xbox_name[%s]", 
                    td.aspreq_data.src_id[0], td.mtq_xbox_name.c_str());
        }
    }
    if (prog_src_info->has_program_xbox_name()) {
        td.program_xbox_name = prog_src_info->program_xbox_name();
    }
    if (prog_src_info->has_is_program_req_new_xbox()) {
        td.is_program_req_new_xbox = prog_src_info->is_program_req_new_xbox();
    }
    if (prog_src_info->has_req_xbox_quota_limit()) {
        td.req_xbox_quota_limit = prog_src_info->req_xbox_quota_limit();
    }
    if (prog_src_info->has_generate_first_stage_all()) {
        td.generate_first_stage_all = prog_src_info->generate_first_stage_all();
    }
    CDEBUG_LOG("generate_first_stage_all = [%u]", td.generate_first_stage_all);
    CDEBUG_LOG("program_req_new_xbox = [%d], name = [%s], limit = [%u]", 
            td.is_program_req_new_xbox, td.program_xbox_name.c_str(), td.req_xbox_quota_limit);
    CDEBUG_LOG("get is_program_idea_srcid = [%d]", td.is_program_idea_srcid);

    if (prog_src_info->has_best_title_num()) {
        td.best_title_num = prog_src_info->best_title_num();
        CDEBUG_LOG("best_title_num[%u] in ThreadData and get from prog_src_info", td.best_title_num);
    }
    if (prog_src_info->has_title_num_select_based_on_titleq()) {
        td.title_num_select_based_on_titleq = prog_src_info->title_num_select_based_on_titleq();
        CDEBUG_LOG("title_num_select_based_on_titleq[%u] in ThreadData and get from prog_src_info", td.title_num_select_based_on_titleq);
    }
    if (prog_src_info->has_best_pic_num()) {
        td.best_pic_num = prog_src_info->best_pic_num();
        CDEBUG_LOG("best_pic_num[%u] in ThreadData and get from prog_src_info", td.best_pic_num);
    }
    if (prog_src_info->has_pic_num_select_based_on_imageq()) {
        td.pic_num_select_based_on_imageq = prog_src_info->pic_num_select_based_on_imageq();
        CDEBUG_LOG("pic_num_select_based_on_imageq[%u] in ThreadData and get from prog_src_info", td.pic_num_select_based_on_imageq);
    }
    if (prog_src_info->has_best_adv_num()) {
        td.best_adv_num = prog_src_info->best_adv_num();
        CDEBUG_LOG("best_adv_num[%u] in ThreadData and get from prog_src_info", td.best_adv_num);
    }
    if (prog_src_info->has_best_adv_num_select_based_on_ee()) {
        td.best_adv_num_select_based_on_ee = prog_src_info->best_adv_num_select_based_on_ee();
        CDEBUG_LOG("best_adv_num_select_based_on_ee[%u] in ThreadData and get from prog_src_info", td.best_adv_num_select_based_on_ee);
    }
    if (prog_src_info->has_select_set_prob()) {
        td.select_set_prob = prog_src_info->select_set_prob();
        CDEBUG_LOG("select_set_prob[%.3f] in ThreadData and get from prog_src_info", td.select_set_prob);
    }
    if (prog_src_info->has_sec_req_roiq_ctrq_trunc_num()) {
        td.sec_req_roiq_ctrq_trunc_num = prog_src_info->sec_req_roiq_ctrq_trunc_num();
        CDEBUG_LOG("sec_req_roiq_ctrq_trunc_num[%.3f] in ThreadData and get from prog_src_info", td.sec_req_roiq_ctrq_trunc_num);
    }
    if (prog_src_info->has_title_num_mtq()) {
        td.title_num_mtq = prog_src_info->title_num_mtq();
        CDEBUG_LOG("title_num_mtq[%u] in ThreadData and get from prog_src_info", td.title_num_mtq);
    }
    if (prog_src_info->has_pic_num_mtq()) {
        td.pic_num_mtq = prog_src_info->pic_num_mtq();
        CDEBUG_LOG("pic_num_mtq[%u] in ThreadData and get from prog_src_info", td.pic_num_mtq);
    }
    if (prog_src_info->has_comb_num_mtq()) {
        td.comb_num_mtq = prog_src_info->comb_num_mtq();
        CDEBUG_LOG("comb_num_mtq[%u] in ThreadData and get from prog_src_info", td.comb_num_mtq);
    }
    if (prog_src_info->has_title_num_fir_stage()) {
        td.title_num_fir_stage = prog_src_info->title_num_fir_stage();
        CDEBUG_LOG("title_num_fir_stage[%u] in ThreadData and get from prog_src_info", td.title_num_fir_stage);
    }
    if (prog_src_info->has_pic_num_fir_stage()) {
        td.pic_num_fir_stage = prog_src_info->pic_num_fir_stage();
        CDEBUG_LOG("pic_num_fir_stage[%u] in ThreadData and get from prog_src_info", td.pic_num_fir_stage);
    }
    if (prog_src_info->has_comb_num_fir_stage()) {
        td.comb_num_fir_stage = prog_src_info->comb_num_fir_stage();
        CDEBUG_LOG("comb_num_fir_stage[%u] in ThreadData and get from prog_src_info", td.comb_num_fir_stage);
    }
    if (prog_src_info->has_select_fir_stage_prob()) {
        td.select_fir_stage_prob = prog_src_info->select_fir_stage_prob();
        CDEBUG_LOG("select_fir_stage_prob[%.3f] in ThreadData and get from prog_src_info", td.select_fir_stage_prob);
    }
    if (prog_src_info->has_invalid_mtq_mtid()) {
        std::string invalid_mtq_mtid = prog_src_info->invalid_mtq_mtid();
        CDEBUG_LOG("invalid_mtq_mtid[%s] in ThreadData and get from prog_src_info", invalid_mtq_mtid.c_str());
        try {
            boost::split(td.invalid_mtq_mtid, invalid_mtq_mtid, boost::is_any_of(","));
            CDEBUG_LOG("split invalid_mtq_mtid success!");
        } catch (...) {
            CDEBUG_LOG("split invalid_mtq_mtid failed!");
        }
    }
    if (prog_src_info->has_max_program_idea_quota()) {
        td.max_program_idea_quota = prog_src_info->max_program_idea_quota();
        CDEBUG_LOG("max_program_idea_quota[%u] in ThreadData and get from prog_src_info", td.max_program_idea_quota);
    }
    if (prog_src_info->has_program_xbox_version()) {
        td.program_xbox_version = prog_src_info->program_xbox_version();
        CDEBUG_LOG("program_xbox_version[%u] in ThreadData and get from prog_src_info", td.program_xbox_version);
    }
    if (prog_src_info->has_program_strategy()) {
        td.program_strategy = prog_src_info->program_strategy();
        CDEBUG_LOG("program_strategy[%u] in ThreadData and get from prog_src_info", td.program_strategy);
    }
    if (prog_src_info->has_select_big_probability()) {
        td.select_big_prob = prog_src_info->select_big_probability();
        CDEBUG_LOG("select_big_prob[%.3f] in ThreadData and get from prog_src_info", td.select_big_prob);
    }
    if (prog_src_info->has_select_multic_probability()) {
        td.select_multi_prob = prog_src_info->select_multic_probability();
        CDEBUG_LOG("select_multi_prob[%.3f] in ThreadData and get from prog_src_info", td.select_multi_prob);
    }
    if (prog_src_info->has_prog_adv_req_mtq_quota()) {
        td.prog_adv_req_mtq_quota = prog_src_info->prog_adv_req_mtq_quota();
        CDEBUG_LOG("prog_adv_req_mtq_quota[%zu] in ThreadData and get from prog_src_info", td.prog_adv_req_mtq_quota);
    }

    if (prog_src_info->has_batch_explore_quota()) {
        td.batch_explore_quota= prog_src_info->batch_explore_quota();
        CDEBUG_LOG("batch_explore_quota[%u] in ThreadData and get from prog_src_info", td.batch_explore_quota);
    }

    if (prog_src_info->has_insert_adv_to_queue_quota()) {
        td.insert_adv_to_queue_quota = prog_src_info->insert_adv_to_queue_quota();
        CDEBUG_LOG("insert_adv_to_queue_quota[%u] in ThreadData and get from prog_src_info", td.insert_adv_to_queue_quota);
    }

    if (prog_src_info->has_go_mtq_thr_t()) {
        td.go_mtq_thr_t= prog_src_info->go_mtq_thr_t();
        CDEBUG_LOG("go_mtq_thr_t[%f] in ThreadData and get from prog_src_info", td.go_mtq_thr_t);
    }
    if (g_switches_on(program_verti_video_transfer_type)) {
        if (prog_src_info->has_program_poster_replace_type()) {
            td.program_poster_replace_type = prog_src_info->program_poster_replace_type();
            CDEBUG_LOG("program_poster_replace_type[%u] in ThreadData and get from prog_src_info", td.program_poster_replace_type);
        }
    }

    const PhaseParamsDesc* phase_params = PD()->get_phase_params_desc_by_src("ee_thompson", valid_srcid);
    if (phase_params == NULL ||
            !PD()->program_conf->has_program_params()) {
        CDEBUG_LOG("program_params or phase_params is NULL");
        return NULL;
    }
    if (phase_params->has_confi_eshow()) {
        td.confi_eshow = phase_params->confi_eshow();
        CDEBUG_LOG("confi_eshow[%u] in ThreadData and get from prog_src_info", td.confi_eshow);
    }
    if (phase_params->has_confi_click()) {
        td.confi_click = phase_params->confi_click();
        CDEBUG_LOG("confi_click[%u] in ThreadData and get from prog_src_info", td.confi_click);
    }
    if (phase_params->has_epsilon()) {
        td.epsilon = phase_params->epsilon();
        CDEBUG_LOG("epsilon[%.3f] in ThreadData and get from prog_src_info", td.epsilon);
    }
    if (phase_params->has_confi_ocpc_eshow()) {
        td.confi_ocpc_eshow = phase_params->confi_ocpc_eshow();
        CDEBUG_LOG("confi_ocpc_eshow[%u] in ThreadData and get from prog_src_info", td.confi_ocpc_eshow);
    }
    if (phase_params->has_confi_ocpc_conv()) {
        td.confi_ocpc_conv = phase_params->confi_ocpc_conv();
        CDEBUG_LOG("confi_ocpc_conv[%u] in ThreadData and get from prog_src_info", td.confi_ocpc_conv);
    }
    return 0;
}
//获取轻量级程序化创意流量级别
char PORG_LIGHT_FLOW_LEVEL_DICT[] = "prog_light_flow_level_dict";
int ReqProcessModule::get_prog_flow_level(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    const char* tu = aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::ProgLightFlowLevelDict::V* res_ptr = NULL;
    if ((res_ptr = ProgLightFlowLevelDict::seek(src_id, tu)) != NULL) {
        td.prog_flow_level = res_ptr->prog_flow_level();
        CDEBUG_LOG("src_id[%u] tu[%s] get prog_flow_level[%u]", src_id, tu, td.prog_flow_level);    
    } else if ((res_ptr = ProgLightFlowLevelDict::seek(src_id, "*")) != NULL) {
        td.prog_flow_level = res_ptr->prog_flow_level();
        CDEBUG_LOG("src_id[%u] tu[%s] get prog_flow_level[%u] from general destribution", src_id, tu, td.prog_flow_level);    
    } else {
        td.prog_flow_level = DEFAULT_PROG_FLOW_LEVEL;
        CDEBUG_LOG("src_id[%u] tu[%s] get prog_flow_level[%u] default", src_id, tu, td.prog_flow_level);
    }
    return 0;
}

char MT_GROUP_SIZE_INFO_DICT[] = "mt_group_size_info_dict";
int ReqProcessModule::parse_mt_multi_size(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[MAX_MT_GROUP_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, MT_GROUP,
                    tmp_buff, MAX_MT_GROUP_LEN)) {
            if (tmp_buff[0] == '\0') {
                CDEBUG_LOG("parse res is empty");
                return -1;
            }
            CDEBUG_LOG("parse res mt_group[%s]", tmp_buff);
            try {
                ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                if (NULL == curr_ctx) {
                    return -1;
                }
                bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                if (NULL == p_resource_pool) {
                    return -1;
                }
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(tmp_buff);
                if (json_dict.is_null()) {
                    CDEBUG_LOG("process mt_group json[%s] fail for null json", tmp_buff);
                    return 0;
                }

                for (size_t i = 0; i < json_dict.size(); ++i) {
                    bsl::var::IVar& mt_style_info_list = json_dict[i];
                    if (mt_style_info_list["mt"].is_null()) {
                        continue;
                    }

                    std::string mt_id = std::string(mt_style_info_list["mt"].to_string().c_str());
                    if (g_switches_on(add_mt_whitelist_new)) {
                        uint32_t mt_id_t = 0;
                        convert_to_uint32(mt_id.c_str(), &(mt_id_t));
                        if (mt_id_t !=0 ) {
                            aspreq_data.mt_whitelist.push_back(mt_id_t);
                            CDEBUG_LOG("add mt_whitelist mt_id[%u]", mt_id_t);
                        }
                        if (!mt_id.empty()) {
                            aspreq_data.mt_whitelist_new.push_back(mt_id);
                            CDEBUG_LOG("add mt_whitelist_new mt_id[%s]", mt_id.c_str());
                        }
                    }
                    std::vector<std::pair<uint32_t, uint32_t> > pic_size_list;
                    pic_size_list.clear();
                    bsl::var::IVar& size_group = mt_style_info_list["size_group"];
                    for (size_t size_index = 0; size_index < size_group.size(); ++size_index) {
                        bsl::var::IVar& pic_size = size_group[size_index];
                        if (pic_size["width"].is_null() || pic_size["height"].is_null()) {
                            continue;
                        }
                        uint32_t req_width = pic_size["width"].to_uint32();
                        uint32_t req_height = pic_size["height"].to_uint32();
                        pic_size_list.push_back(std::pair<uint32_t, uint32_t>(req_width, req_height));
                    }
                    
                    if (pic_size_list.empty()) {
                        CDEBUG_LOG("size info is empty");
                        continue;
                     }

                    const feed::feedas::new_dict::z::MtGroupSizeInfoDict::V* mt_group_size_info_ptr = NULL;
                    mt_style_info candidate_info;
                    int mt_size_info_flag = 0;

                    if ((mt_group_size_info_ptr = MtGroupSizeInfoDict::seek(mt_id.c_str())) != NULL) {
                        CDEBUG_LOG("found mt_id[%s] pic size info in dict",  mt_id.c_str());
                        for (size_t index = 0; index < mt_group_size_info_ptr->pic_info_size(); ++index) {
                            auto pic_size_config = mt_group_size_info_ptr->pic_info(index);
                            std::pair<uint32_t, uint32_t> tmp_info = 
                                std::pair<uint32_t, uint32_t>(pic_size_config.width(), pic_size_config.height());
                            if (is_size_info_in_config(pic_size_list, tmp_info)) {
                                mt_size_info_flag = 1;
                                candidate_info.mt_id = mt_id;
                                candidate_info.width = tmp_info.first;
                                candidate_info.height = tmp_info.second;
                                aspreq_data.mt_group_list.push_back(candidate_info);
                                CDEBUG_LOG("mt_id[%s], width[%u], height[%u]",
                                    candidate_info.mt_id.c_str(), candidate_info.width, candidate_info.height);
                                break;
                            }
                        }
                    } else {
                        CDEBUG_LOG("find mt_id[%s] dict error", mt_id.c_str());
                    }
                    // select the first size_info for not in config
                    if (!mt_size_info_flag) {
                        CDEBUG_LOG("mt_id[%s] size is not in config", mt_id.c_str());
                        candidate_info.mt_id = mt_id;
                        candidate_info.width = pic_size_list[0].first;
                        candidate_info.height = pic_size_list[0].second;
                        aspreq_data.mt_group_list.push_back(candidate_info);
                        CDEBUG_LOG("mt_id[%s], width[%u], height[%u]",
                            candidate_info.mt_id.c_str(), candidate_info.width, candidate_info.height);
                    }
                }
            } catch (const bsl::Exception& cre) {
                CWARNING_LOG("except:%s", cre.what());
                CWARNING_LOG("except:%s", cre.stack());
                return -1;
            } catch (...) {
                CWARNING_LOG("process mt_group json[%s] fail for sth except happened", tmp_buff);
                return -1;
            }
        }
    }
    return 0;
}

void ReqProcessModule::parse_feed_async_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    //parse last_logid
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, LAST_LOG_ID,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.last_logid);
            CDEBUG_LOG("aspreq get last log id:[%lu]", aspreq_data.last_logid);
        }
    }
    CDEBUG_LOG("asp get gr last_logid[%lu]", aspreq_data.last_logid);

    // parse last_cpm
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, LAST_CPM,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buf, &aspreq_data.last_cpm);
            CDEBUG_LOG("aspreq get last cpm:[%lu]", aspreq_data.last_cpm);
        }
    }
    CDEBUG_LOG("asp get last_cpm[%lu]", aspreq_data.last_cpm);

    // parse last_adv_info
    if (g_switches_on(log_last_adv_info)) {
        if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
            get_general_trans_value(aspreq_data.general_trans_value_map, LAST_ADV_INFO, aspreq_data.last_adv_info, NORMAL_BUFFER_LEN);
        }
        CDEBUG_LOG("asp get last_adv_info[%s]", aspreq_data.last_adv_info);
    }

    // parse session_id
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, SESSION_ID, aspreq_data.session_id, NORMAL_BUFFER_LEN);
    }
    CDEBUG_LOG("asp get session_id[%s]", aspreq_data.session_id);

    // parse session_refresh
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, SESSION_REFRESH, aspreq_data.session_refresh, NORMAL_BUFFER_LEN);
    }
    CDEBUG_LOG("asp get session_refresh[%s]", aspreq_data.session_refresh);
    
    // 上游下发"session_refresh_num"字段已失效，这里用新下发的session_refresh字段对其进行赋值，
    // 以兼容使用session_refresh_num的策略
    if (g_switches_on(session_refresh_num_fix)) {
        CDEBUG_LOG("ori_session_refresh_num[%s],session_refresh[%s]", 
                aspreq_data.session_refresh_num, aspreq_data.session_refresh);
        aspreq_data.session_refresh_num[0] = 0;
        int ret_num = snprintf(aspreq_data.session_refresh_num, NORMAL_BUFFER_LEN,
                    "%s", aspreq_data.session_refresh);
        if (ret_num < 0 || ret_num > NORMAL_BUFFER_LEN) {
            CWARNING_LOG("real session_refresh[%s]", aspreq_data.session_refresh);
            aspreq_data.session_refresh_num[0] = 0;
        }
    }

    // parse last_refresh_time
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, LAST_REFRESH_TIME, aspreq_data.last_refresh_time, NORMAL_BUFFER_LEN);
    }
    CDEBUG_LOG("asp get last_refresh_time[%s]", aspreq_data.last_refresh_time);
}

void ReqProcessModule::parse_device_scroll(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // time 滑屏时间
    int last_tsDelta = -1;
    int total_scroll_gap = 0;
    int scroll_gap_max = 0;
    int scroll_gap_min = INT_MAX;
    // num 滑屏次数 
    int scroll_gap_num = 0;
    int scroll_up_num = 0;
    int scroll_down_num = 0;
    // V 滑屏速度
    double total_V = 0.0;
    int total_V_num = 0;
    double scrolledV_max = 0.0;
    double scrolledV_min = DBL_MAX;

    // scroll
    const char* scroll_trace_tmp = aspreq_data.scroll_trace;
    std::vector<std::string> scroll_trace_vec;
    for (base::StringSplitter s(scroll_trace_tmp, '#'); s; ++s) {
        std::string scroll_trace_value(s.field(), s.length());
        scroll_trace_vec.push_back(scroll_trace_value);
    }

    std::string device_scroll_verison = PD()->global_params_conf->device_scroll_verison(); 
    if (scroll_trace_vec.size() == 3 && scroll_trace_vec[0] == device_scroll_verison) {
        aspreq_data.tot_scroll_num = scroll_trace_vec[1]; 
        if (aspreq_data.tot_scroll_num == "0") {
            return;
        }
        const char* scroll_trace_tmp = scroll_trace_vec[2].c_str();
        for (base::StringSplitter s(scroll_trace_tmp, '|'); s; ++s) {
            std::vector<std::string> scroll_unit_vec;
            std::string scroll_info_value(s.field(), s.length());
            for (base::StringSplitter t(scroll_info_value.c_str(), ','); t; ++t) {
                std::string scroll_unit_value(t.field(), t.length());
                scroll_unit_vec.push_back(scroll_unit_value);
            }
            if (scroll_unit_vec.size() < 4) {
                CWARNING_LOG("scroll_unit_vec size[%d] is wrong!", scroll_unit_vec.size());
                continue;
            }
            int tsDelta = atoi(scroll_unit_vec[0].c_str()); 
            if (last_tsDelta != -1) {
                int scroll_gap = last_tsDelta - tsDelta;
                total_scroll_gap += scroll_gap;
                scroll_gap_num += 1;
                if (scroll_gap >= scroll_gap_max) {
                    scroll_gap_max = scroll_gap;
                }
                if (scroll_gap <= scroll_gap_min) {
                    scroll_gap_min = scroll_gap;
                }
            }
            last_tsDelta = tsDelta;
            int scroll_duration = atoi(scroll_unit_vec[1].c_str());
            if (scroll_duration <= 0) {
                continue;
            }
            double scroll_offset = atof(scroll_unit_vec[3].c_str());
            if (scroll_offset > 0) {
                scroll_down_num += 1;
            } else if (scroll_offset < 0) {
                scroll_up_num += 1;
            }
            double scrolledV = fabs(scroll_offset / scroll_duration);
            total_V += scrolledV;
            total_V_num += 1;
            if (scrolledV >= scrolledV_max) {
                scrolledV_max = scrolledV;
            }
            if (scrolledV <= scrolledV_min) {
                scrolledV_min = scrolledV;
            }
        }
        if (scroll_gap_num == 0 || total_V_num == 0) {
            return;
        }
        snprintf(aspreq_data.scroll_down_num, NORMAL_BUFFER_LEN, "%d", scroll_down_num);
        snprintf(aspreq_data.scroll_up_num, NORMAL_BUFFER_LEN, "%d", scroll_up_num);
        int quan_avg_v = (int)(total_V / total_V_num * 10);
        // 滑屏速度均值上限
        quan_avg_v = (quan_avg_v > 50) ? 51 : quan_avg_v;
        snprintf(aspreq_data.scroll_avg_v, NORMAL_BUFFER_LEN, "%d", quan_avg_v);

        // 滑屏速度最大值上限
        int quan_max_v = (int)(scrolledV_max * 10); 
        quan_max_v = (quan_max_v > 100) ? 101 : quan_max_v;
        snprintf(aspreq_data.scroll_max_v, NORMAL_BUFFER_LEN, "%d", quan_max_v);

        // 滑屏速度最小值上限
        int quan_min_v = (int)(scrolledV_min * 10);
        quan_min_v = (scrolledV_min > 30) ? 31 : quan_min_v;
        snprintf(aspreq_data.scroll_min_v, NORMAL_BUFFER_LEN, "%d", quan_min_v);
        // 滑屏间隔归一化
        int quan_avg_gap = (int)((float)total_scroll_gap / scroll_gap_num / 1000.0);
        if (quan_avg_gap < 0) {
            quan_avg_gap = -1;
        } else if (quan_avg_gap > 200) {
            quan_avg_gap = 201;
        }
        snprintf(aspreq_data.scroll_avg_gap, NORMAL_BUFFER_LEN, "%d", quan_avg_gap);

        int quan_max_gap = (int)(scroll_gap_max / 1000.0); 
        if (quan_max_gap < 0) {
            quan_max_gap = -1;
        } else if (quan_max_gap > 300) {
            quan_max_gap = 301;
        }
        snprintf(aspreq_data.scroll_max_gap, NORMAL_BUFFER_LEN, "%d", quan_max_gap);

        int quan_min_gap = (int)(scroll_gap_min / 1000.0);
        if (quan_min_gap < 0) {
            quan_min_gap = -1;
        } else if (quan_min_gap > 100) {
            quan_min_gap = 101;
        }
        snprintf(aspreq_data.scroll_min_gap, NORMAL_BUFFER_LEN, "%d", quan_min_gap);
    }
}

void ReqProcessModule::parse_device_charac(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    // parse device_charac
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        get_general_trans_value(aspreq_data.general_trans_value_map, DEVICE_CHARAC, aspreq_data.device_charac, NORMAL_BUFFER_LEN);
    }
    CDEBUG_LOG("asp get device_charac[%s]", aspreq_data.device_charac);

    // parse scroll_trace
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        if (g_switches_on(fix_device_charac_length)) {
            get_general_trans_value(aspreq_data.general_trans_value_map, SCROLL_TRACE, aspreq_data.scroll_trace, MAX_DEVICE_SCROLL_TRACE_LEN);
        } else {
            get_general_trans_value(aspreq_data.general_trans_value_map, SCROLL_TRACE, aspreq_data.scroll_trace, NORMAL_BUFFER_LEN);
        } 
    }
    CDEBUG_LOG("asp get scroll_trace[%s]", aspreq_data.scroll_trace);

    if (g_switches_on(parse_device_charac_for_model)) {
        // device
        const char* device_charac_tmp = aspreq_data.device_charac;
        std::vector<std::string> device_charac_vec; 
        for (base::StringSplitter s(device_charac_tmp, ','); s; ++s) {
            std::string device_charac_value(s.field(), s.length());
            device_charac_vec.push_back(device_charac_value);
        }
        if (device_charac_vec.size() >= 7) {
            // 只有0和1是合法的
            if (device_charac_vec[1] == "0" || device_charac_vec[1] == "1") {
                aspreq_data.is_power_saving = device_charac_vec[1];
            }
            int cur_power = atoi(device_charac_vec[2].c_str());
            if (cur_power >= 0 && cur_power <= 100) {
                aspreq_data.cur_power = device_charac_vec[2];
            }
            aspreq_data.is_power_charging = device_charac_vec[3];
            aspreq_data.is_link_earphone = device_charac_vec[4];
            aspreq_data.is_music_playing = device_charac_vec[5];
            aspreq_data.is_night_mode = device_charac_vec[6];
        }
        CDEBUG_LOG("is_power_saving[%s] cur_power[%s] is_power_charging[%s] is_link_earphone[%s] is_music_playing[%s] is_night_mode[%s]", 
                aspreq_data.is_power_saving.c_str(), aspreq_data.cur_power.c_str(), aspreq_data.is_power_charging.c_str(), 
                aspreq_data.is_link_earphone.c_str(), aspreq_data.is_music_playing.c_str(), aspreq_data.is_night_mode.c_str());

        parse_device_scroll(q_ctx);
        CDEBUG_LOG("tot_scroll_num[%s] scroll_avg_v[%s] scroll_max_v[%s] scroll_min_v[%s] scroll_avg_gap[%s] " \
                "scroll_max_gap[%s] scroll_min_gap[%s] scroll_down_num[%s] scroll_up_num[%s]", 
                aspreq_data.tot_scroll_num.c_str(), aspreq_data.scroll_avg_v, aspreq_data.scroll_max_v, aspreq_data.scroll_min_v, 
                aspreq_data.scroll_avg_gap, aspreq_data.scroll_max_gap, aspreq_data.scroll_min_gap, 
                aspreq_data.scroll_down_num, aspreq_data.scroll_up_num);
    }
}

void ReqProcessModule::parse_trade2_block_list(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::vector<im::trans_data::Pair> general_trans_list;
    general_trans_list.clear();
    if (get_general_trans_list(aspreq_data.general_trans_list_map, TRADE2_BLOCK_LIST,
                general_trans_list)) {
        for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
            const im::trans_data::Pair& pair = general_trans_list[pidx];
            uint32_t trade2 = 0;
            convert_to_uint32(pair.value().c_str(), &trade2);
            if (trade2 != 0) {
                aspreq_data.trade2_block_list.push_back(trade2);
                CDEBUG_LOG("aspreq get trade2 block:[%u]", trade2);
            }
        }
    }
}

void ReqProcessModule::parse_mini_program_scene(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buff[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SCENE,
                tmp_buff, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_buff, &aspreq_data.scene);
        CDEBUG_LOG("aspreq get scene:[%lu]", aspreq_data.scene);
    }
}

char BLACK_CUID_TAG_LIST_DICT[] = "black_cuid_tag_list_dict";
void ReqProcessModule::parse_user_source_and_cuid_tag(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const feed::feedas::new_dict::z::BlackCuidTagListDict::V* black_cuid_tag_ptr = NULL;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, USER_SOURCE,
                td.user_source, USER_SOURCE_MAX_LEN)) {
        CDEBUG_LOG("aspreq get user_source:[%s]", td.user_source);
    }else {
        CDEBUG_LOG("aspreq get user_source fail");
    }

    // 如果开启从xbox获取cuid_tag那么就不从本地词表获取
    uint32_t src_id = aspreq_data.src_id[0];
    std::string haokan_cuid_tag_srcids = PD()->global_params_conf->haokan_cuid_tag_srcids();
    if (FLAGS_enable_xbox_haokan_cuid_tag 
            && is_src_in_config(haokan_cuid_tag_srcids, src_id)) {
        CDEBUG_LOG("srcid[%u] will get cuid_tag from xbox", src_id);
    } else {
        if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != 0) {
            if ((black_cuid_tag_ptr = BlackCuidTagListDict::seek(td.aspreq_data.mob_cuid)) != NULL) {
                td.cuid_tag = black_cuid_tag_ptr->tag();
                CDEBUG_LOG("get tag:[%u] by cuid:[%s] success", td.cuid_tag, td.aspreq_data.mob_cuid);
            }else {
                CDEBUG_LOG("get cuid:%s 's tag fail", td.aspreq_data.mob_cuid);
            }
        }else {
            CDEBUG_LOG("get cuid:%s error", td.aspreq_data.mob_cuid);
        }
    }
}

void ReqProcessModule::parse_afd_log_id(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    get_general_trans_value(aspreq_data.general_trans_value_map, AFD_LOG_ID,
            aspreq_data.afd_log_id, sizeof(aspreq_data.afd_log_id));
    CDEBUG_LOG("aspreq get afd_log_id:[%s]", aspreq_data.afd_log_id);
}

char TU_TRADE_MAP_DICT[] = "tu_trade_map_dict";
void ReqProcessModule::parse_huichuan_media_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (aspreq_data.chargelog[0].tu == NULL || aspreq_data.chargelog[0].tu[0] == '\0') {
        CDEBUG_LOG("huichuan tu is null! continue");
        return;
    }
    const feed::feedas::new_dict::z::TuTradeMapDict::V* tu_trade_map_ptr = NULL;
    if ((tu_trade_map_ptr = TuTradeMapDict::seek(aspreq_data.chargelog[0].tu)) != NULL) {
        snprintf(aspreq_data.app_trade1, sizeof(aspreq_data.app_trade1), "%s", tu_trade_map_ptr->app_trade1().c_str());
        snprintf(aspreq_data.app_trade2, sizeof(aspreq_data.app_trade2), "%s", tu_trade_map_ptr->app_trade2().c_str());
        snprintf(aspreq_data.site_trade, sizeof(aspreq_data.site_trade), "%s", tu_trade_map_ptr->site_trade().c_str());
    }
    CDEBUG_LOG("huichuan trade info is app_trade1[%s], app_trade2[%s], site_trade[%s]", 
                    aspreq_data.app_trade1, 
                    aspreq_data.app_trade2, 
                    aspreq_data.site_trade);
}

char MEDIA_CATE_DICT[] = "media_cate_dict";
void ReqProcessModule::parse_media_cate(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char* app_sid = aspreq_data.chargelog[0].app_sid;
    if (app_sid == NULL || app_sid[0] == '\0') {
        return;
    }

    const feed::feedas::new_dict::z::MediaCateDict::V* media_cate_ptr = NULL;
    if ((media_cate_ptr = MediaCateDict::seek(app_sid)) != NULL) {
        aspreq_data.media_cate1 = media_cate_ptr->cate1();
        aspreq_data.media_cate2 = media_cate_ptr->cate2();
    }

    CDEBUG_LOG("app_sid[%s] media_cate1[%u] media_cate2[%u]", app_sid, aspreq_data.media_cate1, aspreq_data.media_cate2);
}

int ReqProcessModule::parse_huawei_supid(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, SUPID,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            if (tmp_buff[0] == '\0') {
                CDEBUG_LOG("parse supid is empty");
                return 0;
            }
            CDEBUG_LOG("supid is %s", tmp_buff);
            snprintf(aspreq_data.supid, NORMAL_BUFFER_LEN, "%s", tmp_buff);
        }
    }
    return 0;
}

// parse supid to deviceid
int ReqProcessModule::parse_supid_to_deviceid(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // sup_id为空，不必解析sup_id到device_id
    if (strlen(aspreq_data.supid) == 0 || aspreq_data.supid[0] == '\0') {
        CDEBUG_LOG("In parse_supid_to_deviceid (ReqProcessModule) supid NULL");
        return -1;
    }
    // device_id不为空，不必解析sup_id到device_id
    if (strlen(aspreq_data.device_id) > 0 && aspreq_data.device_id[0] != '\0') {
        CDEBUG_LOG("In parse_supid_to_deviceid (ReqProcessModule) "
                   "already have devide_id[%s]",
                    aspreq_data.device_id);
        return -1;
    }
    // 以上情况之外，解析sup_id到device_id
    if (snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.supid) < 0) {
        CWARNING_LOG("snprintf supid_to_deviceid error");
        return -1;
    } else {
        CDEBUG_LOG("In parse_supid_to_deviceid (ReqProcessModule) supid to devide_id[%s]",
                         aspreq_data.device_id);
    }
    return 0;
}
int ReqProcessModule::use_oaid_cover_deviceid(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // 若没有取到device_id，取到oaid，则替换
    if (aspreq_data.device_id[0] == 0 && aspreq_data.oaid[0] != 0) {
        if (snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.oaid) < 0) {
            CWARNING_LOG("snprintf oaid_to_deviceid error");
        }
        CDEBUG_LOG("cover device_id to [%s]", aspreq_data.device_id);
        if (g_switches_on(add_id_source_type)) {
            aspreq_data.deviceid_src_type = aspreq_data.oaid_src_type;
        }
        if (g_switches_on(dpa_support_oaid)) {
            TD(q_ctx).pa_is_only_oaid = true;
            CDEBUG_LOG("pa device only has oaid[%s]", aspreq_data.device_id);
        }
    }
    if (g_switches_on(bes_dpa_support_oaid) 
        && 0 == strncmp(aspreq_data.device_id, aspreq_data.oaid, strlen(aspreq_data.oaid))) {
        TD(q_ctx).pa_is_only_oaid = true;
        CDEBUG_LOG("bes pa device only has oaid[%s]", aspreq_data.device_id);
    }
    return 0;
}

int ReqProcessModule::cover_deviceid_raw_ids(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_deviceid[NORMAL_BUFFER_LEN];
    tmp_deviceid[0] = '\0';
    // 首先对命中srcid的device_id清空,后续进行赋值
    if (aspreq_data.os_id == MOB_OS_ID_IPHONE || aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        CDEBUG_LOG("before memset device_id[%s] size_device_id[%d]", aspreq_data.device_id, sizeof(aspreq_data.device_id));
        // device_id兜底逻辑
        if (g_switches_on(enable_origin_deviceid_reveal)) {
            if (aspreq_data.device_id[0] != '\0') {
                snprintf(tmp_deviceid, NORMAL_BUFFER_LEN, "%s", aspreq_data.device_id);
                CDEBUG_LOG("reserve origin device_id[%s] with asp device_id[%s]", tmp_deviceid, aspreq_data.device_id);
            }
        }
        aspreq_data.device_id[0] = '\0';
        CDEBUG_LOG("after memset device_id[%s] size_device_id[%d]", aspreq_data.device_id, sizeof(aspreq_data.device_id));
    }
    // device_id赋值, ios使用raw_idfa, android 使用raw_oaid > raw_oaid_md5 > raw_imei > raw_imei_md5
    // 无raw_ids,则使用最原始device_id兜底,加密类型不需要变化
    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) { 
        if (aspreq_data.raw_idfa[0] != '\0') {
            snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.raw_idfa);
            snprintf(aspreq_data.device_id_encrypt_type, NORMAL_BUFFER_LEN, "%s", "0");
            CDEBUG_LOG("bes ios device_id[%s] use raw_idfa[%s] device_id_encrypt_type[%s]", aspreq_data.device_id, 
                    aspreq_data.raw_idfa, aspreq_data.device_id_encrypt_type);
        }
        if (g_switches_on(enable_origin_deviceid_reveal)) {
            if (aspreq_data.device_id[0] == '\0' && tmp_deviceid[0] != '\0') {
                snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", tmp_deviceid);
                CDEBUG_LOG("bes ios reveal device_id[%s] use origin device_id[%s]", aspreq_data.device_id, tmp_deviceid);
            }
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (g_switches_on(modify_deviceid_android_ids)) {
            if (aspreq_data.raw_oaid[0] != '\0') {
                snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.raw_oaid);
                snprintf(aspreq_data.device_id_encrypt_type, NORMAL_BUFFER_LEN, "%s", "0");
                TD(q_ctx).pa_is_use_oaid = true;
                CDEBUG_LOG("bes android device_id[%s] use raw_oaid[%s] device_id_encrypt_type[%s] pa_is_use_oaid[%d]", 
                        aspreq_data.device_id, aspreq_data.raw_oaid, 
                        aspreq_data.device_id_encrypt_type, TD(q_ctx).pa_is_use_oaid);
            } else if (aspreq_data.raw_oaid_md5[0] != '\0') {
                snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.raw_oaid_md5);
                snprintf(aspreq_data.device_id_encrypt_type, NORMAL_BUFFER_LEN, "%s", "2");
                TD(q_ctx).pa_is_use_oaid = true;
                CDEBUG_LOG("bes android device_id[%s] use raw_oaid_md5[%s] device_id_encrypt_type[%s] pa_is_use_oaid[%d]", 
                        aspreq_data.device_id, aspreq_data.raw_oaid_md5, 
                        aspreq_data.device_id_encrypt_type, TD(q_ctx).pa_is_use_oaid);
            } else if (aspreq_data.raw_imei[0] != '\0') {
                snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.raw_imei);
                snprintf(aspreq_data.device_id_encrypt_type, NORMAL_BUFFER_LEN, "%s", "0");
                CDEBUG_LOG("bes android device_id[%s] use raw_imei[%s] device_id_encrypt_type[%s] pa_is_use_oaid[%d]", 
                        aspreq_data.device_id, aspreq_data.raw_imei, 
                        aspreq_data.device_id_encrypt_type, TD(q_ctx).pa_is_use_oaid);
            } else if (aspreq_data.raw_imei_md5[0] != '\0') {
                snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.raw_imei_md5);
                snprintf(aspreq_data.device_id_encrypt_type, NORMAL_BUFFER_LEN, "%s", "2");
                CDEBUG_LOG("bes android device_id[%s] use raw_imei_md5[%s] device_id_encrypt_type[%s] pa_is_use_oaid[%d]", 
                        aspreq_data.device_id, aspreq_data.raw_imei_md5, 
                        aspreq_data.device_id_encrypt_type, TD(q_ctx).pa_is_use_oaid);
            } else {
                if (g_switches_on(enable_origin_deviceid_reveal)) {
                    if (tmp_deviceid[0] != '\0') {
                        snprintf(aspreq_data.device_id, NORMAL_BUFFER_LEN, "%s", tmp_deviceid);
                        CDEBUG_LOG("bes android reveal device_id[%s] use origin device_id[%s]", 
                                aspreq_data.device_id, tmp_deviceid);
                    }
                } else {
                    CDEBUG_LOG("bes device_id is empty[%s]", aspreq_data.device_id);
                }
            }
        } 
    }
    return 0;
}

int ReqProcessModule::set_video_autoplay(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    uint32_t nettype = aspreq_data.nettype;
    std::string video_autoplay_flows = PD()->global_params_conf->video_autoplay_flows(); 
    try {
	// 不同流量用#切分
        for (base::StringSplitter s(video_autoplay_flows.c_str(), '#'); s; ++s) {
            std::string video_autoplay_flow(s.field(), s.length());
            uint32_t index = 0;
            int target_src_id = -1; 
            int target_nettype = -1;
	    // 不同信息用,切分
            for (base::StringSplitter sp(video_autoplay_flow.c_str(), ','); sp; ++sp) {
                std::string cur_str(sp.field(), sp.length()); 
		// 第一位代表srcid 
                if (index == 0) {
                    target_src_id = boost::lexical_cast<int>(cur_str.c_str());
		// 第二位代表nettype
                } else if (index == 1) {
                    target_nettype = boost::lexical_cast<int>(cur_str.c_str());
                }
                ++ index;
            }
            if (index < 2) {
                CWARNING_LOG("video_autoplay_flows[%d] format wrong!", index);
                continue;
            }
            if (target_src_id == src_id && (target_nettype == -1 || target_nettype == nettype)) {
                aspreq_data.is_video_autoplay = true;
                break;
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    CDEBUG_LOG("src_id[%d] nettype[%u] is_video_autoplay[%d]", src_id, nettype, aspreq_data.is_video_autoplay);
    return 0;
}

char BES_TU_MT_INFO_DICT[] = "bes_tu_mt_info_dict";
void ReqProcessModule::set_bes_mt_group_info(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mt_group_list.empty()) {
        CDEBUG_LOG("mt group is empty");
        return;
    }
    uint32_t src_id = aspreq_data.src_id[0];
    const char* tu = aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesMtGroupListDict::V* res_ptr = NULL;
    bool hit_mt_group_dict = false;
    if ((res_ptr = BesMtGroupListDict::seek(src_id, tu)) != NULL){
        hit_mt_group_dict = true;
    } else if ((res_ptr = BesMtGroupListDict::seek(src_id, "*")) != NULL) {
        hit_mt_group_dict = true;
    }
    if (!hit_mt_group_dict) {
        CDEBUG_LOG("do not find in dict");
        return;
    }
    int res_size = res_ptr->mt_size_info_size();
    std::vector<mt_style_info> mt_group_new;
    for (size_t index = 0; index < res_size; ++index) {
        mt_style_info candidate_mt_info;
        candidate_mt_info.mt_id = res_ptr->mt_size_info(index).mt_id().c_str();
        uint32_t mt_id_t = 0;
        convert_to_uint32(candidate_mt_info.mt_id.c_str(), &(mt_id_t));
        if (mt_id_t == PROGRAM_IDEA_STYLENO || mt_id_t == PROGRAM_IDEA_DOWNLOAD_STYLENO) {
            if (g_switches_on(bes_tu_request_userq) && !td.bes_request_program_idea) {
                CDEBUG_LOG("tu[%s] request program idea", tu);
                td.bes_request_program_idea = true;
            }
            CDEBUG_LOG("program style mt[%u]", mt_id_t);
            candidate_mt_info.width = res_ptr->mt_size_info(index).width();
            candidate_mt_info.height = res_ptr->mt_size_info(index).height();
            mt_group_new.push_back(candidate_mt_info);
            continue;
        }
        bool hit_mt_config_dict = false;
        for (size_t i = 0; i < aspreq_data.mt_group_list.size(); ++i) {
            if (aspreq_data.mt_group_list[i].mt_id == candidate_mt_info.mt_id) {
                hit_mt_config_dict = true;
                candidate_mt_info.width = aspreq_data.mt_group_list[i].width;
                candidate_mt_info.height = aspreq_data.mt_group_list[i].height;
                break;
            }
        }
        if (!hit_mt_config_dict) {
            CDEBUG_LOG("do not find mt[%s] in config", candidate_mt_info.mt_id.c_str());
            continue;
        }
        if (res_ptr->mt_size_info(index).width() != 0 && res_ptr->mt_size_info(index).height() != 0) {
            candidate_mt_info.width = res_ptr->mt_size_info(index).width();
            candidate_mt_info.height = res_ptr->mt_size_info(index).height();
        }
        mt_group_new.push_back(candidate_mt_info);
    }
    aspreq_data.mt_group_list.clear(); //清空原vector
    aspreq_data.mt_whitelist.clear();
    aspreq_data.mt_whitelist_new.clear();
    for (size_t index = 0; index < mt_group_new.size(); ++index) {
        aspreq_data.mt_group_list.push_back(mt_group_new[index]);
        CDEBUG_LOG("add mt[%s] width[%u], height[%u]",
            mt_group_new[index].mt_id.c_str(), mt_group_new[index].width, mt_group_new[index].height);
        std::string mt_id = mt_group_new[index].mt_id;
        uint32_t mt_id_t = 0;
        convert_to_uint32(mt_id.c_str(), &(mt_id_t));
        if (mt_id_t !=0) {
            aspreq_data.mt_whitelist.push_back(mt_id_t);
            CDEBUG_LOG("add mt_whitelist mt_id[%u]", mt_id_t);
        }
        if (!mt_id.empty()) {
            aspreq_data.mt_whitelist_new.push_back(mt_id);
            CDEBUG_LOG("add mt_whitelist_new mt_id[%s]", mt_id.c_str());
        }
    }
}

int ReqProcessModule::parse_dmp_info_data(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    if (asp_req_idl == NULL) {
        CWARNING_LOG("asp_req_idl is null");
        return -1;
    }
    feedas_feed::_asp_req_from_asp_t* asp_info_req = asp_req_idl->m_from_asp();
    if (asp_info_req == NULL) {
        CWARNING_LOG("asp_info_req is null");
        return -1;
    }

    if (!g_switches_on(close_old_dmp) && asp_info_req->has_dmp_info()) {
        const feedas_feed::user_dmp_info_t &dmp_info = asp_info_req->dmp_info();
        if (dmp_info.has_edu()) {
            aspreq_data.adx_edu = dmp_info.edu();
            CDEBUG_LOG("adx dmp info edu is %u.", aspreq_data.adx_edu);
        }
        for (uint32_t idx = 0; idx < dmp_info.ei_query().size(); idx++) {
            aspreq_data.adx_ei_query.push_back(dmp_info.ei_query(idx));
            CDEBUG_LOG("adx dmp info ei_query is %lu.", dmp_info.ei_query(idx));
        }
        if (g_switches_on(enable_dmp_raw_data_list_parse) && asp_info_req->has_raw_data_list()) {
            if (aspreq_data.is_pc_raw_data_item) {
                uint32_t list_size = asp_info_req->raw_data_list_size();
                std::string raw_data1 = "";
                std::string raw_data2 = "";
                std::string raw_data3 = "";
                uint32_t timemap = 0;
                bsl::hashset<uint32_t> timeset;
                if (timeset.create(list_size) != 0) {
                    CFATAL_LOG("failed creat hash set");
                    return -1;
                }

                for (uint32_t idx = 0; idx < list_size; ++idx) {
                    const feedas_feed::raw_data_info_t &raw_data_item = asp_info_req->raw_data_list(idx);
                    if (raw_data_item.has_timestamp()) {
                        timemap = raw_data_item.timestamp();
                        timemap = timemap / 100;
                    }
                    if (timeset.get(timemap) == bsl::HASH_EXIST) {
                        continue;
                    }
                    timeset.set(timemap);
                    if (raw_data_item.has_raw_data()) {
                        if (timemap % 3 == 0) {
                            raw_data1 += raw_data_item.raw_data();
                            raw_data1 += "%";
                        } else if (timemap % 3 == 1) {
                            raw_data2 += raw_data_item.raw_data();
                            raw_data2 += "%";
                        } else {
                            raw_data3 += raw_data_item.raw_data();
                            raw_data3 += "%";
                        }
                    }
                }
                snprintf(aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir), "%s", raw_data1.c_str());
                snprintf(aspreq_data.tieba_info.forum_second_dir, sizeof(aspreq_data.tieba_info.forum_second_dir), "%s", raw_data2.c_str());
                snprintf(aspreq_data.tieba_info.forum_name, sizeof(aspreq_data.tieba_info.forum_name), "%s", raw_data3.c_str());
                CDEBUG_LOG("dmp raw data list, raw_data1[%s], raw_data2[%s], raw_data3[%s]", aspreq_data.tieba_info.forum_dir, aspreq_data.tieba_info.forum_second_dir, aspreq_data.tieba_info.forum_name);
                timeset.destroy();
            }
        }

        if (g_switches_on(use_dmp_user_profile) && dmp_info.has_user_profile_info_str()) {
            uap::proto::dmp::UserFeature::UserProfile user_profile_pb;
            unsigned int user_profile_size = 0;
            const char* user_profile_ptr =
                (const char*)(dmp_info.user_profile_info_str(&user_profile_size));
            if (user_profile_ptr == NULL || user_profile_size == 0) {
                CWARNING_LOG("parse user_profile_ptr size ptr failed");
                return -1;
            }
            if (!user_profile_pb.ParseFromArray(user_profile_ptr,
                    user_profile_size)) {
                CWARNING_LOG("parse user_profile failed");
                return -1;
            }
            CDEBUG_LOG("user_profile:%s", user_profile_pb.DebugString().c_str()); 

            KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
            IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
            if (kaiwu_ctx == NULL) {
                CFATAL_LOG("kaiwu ctx is null");
                return -1;
            }
            if (intent_ctx == NULL) {
                CFATAL_LOG("intent_ctx is null");
                return -1;
            }
            int dmp_lookalike_num_limit = PD()->global_params_conf->dmp_lookalike_num_limit(); 
            int profile_tags_len = min(user_profile_pb.profile_tags_size(), dmp_lookalike_num_limit);
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                intent_ctx->_looklike_crowds.reserve(profile_tags_len);
            } else {
                kaiwu_ctx->_looklike_crowds.reserve(profile_tags_len);
            }
            for (int tag_index = 0; tag_index < profile_tags_len; tag_index++) {
                kaiwu::kaiwu4nad::UserProfile* looklike_crowd;
                if (g_switches_on(add_new_intent) && td._is_req_intent) {
                    intent_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                    looklike_crowd = &intent_ctx->_looklike_crowds.back();
                } else {
                    kaiwu_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                    looklike_crowd = &kaiwu_ctx->_looklike_crowds.back();
                }
                if (looklike_crowd != NULL) {
                    looklike_crowd->set_tag_id(user_profile_pb.profile_tags(tag_index).tag_id());
                    looklike_crowd->set_weight(user_profile_pb.profile_tags(tag_index).weight());
                    looklike_crowd->set_source(kaiwu::kaiwu4nad::UserProfile::LOOKALIKE);
                    CDEBUG_LOG("looklike_item:%s", looklike_crowd->DebugString().c_str()); 
                }
            }
            int dmp_rt_tag_num_limit = PD()->global_params_conf->dmp_rt_tag_num_limit();
            profile_tags_len = min(user_profile_pb.profile_tags_size(), dmp_rt_tag_num_limit);
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                std::vector<kaiwu::kaiwu4nad::UserProfile> (intent_ctx->_looklike_crowds).swap(intent_ctx->_looklike_crowds);
                intent_ctx->_pa_user_profile.reserve(profile_tags_len);
            } else {
                std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_looklike_crowds).swap(kaiwu_ctx->_looklike_crowds);
                kaiwu_ctx->_pa_user_profile.reserve(profile_tags_len);
            }
            for (int tag_index = 0; tag_index < profile_tags_len; tag_index++) {
                if (user_profile_pb.profile_tags(tag_index).has_openid_property()){
                    kaiwu::kaiwu4nad::UserProfile* one_user_profile;
                    if (g_switches_on(add_new_intent) && td._is_req_intent) {
                        intent_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                        one_user_profile = &intent_ctx->_pa_user_profile.back();
                    } else {
                        kaiwu_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                        one_user_profile = &kaiwu_ctx->_pa_user_profile.back();
                    }
                    one_user_profile->set_tag_id(user_profile_pb.profile_tags(tag_index).tag_id());
                    one_user_profile->set_weight(user_profile_pb.profile_tags(tag_index).weight());
                    one_user_profile->set_source(kaiwu::kaiwu4nad::UserProfile::SHANTOU);
                    one_user_profile->set_timestamp(user_profile_pb.profile_tags(tag_index).timestamp());
                    uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty*  openid_property =
                        one_user_profile->mutable_openid_property();
                    if (openid_property == NULL) {
                        CWARNING_LOG("openid_property is null");
                        return -1;
                    }
                    *openid_property = user_profile_pb.profile_tags(tag_index).openid_property();
                    CDEBUG_LOG("pa_user_profile:%s", one_user_profile->DebugString().c_str());
                }    
            }
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                std::vector<kaiwu::kaiwu4nad::UserProfile> (intent_ctx->_pa_user_profile).swap(intent_ctx->_pa_user_profile);
            } else {
                std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_pa_user_profile).swap(kaiwu_ctx->_pa_user_profile);
            }
        }
    } else {
        if (g_switches_on(add_adx_trans)) {
            
            if (!aspreq_data.adx_trans_req.has_intent_all_response()) {
                CDEBUG_LOG("adx_trans_req has no intent_all_response");
                return -1;
            }
            
            const im::goldengate::intent::IntentAllResponse& intentservice_response = aspreq_data.adx_trans_req.intent_all_response();
            const im::goldengate::intent::DMPResponse& dmp_response = intentservice_response.dmp_response();
            IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
            if (intent_service_module == NULL) {
                CFATAL_LOG("intent_service_module is NULL");
                return -1;
            }
            IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
            if (intent_ctx == NULL) {
                CFATAL_LOG("intent ctx is null");
                return -1;
            }
            if (g_switches_on(add_adx_srcids)) {
                int src_id = aspreq_data.src_id[0];
                std::string add_adx_black_srcids = PD()->global_params_conf->add_adx_black_srcids();
                if (!is_src_in_config(add_adx_black_srcids, src_id)) {
                    if (intent_service_module->parse_new_looklike_crowds(dmp_response, q_ctx) != 0) {
                        CWARNING_LOG("parse_new_looklike_crowds failed");
                    }
                }
            } else {
                if (intent_service_module->parse_new_looklike_crowds(dmp_response, q_ctx) != 0) {
                    CWARNING_LOG("parse_new_looklike_crowds failed");
                }
            }
            if (intent_service_module->parse_new_ei_query_list_info(&dmp_response, intent_ctx->_kaiwu_attr, q_ctx) != 0) {
                CWARNING_LOG("parse_new_ei_query_list_info failed");
            }
            if (g_switches_on(add_adx_dmp_location)) {
                if (intent_service_module->parse_user_locations(&dmp_response, intent_ctx->_kaiwu_attr, q_ctx) != 0) {
                    CWARNING_LOG("parse_user_locations failed");
                }
            }
            {
                if (intentservice_response.has_thirdparty_response() && 
                        intentservice_response.thirdparty_response().has_getui()) {
                    const im::goldengate::intent::GetuiResponse& getui_response = intentservice_response.thirdparty_response().getui();
                    CDEBUG_LOG("inner adx start to get getui info");
                    if (intent_service_module->parse_getui_info(&getui_response, q_ctx) != 0) {
                        CWARNING_LOG("parse_getui_info failed");
                    }  
                }
            }

            if (g_switches_on(enable_parse_fc_query) && intentservice_response.has_behavior_response()) {
                CDEBUG_LOG("req, parse bes fc_query from behavior_response, wise_query_list status [%u]", td.is_parse_bes_wise_query_list);
                const auto& bev_res = intentservice_response.behavior_response();
                intent_service_module->parse_fc_query(q_ctx, bev_res);
                td.is_parse_bes_wise_query_list = true;
            }

            if (g_switches_on(enable_parse_hierarchy_singals) && intentservice_response.has_user_tag_response()) {
                CDEBUG_LOG("begin to parse hierarchy_trigger_signals in adx");
                const auto& user_tag = intentservice_response.user_tag_response();
                intent_service_module->parse_user_understand_xbox_signal(q_ctx, user_tag);
            }

            if (g_switches_on(add_freq_location_adx) && intentservice_response.has_location_response()) {
                const auto& location_response = intentservice_response.location_response();
                CDEBUG_LOG("begin to adx_parse_user_freq_locations");
                if (intent_service_module->parse_user_freq_locations(location_response, q_ctx) != 0) {
                    CDEBUG_LOG("adx_parse_user_freq_locations failed");
                }
            }

            if (g_switches_on(add_bes_phone_location_adx) && intentservice_response.has_location_response()) {
                const auto& location_response = intentservice_response.location_response();
                if (location_response.phone_loc_cid_list_size() > 0) {
                    td.merged_phone_loc_cid = location_response.phone_loc_cid_list(0);
                    td.merged_phone_loc_source = MERGE_UAS_SOURCE;
                    const feed::feedas::new_dict::z::BesPhoneLocDict::V* result_ptr = BesPhoneLocDict::seek(td.merged_phone_loc_cid);
                    if (result_ptr != NULL) {
                        td.merged_phone_loc_pid = result_ptr->pid();
                        CDEBUG_LOG("adx_phone_loc_parse_found dict, cid key: [%u], pid: [%u]", td.merged_phone_loc_cid, td.merged_phone_loc_pid);
                    } else {
                        CDEBUG_LOG("adx_phone_loc_parse_not found dict, cid key: [%u]", td.merged_phone_loc_cid);
                    }
                }
                CDEBUG_LOG("adx_phone_loc_parse_get uas pid: [%u], cid: [%u]", td.merged_phone_loc_pid, td.merged_phone_loc_cid);
            }

            if (g_switches_on(enable_parse_bes_feed_fc_clk_title) && intentservice_response.has_behavior_response()) {
                CDEBUG_LOG("req parse 180_clk_title from behavior_response");
                const auto& bev_res = intentservice_response.behavior_response();
                intent_service_module->parse_half_year_clk_titles(q_ctx, bev_res);
            }


            if (g_switches_on(enable_parse_bes_appstore_search_query) && intentservice_response.has_behavior_response()) {
                CDEBUG_LOG("req parse_bes_appstore_search_query from behavior_response");
                const auto& bev_res = intentservice_response.behavior_response();
                intent_service_module->parse_bes_appstore_search_query(q_ctx, bev_res);
            }

            if (g_switches_on(enable_parse_operators) && intentservice_response.has_user_profile_response()) {
                CDEBUG_LOG("req parse operatores from user_profile_response.");
                const auto& user_profile = intentservice_response.user_profile_response();
                intent_service_module->parse_operators(q_ctx, user_profile);
            } 

            if (intent_service_module->parse_new_mini_app_feature(dmp_response, q_ctx) != 0) {
                CWARNING_LOG("parse_new_mini_app_feature failed");
            }

            if (g_switches_on(move_search_keyword_to_as) && intentservice_response.has_intent_response()) {

                uint64_t cur_time = td.feedas_cur_time;
                uint32_t one_week = 3600 * 24 * 7; 

                CDEBUG_LOG("current timestamp [%ld]", cur_time);

                if (g_switches_on(move_search_keyword_to_as)) {
                    for (const auto& entity : 
                            intentservice_response.intent_response().search_query_rewrite_feedbw_list()) {
                        UserIntentRewriteItem item;
                    
                        if (cur_time <= entity.timestamp() + one_week) {
                            CDEBUG_LOG("bidword [%s] is added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());
                            const char* query = entity.rewrite_intent().c_str();
                            uint32_t query_len = strlen(query);
                            uint32_t high = 0;
                            uint32_t low = 0;
                            creat_sign_fs64(const_cast<char*>(query), query_len, &high, &low);
                            uint64_t query_sign = (static_cast<uint64_t>(high) << 32) | low;

                            IntentInfoAs searchkeyword_info;
                            searchkeyword_info.query_sign = query_sign;
                            searchkeyword_info.query = entity.rewrite_intent();
                            searchkeyword_info.branch = SQ_WIDE;
                            searchkeyword_info.time_type = SQ_SEVEN_DAY;
                            searchkeyword_info.query_trigger = "as_intentservice";
                            
                            TD(q_ctx).search_keyword_list.emplace_back(searchkeyword_info);
                        } else {
                            CDEBUG_LOG("bidword [%s] is not added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());
                        }
                    }

                    CDEBUG_LOG("length of searchkeyword [%d]", TD(q_ctx).search_keyword_list.size());
                }
            }

            if (intentservice_response.has_intent_response()) {
                if (g_switches_on(enable_parse_bes_entity)) {
                    for (const auto& entity : intentservice_response.intent_response().bes_ad_clk_entity_list()) {
                        UserIntentionItem item;
                        intent_service_module->make_user_intention_item(entity, item);
                        td.user_intention_ad_list.emplace_back(item);
                    }
                    std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
                    CDEBUG_LOG("bes, length of user_intention_ad_list [%d]", td.user_intention_ad_list.size());
                }

                if (g_switches_on(enable_parse_feed_entity)) {
                    for (const auto& entity : intentservice_response.intent_response().search_query_entity_list()) {
                        UserIntentionItem item;
                        intent_service_module->make_user_intention_item(entity, item);
                        td.user_intention_query_list.emplace_back(item);
                    }
                    std::sort(td.user_intention_query_list.begin(), td.user_intention_query_list.end());
                    CDEBUG_LOG("feed, length of user_intention_query_list [%d]", td.user_intention_query_list.size());

                    for (const auto& entity : intentservice_response.intent_response().feed_ad_clk_entity_list()) {
                        UserIntentionItem item;
                        intent_service_module->make_user_intention_item(entity, item);
                        td.user_intention_ad_list.emplace_back(item);
                    }
                    std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
                    CDEBUG_LOG("feed, length of user_intention_ad_list [%d]", td.user_intention_ad_list.size());
                }
            }
        }
    }

    if (g_switches_on(enable_bes_gt_rec_query_not_visit_goldengate) &&
        aspreq_data.adx_trans_req.has_intent_all_response()) {
        const im::goldengate::intent::IntentAllResponse& intentservice_response = aspreq_data.adx_trans_req.intent_all_response();
        if (intentservice_response.has_intent_response()) {
            CDEBUG_LOG("transas outer intent query bidword");
            for (const auto& entity : 
                    intentservice_response.intent_response().search_query_rewrite_feedbw_list()) {
                UserIntentRewriteItem item;
                item.rewrite_intent = entity.rewrite_intent();
                item.timestamp = entity.timestamp();
                item.predict_cpm = entity.predict_cpm();
                for (const auto& tag_id : entity.tag_ids()) {
                    item.tag_ids.emplace_back(tag_id);
                }
                CDEBUG_LOG("transas make user intention query bidword item rewrite_intent[%s] timestamp[%u] predict_cpm[%f], tag_ids[%u]", 
                        item.rewrite_intent.c_str(), item.timestamp, item.predict_cpm, item.tag_ids.size());
                TD(q_ctx).user_query_bidword_list.emplace_back(item);
            }

            CDEBUG_LOG("transas outer intent title bidword");
            for (const auto& entity : 
                    intentservice_response.intent_response().title_rewrite_bidword_list()) {
                UserIntentRewriteItem item(INTENT_TITLE_BIDWORD);
                item.rewrite_intent = entity.rewrite_intent();
                item.timestamp = entity.timestamp();
                item.predict_cpm = entity.predict_cpm();
                item.source = entity.source();
                for (const auto& tag_id : entity.tag_ids()) {
                    item.tag_ids.emplace_back(tag_id);
            
                }
                CDEBUG_LOG("transas make user intention title bidword item rewrite_intent[%s] timestamp[%u] predict_cpm[%f], source[%u] tag_ids[%u]", 
                        item.rewrite_intent.c_str(), item.timestamp, item.predict_cpm, item.source, item.tag_ids.size());
                TD(q_ctx).user_title_bidword_list.emplace_back(item);
            }
        }
    }
    
    if (g_switches_on(bes_change_winlose_source) && aspreq_data.adx_trans_req.has_intent_all_response()) {
        const im::goldengate::intent::IntentAllResponse& intentservice_response = aspreq_data.adx_trans_req.intent_all_response();
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        if (intentservice_response.has_behavior_response()) {
            CDEBUG_LOG("req parse_bes_win_lose from behavior_response");
            const auto& bev_res = intentservice_response.behavior_response();
            intent_service_module->parse_bes_win_lose_info(q_ctx, bev_res);
        }
    }

    return 0;
}

int ReqProcessModule::parse_adx_blacklist_info(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    if (g_switches_on(enable_adx_trade_blacklist) &&
        aspreq_data.adx_trans_req.excluded_product_category_size()>0) {
        int adx_trade_blacklist_size = aspreq_data.adx_trans_req.excluded_product_category_size();
        for (int i = 0; i < adx_trade_blacklist_size; ++i) {
            int32_t trade_id = aspreq_data.adx_trans_req.excluded_product_category(i);
            aspreq_data.adx_trade_blacklist.insert(trade_id);
            CDEBUG_LOG("adx trade blacklist insert trade_id:[%u]", trade_id);
         }
    }

    if (g_switches_on(enable_adx_apk_blacklist) &&
        aspreq_data.adx_trans_req.adslot_size()>0) {
        int adslot_size = aspreq_data.adx_trans_req.adslot_size();
        for (int i = 0; i < adslot_size; ++i) {
            int excluded_package_name_size = aspreq_data.adx_trans_req.adslot(i).excluded_package_name_size();
            for (int j = 0; j < excluded_package_name_size; ++j) {
                const std::string& apk_str = aspreq_data.adx_trans_req.adslot(i).excluded_package_name(j);
                aspreq_data.adx_apk_blacklist.insert(apk_str);
                CDEBUG_LOG("adx apk blacklist insert apk:[%s]", apk_str.c_str());
            }
        }
    }

    // read media type and scene type from bes
    if (aspreq_data.adx_trans_req.adslot_size() > 0) {
        int adslot_size = aspreq_data.adx_trans_req.adslot_size();
        for (int i = 0; i < adslot_size; ++i) {
            uint32_t bes_media_group = aspreq_data.adx_trans_req.adslot(i).adinfo().context().mediumgroup();
            int bes_scene_group = aspreq_data.adx_trans_req.adslot(i).adinfo().context().scenegroup();
            aspreq_data.bes_media_group_list.emplace_back(bes_media_group);
            aspreq_data.bes_scene_group_list.emplace_back(bes_scene_group);
            CDEBUG_LOG("bes media group list push bes_media_group:[%u]", bes_media_group);
            CDEBUG_LOG("bes scene group list push bes_scene_group:[%u]", bes_scene_group);
        }
    }

    return 0;
}

int ReqProcessModule::parse_adx_uas_info(im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    auto* uas_module = GET_MODULE(UasProcessModule);
    // 不需要UAS数据，则不解析
    if (uas_module == nullptr || uas_module->set_ignore_uas(q_ctx)) {
        CDEBUG_LOG("should ignore uas_response in adx_trans_req");
        return -1;
    }
 
    auto &td = TD(q_ctx);
    return uas_module->handle_intent_merged_uas_data(q_ctx,
                td.aspreq_data.adx_trans_req.intent_all_response());
}

int ReqProcessModule::parse_extension(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    const std::string& parse_extension_srcids = PD()->global_params_conf->parse_extension_srcids();

    if (!is_src_in_config(parse_extension_srcids, src_id)) {
        return 0;
    }

    try {
        if (!aspreq_data.adx_trans_req.has_extension()) {
            // 不存在extension字段
            if (g_switches_on(enable_parse_extension_sdk_v)) {
                // 内容联盟api流量标识
                snprintf(aspreq_data.chargelog[0].sdk_v, NORMAL_BUFFER_LEN, "%d", ACCESS_BY_API);
                CDEBUG_LOG("set sdk_v[%s] by extension", aspreq_data.chargelog[0].sdk_v);
            }

            CDEBUG_LOG("aspreq extension not exists");
            return 0;
        }
        
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        CHECK_STAT((curr_ctx != NULL), -1, "curr_ctx is null");
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        CHECK_STAT((p_resource_pool != NULL), -1, "p_resource_pool is null");
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& extension_json = jd.deserialize(aspreq_data.adx_trans_req.extension().c_str());

        if (g_switches_on(enable_parse_extension_sdk_v)) {
            CDEBUG_LOG("DYNC_enable_parse_extension_sdk_v is on and src_id[%u] in parse_extension_srcids", src_id);
            if (extension_json["sdk_v"].is_null()) {
                // extension不包含sdk_v字段
                // 内容联盟api流量标识
                snprintf(aspreq_data.chargelog[0].sdk_v, NORMAL_BUFFER_LEN, "%d", ACCESS_BY_API);
                CDEBUG_LOG("set sdk_v[%s] by extension", aspreq_data.chargelog[0].sdk_v);
            } else {
                const char* sdk_v_str = extension_json["sdk_v"].c_str();
                CDEBUG_LOG("get sdk_v[%s] from extension", sdk_v_str);
                if (strlen(sdk_v_str) >= 7 && strncmp(sdk_v_str, "android", 7) == 0) {
                    // 内容联盟android流量标识
                    snprintf(aspreq_data.chargelog[0].sdk_v, NORMAL_BUFFER_LEN, "%d", ACCESS_BY_ANDROID_SDK);
                    CDEBUG_LOG("set sdk_v[%s] by extension", aspreq_data.chargelog[0].sdk_v);
                } else if (strlen(sdk_v_str) >= 3 && strncmp(sdk_v_str, "ios", 3) == 0) {
                    // 内容联盟ios流量标识
                    snprintf(aspreq_data.chargelog[0].sdk_v, NORMAL_BUFFER_LEN, "%d", ACCESS_BY_IOS_SDK);
                    CDEBUG_LOG("set sdk_v[%s] by extension", aspreq_data.chargelog[0].sdk_v);
                } else {
                    CDEBUG_LOG("unkown extension sdk_v");
                }
            }
            if (g_switches_on(enable_parse_extension_content_field)) {
                CDEBUG_LOG("DYNC_enable_parse_extension_content_field is on and src_id[%u] in parse_extension_srcids", src_id);
                if (!extension_json["accessPattern"].is_null()) {
                    // set accessPattern to aspreq_data
                    aspreq_data.access_pattern = extension_json["accessPattern"].to_int32();
                    CDEBUG_LOG("get and set access_pattern[%d] from extension", aspreq_data.access_pattern);
                }
                if (!extension_json["lockScreen"].is_null()) {		
                    // set lockScreen to aspreq_data
                    aspreq_data.lock_screen = extension_json["lockScreen"].to_int32();
                    CDEBUG_LOG("get and set lock_screen[%d] from extension", aspreq_data.lock_screen);
                }
                if (!extension_json["flowFrom"].is_null()) {
                    // set flowFrom to aspreq_data
                    aspreq_data.flow_from = extension_json["flowFrom"].to_int32();
                    CDEBUG_LOG("get and set flow_from[%d] from extension", aspreq_data.flow_from);
                }
            }
        }
    }  catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("parse extension fail");
        return -1;
    }
    return 0;
}

char APPSID_TU_TITLE_TRUNC_DICT[] = "appsid_tu_title_trunc_dict";
int ReqProcessModule::parse_appsid_tu_title_trunc(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }

    ThreadData& td = TD(q_ctx);
    td.title_trunc_bottom_num = 0;  //初始化最小截断值
    td.title_trunc_top_num = 0;  //初始化最大截断值
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    //判断appsid及tu是否为空或与默认值相等
    if (app_sid == NULL || tu == NULL || app_sid[0] == '\0' || tu[0] == '\0'){
        CDEBUG_LOG("In parse_appsid_tu_title_trunc (ReqProcessModule) app_sid invalid or tu invalid");
        return -1;
    }

    const feed::feedas::new_dict::z::AppsidTuTitleTruncDict::V* title_trunc_dict_ptr = NULL;
    if ((title_trunc_dict_ptr = AppsidTuTitleTruncDict::seek(app_sid, tu)) != NULL) {
        uint32_t trunc_bottom_tmp = title_trunc_dict_ptr->trunc_bottom();
        uint32_t trunc_top_tmp = title_trunc_dict_ptr->trunc_top();
        //上下限正常，将词典数据读入td相应数据结构
        if (trunc_top_tmp > trunc_bottom_tmp) {
            td.title_trunc_bottom_num = trunc_bottom_tmp;
            td.title_trunc_top_num = trunc_top_tmp;
            CDEBUG_LOG("FOUND: in parse_appsid_tu_title_trunc (ReqProcessModule) "
                             "app_sid[%s] tu[%s] trunc_bottom_num[%u] trunc_top_num[%u]",
                             app_sid, tu, trunc_bottom_tmp, trunc_top_tmp);
        } else {
            //上下限异常，不做处理，保持上下限为0
            CDEBUG_LOG("In parse_appsid_tu_title_trunc (ReqProcessModule) trunc_top_num and trunc_bottom_num invalid");
            return -1;
        }
    }
    return 0;
}

char APPSID_PAY_CATEGORIZE_DICT[] = "appsid_pay_categorize_dict";
int ReqProcessModule::parse_appsid_pay_categorize(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    if (app_sid == NULL || app_sid[0] == '\0'){
        CDEBUG_LOG("In parse_appsid_pay_categorize app_sid invalid");
        return -1;
    }
    const feed::feedas::new_dict::z::AppsidPayCategorizeDict::V* appsid_pay_categorize_ptr = NULL;
    if ((appsid_pay_categorize_ptr = AppsidPayCategorizeDict::seek(app_sid)) != NULL) {
        td.medium_category = appsid_pay_categorize_ptr->medium_category().c_str();
        td.sub_medium_category = appsid_pay_categorize_ptr->sub_medium_category().c_str();
        td.is_earning_online = appsid_pay_categorize_ptr->is_earning_online().c_str();

        CDEBUG_LOG("achieve appsid medium_category[%s], sub_medium_category[%s], is_earning_online[%s]", td.medium_category.c_str(), td.sub_medium_category.c_str(), td.is_earning_online.c_str());

    } else{
        CDEBUG_LOG("Not Found app category");
        return -1;
    }
    return 0;
}


char BES_MOBILE_BRAND_DICT[] = "bes_mobile_brand_dict";
int ReqProcessModule::parse_bes_mobile_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    const char* bes_mobile_brand = td.aspreq_data.dev_tp;
    if (bes_mobile_brand == NULL || bes_mobile_brand[0] == '\0'){
        CDEBUG_LOG("In parse_bes_mobile_info bes_mobile_brand invalid");
        return -1;
    }
    const feed::feedas::new_dict::z::BesMobileBrandDict::V* result_ptr = BesMobileBrandDict::seek(bes_mobile_brand);
    if (result_ptr != NULL) {
        td.dev_sale_price = result_ptr->dev_sale_price().c_str();
        td.dev_cur_price = result_ptr->dev_cur_price().c_str();
        td.dev_month_gap = result_ptr->dev_month_gap().c_str();

        CDEBUG_LOG("achieve bes_mobile_brand[%s], dev_sale_price[%s], dev_cur_price[%s], dev_month_gap[%s]", 
                    bes_mobile_brand, td.dev_sale_price.c_str(), td.dev_cur_price.c_str(), td.dev_month_gap.c_str());

    } else{
        CDEBUG_LOG("Not Found bes_mobile_brand category");
        return -1;
    }
    return 0;
}

char BES_NEWTRADE_APPSID_PROFILE_DICT[] = "bes_newtrade_appsid_profile_dict";
int ReqProcessModule::parse_bes_new_trade_profile(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    std::tuple<const char*, const char*> keys[] = 
    {
        {app_sid, tu},
        {app_sid, "*"},
    };
    if (BesNewtradeAppsidProfileDict::seek_any(keys, [&](const auto* item) {
            td.newtrade_appsid_matrix_profile = item->appsid_matrix().c_str();
            td.newtrade_appsid_trade_1st_profile = item->appsid_trade_1st().c_str();
            td.newtrade_appsid_trade_2nd_profile = item->appsid_trade_2nd().c_str();
            td.newtrade_tu_crowd_tag_profile = item->tu_crowd_tag().c_str();
            td.newtrade_tu_crowd_channel_profile = item->tu_crowd_channel().c_str();
            return true;
        })
    ) {
        CDEBUG_LOG("appsid[%s] tu[%s] matrix[%s] trade_1st[%s] trade_2nd[%s] crowd_tag[%s] crowd_channel[%s]",
            app_sid, tu, td.newtrade_appsid_matrix_profile.c_str(), td.newtrade_appsid_trade_1st_profile.c_str(),
            td.newtrade_appsid_trade_2nd_profile.c_str(), td.newtrade_tu_crowd_tag_profile.c_str(), td.newtrade_tu_crowd_channel_profile.c_str());
    }
    return 0;
}

int ReqProcessModule::parse_allowed_product_category(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        std::vector<im::trans_data::Pair> general_trans_list;
        general_trans_list.clear();
        if (get_general_trans_list(aspreq_data.general_trans_list_map,
                    ALLOWED_PRODUCT_CATEGORY, general_trans_list)) {
            for (int pidx = 0; pidx < general_trans_list.size(); ++pidx) {
                const im::trans_data::Pair& pair = general_trans_list[pidx];
                uint32_t trade_id = 0;
                convert_to_uint32(pair.value().c_str(), &(trade_id));
                if (trade_id != 0) {
                    aspreq_data.risk_trade_id_list.push_back(trade_id);
                    CDEBUG_LOG("aspreq get trade_id[%u]", trade_id);
                }
            }
        }
        if (aspreq_data.risk_trade_id_list.empty()) {
            CDEBUG_LOG("parse risk_trade_id res is empty");
        }
    }
    return 0;
}

int ReqProcessModule::parse_crowd_tags_from_adx(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, CROWD_TAGS,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            if (tmp_buff[0] == '\0') {
                CDEBUG_LOG("parse res is empty");
                return -1;
            }
            std::vector<std::string> crowds_vector;
            string_split(crowds_vector, tmp_buff, '|');
            for (size_t i = 0; i < crowds_vector.size(); ++i) {
                std::vector<std::string> crowd_info;
                string_split(crowd_info, crowds_vector[i].c_str(), '#', 1);
                if(crowd_info.size() != 2) {
                    CDEBUG_LOG("wrong crowd_info[%s]!", crowds_vector[i].c_str());
                    continue;
                };
                uint32_t crowd_key;
                convert_to_uint32(crowd_info[0].c_str(), &crowd_key);
                int tag_info = 0;
                try {
                    tag_info = std::stoi(crowd_info[1].c_str());
                } catch (std::exception& e) {
                    CWARNING_LOG("trans force_attribution_redis time fail, e:%s", e.what());
                    continue;
                }
                aspreq_data.adx_crowd_tags_info[crowd_key] = tag_info;
                CDEBUG_LOG("insert to adx_crowd_tags_info, crowd_tag[%u], tag_info[%s]", crowd_key, crowd_info[1].c_str());
            }
        }
    }
    return 0;
}

void ReqProcessModule::parse_inputting_sug(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    feed::HierarchyTriggerSignals input_sug_item;
    char tmp_sug[NORMAL_BUFFER_LEN] = {0};

    if(get_general_trans_value(aspreq_data.general_trans_value_map, INPUT_SUG,
                tmp_sug, NORMAL_BUFFER_LEN)){
        input_sug_item.set_signal_type("input_sug");
        input_sug_item.add_signals(tmp_sug);
        CDEBUG_LOG("input_sug add signals:[%s]",tmp_sug);
        td._hierarchy_trigger_signals.emplace_back(std::move(input_sug_item));
    }
}

void ReqProcessModule::parse_enable_expected_cpm(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CDEBUG_LOG("parse enable_expected_cpm on");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ENABLE_EXPECTED_CPM,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buff, &(aspreq_data.enable_expected_cpm));
        }
        CDEBUG_LOG("parse enable_expected_cpm is [%lu]", aspreq_data.enable_expected_cpm);
    }
}

void ReqProcessModule::parse_enable_bidding_adcpm(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CDEBUG_LOG("parse enable_bidding_adcpm");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, ENABLE_BIDDING_ADCPM,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buff, &(aspreq_data.enable_bidding_adcpm));
        }
        CDEBUG_LOG("parse enable_bidding_adcpm is [%lu]", aspreq_data.enable_bidding_adcpm);
        if (g_switches_on(bidding_adcpm_ratio) && aspreq_data.enable_bidding_adcpm) {
            tmp_buff[0] = '\0';
            if (get_general_trans_value(aspreq_data.general_trans_value_map, BIDDING_ADCPM_RATIO,
                        tmp_buff, NORMAL_BUFFER_LEN)) {
                convert_to_float(tmp_buff, &(aspreq_data.bidding_adcpm_ratio));
            }
            CDEBUG_LOG("parse bidding_adcpm_ratio is [%.2f]", aspreq_data.bidding_adcpm_ratio);
        }
    }
}

void ReqProcessModule::parse_realtime_control_label(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CDEBUG_LOG("parse realtime_control_label");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REALTIME_CONTROL_LABEL,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buff, &(aspreq_data.realtime_control_label));
        }
        CDEBUG_LOG("parse realtime_control_label is [%u]", aspreq_data.realtime_control_label);
    }
}

void ReqProcessModule::parse_realtime_mt_comp_bid(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CDEBUG_LOG("parse realtime_mt_comp_bid on");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, REALTIME_MT_COMP_BID,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buff, &(aspreq_data.realtime_mt_comp_bid));
        }
        CDEBUG_LOG("parse realtime_mt_comp_bid is [%lu]", aspreq_data.realtime_mt_comp_bid);
    }
}

void ReqProcessModule::parse_expected_min_cpm(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    CDEBUG_LOG("parse expected min cpm on");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, EXPECTED_MIN_CPM,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            convert_to_uint64(tmp_buff, &(aspreq_data.expected_min_cpm));
        }
        CDEBUG_LOG("expected_min_cpm[%lu]", aspreq_data.expected_min_cpm);
    }
}

void ReqProcessModule::parse_bes_scene(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) { 
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_SCENE,
                    tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &aspreq_data.bes_scene);
        }
         CDEBUG_LOG("bes_scene is :[%u]", aspreq_data.bes_scene);
    }
}

int ReqProcessModule::parse_flow_bid_layer_info(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("parse bid layer and divide ratio on");
    if (0 == aspreq_data.general_trans_data.data_type().compare(FEEDAS_GENERAL_KEY)) {
        char tmp_buff[NORMAL_BUFFER_LEN] = {0};
        if (get_general_trans_value(aspreq_data.general_trans_value_map, BID_LAYER_INFO,
                    tmp_buff, NORMAL_BUFFER_LEN)) {
            if (tmp_buff[0] == '\0') {
                CDEBUG_LOG("parse res is empty");
                return -1;
            }
            CDEBUG_LOG("parse res info[%s]", tmp_buff);
            try {
                ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                CHECK_STAT((curr_ctx != NULL), -1, "curr_ctx is null");
                bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                if (NULL == p_resource_pool) {
                    return -1;
                }
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(tmp_buff);
                if (json_dict.is_null() || json_dict["layer"].is_null() || json_dict["ratio"].is_null()) {
                    return -1;
                }
                bsl::var::IVar& layer_list = json_dict["layer"];
                for (size_t size_index = 0; size_index < layer_list.size(); ++size_index) {
                    uint64_t tag = layer_list[size_index].to_uint64();
                    aspreq_data.bid_layer_info.push_back(tag);
                }
                float ratio = json_dict["ratio"].to_float();
                aspreq_data.divide_ratio = ratio;
                if (g_switches_on(enable_no_divide_ratio)) {
                    aspreq_data.divide_ratio = 1.0;
                    CDEBUG_LOG("change divide_ratio[%.2f]", aspreq_data.divide_ratio);
                }
            } catch (const bsl::Exception& cre) {
                CWARNING_LOG("except:%s", cre.what());
                CWARNING_LOG("except:%s", cre.stack());
                return -1;
            } catch (...) {
                CWARNING_LOG("process json[%s] fail for sth except happened", tmp_buff);
                return -1;
            }
        }
    }
    return 0;
}

int ReqProcessModule::parse_xiaopindao_querycate(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char xpd_querycate[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, XIAOPINDAO_QUERYCATE, xpd_querycate, NORMAL_BUFFER_LEN)) {
        snprintf(aspreq_data.xpd_querycate, NORMAL_BUFFER_LEN, "%s", xpd_querycate);
        CDEBUG_LOG("get general xiaopindao_querycate[%s]", aspreq_data.xpd_querycate);
    } else {
        CDEBUG_LOG("get general xiaopindao_querycate failed");
    }
    return 0;
}

extern char BID_LAYER_CPM_THR_DICT[];
void ReqProcessModule::set_bes_cpm_thr_list(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const float EPSILON = 1e-6;
    double trans_ratio = 100.0;
    const char* tu = aspreq_data.chargelog[0].tu;

    if (aspreq_data.min_cpm > 0) {
        td.bes_cpm_thr_list.push_back(aspreq_data.min_cpm * trans_ratio);

        if (g_switches_on(bes_mvp_update_v5) && (td._bes_flow_adcpm_type != BES_FLOW_MINCPM_OFFLINE)) {
            td._bes_flow_adcpm_type = BES_FLOW_MINCPM_ADX;
            CDEBUG_LOG("tu[%s] mincpm[%lu] bes_flow_adcpm_type[%lu]", 
                    tu, aspreq_data.min_cpm, td._bes_flow_adcpm_type);
        }
    }
    if (aspreq_data.bid_layer_info.empty() 
            || aspreq_data.divide_ratio < EPSILON 
            || tu == NULL 
            || tu[0] == '\0'
            ) {
        if (!td.bes_cpm_thr_list.empty()) {
            std::sort(td.bes_cpm_thr_list.begin(), td.bes_cpm_thr_list.end());
        }
        return;
    }
  
    const feed::feedas::new_dict::z::BidLayerCpmThrDict::V* res_ptr = NULL;
    for (size_t index = 0; index < aspreq_data.bid_layer_info.size(); ++index) {
        uint64_t bid_layer = aspreq_data.bid_layer_info[index];
        if ((res_ptr = BidLayerCpmThrDict::seek(tu, bid_layer)) != NULL) {
            double cpm_thr = res_ptr->ad_cpm_thr() / aspreq_data.divide_ratio * trans_ratio;
            td.bes_cpm_thr_list.push_back(cpm_thr);
        }
    }
    if (!td.bes_cpm_thr_list.empty()) {
        std::sort(td.bes_cpm_thr_list.begin(), td.bes_cpm_thr_list.end());
    }

    if (g_switches_on(bes_mvp_update_v5) && (td.bes_cpm_thr_list.size() > 1)) {
        td._bes_flow_adcpm_type = BES_FLOW_MINCPM_LAYER;
        CDEBUG_LOG("tu[%s] mincpm[%lu] bes_flow_adcpm_type[%lu]",
                tu, aspreq_data.min_cpm, td._bes_flow_adcpm_type);
    }

    // bes_tu_type bidlayer asp_log
    if (g_switches_on(enable_bes_tu_type_asp_log) && (td.bes_cpm_thr_list.size() > 1)) {
        td.bes_adcpm_flow_type = BES_BIDLAYER_FLOW;
        CDEBUG_LOG("tu[%s] corresponding flow_type[%u]", tu, td.bes_adcpm_flow_type);
    }
}

void ReqProcessModule::parse_tieba_context(std::vector<im::trans_data::Pair> &value_list, 
        std::vector<std::string> &context_list) {
    for (int pidx = 0; pidx < value_list.size(); ++pidx) {
        const im::trans_data::Pair& pair = value_list[pidx];
        const std::string& tieba_str = pair.value();
        if (!tieba_str.empty()) {
            context_list.push_back(tieba_str);
            CDEBUG_LOG("parse tieba context info:[%s]",tieba_str.c_str());
        }
    }
}

int ReqProcessModule::parse_chenjin_control(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    const int TEMP_SIZE = 2;//bool 0 or 1 last char \0
    char temp[TEMP_SIZE];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CHENJIN_CONTROL,
            temp, TEMP_SIZE)) {
        aspreq_data.is_chenjin = temp[0] == '1';
    }
    CDEBUG_LOG("get general bool[is_chenjin] is [%u]", aspreq_data.is_chenjin);
    return 0;
}

void ReqProcessModule::parse_history_ad_infos(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char ad_infos[MAX_HISTORY_AD_INFOS_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, HISTORY_AD_INFOS,
                ad_infos, sizeof(ad_infos))) {
        aspreq_data.history_ad_infos.assign(ad_infos);
        CDEBUG_LOG("aspreq get history_ad_info from general_trans_data");
    }
    CDEBUG_LOG("history_ad_info[%s]", aspreq_data.history_ad_infos.c_str());
}

void ReqProcessModule::parse_video_context(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char video_context[MAX_VIDEO_CONTEXT_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, VIDEO_CONTEXT,
                video_context, sizeof(video_context))) {
        aspreq_data.video_context.assign(video_context);
        CDEBUG_LOG("aspreq get video_context from general_trans_data");
    }
    CDEBUG_LOG("video_context[%s]", aspreq_data.video_context.c_str());
}

void ReqProcessModule::parse_entry_video_type(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char entry_video_type[MAX_ENTRY_VIDEO_TYPE_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, ENTRY_VIDEO_TYPE,
                entry_video_type, sizeof(entry_video_type))) {
        aspreq_data.entry_video_type.assign(entry_video_type);
        CDEBUG_LOG("aspreq get entry_video_type from general_trans_data");
    }
    CDEBUG_LOG("entry_video_type[%s]", aspreq_data.entry_video_type.c_str());
}

void ReqProcessModule::parse_union_flow_type(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char union_flow_type[MAX_CHARGELOG_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, UNION_FLOW_TYPE,
                union_flow_type, sizeof(union_flow_type))) {
        aspreq_data.union_flow_type.assign(union_flow_type);
        CDEBUG_LOG("besas: aspreq get union flow type from general_trans_data");
    }
    CDEBUG_LOG("besas: union_flow_type[%s]", aspreq_data.union_flow_type.c_str());
}

//as parse sug_bid_price
void ReqProcessModule::parse_bes_huawei_sug_bid_price(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char sug_bid_price[NORMAL_BUFFER_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SUG_BID_PRICE,
                sug_bid_price, sizeof(sug_bid_price))) {
        aspreq_data.sug_bid_price.assign(sug_bid_price);
        CDEBUG_LOG("besas: aspreq get sug bid price from general_trans_data");
    }
    CDEBUG_LOG("besas: sug_bid_price[%s]", aspreq_data.sug_bid_price.c_str());
}

std::string output_video_context_status_list(std::vector<std::string> input_list, int pos) {
    if (pos == -1) {
        return "-";
    }
    if (pos == 0) {
        return "0";
    }
    return boost::join(input_list, "#");
}

std::string output_video_context_status_list_new(std::vector<std::string> &input_list, int pos) {
    if (pos == -1) {
        return "-";
    }
    if (pos == 0) {
        return "0";
    }
    return boost::join(input_list, "#");
}

void ReqProcessModule::parse_video_context_status(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string video_context = aspreq_data.video_context;

    const int32_t MAX_LEN = PD()->global_params_conf->video_context_status_max_len();
    const int32_t MAX_PLAYTIME = PD()->global_params_conf->video_context_status_max_playtime();
    const int32_t MAX_PLAYTIME_MAX = PD()->global_params_conf->video_context_status_max_playtime_max();
    const int32_t MAX_DURATION = PD()->global_params_conf->video_context_status_max_duration();
    const int32_t MAX_PLAY_RATIO_ALL = PD()->global_params_conf->video_context_status_max_play_ratio_all();
    const int32_t MAX_REPLAY =PD()->global_params_conf->video_context_status_max_replay();
    const int32_t MAX_QIBO = PD()->global_params_conf->video_context_status_max_qibo();
    CDEBUG_LOG("MAX_LEN[%d] MAX_PLAYTIME[%d] MAX_PLAYTIME_MAX[%d] MAX_DURATION[%d] MAX_PLAY_RATIO_ALL[%d] "
                "MAX_REPLAY[%d] MAX_QIBO[%d]", MAX_LEN, MAX_PLAYTIME, MAX_PLAYTIME_MAX, MAX_DURATION, MAX_PLAY_RATIO_ALL,
                MAX_REPLAY, MAX_QIBO);

    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& nid_json_list = jd.deserialize(video_context.c_str());
        CDEBUG_LOG("os_id[%u] parse nid_json_list success vide_context[%s] nid_list.size()=[%u]", aspreq_data.os_id, 
                video_context.c_str(), nid_json_list.size());

        int32_t pos = nid_json_list.size() > 0 ? 0 : -1;
        int32_t news_len = 0;
        int32_t is_play = 0;
        std::vector<std::string> progress_all_pos_list;
        std::vector<std::string> progress_max_pos_list;
        std::vector<std::string> play_ratio_all_pos_list;
        std::vector<std::string> play_ratio_max_pos_list;
        std::vector<std::string> liked_pos_list;
        std::vector<std::string> finished_pos_dur_list;
        std::vector<std::string> replay_pos_dur_list;

        for (int32_t idx = nid_json_list.size() - 1; idx >= 0; --idx) {
            if (news_len >= MAX_LEN || pos >= MAX_QIBO){
                break;
            }
            news_len += 1;
            bsl::var::IVar& nid_json = nid_json_list[idx];
            
            // 过滤非资讯的nid
            if (nid_json["nid"].is_null()){
                CDEBUG_LOG("idx[%d] nid is null", idx);
                continue;
            }
            std::string nid = std::string(nid_json["nid"].to_string().c_str());
            
            if (nid.find("sv_", 0) != 0) {
                CDEBUG_LOG("idx[%d] nid [%s] not sv_ prefix", idx, nid.c_str());
                continue;
            }
            // 过滤未曝光资讯
            if (nid_json["progress"].is_null() && nid_json["finished"].is_null() 
                    && nid_json["replay"].is_null() && is_play != 1) {
                CDEBUG_LOG("nid[%s] not qibo", nid.c_str());
                continue;
            }
            is_play = 1;
            pos += 1;
            int32_t progress = 0;
            int32_t finished = 0;
            int32_t replay = 0;
            int32_t duration = 0;
            int32_t liked = 0;
            try {
                progress = nid_json["progress"].to_int32();
            }  catch (...) {
                progress = 0;
            }
            try {
                finished = nid_json["finished"].to_int32();
            }  catch (...) {
                finished = 0;
            }
            try {
                replay = nid_json["replay"].to_int32();
            }  catch (...) {
                replay = 0;
            }
            
            try {
                duration = max(0, nid_json["duration"].to_int32());
            }  catch (...) {
                duration = 0;
            }
            duration = min(duration, MAX_DURATION);
            try {
                liked = nid_json["liked"].to_int32();
            }  catch (...) {
                liked = 0;
            }
            
            CDEBUG_LOG("before process: os_id[%u] pos[%d] nid[%s] progress[%d] finished[%d] replay[%d] duration[%d]"
                " liked[%d]", aspreq_data.os_id, pos, nid.c_str(), progress, finished, replay, duration, liked);
            if (progress > duration && duration != 0){
                CDEBUG_LOG("nid[%s] progress[%d] > duration[%d]", nid.c_str(), progress, duration);
                progress = duration;
            }
            
            int32_t progress_max = progress;    // 最大播放刻度
            int32_t progress_all = progress;    // 播放时长
            if (finished == 1 && duration != 0) {
                progress_max = duration;
            }
            // replay字段处理
            if (aspreq_data.os_id == MOB_OS_ID_ANDROID && replay > 0) {
                if (progress == duration && duration != 0 && replay > 1) {
                    progress_all += (replay-2) * duration;
                    replay = (replay-2);
                } else {
                    progress_all += (replay-1) * duration;
                    replay = (replay-1);
                }
            } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE && replay > 0) {
                if (progress == duration && duration != 0) {
                    progress_all += (replay-1) * duration;
                    replay = (replay-1);
                } else {
                    progress_all += replay * duration;
                }
            }
            progress_all = min(progress_all, MAX_PLAYTIME);
            progress_max = min(progress_max, MAX_PLAYTIME_MAX);
            replay = min(replay, MAX_REPLAY);
            int32_t play_ratio_max = -1;    // 归一化播放率
            int32_t play_ratio_all = -1;    // 播放率
            if (duration != 0) {
                play_ratio_max = 100 * progress_max / duration;
                play_ratio_all = 100 * progress_all / duration;
            }
            play_ratio_all = min(play_ratio_all, MAX_PLAY_RATIO_ALL);
            
            CDEBUG_LOG("pos[%d] nid[%s] finished[%d] liked[%d] progress[%d] replay[%d] duration[%d] progress_all[%d] "
                        "progress_max[%d] play_ratio_all[%d] play_ratio_max[%d]", pos, nid.c_str(), finished, liked, progress, 
                        replay, duration, progress_all, progress_max, play_ratio_all, play_ratio_max);
            
            progress_all_pos_list.emplace_back(to_string(pos) + "-" + to_string(progress_all));
            progress_max_pos_list.emplace_back(to_string(pos) + "-" + to_string(progress_max));
            play_ratio_all_pos_list.emplace_back(to_string(pos) + "-" + to_string(play_ratio_all));
            play_ratio_max_pos_list.emplace_back(to_string(pos) + "-" + to_string(play_ratio_max));
            liked_pos_list.emplace_back(to_string(pos) + "-" + to_string(liked));
            finished_pos_dur_list.emplace_back(to_string(pos) + "-" + to_string(finished) + "-" + to_string(duration));
            replay_pos_dur_list.emplace_back(to_string(pos) + "-" + to_string(replay) + "-" + to_string(duration));
        }
        aspreq_data.nid_qibo = pos;
        aspreq_data.progress_all_pos_list.assign(output_video_context_status_list(progress_all_pos_list, pos));
        aspreq_data.progress_max_pos_list.assign(output_video_context_status_list(progress_max_pos_list, pos));
        aspreq_data.play_ratio_all_pos_list.assign(output_video_context_status_list(play_ratio_all_pos_list, pos));
        aspreq_data.play_ratio_max_pos_list.assign(output_video_context_status_list(play_ratio_max_pos_list, pos));
        aspreq_data.liked_pos_list.assign(output_video_context_status_list(liked_pos_list, pos));
        aspreq_data.finished_pos_dur_list.assign(output_video_context_status_list(finished_pos_dur_list, pos));
        aspreq_data.replay_pos_dur_list.assign(output_video_context_status_list(replay_pos_dur_list, pos));

    } catch (...) {
        CDEBUG_LOG("os_id[%u] parse nid_json_list failed vide_context[%s]", aspreq_data.os_id, video_context.c_str());
        aspreq_data.nid_qibo = -1;
        aspreq_data.progress_all_pos_list.assign("-");
        aspreq_data.progress_max_pos_list.assign("-");
        aspreq_data.play_ratio_all_pos_list.assign("-");
        aspreq_data.play_ratio_max_pos_list.assign("-");
        aspreq_data.liked_pos_list.assign("-");
        aspreq_data.finished_pos_dur_list.assign("-");
        aspreq_data.replay_pos_dur_list.assign("-");
    }

    CDEBUG_LOG("parse_video_context_status: nid_qibo[%d] progress_all_pos_list[%s] progress_max_pos_list[%s] "
        "play_ratio_all_pos_list[%s] play_ratio_max_pos_list[%s] liked_pos_list[%s] finished_pos_dur_list[%s] replay_pos_dur_list[%s]",
        aspreq_data.nid_qibo, aspreq_data.progress_all_pos_list.c_str(), aspreq_data.progress_max_pos_list.c_str(), 
        aspreq_data.play_ratio_all_pos_list.c_str(), aspreq_data.play_ratio_max_pos_list.c_str(), 
        aspreq_data.liked_pos_list.c_str(), aspreq_data.finished_pos_dur_list.c_str(), 
        aspreq_data.replay_pos_dur_list.c_str());
    return;
}

void ReqProcessModule::parse_haokan_video_context_status(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const std::string& video_context = aspreq_data.video_context;
 
    const int32_t max_len = PD()->global_params_conf->haokan_video_context_status_max_len();
    const int32_t max_playtime = PD()->global_params_conf->haokan_video_context_status_max_playtime();
    const int32_t max_playtime_max = PD()->global_params_conf->haokan_video_context_status_max_playtime_max();
    const int32_t max_duration = PD()->global_params_conf->haokan_video_context_status_max_duration();
    const int32_t max_play_ratio_all = PD()->global_params_conf->haokan_video_context_status_max_play_ratio_all();
    const int32_t max_replay =PD()->global_params_conf->haokan_video_context_status_max_replay();
    const int32_t max_qibo = PD()->global_params_conf->haokan_video_context_status_max_qibo();
    int32_t playtime_bin = PD()->global_params_conf->haokan_video_context_status_playtime_bin();
    playtime_bin = max(1, playtime_bin);
 
    CDEBUG_LOG("haokan max_len[%d] max_playtime[%d] max_playtime_max[%d] max_duration[%d] max_play_ratio_all[%d] "
                "max_replay[%d] max_qibo[%d] playtime_bin[%d]", max_len, max_playtime, max_playtime_max, max_duration, max_play_ratio_all,
                max_replay, max_qibo, playtime_bin);
 
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& nid_json_list = jd.deserialize(video_context.c_str());
        CDEBUG_LOG("haokan os_id[%u] parse nid_json_list success video_context[%s] nid_list.size()=[%u]", aspreq_data.os_id, 
                video_context.c_str(), nid_json_list.size());
 
        int32_t pos = nid_json_list.size() > 0 ? 0 : -1;
        int32_t news_len = 0;
        int32_t is_play = 0;
        std::vector<std::string> progress_all_pos_list;
        std::vector<std::string> progress_max_pos_list;
        std::vector<std::string> play_ratio_all_pos_list;
        std::vector<std::string> play_ratio_max_pos_list;
        std::vector<std::string> liked_pos_list;
        std::vector<std::string> finished_pos_dur_list;
        std::vector<std::string> replay_pos_dur_list;
        progress_all_pos_list.reserve(max_len);
        progress_max_pos_list.reserve(max_len);
        play_ratio_all_pos_list.reserve(max_len);
        play_ratio_max_pos_list.reserve(max_len);
        liked_pos_list.reserve(max_len);
        finished_pos_dur_list.reserve(max_len);
        replay_pos_dur_list.reserve(max_len);
 
        for (int32_t idx = nid_json_list.size() - 1; idx >= 0; --idx) {
            if (news_len >= max_len || pos >= max_qibo){
                break;
            }
            news_len += 1;
            bsl::var::IVar& nid_json = nid_json_list[idx];
            
            // 过滤非资讯的nid
            if (nid_json["vid"].is_null()){
                CDEBUG_LOG("haokna idx[%d] nid is null", idx);
                continue;
            }
            std::string nid = std::string(nid_json["vid"].to_string().c_str());
            
            if (nid.find("ad_", 0) == 0 || nid == "") {
                CDEBUG_LOG("haokan idx[%d] vid [%s] not videonews", idx, nid.c_str());
                continue;
            }
            // 过滤未曝光资讯
            if (nid_json["progressDuration"].is_null() && nid_json["completionCnt"].is_null() && is_play != 1) {
                CDEBUG_LOG("haokan nid[%s] not qibo", nid.c_str());
                continue;
            }
            is_play = 1;
            pos += 1;
            int32_t progress = 0;
            int32_t finished = 0;
            int32_t replay = 0;
            int32_t duration = 0;
            int32_t liked = 0;
            try {
                progress = nid_json["progressDuration"].to_int32();
            } catch (...) {
                progress = 0;
            }
            try {
                replay = nid_json["completionCnt"].to_int32();
            } catch (...) {
                replay = 0;
            }
 
            finished = replay > 0 ? 1 : 0;
            
            try {
                duration = max(0, nid_json["duration"].to_int32());
                duration = min(duration, max_duration);
            } catch (...) {
                duration = 0;
            }
            
            try {
                liked = nid_json["isLike"].to_int32();
            } catch (...) {
                liked = 0;
            }
            
            CDEBUG_LOG("before process haokan: os_id[%u] pos[%d] nid[%s] progress[%d] finished[%d] replay[%d] duration[%d]"
                " liked[%d]", aspreq_data.os_id, pos, nid.c_str(), progress, finished, replay, duration, liked);
            if (progress > duration && duration != 0){
                CDEBUG_LOG("haokan nid[%s] progress[%d] > duration[%d]", nid.c_str(), progress, duration);
                progress = duration;
            }
            
            int32_t progress_max = progress;    // 最大播放刻度
            int32_t progress_all = progress;    // 播放时长
            if (finished == 1 && duration != 0) {
                progress_max = duration;
            }

            if (replay > 0 && duration != 0) {
                progress_all += replay * duration;
            }
 
            progress_all = min(progress_all, max_playtime);
            progress_max = min(progress_max, max_playtime_max);
            replay = min(replay, max_replay);
            int32_t play_ratio_max = -1;    // 归一化播放率
            int32_t play_ratio_all = -1;    // 播放率
            if (duration != 0) {
                play_ratio_max = 100 * progress_max / duration;
                play_ratio_all = 100 * progress_all / duration;
            }
            play_ratio_all = min(play_ratio_all, max_play_ratio_all);
            
            progress_all = (progress_all + playtime_bin - 1) / playtime_bin * playtime_bin;
            progress_max = (progress_max + playtime_bin - 1) / playtime_bin * playtime_bin;
 
            CDEBUG_LOG("haokan pos[%d] nid[%s] finished[%d] liked[%d] progress[%d] replay[%d] duration[%d] progress_all[%d] "
                        "progress_max[%d] play_ratio_all[%d] play_ratio_max[%d]", pos, nid.c_str(), finished, liked, progress, 
                        replay, duration, progress_all, progress_max, play_ratio_all, play_ratio_max);
            
            progress_all_pos_list.emplace_back(base::string_printf("%d-%d", pos, progress_all));
            progress_max_pos_list.emplace_back(base::string_printf("%d-%d", pos, progress_max));
            play_ratio_all_pos_list.emplace_back(base::string_printf("%d-%d", pos, play_ratio_all));
            play_ratio_max_pos_list.emplace_back(base::string_printf("%d-%d", pos, play_ratio_max));
            liked_pos_list.emplace_back(base::string_printf("%d-%d", pos, liked));
            finished_pos_dur_list.emplace_back(base::string_printf("%d-%d-%d", pos, finished, duration));
            replay_pos_dur_list.emplace_back(base::string_printf("%d-%d-%d", pos, replay, duration));
        }
        aspreq_data.nid_qibo = pos;
        aspreq_data.progress_all_pos_list.assign(output_video_context_status_list_new(progress_all_pos_list, pos));
        aspreq_data.progress_max_pos_list.assign(output_video_context_status_list_new(progress_max_pos_list, pos));
        aspreq_data.play_ratio_all_pos_list.assign(output_video_context_status_list_new(play_ratio_all_pos_list, pos));
        aspreq_data.play_ratio_max_pos_list.assign(output_video_context_status_list_new(play_ratio_max_pos_list, pos));
        aspreq_data.liked_pos_list.assign(output_video_context_status_list_new(liked_pos_list, pos));
        aspreq_data.finished_pos_dur_list.assign(output_video_context_status_list_new(finished_pos_dur_list, pos));
        aspreq_data.replay_pos_dur_list.assign(output_video_context_status_list_new(replay_pos_dur_list, pos));
 
    } catch (...) {
        CDEBUG_LOG("os_id[%u] parse haokan nid_json_list failed haokan video_context[%s]", aspreq_data.os_id, video_context.c_str());
        aspreq_data.nid_qibo = -1;
        aspreq_data.progress_all_pos_list.assign("-");
        aspreq_data.progress_max_pos_list.assign("-");
        aspreq_data.play_ratio_all_pos_list.assign("-");
        aspreq_data.play_ratio_max_pos_list.assign("-");
        aspreq_data.liked_pos_list.assign("-");
        aspreq_data.finished_pos_dur_list.assign("-");
        aspreq_data.replay_pos_dur_list.assign("-");
    }
 
    CDEBUG_LOG("parse_haokan_video_context_status: nid_qibo[%d] progress_all_pos_list[%s] progress_max_pos_list[%s] "
        "play_ratio_all_pos_list[%s] play_ratio_max_pos_list[%s] liked_pos_list[%s] finished_pos_dur_list[%s] replay_pos_dur_list[%s]",
        aspreq_data.nid_qibo, aspreq_data.progress_all_pos_list.c_str(), aspreq_data.progress_max_pos_list.c_str(), 
        aspreq_data.play_ratio_all_pos_list.c_str(), aspreq_data.play_ratio_max_pos_list.c_str(), 
        aspreq_data.liked_pos_list.c_str(), aspreq_data.finished_pos_dur_list.c_str(), 
        aspreq_data.replay_pos_dur_list.c_str());
}

void ReqProcessModule::parse_huichuan_fenlei(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (!aspreq_data.general_trans_value_map.is_created() || 
            aspreq_data.general_trans_value_map.size() == 0) {
        return;
    }

    bsl::string temp_general_value;
    // 1. 读取fenlei字段
    if (bsl::HASH_EXIST == aspreq_data.general_trans_value_map.get(bsl::string(HUICHUAN_FENLEI), &temp_general_value)) {
        const char *huichuan_fenlei = temp_general_value.c_str();
        CDEBUG_LOG("aspreq get huichuan_fenlei[%s]", huichuan_fenlei);
        if (huichuan_fenlei[0] == '\0') {
            return;
        }
        // 2. 按&拆分fenlei字段
        std::vector<std::string> huichuan_fenlei_vector;
        string_split(huichuan_fenlei_vector, huichuan_fenlei, '&', 1);
        for (uint32_t i = 0; i < huichuan_fenlei_vector.size(); ++i) {
            // 3. 对于fenlei字段中的每一个子字段，按=拆分提取kv
            CDEBUG_LOG("huichuan fenlei parsing word[%s]", huichuan_fenlei_vector[i].c_str());
            const char *huichuan_fenlei_temp_str = huichuan_fenlei_vector[i].c_str();
            std::vector<std::string> huichuan_fenlei_temp_vector;
            string_split(huichuan_fenlei_temp_vector, huichuan_fenlei_temp_str, '=', 1);
            if (huichuan_fenlei_temp_vector.size() == 2) {
                if (strcmp(huichuan_fenlei_temp_vector[0].c_str(), "vn") == 0) {
                    aspreq_data.huichuan_vn.assign(huichuan_fenlei_temp_vector[1].c_str());
                    CDEBUG_LOG("aspreq get huichuan_fenlei_vn[%s]", aspreq_data.huichuan_vn.c_str());
                }
                if (g_switches_on(add_fenlei_sg_to_k_field)) {
                    uint32_t src_id = aspreq_data.src_id[0];
                    CDEBUG_LOG("start parse_huichuan_fenlei_sg for midpage_srcid[%d]", src_id);
                    if (huichuan_fenlei_temp_vector[0] == "sg") {
                        aspreq_data.fenlei_sg.assign(huichuan_fenlei_temp_vector[1].c_str());
                        CDEBUG_LOG("aspreq get huichuan_fenlei_sg[%s]", aspreq_data.fenlei_sg.c_str());
                    }
                }
                if (g_switches_on(add_huichuan_fenlei_to_k_field)) {
                    std::string hc_dasou_fenlei_srcids = PD()->global_params_conf->hc_dasou_fenlei_srcids();
                    uint32_t src_id = aspreq_data.src_id[0];
                    if(is_src_in_config(hc_dasou_fenlei_srcids, src_id)) {
                        CDEBUG_LOG("start parse_huichuan_fenlei for dasou_srcid[%d]", src_id);
                        if (huichuan_fenlei_temp_vector[0] == "ssp2") {
                            aspreq_data.fenlei_ssp2.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_ssp2[%s]", aspreq_data.fenlei_ssp2.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "ttp") {
                            aspreq_data.fenlei_ttp.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_ttp[%s]", aspreq_data.fenlei_ttp.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "s") {
                            aspreq_data.luranker_s.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_luranker_s[%s]", aspreq_data.luranker_s.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "lus") {
                            aspreq_data.fenlei_lus.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_lus[%s]", aspreq_data.fenlei_lus.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "lust") {
                            aspreq_data.fenlei_lust.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_lust[%s]", aspreq_data.fenlei_lust.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "luct") {
                            aspreq_data.fenlei_luct.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_luct[%s]", aspreq_data.fenlei_luct.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "tdid") {
                            aspreq_data.fenlei_tdid.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_tdid[%s]", aspreq_data.fenlei_tdid.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "app_sid") {
                            aspreq_data.fenlei_appsid.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_appsid[%s]", aspreq_data.fenlei_appsid.c_str());
                        }
                        if (huichuan_fenlei_temp_vector[0] == "sce") {
                            aspreq_data.fenlei_sce.assign(huichuan_fenlei_temp_vector[1].c_str());
                            CDEBUG_LOG("aspreq get huichuan_fenlei_sce[%s]", aspreq_data.fenlei_sce.c_str());
                        }
                    }
                }
            }
        }
    }
    CDEBUG_LOG("huichuan_vn[%s]", aspreq_data.huichuan_vn.c_str());
}

int ReqProcessModule::parse_xiaochengxu_ad_first_clk_time(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null")
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char xiaochengxu_ad_clk_t[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, XIAOCHENGXU_AD_FST_CLK_T,
            xiaochengxu_ad_clk_t, NORMAL_BUFFER_LEN)) {
        snprintf(aspreq_data.xiaochengxu_ad_fst_clk_t, NORMAL_BUFFER_LEN, "%s", xiaochengxu_ad_clk_t);
        CDEBUG_LOG("get general xiaochengxu_ad_fst_clk_t[%s]", aspreq_data.xiaochengxu_ad_fst_clk_t);
    } else {
        CDEBUG_LOG("get general xiaochengxu_ad_fst_clk_t failed");
    }
    return 0;
}

void ReqProcessModule::parse_scheme_from(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SCHEME_FROM,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.scheme_from);
        CDEBUG_LOG("scheme_from[%d]", aspreq_data.scheme_from);
    }
}

void ReqProcessModule::parse_is_haokan_new_user(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, IS_HAOKAN_NEW_USER,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.is_haokan_new_user);
        CDEBUG_LOG("is_haokan_new_user[%u]", aspreq_data.is_haokan_new_user);
    }
}

void ReqProcessModule::parse_encourage_pics_num(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, TEMPLATE_AD_NUM,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.template_ad_num);
        CDEBUG_LOG("encourage pics num[%u]", aspreq_data.template_ad_num);
    }
    if (aspreq_data.template_ad_num > 0) {
        TD(q_ctx)._is_support_encourage_pics = true;
        CDEBUG_LOG("_is_support_encourage_pics[%d]", TD(q_ctx)._is_support_encourage_pics);
    }
}

int ReqProcessModule::parse_osbranch_and_submatrix(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_str[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, OSBRANCH,
                tmp_str, sizeof(tmp_str))) {
        aspreq_data.osbranch.assign(tmp_str);
    }
    tmp_str[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, SUBMATRIX,
                tmp_str, sizeof(tmp_str))) {
        aspreq_data.submatrix.assign(tmp_str);
    }
    CDEBUG_LOG("get osbranch[%s] submatrix[%s]", aspreq_data.osbranch.c_str(), aspreq_data.submatrix.c_str());
    return 0;
}

int ReqProcessModule::set_video_explore_params(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;

    const std::string& video_explore_tu_list = PD()->global_params_conf->video_explore_tu_list();
    const std::string& video_explore_appsid_list = PD()->global_params_conf->video_explore_appsid_list();

    if (is_string_in_config(video_explore_tu_list, tu)) {
        TD(q_ctx).is_video_explore_pv = true;
        CDEBUG_LOG("tu[%s] is_video_explore_pv", tu);
    } else if (is_string_in_config(video_explore_appsid_list, app_sid)) {
        TD(q_ctx).is_video_explore_pv = true;
        CDEBUG_LOG("app_sid[%s] is_video_explore_pv", app_sid);
    }

    return 0;
}

int ReqProcessModule::set_pid_and_cid(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    IntentServiceProcessModule* intent_module = GET_MODULE(IntentServiceProcessModule);
    CHECK_STAT((intent_module != NULL), -1, "intent_module is null");
    bool ignore_dmp = intent_module->set_ignore_dmp(q_ctx);
    ThreadData& td = TD(q_ctx);
    CHECK_STAT_FATAL((td.src_info != NULL), -1, "td.src_info is null");
    if (ignore_dmp == false && td.src_info->src_params().intent_location_alive() == 1) {
        td.aspreq_data.region_idx[0] = 0;
        td.aspreq_data.region_idx[1] = 0;
        td.location_select_type = 2;
        CDEBUG_LOG("use intent pid cid");
    } else {
        if (0 == td.afd_pid) {
            td.aspreq_data.region_idx[0] = td.tl_pid;
            td.aspreq_data.region_idx[1] = td.tl_cid;
            td.location_select_type = 3;
            CDEBUG_LOG("use tianlu pid[%d] cid[%d]", td.tl_pid, td.tl_cid);
        } else{
            td.aspreq_data.region_idx[0] = td.afd_pid;
            td.aspreq_data.region_idx[1] = td.afd_cid;
            td.location_select_type = 1;
            CDEBUG_LOG("use afd pid[%d] cid[%d]", td.afd_pid, td.afd_cid);
        }
    }

    return 0;
}

void ReqProcessModule::parse_topview_eshow(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    if (get_general_trans_value(aspreq_data.general_trans_value_map, TOPVIEW_ESHOW,
            tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint32(tmp_buf, &aspreq_data.topview_eshow);
        CDEBUG_LOG("get topview_eshow val[%u]", aspreq_data.topview_eshow);
    } else {
        CDEBUG_LOG("topview_eshow not in general_trans_data, using default value[%u]",
                aspreq_data.topview_eshow);
    }
}

int ReqProcessModule::parse_cuid_visit_mode(im::remix::QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("parse_cuid_visit_mode DYNC_enable_cuid_visit_mode is on");
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CUID_VISIT_MODE,
            aspreq_data.close_personal_mode, sizeof(aspreq_data.close_personal_mode))) {
        CDEBUG_LOG("get cuid visit mode finish");
    }
    // key: cmode, value: "2_x_x": value splitted by '_', index 0 for personal mode
    if (strlen(aspreq_data.close_personal_mode) > 0 && aspreq_data.close_personal_mode[0] == '2') {
        aspreq_data.is_close_personal_mode = true;
        CDEBUG_LOG("cuid mode is 2, enable clear personalized info");
    }
    if (g_switches_on(bes_close_personal_mode)) {
        char tmp_buf[NORMAL_BUFFER_LEN] = {0};
        uint32_t privacy_authorization = 0;
        if (get_general_trans_value(aspreq_data.general_trans_value_map, PRIVACY, tmp_buf, NORMAL_BUFFER_LEN)) {
            convert_to_uint32(tmp_buf, &privacy_authorization);
            if (privacy_authorization == 2) {
                aspreq_data.is_close_personal_mode = true;
                CDEBUG_LOG("feedas: general_trans_data privacy_authorization is [%u] set close_personal_mode true", privacy_authorization);
            } else {
                CDEBUG_LOG("feedas: privacy_authorization is [%u]", privacy_authorization);
            }
        }
    }
    return 0;
}

void ReqProcessModule::parse_flow_package_ids(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);

        char flow_package_ids_ch[NORMAL_BUFFER_LEN];
        feed::HierarchyTriggerSignals flow_package_ids_item;

        if (get_general_trans_value(aspreq_data.general_trans_value_map, FLOW_PACKAGE_IDS,
            flow_package_ids_ch, NORMAL_BUFFER_LEN)) {
            bsl::var::IVar& flow_package_ids_ivar = jd.deserialize(flow_package_ids_ch);
            if (flow_package_ids_ivar.is_null()) {
                CDEBUG_LOG("flow_package_ids is null");
                return;
            }

            flow_package_ids_item.set_signal_type("flow_package_ids");
            for (size_t i = 0; i < flow_package_ids_ivar.size(); i++) {
                flow_package_ids_item.add_signals(std::string(flow_package_ids_ivar[i].to_string().c_str()));
                CDEBUG_LOG("flow_package_ids_item emplace id[%s]", flow_package_ids_ivar[i].to_string().c_str());
            }

            td._hierarchy_trigger_signals.emplace_back(std::move(flow_package_ids_item));
        }
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::parse_crowd_package_ids(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);

        char crowd_package_ids_ch[NORMAL_BUFFER_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, CROWD_PACKAGE_IDS,
            crowd_package_ids_ch, NORMAL_BUFFER_LEN)) {
            bsl::var::IVar& crowd_package_ids_ivar = jd.deserialize(crowd_package_ids_ch);
            if (crowd_package_ids_ivar.is_null()) {
                CDEBUG_LOG("crowd_package_ids is null");
                return;
            }
            for (size_t i = 0; i < crowd_package_ids_ivar.size(); i++) {
                aspreq_data.crowd_package_ids.emplace_back(std::string(crowd_package_ids_ivar[i].to_string().c_str()));
                CDEBUG_LOG("crowd_package_ids emplace id[%s]", crowd_package_ids_ivar[i].to_string().c_str());
            }
        }
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::parse_crowdpackage_appinfo(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("feedas: parse_crowdpackage_appinfo DYNC_bes_get_crowdpackage_appinfo is on");
    char app_info[FEEDAS_LINE_SIZE] = {0}; // 媒体建议投放app列表
    char crowd_package_status[NORMAL_BUFFER_LEN] = {0}; // 标识本次流量是否命中人群包
    char crowd_package_ids[NORMAL_BUFFER_LEN] = {0}; // 人群包列表

    if (g_switches_on(parse_crowd_package_ids_v2)) {
        parse_crowd_package_ids(q_ctx);
    } else {
        if (get_general_trans_value(aspreq_data.general_trans_value_map, CROWD_PACKAGE_IDS,
            crowd_package_ids, sizeof(crowd_package_ids))) {
            split_string_to_vec(crowd_package_ids, ',', &aspreq_data.crowd_package_ids);
            CDEBUG_LOG("feedas: get crowd_package_ids[%s]", crowd_package_ids);
        }
    }

    if (get_general_trans_value(aspreq_data.general_trans_value_map, CROWD_STATUS,
            crowd_package_status, sizeof(crowd_package_status))) {
        convert_to_uint32(crowd_package_status, &aspreq_data.crowd_package_status);
        CDEBUG_LOG("feedas: get crowd_package_status[%u]", aspreq_data.crowd_package_status);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, APP_INFO, app_info, sizeof(app_info))) {
        if (app_info[0] == '\0') {
            CDEBUG_LOG("feedas: parse app_info is empty");
            return;
        } else {
            CDEBUG_LOG("feedas: parse app_info[%s]", app_info);
            try {
                ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
                if (NULL == curr_ctx) {
                    return;
                }
                bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
                if (NULL == p_resource_pool) {
                    return;
                }
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(app_info);
                if (json_dict.is_null()) {
                    CDEBUG_LOG("feedas: process app_info json fail for null json");
                    return;
                }
                for (size_t i = 0; i < json_dict.size(); ++i) {
                    bsl::var::IVar& score_appid_pair = json_dict[i];
                    if (score_appid_pair["score"].is_null() || score_appid_pair["id"].is_null()) {
                        continue;
                    }
                    float score = std::stof(std::string(score_appid_pair["score"].to_string().c_str()));
                    std::string id = std::string(score_appid_pair["id"].to_string().c_str());
                    aspreq_data.app_info.emplace_back(std::pair<float, std::string>(score, id));
                    CDEBUG_LOG("feedas: score[%f] id[%s] pair emplace_back", score, id.c_str());
                }
            } catch (const bsl::Exception& cre) {
                CWARNING_LOG("except:%s", cre.what());
                CWARNING_LOG("except:%s", cre.stack());
                return;
            } catch (...) {
                CWARNING_LOG("feedas: process app_info[%s] fail for sth except happened", app_info);
                return;
            }
        }
    }
}

void ReqProcessModule::parse_shop_increase_ratio(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CDEBUG_LOG("besas: parse_increase_ratio DYNC_parse_increase_ratio is on");

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);

        char increase_ratios[NORMAL_BUFFER_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, INCREASE_RATIOS,
            increase_ratios, NORMAL_BUFFER_LEN)) {
            CDEBUG_LOG("parse increase_ratios from afdbes");
            bsl::var::IVar& ivar = jd.deserialize(increase_ratios);
            if (ivar.is_null()) {
                CDEBUG_LOG("increase_ratios is null");
                return;
            }

            CDEBUG_LOG("start parse josn reslut");
            float increase_ratio = 0.0;
            for (size_t i = 0; i < ivar.size(); i++) {
                std::vector<std::string> temp_vector;
                temp_vector.reserve(VEC_INIT_SIZE);
                base::StringSplitter sp(ivar[i].c_str(), ':');
                while (sp && (temp_vector.size() < VEC_INIT_SIZE)) {
                    temp_vector.emplace_back(sp.field(), sp.length());
                    ++sp;
                }
                if (sp || temp_vector.size() != VEC_INIT_SIZE) {
                    CWARNING_LOG("invalid increase_ratios string or abnormal temp_vector size!!!");
                    return;
                }

                increase_ratio = std::stof(temp_vector[1]);
                CDEBUG_LOG("after string split increase_ratios contains pkg_info[%s] increase_ratio[%.2f]", 
                        temp_vector[0].c_str(), increase_ratio);
                aspreq_data.increase_ratios.emplace_back(std::make_pair(temp_vector[0].c_str(), increase_ratio));
            }
        }
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::parse_oppo_cat(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CATEGORY_FIRST,
            aspreq_data.category_first, NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("parse category_first[%s]", aspreq_data.category_first);
    }
    if (get_general_trans_value(aspreq_data.general_trans_value_map, CATEGORY_SECOND,
            aspreq_data.category_second, NORMAL_BUFFER_LEN)) {
        CDEBUG_LOG("parse category_second[%s]", aspreq_data.category_second);
    }
}

void ReqProcessModule::parse_bes_hd_chaping(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    char bes_hd_chaping_ch[NORMAL_BUFFER_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, BES_HD_CHAPING,
        bes_hd_chaping_ch, NORMAL_BUFFER_LEN)) {
        td.is_support_hd_chaping = true;
        CDEBUG_LOG("parse_bes_hd_chaping success");
    }
} 

void ReqProcessModule::parse_media_attribute(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    char media_attribute_ch[MAX_MEDIA_ATTRIBUTE_LEN];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, MEDIA_ATTRIBUTE,
        media_attribute_ch, MAX_MEDIA_ATTRIBUTE_LEN)) {
        // parse media_attribute
        cm::MediaAttribute media_attribute;
        if (g_switches_on(enable_fix_parse_media_attribute)) {
            if (!media_attribute.ParseFromString(media_attribute_ch)) {
                CDEBUG_LOG("parse general_trans_value_map media_attribute failed");
                return;
            }
        } else {
            if (!media_attribute.ParseFromArray(media_attribute_ch, MAX_MEDIA_ATTRIBUTE_LEN)) {
                CDEBUG_LOG("parse general_trans_value_map media_attribute failed");
                return;
            }
        }

        // pkg_whitelist
        for (size_t i = 0; i < media_attribute.pkg_whitelist_size(); i++) {
            aspreq_data.pkg_whitelist.emplace(media_attribute.pkg_whitelist(i).c_str());
            CDEBUG_LOG("pkg_whitelist emplace package_name[%s]", media_attribute.pkg_whitelist(i).c_str());

            if (g_switches_on(enable_pkg_whitelist_to_app_info)) {
                aspreq_data.app_info.emplace_back(std::pair<float, std::string>(
                    HUAWEI_DEFAULT_APP_INFO_SCORE, media_attribute.pkg_whitelist(i).c_str()
                ));
                CDEBUG_LOG("put apk_name[%s] into app_info", media_attribute.pkg_whitelist(i).c_str());
            }

            if (g_switches_on(bes_pkg_whitelist_hierarchy_pos_signal)) {
                aspreq_data.pkg_whitelist_pos.emplace_back(media_attribute.pkg_whitelist(i).c_str());
                CDEBUG_LOG("besas: pkg_whitelist_pos emplace_back pkg[%s]",
                    media_attribute.pkg_whitelist(i).c_str());
            }
        }

        // pkg_blacklist
        for (size_t i = 0; i < media_attribute.pkg_blacklist_size(); i++) {
            aspreq_data.pkg_blacklist.emplace(media_attribute.pkg_blacklist(i).c_str());
            CDEBUG_LOG("pkg_blacklist emplace package_name[%s]", media_attribute.pkg_blacklist(i).c_str());
        }

        if (g_switches_on(enable_competitor_info) && media_attribute.comp_info_size() > 0) {
            const char* app_sid = aspreq_data.chargelog[0].app_sid;
            const std::string& bes_comp_info_appsids = PD()->global_params_conf->bes_comp_info_appsids();
            const std::string& bes_comp_info_competitors = PD()->global_params_conf->bes_comp_info_competitors();
            std::set<int> bes_comp_info_competitors_set;
            parse_string_into_int_set(bes_comp_info_competitors, bes_comp_info_competitors_set);
            uint32_t temp_competitor = media_attribute.comp_info(0).has_competitor() ? media_attribute.comp_info(0).competitor() : 0;
            // 先判断满足限制appsid && 满足条件限制的competitor才进行赋值
            if (is_string_in_config(bes_comp_info_appsids, app_sid) && 
            bes_comp_info_competitors_set.find(temp_competitor) != bes_comp_info_competitors_set.end()) {
                aspreq_data.competitor = media_attribute.comp_info(0).has_competitor() ? media_attribute.comp_info(0).competitor() : 0;
                aspreq_data.comp_price = media_attribute.comp_info(0).has_price() ? media_attribute.comp_info(0).price() : 0;
                aspreq_data.comp_bidmod = media_attribute.comp_info(0).has_bid_mod() ? media_attribute.comp_info(0).bid_mod() : 0;
                aspreq_data.comp_brand_name = media_attribute.comp_info(0).has_brand_name() ? media_attribute.comp_info(0).brand_name() : "";
                aspreq_data.comp_title = media_attribute.comp_info(0).has_title() ? media_attribute.comp_info(0).title() : "";
                aspreq_data.comp_desc = media_attribute.comp_info(0).has_desc() ? media_attribute.comp_info(0).desc() : "";
                CDEBUG_LOG("aspreq_data set comp_info %u_%u_%u_%s_%s_%s", 
                            aspreq_data.competitor, aspreq_data.comp_price, aspreq_data.comp_bidmod, 
                            aspreq_data.comp_brand_name.c_str(), 
                            aspreq_data.comp_title.c_str(), 
                            aspreq_data.comp_desc.c_str());
            }
        }
    }
}

void ReqProcessModule::parse_huawei_search_info(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    int huawei_kw_max_length = NORMAL_BUFFER_LEN;
    if (FLAGS_huawei_kw_max_length > 0) {
        huawei_kw_max_length = FLAGS_huawei_kw_max_length;
        CDEBUG_LOG("get huawei_kw_max_length[%d]", huawei_kw_max_length);
    }

    char huawei_search_info_ch[huawei_kw_max_length];
    if (get_general_trans_value(aspreq_data.general_trans_value_map, HUAWEI_SEARCH_INFO,
        huawei_search_info_ch, huawei_kw_max_length)) {
        try {
            ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
            bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(huawei_search_info_ch);
            if (ivar.is_null()) {
                CDEBUG_LOG("huawei_search_info is null");
                return;
            }

            // parse kw
            if (ivar["kws"].is_null()) {
                CDEBUG_LOG("huawei_search_info kws is null");
                return;
            }

            std::unordered_set<std::string> search_info_pkg_whitelist;
            for (size_t i = 0; i < ivar["kws"].size(); i++) {
                if (!ivar["kws"][i]["type"].is_null() && !ivar["kws"][i]["kw"].is_null()) {
                    if (ivar["kws"][i]["type"].to_int32() == HUAWEI_STORE_PKG_WHITELIST) {
                        search_info_pkg_whitelist.emplace(ivar["kws"][i]["kw"].to_string().c_str());
                        if (g_switches_on(enable_kw_to_asp_log)) {
                            aspreq_data.huawei_search_info_pkg_whitelist.emplace(
                                ivar["kws"][i]["kw"].to_string().c_str());
                        }
                        CDEBUG_LOG("huawei_search_info get pkg[%s]", ivar["kws"][i]["kw"].to_string().c_str());
                    } else {
                        CDEBUG_LOG("huawei_search_info unkown type[%u]", ivar["kws"][i]["type"].to_int32());
                    }
                } else {
                    CDEBUG_LOG("huawei_search_info type or kw is null");
                }
            }

            if (g_switches_on(enable_filter_with_huawei_kw)) {
                // filter with kw
                if (aspreq_data.pkg_whitelist.size() == 0) {
                    // pkg_whitelist is empty, use kw as pkg_whitelist
                    aspreq_data.pkg_whitelist = search_info_pkg_whitelist;
                    CDEBUG_LOG("pkg_whitelist is empty, use huawei_search_info as pkg_whitelist");
                } else if (search_info_pkg_whitelist.size() == 0) {
                    // kw is empty, keep pkg_whitelist
                    CDEBUG_LOG("huawei_search_info is empty, keep pkg_whitelist");
                } else {
                    // merge kw and pkg_whitelist
                    CDEBUG_LOG("merge huawei_search_info and pkg_whitelist");
                    for (std::unordered_set<std::string>::iterator it = aspreq_data.pkg_whitelist.begin();
                        it != aspreq_data.pkg_whitelist.end();) {
                        if (search_info_pkg_whitelist.find(*it) == search_info_pkg_whitelist.end()) {
                            CDEBUG_LOG("pkg_whitelist erase package_name[%s] according to search_info",
                                            (*it).c_str());
                            it = aspreq_data.pkg_whitelist.erase(it);
                        } else {
                            it++;
                        }
                    }
                }
            } else {
                // do not filter with kw
                CDEBUG_LOG("do not filter with kw");
            }

            // put kw into app_info
            if (g_switches_on(enable_huawei_kw_app_info)) {
                for (std::unordered_set<std::string>::iterator it = search_info_pkg_whitelist.begin();
                    it != search_info_pkg_whitelist.end(); it++) {
                    aspreq_data.app_info.emplace_back(std::pair<float, std::string>(
                        HUAWEI_DEFAULT_APP_INFO_SCORE, (*it).c_str()
                    ));
                    CDEBUG_LOG("put huawei_search_info kw pkg[%s] to app_info", (*it).c_str());
                }
            }
        }  catch (bsl::Exception& cre) {
            CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
            return;
        } catch (...) {
            CWARNING_LOG("parse buffer to idl ERROR");
            return;
        }
    }
}

void ReqProcessModule::merge_huawei_search_info_pkg_whitelist(
    std::unordered_set<std::string>& pkg_whitelist,
    std::unordered_set<std::string>& huawei_search_info_pkg_whitelist) {
    for (std::unordered_set<std::string>::iterator it =
        pkg_whitelist.begin(); it != pkg_whitelist.end();) {
        if (huawei_search_info_pkg_whitelist.find(*it) ==
            huawei_search_info_pkg_whitelist.end()) {
            it = pkg_whitelist.erase(it);
            CDEBUG_LOG("huawei_pkg_whitelist erase package_name[%s]", (*it).c_str());
        } else {
            it++;
        }
    }
}

void ReqProcessModule::parse_kw_direct_relevance(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    for (size_t i = 0; i < aspreq_data.huawei_search_info.kws.size(); i++) {
        if (aspreq_data.huawei_search_info.kws[i].type == HUAWEI_KW_TYPE_APK_NAME) {
            aspreq_data.huawei_search_info_pkg_whitelist.emplace(
                aspreq_data.huawei_search_info.kws[i].kw.c_str()
            );
        }
    }

    // filter with kw
    if (g_switches_on(enable_filter_with_huawei_kw)) {
        if (aspreq_data.pkg_whitelist.size() == 0) {
            aspreq_data.pkg_whitelist = aspreq_data.huawei_search_info_pkg_whitelist;
            CDEBUG_LOG("pkg_whitelist is empty, use huawei_search_info as pkg_whitelist");
        } else if (aspreq_data.huawei_search_info_pkg_whitelist.size() == 0) {
            CDEBUG_LOG("huawei_search_info is empty, keep pkg_whitelist");
        } else {
            merge_huawei_search_info_pkg_whitelist(
                aspreq_data.pkg_whitelist,
                aspreq_data.huawei_search_info_pkg_whitelist
            );
            CDEBUG_LOG("merge huawei_search_info and pkg_whitelist");
        }
    }

    // put kw into app_info
    if (g_switches_on(enable_huawei_kw_app_info)) {
        for (std::unordered_set<std::string>::iterator it =
            aspreq_data.huawei_search_info_pkg_whitelist.begin();
            it != aspreq_data.huawei_search_info_pkg_whitelist.end(); it++) {
            aspreq_data.app_info.emplace_back(std::pair<float, std::string>(
                HUAWEI_DEFAULT_APP_INFO_SCORE, (*it).c_str()
            ));
            CDEBUG_LOG("put huawei_search_info kw pkg[%s] to app_info", (*it).c_str());
        }
    }
}

void ReqProcessModule::parse_huawei_search_info_v2(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    int huawei_kw_max_length = NORMAL_BUFFER_LEN;
    if (FLAGS_huawei_kw_max_length > 0) {
        huawei_kw_max_length = FLAGS_huawei_kw_max_length;
        CDEBUG_LOG("get huawei_kw_max_length[%d]", huawei_kw_max_length);
    }

    char huawei_search_info_ch[huawei_kw_max_length];
    bool get_info_succuss = get_general_trans_value(aspreq_data.general_trans_value_map, HUAWEI_SEARCH_INFO,
                                                    huawei_search_info_ch, huawei_kw_max_length);
    if (!get_info_succuss) {
        CDEBUG_LOG("get huawei_search_info failed.");
        return;
    }

    // trans huawei_search_info from utf-8 to gbk for kw in Chinese
    if (g_switches_on(trans_kw_to_gbk)) {
        char tmp_buff[huawei_kw_max_length];
        TRANS_STR_TO_GBK(tmp_buff, huawei_search_info_ch);
        CDEBUG_LOG("gbk huawei_search_info[%s]", huawei_search_info_ch);
    }

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& ivar = jd.deserialize(huawei_search_info_ch);
        if (ivar.is_null()) {
            CDEBUG_LOG("huawei_search_info is null");
            return;
        }

        // parse qry
        if (!ivar["qry"].is_null()) {
            aspreq_data.huawei_search_info.qry = ivar["qry"].to_string().c_str();
            CDEBUG_LOG("parse huawei_search_info qry[%s]", aspreq_data.huawei_search_info.qry.c_str());
        }

        // parse chnl
        if (!ivar["chnl"].is_null()) {
            aspreq_data.huawei_search_info.chnl = ivar["chnl"].to_string().c_str();
            CDEBUG_LOG("parse huawei_search_info chnl[%s]", aspreq_data.huawei_search_info.chnl.c_str());
        }

        // parse relevance
        if (!ivar["relevance"].is_null()) {
            for (size_t i = 0; i < ivar["relevance"].size(); i++) {
                aspreq_data.huawei_search_info.relevance.emplace_back(ivar["relevance"][i].to_int32());
                CDEBUG_LOG("parse huawei_search_info relevance[%u]", aspreq_data.huawei_search_info.relevance.back());
            }
        }

        // parse kws
        if (!ivar["kws"].is_null()) {
            for (size_t i = 0; i < ivar["kws"].size(); i++) {
                if (ivar["kws"][i]["type"].is_null() ||
                    ivar["kws"][i]["kw"].is_null()) {
                    continue;
                }
                aspreq_data.huawei_search_info.emplace_back_kws(
                    ivar["kws"][i]["type"].to_int32(),
                    ivar["kws"][i]["kw"].to_string().c_str()
                );
                CDEBUG_LOG("emplace huawei_search_info kws: type[%u], kw[%s]",
                                aspreq_data.huawei_search_info.kws.back().type,
                                aspreq_data.huawei_search_info.kws.back().kw.c_str());
            }
        }

        // for direct relevance
        if (aspreq_data.huawei_search_info.relevance.size() > 0 &&
            aspreq_data.huawei_search_info.relevance[0] == HUAWEI_DIRECT_RELEVANCE) {
            parse_kw_direct_relevance(q_ctx);
        }

        // for kw hierarchy_trigger_signals
        if (g_switches_on(enable_kw_hierarchy_trigger_signals)) {
            parse_kw_hierarchy_trigger_signals(q_ctx);
        }

    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::parse_original_query_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    feed::HierarchyTriggerSignals original_query_item;
    original_query_item.set_signal_type("original_query");
    original_query_item.add_signals(aspreq_data.original_query);

    CDEBUG_LOG("hierarchy_trigger_signals add original_query_item [%s]", original_query_item.signals(0).c_str());
    td._hierarchy_trigger_signals.emplace_back(std::move(original_query_item));
}

void ReqProcessModule::parse_unionflowtype_trigger(im::remix::QueryContext* q_ctx) {
    parse_union_flow_type(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    feed::HierarchyTriggerSignals union_flow_type_item;
    union_flow_type_item.set_signal_type("union_flow_type");
    union_flow_type_item.add_signals(aspreq_data.union_flow_type);

    CDEBUG_LOG("hierarchy_trigger_signals add union_flow_type_item [%s]", union_flow_type_item.signals(0).c_str());
    td._hierarchy_trigger_signals.emplace_back(std::move(union_flow_type_item));
}

void ReqProcessModule::parse_pkg_whitelist_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    feed::HierarchyTriggerSignals pkg_whitelist_item;
    pkg_whitelist_item.set_signal_type("pkg_whitelist");

    for (std::unordered_set<std::string>::iterator it =
            aspreq_data.pkg_whitelist.begin();
            it != aspreq_data.pkg_whitelist.end(); it++) {
            pkg_whitelist_item.add_signals((*it).c_str());
    }

    CDEBUG_LOG("hierarchy_trigger_signals add pkg_whitelist_item [%lu]", pkg_whitelist_item.signals_size());
    td._hierarchy_trigger_signals.emplace_back(std::move(pkg_whitelist_item));
}

void ReqProcessModule::parse_pkg_whitelist_hierarchy_pos_signal(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const uint32_t &pkg_whitelist_pos_1st_gear_size = PD()->global_params_conf->pkg_whitelist_pos_1st_gear_size();
    const uint32_t &pkg_whitelist_pos_2nd_gear_size = PD()->global_params_conf->pkg_whitelist_pos_2nd_gear_size();

    feed::HierarchyTriggerSignals pkg_whitelist_pos_1st_gear_item;
    feed::HierarchyTriggerSignals pkg_whitelist_pos_2nd_gear_item;
    feed::HierarchyTriggerSignals pkg_whitelist_pos_3rd_gear_item;
    pkg_whitelist_pos_1st_gear_item.set_signal_type("pkg_whitelist_pos_1st_gear");
    pkg_whitelist_pos_2nd_gear_item.set_signal_type("pkg_whitelist_pos_2nd_gear");
    pkg_whitelist_pos_3rd_gear_item.set_signal_type("pkg_whitelist_pos_3rd_gear");

    for (size_t i = 0; i < aspreq_data.pkg_whitelist_pos.size(); i++) {
        if (pkg_whitelist_pos_1st_gear_item.signals_size() < pkg_whitelist_pos_1st_gear_size) {
            pkg_whitelist_pos_1st_gear_item.add_signals(aspreq_data.pkg_whitelist_pos[i].c_str());
        } else if (pkg_whitelist_pos_2nd_gear_item.signals_size() < pkg_whitelist_pos_2nd_gear_size) {
            pkg_whitelist_pos_2nd_gear_item.add_signals(aspreq_data.pkg_whitelist_pos[i].c_str());
        } else {
            pkg_whitelist_pos_3rd_gear_item.add_signals(aspreq_data.pkg_whitelist_pos[i].c_str());
        }
    }

    CDEBUG_LOG("besas: hierarchy_trigger_signals add [%lu] pkg_whitelist_pos_1st_gear_item", pkg_whitelist_pos_1st_gear_item.signals_size());
    CDEBUG_LOG("besas: hierarchy_trigger_signals add [%lu] pkg_whitelist_pos_2nd_gear_item", pkg_whitelist_pos_2nd_gear_item.signals_size());
    CDEBUG_LOG("besas: hierarchy_trigger_signals add [%lu] pkg_whitelist_pos_3rd_gear_item", pkg_whitelist_pos_3rd_gear_item.signals_size());

    td._hierarchy_trigger_signals.emplace_back(std::move(pkg_whitelist_pos_1st_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(pkg_whitelist_pos_2nd_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(pkg_whitelist_pos_3rd_gear_item));
}

void ReqProcessModule::parse_kw_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const uint32_t &kw_1st_gear_size = PD()->global_params_conf->kw_1st_gear_size();
    const uint32_t &kw_2nd_gear_size = PD()->global_params_conf->kw_2nd_gear_size();

    feed::HierarchyTriggerSignals kw_apkname_1st_gear_item;
    feed::HierarchyTriggerSignals kw_apkname_2nd_gear_item;
    feed::HierarchyTriggerSignals kw_apkname_3rd_gear_item;
    feed::HierarchyTriggerSignals kw_appname_1st_gear_item;
    feed::HierarchyTriggerSignals kw_appname_2nd_gear_item;
    feed::HierarchyTriggerSignals kw_appname_3rd_gear_item;
    feed::HierarchyTriggerSignals kw_apptype_item;

    kw_apkname_1st_gear_item.set_signal_type("kw_apkname_1st_gear");
    kw_apkname_2nd_gear_item.set_signal_type("kw_apkname_2nd_gear");
    kw_apkname_3rd_gear_item.set_signal_type("kw_apkname_3rd_gear");
    kw_appname_1st_gear_item.set_signal_type("kw_appname_1st_gear");
    kw_appname_2nd_gear_item.set_signal_type("kw_appname_2nd_gear");
    kw_appname_3rd_gear_item.set_signal_type("kw_appname_3rd_gear");
    kw_apptype_item.set_signal_type("kw_apptype");

    for (size_t i = 0; i < aspreq_data.huawei_search_info.kws.size(); i++) {
        if (aspreq_data.huawei_search_info.kws[i].type == HUAWEI_KW_TYPE_APK_NAME) {
            if (kw_apkname_1st_gear_item.signals_size() < kw_1st_gear_size) {
                kw_apkname_1st_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            } else if (kw_apkname_2nd_gear_item.signals_size() < kw_2nd_gear_size) {
                kw_apkname_2nd_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            } else {
                kw_apkname_3rd_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            }
        } else if (aspreq_data.huawei_search_info.kws[i].type == HUAWEI_KW_TYPE_APP_NAME) {
            if (kw_appname_1st_gear_item.signals_size() < kw_1st_gear_size) {
                kw_appname_1st_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            } else if (kw_appname_2nd_gear_item.signals_size() < kw_2nd_gear_size) {
                kw_appname_2nd_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            } else {
                kw_appname_3rd_gear_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
            }
        } else if (aspreq_data.huawei_search_info.kws[i].type == HUAWEI_KW_TYPE_APP_TYPE) {
            kw_apptype_item.add_signals(aspreq_data.huawei_search_info.kws[i].kw.c_str());
        }
    }

    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_apkname_1st_gear", kw_apkname_1st_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_apkname_2nd_gear", kw_apkname_2nd_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_apkname_3rd_gear", kw_apkname_3rd_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_appname_1st_gear", kw_appname_1st_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_appname_2nd_gear", kw_appname_2nd_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_appname_3rd_gear", kw_appname_3rd_gear_item.signals_size());
    CDEBUG_LOG("hierarchy_trigger_signals add [%lu] kw_apptype", kw_apptype_item.signals_size());

    td._hierarchy_trigger_signals.emplace_back(std::move(kw_apkname_1st_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_apkname_2nd_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_apkname_3rd_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_appname_1st_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_appname_2nd_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_appname_3rd_gear_item));
    td._hierarchy_trigger_signals.emplace_back(std::move(kw_apptype_item));
}

void ReqProcessModule::parse_trade_list(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);

        // parse trade_whitelist
        char trade_whitelist_ch[NORMAL_BUFFER_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, TRADE_WHITELIST,
            trade_whitelist_ch, NORMAL_BUFFER_LEN)) {
            bsl::var::IVar& trade_whitelist_ivar = jd.deserialize(trade_whitelist_ch);
            if (trade_whitelist_ivar.is_null()) {
                CDEBUG_LOG("trade_whitelist is null");
                return;
            }
            for (size_t i = 0; i < trade_whitelist_ivar.size(); i++) {
                aspreq_data.trade_whitelist.emplace(trade_whitelist_ivar[i].to_int32());
                CDEBUG_LOG("trade_whitelist emplace trade[%u]", trade_whitelist_ivar[i].to_int32());
            }
        }

        // parse trade_blacklist
        char trade_blacklist_ch[NORMAL_BUFFER_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, TRADE_BLACKLIST,
            trade_blacklist_ch, NORMAL_BUFFER_LEN)) {
            bsl::var::IVar& trade_blacklist_ivar = jd.deserialize(trade_blacklist_ch);
            if (trade_blacklist_ivar.is_null()) {
                CDEBUG_LOG("trade_blacklist is null");
                return;
            }
            for (size_t i = 0; i < trade_blacklist_ivar.size(); i++) {
                aspreq_data.trade_blacklist.emplace(trade_blacklist_ivar[i].to_int32());
                CDEBUG_LOG("trade_blacklist emplace trade[%u]", trade_blacklist_ivar[i].to_int32());
            }
        }
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::parse_ideaid_blacklist(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    try {
        ReqProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
        bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);

        char ideaid_blacklist_ch[NORMAL_BUFFER_LEN];
        if (get_general_trans_value(aspreq_data.general_trans_value_map, IDEAID_BLACKLIST,
            ideaid_blacklist_ch, NORMAL_BUFFER_LEN)) {
            bsl::var::IVar& ivar = jd.deserialize(ideaid_blacklist_ch);
            if (ivar.is_null()) {
                CDEBUG_LOG("ideaid_blacklist_ch is null");
                return;
            }
            for (size_t i = 0; i < ivar.size(); i++) {
                aspreq_data.ideaid_blacklist.emplace(ivar[i].to_int64());
                CDEBUG_LOG("ideaid_blacklist emplace idea_id[%u]", ivar[i].to_int64());
            }
        }
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return;
    }
}

void ReqProcessModule::add_information_to_headers(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    td.headers.insert(std::pair<string, string>("cmatch", std::to_string(aspreq_data.cmatch[0])));
    td.headers.insert(std::pair<string, string>("src_id", std::to_string(aspreq_data.src_id[0])));

    if (g_switches_on(add_ovlexp_to_headers)) {
        // 用 ',' 分割
        char ovlexpid[FEEDAS_LINE_SIZE];
        ovlexpid[0] = '\0';
        if (cat_all_expids(td.ovlexp_info, ovlexpid,
            sizeof(ovlexpid), ',') < 0) {
            CFATAL_LOG("join ovlexpid failed!");
            return;
        }
        td.headers.insert(std::pair<string, string>("ovlexpid", ovlexpid));
        CDEBUG_LOG("add ovlexpid to headers");
    }
}

void ReqProcessModule::set_is_eplay_convq_req(im::remix::QueryContext* q_ctx) {
    // srcid不在配置中，不请求
    ThreadData& td = TD(q_ctx);

    int src_id = td.aspreq_data.src_id[0];
    const std::string& eplay_convq_srcids = PD()->global_params_conf->eplay_convq_srcids();
    if (!is_src_in_config(eplay_convq_srcids, src_id)) {
        CDEBUG_LOG("src_id[%d] not in eplay_convq_srcids[%s], skip eplay_convq", 
            src_id, eplay_convq_srcids.c_str());
        return;
    }

    if (td.src_info == NULL) {
        return;
    }

    const SrcParams& src_params = td.src_info->src_params();

    // 厂商流量的话，商店不请求
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const std::string& eplay_convq_black_app_sid_list = src_params.eplay_convq_black_app_sid_list();
    if (src_params.has_eplay_convq_black_app_sid_list() && is_string_in_config(eplay_convq_black_app_sid_list, app_sid)) {
        CDEBUG_LOG("app_sid[%s] in eplay_convq_black_app_sid_list[%s], skip eplay_convq", 
            app_sid, eplay_convq_black_app_sid_list.c_str());
        return;
    }

    td.aspreq_data.is_eplay_convq_req = true;
}

void ReqProcessModule::parse_fc_app_req_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CWARNING_LOG("parse_fc_app_req_info null q_ctx");
        return;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
   
    char tmp_buf[NORMAL_BUFFER_LEN] = {0};
    uint64_t tmp_req_type = 0;
    if (get_general_trans_value(aspreq_data.general_trans_value_map, FC_APP_REQ_TYPE,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        convert_to_uint64(tmp_buf, &aspreq_data.fc_app_req_type);
        CDEBUG_LOG("parse app_req_type[%lu].", aspreq_data.fc_app_req_type);
    }
 
    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, FC_APP_REQ_KEY,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        aspreq_data.fc_app_req_key.assign(tmp_buf);
        CDEBUG_LOG("parse app_req_key[%s].", tmp_buf);
    }
 
    tmp_buf[0] = '\0';
    if (get_general_trans_value(aspreq_data.general_trans_value_map, FC_APP_RCM_TYPE,
                tmp_buf, NORMAL_BUFFER_LEN)) {
        aspreq_data.fc_app_rcm_type.assign(tmp_buf);
        CDEBUG_LOG("parse app_rcm_type[%s].", tmp_buf);
    }
}

char FULL_WIDTH_APPSID_DICT[] = "full_width_appsid_dict";
void ReqProcessModule::check_flow_for_full_width_title(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);

    if (td.src_info == nullptr) {
        CWARNING_LOG("src_id[%d] src_info is nullptr", td.aspreq_data.src_id[0]);
        return;
    }

    if (!td.src_info->src_params().need_full_width_title()) {
        CDEBUG_LOG("src_id[%d] need_full_width_title[%d]",
            td.aspreq_data.src_id[0], td.src_info->src_params().need_full_width_title());
        return;
    }

    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    if (FullWidthAppsidDict::seek(app_sid) != nullptr) {
        CDEBUG_LOG("src_id[%d] app_sid[%s] need_full_width_title", 
            td.aspreq_data.src_id[0], app_sid);
        td.need_full_width_title = true;
    }
}

char DEVICE_PRICES_DICT[] = "device_prices_dict";
int ReqProcessModule::parse_device_prices_info(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CDEBUG_LOG("q_ctx is NULL");
        return -1;
    }

    ThreadData& td = TD(q_ctx);
    const char* device_model = td.aspreq_data.dev_tp;
    if ('\0' == device_model[0]){
        CDEBUG_LOG("In parse_device_prices_info device_model invalid");
        return -1;
    }

    const feed::feedas::new_dict::z::DevicePricesDict::V* device_prices_ptr = NULL;
    if (NULL != (device_prices_ptr = DevicePricesDict::seek(device_model))) {
        td.device_selling_price = device_prices_ptr->selling_price();
        td.device_current_price = device_prices_ptr->current_price();
        td.device_selling_timestamp = device_prices_ptr->selling_timestamp();

        CDEBUG_LOG("achieve device_model selling_price[%d], current_price[%d], selling_timestamp[%ld]",
                   td.device_selling_price, td.device_current_price, td.device_selling_timestamp);
    } else {
        CDEBUG_LOG("Not Found device prices");
        return -1;
    }

    return 0;
}

} // namespace feedas
} // namespace feed

