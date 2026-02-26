/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file include/data_struct_common.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/01 13:14:30
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_COMMON_DATA_STRUCT_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_COMMON_DATA_STRUCT_H

#include <mempool.h>
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "general_trans_data.pb.h"
#include "common_types.pb.h"
#include "afd_bes_trans_req.pb.h"
#include "litesearch_redis_adv_info.pb.h"
#include "common.pb.h"
#include "style_optimization_request.pb.h"
#include "sonar_trace.pb.h"

namespace feed {
namespace feedas {

static const uint32_t MRI_DEFAULT_UNSET =  0xFFFFFFFF;
static const uint32_t BEGIN_POINT = 1000;

struct cs_intent_query_info_t {
    cs_intent_query_info_t ()
        : query(""),
        branch(-1),
        branch_rank(-1),
        product_id(-1),
        branch_weight(1.0f),
        trade_id(0), 
        cpm(0.0),
        epvq(0.0),       
        intentq(0.0),
        acp(0.0),
        score(0.0),
        pv(0),
        query_trigger("")
    { };

    bsl::string query;
    int32_t     branch; // type
    int32_t     branch_rank;
    int32_t     product_id;
    double      branch_weight;

    int32_t     trade_id;
    double      cpm;
    double      epvq;
    double      intentq;
    double      acp;

    double      score;
    uint32_t    pv;
    bsl::string query_trigger;
    bool operator < (const cs_intent_query_info_t& item) const {
        return branch_weight > item.branch_weight;
    }
};

struct intent_xq_info_t {
    intent_xq_info_t ()
        : trade_id(100),
        trade_q(0.0),
        weight_trade_q(0.0),
        thr_trade_q(0.0),
        remove_flag(0)
    { };

    int32_t     trade_id; // type
    double      trade_q;
    double      weight_trade_q;
    double      thr_trade_q;
    int32_t     remove_flag;
};

struct adcpm_bucket_info_t {
    adcpm_bucket_info_t ()
        : adcpm_min(0),
        adcpm_max(0),
        sprice(0),
        win_ratio(0.0)
    { };

    uint64_t     adcpm_min; 
    uint64_t     adcpm_max;
    uint64_t     sprice;
    double       win_ratio;
};

struct adx_adcpm_bucket_info_t {
    adx_adcpm_bucket_info_t ()
        : left_adcpm(0),
        right_adcpm(0),
        sprice_buc(0),
        ctr_buc(0),
        cvr_buc(0),
        win_ratio_buc(0.0)
    { };

    uint64_t left_adcpm;
    uint64_t right_adcpm;
    uint64_t sprice_buc;
    uint32_t ctr_buc;
    uint32_t cvr_buc;
    double win_ratio_buc;
};

struct ctr_ee_ratio_bucket_info_t {
    ctr_ee_ratio_bucket_info_t ()
        : ctr_thr(0),
        ee_ratio(1.0)
    { };

    uint32_t  ctr_thr; 
    float     ee_ratio;
};

struct acb_level_bucket_t {
    acb_level_bucket_t ()
        : acb_thr(0),
        comp_level(0)
    { };

    uint32_t  acb_thr; 
    uint32_t  comp_level;
};

struct pursuit_mobads_info_t {
    pursuit_mobads_info_t ()
        : mobads_pkg_name(""),
        mobads_searchid(""),
        mobads_ideaid(0),
        mobads_timestamp(0),
        mobads_status("000")
    { };

    std::string mobads_pkg_name;
    std::string mobads_searchid;
    uint64_t    mobads_ideaid;
    uint64_t    mobads_timestamp;
    std::string mobads_status;
};

struct pursuit_compet_info_t {
    pursuit_compet_info_t ()
        : compet_pkg_name(""),
        compet_timestamp(0),
        compet_is_install(-1),
        compet_dsp(-1)
    { };

    std::string compet_pkg_name;
    uint64_t    compet_timestamp;
    int32_t     compet_is_install;
    int32_t     compet_dsp;
};

//trans to proxy filter type
enum TransToProxyFilterType {
    CUID_LEVEL_BASED_ESHOW_CONTROL_TYPE = 1,
    DISLIKE_TRADE_ESHOW_CONTROL_TYPE = 2,
    ENTITY_EXPLORE_AND_EXIT_TYPE = 4,
};

enum UserTagMaxValue {
    GAME_ESHOW_CONTROL_MAX_VALUE = 20,
    DISLIKE_TRADE_EHSOW_CONTROL_MAX_VALUE = 23,
    ENTITY_EXPLORE_AND_EXIT_MAX_NUM = 5000,
    ENTITY_EXPLORE_AND_EXIT_MAX_NUM_TOTAL = 10000,
};

enum ExploreAndExitKeyType{
    EXPLORE_KEY_TYPE_ENTITY = 1,
};

enum cache_ad_type {
    AD_TYPE_DEFAULT = 0, // BES OR FEED
    AD_TYPE_RTA = 1,
    AD_TYPE_PA = 2,
};

enum cache_type {
    CACHE_FLT_IDEA = 1, // 按照idea层级过滤
    CACHE_FLT_UNIT = 2, // 按照unit层级过滤
};

enum IntentServiceBidwordType {
    INTENT_QUERY_BIDWORD = 34,
    INTENT_TITLE_BIDWORD = 5,
};

//user preference info
enum UserPreferenceAdType {
    EXIT_AD_TYPE_IDEA = 1,
    EXIT_AD_TYPE_UNIT = 2,
    EXIT_AD_TYPE_BRAND = 3,
    EXIT_AD_TYPE_USER = 4,
    EXIT_AD_TYPE_PLAN = 5,
    EXIT_AD_TYPE_DISLIKE_TRADE1 = 6,
    EXIT_AD_TYPE_DISLIKE_TRADE2 = 7,
    EXIT_AD_TYPE_DISLIKE_TRADE3 = 8,
    EXIT_TYPE_USER_TAG_OF_TRADE2 = 9,
    EXIT_TYPE_USER_TAG_OF_MEG_TRADE2 = 10,
};

// mobile network type, defines are from fc-mixer, see:
// app/ecom/im/mixer/include/msa_mobile.h:MOB_NET_TYPE_UNKNOWN
enum mobile_net_type_t {
    MOB_NET_TYPE_UNKNOWN        = 0,
    MOB_NET_TYPE_WIFI           = 1,
    MOB_NET_TYPE_2G             = 2,
    MOB_NET_TYPE_3G             = 3,
    MOB_NET_TYPE_4G             = 4,
};

// mobile os id, defines are from fc-mixer, see:
// app/ecom/im/mixer/include/msa_mobile.h:MOB_OS_ID_OTHERS
enum mobile_os_id_t {
    MOB_OS_ID_OTHERS            = 0,
    MOB_OS_ID_IPHONE            = 1,
    MOB_OS_ID_ANDROID           = 2,
    MOB_OS_ID_WINDOWS           = 3,
    MOB_OS_ID_PC                = 4,
};

enum carrier_id_type {
    CARRIER_ID1           = 46000,
    CARRIER_ID2           = 46001,
    CARRIER_ID3           = 46002,
    CARRIER_ID4           = 46003,
    CARRIER_ID5           = 46007,
    CARRIER_ID6           = 460011,
};

enum flow_type_t {
    FLOW_TYPE_APP               = 1,
    FLOW_TYPE_WAP               = 2,
    // FLOW_TYPE_PC                = 3, deleted
};

enum deviceid_type {
    DEVICEID_TYPE_IMEI = 1,
    DEVICEID_TYPE_OAID = 2,
    DEVICEID_TYPE_OTHER = 3,
};

enum adv_quality_t{
    ADV_QUALITY_BAD = 0,
    ADV_QUALITY_LOW = 1,
    ADV_QUALITY_NORMAL = 2,
    ADV_QUALITY_HIGH = 3,
    ADV_QUALITY_NONE = std::numeric_limits<uint32_t>::max(),
};

enum replace_adv_t{
    REPLACE_OLD_ADV_RANDOMLY = 1,
    REPLACE_OLD_ADV_EE = 2,
};

enum select_boost_adv_t{
    SELECT_BOOST_ADV_RANDOMLY = 1,
    SELECT_BOOST_ADV_EE = 2,
};

enum user_level_t {
    USER_LEVEL_HIGH_SENSITIVE = 0,
    USER_LEVEL_MEDIUM_SENSITIVE = 1,
    USER_LEVEL_LOW_SENSITIVE = 2,
};

enum product_type_t {
    // PRODUCT_TYPE_SHOUBAI               = 1, deleted
    // PRODUCT_TYPE_TIEBA               = 2, deleted
    // PRODUCT_TYPE_BROWSER                = 3, deleted
    // PRODUCT_TYPE_HUICHUAN               = 4, deleted
    PRODUCT_TYPE_BES              = 5,
};

enum scene_ftype {
    //bs返回的ad_lib_src字段
    SCENE_TYPE_FEED             = 65536,        //信息流 1<<16
    SCENE_TYPE_INTER            = 131072,       //横幅和插屏 1<<17
    SCENE_TYPE_OPENING          = 262144,       //开屏 1<<18
    SCENE_TYPE_ENCOURAGE_VIDEO  = 524288,       //激励视频 1<<19
};

enum uas_education {
    UAS_EDU_GAOZHONG        = 70060100,//高中及以下
    UAS_EDU_DAZHUAN         = 70060300,//大专
    UAS_EDU_DAXUE           = 70060200,//本科及以上
};

enum app_install_state {
    UNKNOWN_INSTALL = 0,
    INSTALLED       = 1,
    UNINSTALLED     = 2,
};

enum interact_module_type {
    DOWNLOAD_TEMPLATE             = 1,
    DEFAULT_TEMPLATE              = 2,
    RETAILERS_TEMPLATE            = 3,
    RECOMMEND_TAG_TEMPLATE        = 4,
    NEW_RECOMMEND_TAG_TEMPLATE    = 5,  
    DUXIAODIAN_ORDER_OPTIMIZE     = 6,
};

enum new_interact_module_type {
    INTERACT_DEFAULT_TEMPLATE     = 0,
    INTERACT_TAG_TEMPLATE         = 1,
    INTERACT_DOWNLOAD_TEMPLATE    = 2,
};

enum tag_type {
    REC_REASON_TEMPLATE             = 1,
    REC_TAG_TEMPLATE                = 2,
};

enum click_area_type {
    FULL_SCREEN = 0,
    PARTIAL_AREA = 1,
    FULL_SCREEN_WITH_CLICK_AREA = 2,
};

struct chapter_info_t {
    static const int MAX_CHAPTER_LEN = 256;
    char cno[MAX_CHAPTER_LEN];
    char chapter_title[MAX_CHAPTER_LEN];
    char fontsize[MAX_CHAPTER_LEN];
    char pagespeed[MAX_CHAPTER_LEN];
    uint32_t  fontsize_level;
    char novel_readBg[MAX_CHAPTER_LEN];
    uint32_t novel_brightLevel;
    char novel_lineSpace[MAX_CHAPTER_LEN];
    char novel_flipStyle[MAX_CHAPTER_LEN];
    char novel_sourceId[MAX_CHAPTER_LEN];
    uint32_t pv_again;
    uint32_t novel_duration;
    uint32_t rfmtype;
    char new_chapter_id[MAX_CHAPTER_LEN];
    void clear() {
        cno[0] = '\0';
        chapter_title[0] = '\0';
        fontsize[0] = '\0';
        pagespeed[0] = '\0';
        fontsize_level = 0;
        novel_readBg[0] = '\0';
        novel_brightLevel = 0;
        novel_lineSpace[0] = '\0';
        novel_flipStyle[0] = '\0';
        novel_sourceId[0] = '\0';
        pv_again = 0;
        novel_duration = 0;
        rfmtype = 0;
        new_chapter_id[0] = '\0';
    }
};

struct tieba_info_t {
    //add by lixingdong
    static const int MAX_FORUM_ID_LEN = 128;
    static const int MAX_FORUM_NAME_LEN = 512;
    static const int MAX_FORUM_DIR_LEN = 512;
    static const int MAX_FORUM_SECOND_DIR_LEN = 512;
    static const int MAX_PAGE_NAME_LEN = 64;
    static const int MAX_THREAD_TITLE_LEN = 1024;
    static const int MAX_IMEI_LEN = 1024;
    static const int MAX_IDFA_LEN = 1024;
    static const int MAX_SDK_VERSION_LEN = 128;
    static const int MAX_VERSION_LEN = 128;

    char forum_id[MAX_FORUM_ID_LEN];
    char forum_name[MAX_FORUM_NAME_LEN];
    char forum_dir[MAX_FORUM_DIR_LEN];
    char forum_second_dir[MAX_FORUM_SECOND_DIR_LEN];
    char page_name[MAX_PAGE_NAME_LEN];
    char thread_title[MAX_THREAD_TITLE_LEN];
    char imei[MAX_IMEI_LEN];
    char idfa[MAX_IDFA_LEN];
    char sdk_version[MAX_SDK_VERSION_LEN];
    char app_version[MAX_VERSION_LEN];
    void clear() {
        forum_id[0] = '\0';
        forum_name[0] = '\0';
        forum_dir[0] = '\0';
        forum_second_dir[0] = '\0';
        page_name[0] = '\0';
        thread_title[0] = '\0';
        imei[0] = '\0';
        idfa[0] = '\0';
        sdk_version[0] = '\0';
        app_version[0] = '\0';
    }
};
struct chargelog_field_t {
    static const int MAX_CHARGELOG_FIELD_LEN = 512;

    int valid;
    char wi[MAX_CHARGELOG_FIELD_LEN];
    char fn[MAX_CHARGELOG_FIELD_LEN];
    char ctk[MAX_CHARGELOG_FIELD_LEN];
    char tu[MAX_CHARGELOG_FIELD_LEN];
    char adclass[MAX_CHARGELOG_FIELD_LEN];
    char tm[MAX_CHARGELOG_FIELD_LEN];
    char acid[MAX_CHARGELOG_FIELD_LEN];
    char sdk_v[MAX_CHARGELOG_FIELD_LEN];
    char ssp[MAX_CHARGELOG_FIELD_LEN];
    char td[MAX_CHARGELOG_FIELD_LEN];
    char ch[MAX_CHARGELOG_FIELD_LEN];
    char nttp[MAX_CHARGELOG_FIELD_LEN];
    char app_sid[MAX_CHARGELOG_FIELD_LEN];
    char itm[MAX_CHARGELOG_FIELD_LEN];

    void operator= (chargelog_field_t &chargelog_field) {
        this->valid = chargelog_field.valid;
        snprintf(this->wi, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.wi);
        snprintf(this->fn, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.fn);
        snprintf(this->ctk, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.ctk);
        snprintf(this->tu, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.tu);
        snprintf(this->adclass, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.adclass);
        snprintf(this->tm, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.tm);
        snprintf(this->acid, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.acid);
        snprintf(this->sdk_v, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.sdk_v);
        snprintf(this->ssp, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.ssp);
        snprintf(this->td, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.td);
        snprintf(this->ch, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.ch);
        snprintf(this->nttp, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.nttp);
        snprintf(this->app_sid, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.app_sid);
        snprintf(this->itm, MAX_CHARGELOG_FIELD_LEN, "%s", chargelog_field.itm);
    }

    void clear() {
        valid = 0;
        wi[0] = '\0';
        fn[0] = '\0';
        ctk[0] = '\0';
        tu[0] = '\0';
        adclass[0] = '\0';
        tm[0] = '\0';
        acid[0] = '\0';
        sdk_v[0] = '\0';
        ssp[0] = '\0';
        td[0] = '\0';
        ch[0] = '\0';
        nttp[0] = '\0';
        app_sid[0] = '\0';
        itm[0] = '\0';
    }
};

enum tu_ignore_q_t {
    TU_IGNORE_FEEDANNQ   = 1,
    TU_IGNORE_FEEDWCONVQ = 2,
    TU_IGNORE_FEEDBESQ   = 4,
    TU_IGNORE_FEEDBESLQ   = 8,
    TU_IGNORE_FEEDDNNBESQ   = 16,
    TU_IGNORE_BESANNQ    = 32,
    TU_IGNORE_VIDEOFEEDCTRQ    = 64,
    TU_IGNORE_FEEDBESROIQ    = 128,
    TU_IGNORE_BESCTCVRUSERQ = 256,
    TU_IGNORE_BESSCVRANNQ = 1024,
};

enum ignore_feedas_module_t {
    TU_IGNORE_FEEDBESXBOX = 2,
    TU_IGNORE_UAS = 4,
    TU_IGNORE_USERCENTER = 8,
    TU_IGNORE_GOLDENGATE = 128,
    TU_IGNORE_USEREMBEDDING = 256,
    TU_IGNORE_SEARCHKEYWORD = 512,
    TU_IGNORE_REDIS = 1024,
    TU_IGNORE_QUERY = 2048,
    TU_IGNORE_FEEDPROXY = 8192,
    TU_IGNORE_ADREST = 16384,
    TU_IGNORE_STRATEGY = 32768,
    TU_IGNORE_POST = 65536,
    TU_IGNORE_RTA = 131072,
    TU_IGNORE_LITESEARCH = 262144,
    TU_IGNORE_PA_PRE_PROCESS = 1048576,
    TU_IGNORE_PA_ADREST_PROCESS = 2097152,
    TU_IGNORE_PA_POST_PROCESS = 4194304,
    TU_IGNORE_PA_BDRP_PROCESS = 8388608,
    IGNORE_FEEDAS_MODULE_COUNT = 33554432, // 在枚举中新增模块或下线模块，需要更新COUNT值
};

enum check_crowd_id_t
{
    LITE_INTENT_HAVE_EXLUDE_CROWDID = 1,
    LITE_INTENT_HAS_CUTOFF_CROWDID = 2,
    TO_PROXY_HAVE_EXLUDE_CROWDID = 4,
    TO_PROXY_HAS_CUTOFF_CROWDID = 8,
};

enum intent_level_t {
    INTENT_LEVEL_NORMAL = 0,
    INTENT_LEVEL_IGNORE_UAS = 1,
    INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE = 2,
};

enum tu_ignore_bs_trigger_t {
    TU_IGNORE_MATCH_TYPE_LBS = 2,
    TU_IGNORE_MATCH_TYPE_LOOKLIKE = 4,
    TU_IGNORE_MATCH_TYPE_SEARCH_KEYWORDS = 8,
};

enum feed_async_ad_t {
    NO_ASYNC_AD = 0,
    BOUNDLESS = 1,
    NEXT_REQ = 2,
};

enum bes_level_t {
    DEFAULT_BES_LEVEL = 0,
    AFD_IGNORE_TU = 1,
    FEEDAS_IGNORE_TU = 2,
    // PERFORMANCE_REQUIREMENT_TU = 3,
    LOW_BES_LEVEL = 4,
    MEDIUM_BES_LEVEL = 5,
    HIGH_BES_LEVEL = 6,
    UNKNOWNUSER_BES_LEVEL = 7,//未知用户信息的流量
    AFD_FIX_PACKS = 10,
    LITE_BES_LEVEL = 98,// lite bes adplus
    LITE_BES_BS_LEVEL = 99, // lite bes bs
};

// 将bes_level字段在配置中映射为高中低三个等级，用于分级预算控制
enum quality_level_t {
    LOW_QUALITY_LEVEL = 1,
    MEDIUM_QUALITY_LEVEL = 2,
    HIGH_QUALITY_LEVEL = 3,
};

// bcn字段统计cmatch在cmatch_list中的高中低质流量
enum bcn_budget_control_t {
    BCN_CMATCH_LIST1_LOW_QUALITY = 1,
    BCN_CMATCH_LIST1_MEDIUM_QUALITY = 2,
    BCN_CMATCH_LIST1_HIGH_QUALITY = 3,
    BCN_CMATCH_LIST2_LOW_QUALITY = 4,
    BCN_CMATCH_LIST2_MEDIUM_QUALITY = 5,
    BCN_CMATCH_LIST2_HIGH_QUALITY = 6,
};

enum bes_clk_conv_profile_day30_key_type {
    BES_CLK_CONV_TOTAL_PROFILE_DAY30 = 0,
    BES_CLK_CONV_CMATCH_PROFILE_DAY30 = 1,
    BES_CLK_CONV_USERID_PROFILE_DAY30 = 2,
    BES_CLK_CONV_IDEAID_PROFILE_DAY30 = 3,
    BES_CLK_CONV_TITLE_PROFILE_DAY30 = 4,
    BES_CLK_CONV_MTID_PROFILE_DAY30 = 5,
    BES_CLK_CONV_TU_PROFILE_DAY30 = 6,
    BES_CLK_CONV_CN_PROFILE_DAY30 = 7,
    BES_CLK_CONV_MEDIAID_PROFILE_DAY30 = 8,
    BES_CLK_CONV_MEDIACATEGORY_PROFILE_DAY30 = 9,
    BES_CLK_CONV_APPSID_PROFILE_DAY30 = 10,
    BES_CLK_CONV_TRANSTYPE_PROFILE_DAY30 = 11,
    BES_CLK_CONV_SUBJECT_PROFILE_DAY30 = 12,
    BES_CLK_CONV_MEGTRADE_PROFILE_DAY30 = 13,
};

enum bes_clk_conv_profile_day7_key_type {
    BES_CLK_CONV_TOTAL_PROFILE_DAY7 = 0,
    BES_CLK_CONV_CMATCH_PROFILE_DAY7 = 1,
    BES_CLK_CONV_USERID_PROFILE_DAY7 = 2,
    BES_CLK_CONV_IDEAID_PROFILE_DAY7 = 3,
    BES_CLK_CONV_TITLE_PROFILE_DAY7 = 4,
    BES_CLK_CONV_MTID_PROFILE_DAY7 = 5,
    BES_CLK_CONV_TU_PROFILE_DAY7 = 6,
    BES_CLK_CONV_CN_PROFILE_DAY7 = 7,
    BES_CLK_CONV_MEDIAID_PROFILE_DAY7 = 8,
    BES_CLK_CONV_MEDIACATEGORY_PROFILE_DAY7 = 9,
    BES_CLK_CONV_APPSID_PROFILE_DAY7 = 10,
    BES_CLK_CONV_TRANSTYPE_PROFILE_DAY7 = 11,
    BES_CLK_CONV_SUBJECT_PROFILE_DAY7 = 12,
    BES_CLK_CONV_MEGTRADE_PROFILE_DAY7 = 13,
};

enum flow_level_tag_t {
    FEED_ASYNC_AD_LEVEL = 1,
    HUICHUAN_LEVEL = 2,
    ENCOURAGE_LEVEL = 3,
    PAY_NOVEL_LEVEL = 4,
    XIAOCHENGXU_LEVEL = 5,
};

enum cache_id_type {
    USE_IDEAID = 1,
    USE_UNITID = 2,
};

// conv profile dict key type for bes roiq
enum bes_conv_profile_key_type {
    CMATCH_CVR = 0,
    TU_CVR = 1,
    USERID_CVR = 2,
    UNITID_CVR = 3,
    PLANID_CVR = 4,
    TRANSTYPE_CVR = 5,
    TRANS_ID_CVR = 6,
    TRADE2_CVR = 7,
    GT_SND_LEVEL_INTEREST_CVR = 8,
    GT_TRD_LEVEL_INTEREST_CVR = 9,
    CMATCH_CLK_CONV = 10,
    TU_CLK_CONV = 11,
    USERID_CLK_CONV = 12,
    UNITID_CLK_CONV = 13,
    PLANID_CLK_CONV = 14,
    TRANSTYPE_CLK_CONV = 15,
    TRANS_ID_CLK_CONV = 16,
    TRADE2_CLK_CONV = 17,
    GT_SND_LEVEL_INTEREST_CLK_CONV = 18,
    GT_TRD_LEVEL_INTEREST_CLK_CONV = 19,
};

enum bes_is_in_feature_key_type {
    ACTIVE_APPLIST_3DAY = 0,
    ACTIVE_APPLIST_7DAY = 1,
    ACTIVE_APPLIST_15DAY = 2,
    ACTIVE_APPLIST_30DAY = 3,
    ACTIVE_APPLIST_90DAY = 4,
    ACTIVE_IS_IN_TYPE1 = 5,
    ACTIVE_IS_IN_TYPE2 = 6,
    PROFILE_IS_IN_TYPE1 = 7,
    PROFILE_IS_IN_TYPE2 = 8,
};

enum accelerate_coldboost_type {
    ACCELERATE_COLDBOOST_NONE = 0,
    ACCELERATE_COLDBOOST_NO_BUCKET = 1,
    ACCELERATE_COLDBOOST_BUCKET = 2,
};

enum bucket_type_info {
    ADCPM_BUCKET_TYPE = 1,
    ROIQ_BUCKET_TYPE = 2,
};

struct bes_cache_package {
    bool req_succ;
    bool multi_tu;
    std::vector<std::string> cache_res_str;
    std::vector<uint32_t> cache_res_size;

    void clear() {
        req_succ = false;
        multi_tu = false;
        cache_res_str.clear();
        cache_res_size.clear();
    }
};

struct bes_strategy_tag_t {
    bool is_bes_level_req;
    bool is_flow_level_req;
    bool is_unknown_user_level_req;
    uint32_t bes_level;
    uint32_t lite_bes_level;
    uint32_t original_bes_level;
    uint32_t trans_bes_level;
    uint32_t flow_level_tag;
    uint32_t ignore_feedas_module;
    uint32_t ignore_proxy_module;
    uint32_t ignore_downstream;
    uint32_t strategy_gid;
    uint32_t ignore_bs_trigger;
    uint32_t quality_level;
    std::map<std::string, uint32_t> module_timeout_map;
    uint32_t trochi_index;
    bes_cache_package cache_package;

    void Clear() {
        is_bes_level_req = false;
        is_flow_level_req = false;
        is_unknown_user_level_req = false;
        bes_level = 0;
        lite_bes_level = 0;
        original_bes_level = 0;
        trans_bes_level = 0;
        flow_level_tag = 0;
        ignore_feedas_module = 0;
        ignore_proxy_module = 0;
        ignore_downstream = 0;
        strategy_gid = 0;
        ignore_bs_trigger = 0;
        quality_level = 0;
        module_timeout_map.clear();
        trochi_index = 0;
        cache_package.clear();
    }

    bsl::string print_module_timeout() {
        bsl::string module_timeout_str;
        std::map<std::string, uint32_t>::iterator it = module_timeout_map.begin();
        for (; it != module_timeout_map.end(); ++it) {
            char temp_buff[FEEDAS_LINE_SIZE];
            temp_buff[0] = '\0';
            snprintf(temp_buff, FEEDAS_LINE_SIZE, "%s:%u,", it->first.c_str(), it->second);
            module_timeout_str.appendf("%s", temp_buff);
        }
        return module_timeout_str;
    }

    uint32_t find_module_timeout(const std::string& module_name) const {
        std::map<std::string, uint32_t>::const_iterator it = module_timeout_map.find(module_name);
        if (it != module_timeout_map.end()) {
            return it->second;
        }
        return 0;
    }

};

struct news_attention_item {
    char item[FEED_MAX_QUERY_LEN];
    uint32_t weight;
    news_attention_item() {
        item[0] = '\0';
        weight  = 0;
    }
};

struct bes_rtprofile_item {
    bes_rtprofile_item(){
        clear();
    }
    void clear(){
        id = "";
        show_num = 0;
        click_num = 0;
    }
    std::string id;
    int show_num;
    int click_num;
};

struct bes_winq_feature_item {
    bes_winq_feature_item(){
        clear();
    }
    void clear(){
        feasign.clear();
        weight = 0.0;
    }

    std::vector<uint64_t> feasign;
    float weight;
};

struct tracer_pv_key {
    tracer_pv_key() {
        clear();
    }
    void clear() {
        src_id = 0;
        match_type = 0;
        advlist_type = 0;
    }
    uint32_t src_id;
    uint32_t match_type;
    uint32_t advlist_type;
};

enum tag_id_type {
    ADV_FILTER = 1,
    Q_VALUE = 2,
    FEATURE = 3,
    DISTRIBUTION = 4,
    AVG = 5,
};

struct adv_mri_key {
    adv_mri_key(uint32_t tag_id) {
        clear();
        _tag_id = tag_id;
    }
    adv_mri_key(uint32_t tag_id, uint32_t bid_type, uint32_t bstype, uint32_t mining_type): 
             _bid_type(bid_type), _bstype(bstype), _mining_type(mining_type), _tag_id(tag_id) {};
    
    void clear() {
        _bstype = MRI_DEFAULT_UNSET;
        _mining_type = MRI_DEFAULT_UNSET;
        _bid_type = MRI_DEFAULT_UNSET;
    }
    uint32_t _bstype;
    uint32_t _mining_type;
    uint32_t _bid_type;
    uint32_t _tag_id;
};

struct mt_style_info {
    mt_style_info() {
        clear();
    }

    void clear() {
        mt_id = "";
        width = 0;
        height = 0;
    }

    std::string mt_id;
    uint32_t width;
    uint32_t height;
};

struct program_idea_compete_info_t {
    program_idea_compete_info_t() {
        clear();
    }

    void clear() {
        idea_id = 0;
        mt_id = 0;
        program_title_id = 0;
        program_video_id = 0;
        program_pic_id.clear();
        is_win = 0;
    }

    uint64_t idea_id;
    uint32_t mt_id;
    uint64_t program_title_id;
    uint64_t program_video_id;
    std::vector<uint64_t> program_pic_id;
    uint32_t is_win;
};

struct caid_version_group_t {
    caid_version_group_t() {
        clear();
    }
    void clear() {
        version.clear();
        caid.clear();
    }
    void debug_print() {
        CDEBUG_LOG("caid_version_group_t version[%s], caid[%s]", version.c_str(), caid.c_str());
    }
    std::string version;
    std::string caid;
};

struct caid_company_group_t {
    caid_company_group_t() {
        clear();
    }
    void clear() {
        vendor.clear();
        generateTime.clear();
        caid_version_group_vec.clear();
    }
    void debug_print() {
        CDEBUG_LOG("caid_company_group_t vendor[%s], generateTime[%s] caid_version_group_vec size[%d]",
                vendor.c_str(), generateTime.c_str(), caid_version_group_vec.size());
        for (int i = 0; i < caid_version_group_vec.size(); ++i)  {
            caid_version_group_vec[i].debug_print();
        }    
    }
    std::string vendor;
    std::string generateTime;
    std::vector<caid_version_group_t> caid_version_group_vec;
};

struct huawei_kw_item_t {
    huawei_kw_item_t() {
        clear();
    }

    void clear() {
        type = 0;
        kw = "";
    }

    uint32_t type;
    std::string kw;
};

struct huawei_search_info_t {
    huawei_search_info_t() {
        clear();
    }

    void clear() {
        qry = "";
        chnl = "";
        relevance.clear();
        kws.clear();
    }

    void emplace_back_kws(uint32_t type, std::string kw) {
        huawei_kw_item_t kw_item;
        kw_item.type = type;
        kw_item.kw = kw;
        kws.emplace_back(kw_item);
    }

    std::string qry;
    std::string chnl;
    std::vector<uint32_t> relevance;
    std::vector<huawei_kw_item_t> kws;
};

struct aspreq_data_t {

// === 数据成员区域 ===  来自asp的数据请添加到此，勿直接放到TD中

    float wepvq;
    uint32_t qid[2];
    uint64_t qid_64;
    char* search_id;
    char adx_request_id[NORMAL_BUFFER_LEN];
    char flow_tag[16];
    uint16_t query_source;
    char original_query[FEED_MAX_QUERY_LEN];
    char befor_minning_original_query[FEED_MAX_QUERY_LEN];
    char extend_query[FEED_MAX_QUERY_LEN];
    uint32_t user_ip;
    char user_ip_str[INET_ADDRSTRLEN];
    uint8_t user_ipv6[IPV6_BYTE_NUM];
    char user_ipv6_str[INET6_ADDRSTRLEN];
    int region_idx[2];
    uint32_t ipdx_ip;
    char template_name[NORMAL_BUFFER_LEN];
    char charge_name[NORMAL_BUFFER_LEN];
    uint16_t page_no;
    char baidu_id[FEED_BAIDU_ID_LEN];

    bool is_close_personal_mode;
    char close_personal_mode[NORMAL_BUFFER_LEN];
    uint64_t passport_user_id;
    int src_num;
    int src_id[MAX_SRC_NUM];
    std::vector<int> place_id_list; // 上游请求广告位id列表

    // iqiyi video data
    uint64_t iqiyi_album_id;
    uint64_t iqiyi_channel_id;
    uint64_t iqiyi_video_len;
    
    std::unordered_map<uint64_t, uint64_t> uid2ts;
    std::unordered_map<uint64_t, uint64_t> room2ts;

    int req_num[MAX_SRC_NUM];
    int deny_src[MAX_SRC_NUM];
    std::map<int, std::string> src_to_placeid;
    int cmatch[MAX_SRC_NUM];
    int ctr_cmatch[MAX_SRC_NUM];
    int roiq_cmatch[MAX_SRC_NUM];
    int eshow_convq_cmatch[MAX_SRC_NUM];
    chargelog_field_t chargelog[MAX_SRC_NUM];
    bool is_inner;
    char req_print[USER_AGENT_SIZE];
    char refer[REFERER_SIZE];
    uint32_t original_query_sign[2];
    char router_tag[MAX_ROUTER_TAG_LEN];
    // 上游router的ip
    char router_ip[32];
    char eid[MAX_EXPID_LEN];
    // 由于 tianlu 对于 eid 有16个长度的截断限制，导致上面的 eid 有缺失，因此AFD 新增透传字段 new_eid 用来表示全量的 eid，防止下游使用时出现问题
    char new_eid[MAX_EXPID_LEN];
    bsl::string gr_sid_list; // 用于存储gr侧下发的全量实验列表
    int rstag;
    uint64_t request_time;
    std::string shown_info;
    std::string user_dislike_ad;
    
    std::vector<std::string> crowd_package_ids; // 人群包列表
    uint32_t crowd_package_status; // 标识本次流量是否命中人群包,1表示命中,2为未命中
    std::vector<std::pair<float, std::string> > app_info; // 媒体建议投放app列表,pair组成<score, id>
    char category_first[NORMAL_BUFFER_LEN]; // oppo一级行业
    char category_second[NORMAL_BUFFER_LEN]; // oppo二级行业
    std::unordered_set<std::string> pkg_whitelist; // 包名白名单
    std::unordered_set<std::string> pkg_blacklist; // 包名黑名单
    std::unordered_set<uint32_t> trade_whitelist; // 行业白名单
    std::unordered_set<uint32_t> trade_blacklist; // 行业黑名单
    std::unordered_set<uint64_t> ideaid_blacklist; // 创意黑名单
    std::unordered_set<std::string> huawei_search_info_pkg_whitelist;
    std::vector<std::string> pkg_whitelist_pos; // 有序包名白名单
    huawei_search_info_t huawei_search_info;

    std::vector<std::pair<std::string, float> > increase_ratios; // 媒体建议报价系数上抬ratio,pair组成<pkg_info, ratio>
    
    uint32_t competitor; // 竞品平台穿山甲=1、百青藤=2、优量汇=3、快手=4、其他=5
    uint32_t comp_price; // 竞品广告出价,单位分，单阶=price，多阶/bidding=ecpm
    uint32_t comp_bidmod; // 竞品广告竞价模式 单阶 = 0，多阶 = 1，c2sbidding = 2，其他ADX = 3 
    std::string comp_brand_name; // 竞品广告brand name
    std::string comp_title; // 竞品广告title
    std::string comp_desc; // 竞品广告desc

    //add by lixingdong,不要忘记clear
    char adapt_pic_width[NORMAL_BUFFER_LEN];
    char adapt_pic_height[NORMAL_BUFFER_LEN];

    // for baijiahao
    char article_nid[NORMAL_BUFFER_LEN];
    char article_update_time[NORMAL_BUFFER_LEN];
    char article_title[NORMAL_BUFFER_LEN];
    
    //触发545阅后推橱窗的点击广告信息
    char clicked_adv_title[FEED_MAX_QUERY_LEN];

    char mob_cuid[USER_AGENT_SIZE]; //asp传递过来的加密的cuid

    char mob_ecrypted_cuid[USER_AGENT_SIZE]; //解密后的cuid
    uint32_t os_id;
    uint32_t pt_id;
    char app_trade1[NORMAL_BUFFER_LEN];
    char app_trade2[NORMAL_BUFFER_LEN];
    char site_trade[NORMAL_BUFFER_LEN];
    uint32_t media_cate1;
    uint32_t media_cate2;
    char vertical_search[NORMAL_BUFFER_LEN]; //汇川游戏中间页query的游戏分类以及分析主题
    char encoded_gps[USER_AGENT_SIZE];
    char decoded_gps[USER_AGENT_SIZE];
    int32_t mob_pbt;
    uint32_t nettype;
    char caid_json[MAX_ADV_JSON_LEN];
    char aaid_json[MAX_ADV_JSON_LEN];
    std::vector<caid_company_group_t> caid_company_group; //包含aaid和caid
    char encoded_ua[USER_AGENT_SIZE];//encoded ua
    char mob_ua[USER_AGENT_SIZE];//decoded ua
    char encoded_ua_new[USER_AGENT_SIZE];
    char framework_ver[NORMAL_BUFFER_LEN];//小程序框架包版本
    char swan_game_ver[NORMAL_BUFFER_LEN];//小游戏框架包版本
    std::string sdk_ver;//手百sdk版本，从encoded_ua_new里正则匹配取的
    char location[NORMAL_BUFFER_LEN];//location from afd
    char dislike_no_dsp[NORMAL_BUFFER_LEN];
    char dislike_info_go_personalized[NORMAL_BUFFER_LEN];
    im::trans_data::GeneralTransData general_trans_data;
    bsl::hashmap<bsl::string, std::vector<im::trans_data::Pair> > general_trans_list_map;
    bsl::hashmap<bsl::string, bsl::string> general_trans_value_map;
    tieba_info_t tieba_info;
    chapter_info_t chapter_info;
    chargelog_field_t chargelog_field;
    bes_strategy_tag_t bes_stra;
    uint32_t browser_id;
    char ui_url[MAX_UI_URL];
    char mob_uid[MAX_REQ_PRINT_LEN];
    char browser_version[MAX_REQ_PRINT_LEN];
    uint32_t mob_speed;
    uint32_t phone_id;
    char phone_num[MAX_REQ_PRINT_LEN];
    char os_version[MAX_REQ_PRINT_LEN];
    // 设备型号-机型
    char mobile_model[MAX_REQ_PRINT_LEN];
    // 设备运营商
    char operator_type[MAX_REQ_PRINT_LEN];
    // gps
    uint32_t wgpstag;
    char mob_coordinate[MAX_REQ_PRINT_LEN];
    char mob_addr[MAX_REQ_PRINT_LEN];
    uint64_t mob_gps_timestamp;
    // user divice mac
    char mac[MAX_DEVICE_MAC_LEN];
    char mac_md5[NORMAL_BUFFER_LEN];
    char mac_nocolon_md5[NORMAL_BUFFER_LEN];
    // 安卓设备oaid, 用以逐步代替imei
    char oaid[MAX_DEVICE_MAC_LEN]; 
    char oaid_md5[NORMAL_BUFFER_LEN];

    // bes adapt honor oaid
    char oaid_r[MAX_DEVICE_MAC_LEN]; 
    char oaid_r_md5[NORMAL_BUFFER_LEN];

    // 无冒号的mac地址
    std::string mac_nocolon;
    // app 探测
    uint64_t iad_id;
    // gr logid
    uint64_t logid;
    uint64_t passport_user_id_ums;
    uint64_t last_logid; // 异步请求下发的同步请求logid
    uint64_t last_cpm; // 异步请求下发的同步请求待替换广告的cpm
    char session_id[NORMAL_BUFFER_LEN]; // session开始时间，毫秒级别的时间戳
    char session_refresh[NORMAL_BUFFER_LEN]; // session内部的刷次信息
    char last_refresh_time[NORMAL_BUFFER_LEN]; // 上一刷的请求时间
    char immersive_play_type[NORMAL_BUFFER_LEN]; // 沉浸式类型
    char device_charac[NORMAL_BUFFER_LEN]; // 设备特征
    char scroll_trace[MAX_DEVICE_SCROLL_TRACE_LEN]; // 划屏特征
    char afd_log_id[NORMAL_BUFFER_LEN];//afd自身的logid

    std::string iad_applist;
    std::string is_power_saving;
    std::string cur_power;
    std::string is_power_charging;
    std::string is_link_earphone;
    std::string is_music_playing;
    std::string is_night_mode;

    std::string tot_scroll_num;
    char scroll_avg_v[NORMAL_BUFFER_LEN];
    char scroll_max_v[NORMAL_BUFFER_LEN];
    char scroll_min_v[NORMAL_BUFFER_LEN];
    char scroll_avg_gap[NORMAL_BUFFER_LEN];
    char scroll_max_gap[NORMAL_BUFFER_LEN];
    char scroll_min_gap[NORMAL_BUFFER_LEN];
    char scroll_down_num[NORMAL_BUFFER_LEN];
    char scroll_up_num[NORMAL_BUFFER_LEN];

    // src数据源判定
    bool is_app_req;
    bool is_wap_req;
    bool is_feed_vc;
    bool is_eplay_callback_dedup_src; // 需要进行播放归因请求去重的数据源
    bool is_shoubai_mt_profile_req;
    bool is_bes_profile_req;
    bool is_video_profile_req;
    bool set_eplayq_if_needed;   //仅当需要eplayq的广告和srcid才进行eplayq的赋值
    bool is_shoubai_external_session_req;
    bool is_tieba_profile_req;
    bool is_tieba_title_individuation;
    bool is_tieba_have_original_query;
    bool is_tieba_long_title_replace;
    bool is_noval_profile;
    bool is_bes_novel_profile;
    bool is_translate_tag;
    bool is_zhidao_page_ori_query;
    bool is_pc_raw_data_item;
    bool is_video_aiqiyi;
    bool is_bes_ei_query;
    bool is_intentservice_idm;
    bool is_need_forum_name;
    bool is_force_video_profile;
    bool is_asplog_session_fp_req_additional;
    bool is_no_kaiwu_req;
    bool is_no_upin_req;
    bool is_pa_req;
    bool is_bs_req;
    bool is_uas_req;
    bool is_ums_req;
    bool is_detail_page_title_branch_req;
    bool is_shoubai_mt_req;
    bool is_usercenter_req; // 判断流量是否走usercenter
    bool is_xiaochengxu_have_original_query;
    bool is_recommendforu_have_original_query;
    bool is_xiaochengxu_req;
    bool is_hudongye_req;
    bool is_eplay_convq_req;
    uint32_t upin_plugin_id;
    uint32_t kaiwu_client_id;
    std::string kaiwu_sdk_version;
    uint32_t pa_flow_type;
    uint32_t pa_feature_from_kaiwu4nad;
    uint32_t as_truncate_num;
    uint32_t kaiwu_read_timeout;
    uint32_t feedproxy_read_timeout;
    uint32_t feedproxy_hedge_timeout;
    uint32_t usercenter_read_timeout;
    uint32_t goldengate_rpc_usec;
    uint32_t intentservice_read_timeout;
    //GD 流量类型
    uint32_t gd_flow_type;

    // need del start
    bool is_feed_shoubai;
    bool is_feed_wap;
    bool is_feed_shoubai_pb; //手百详情页
    bool is_feed_shoubai_shipin_pb;
    bool is_feed_app_tieba_frs;
    bool is_feed_app_tieba_pb;
    bool is_feed_wap_tieba_frs;
    bool is_feed_wap_tieba_pb;
    bool is_feed_pc_tieba_frs;
    bool is_feed_pc_tieba_pb;
    bool is_feed_app_tieba_home;
    bool is_feed_wap_tieba_req;
    bool is_feed_app_tieba_req;
    bool is_feed_pc_tieba_req;
    bool is_feed_wise_tuji;
    bool is_feed_app_huichuan;
    bool is_feed_wap_huichuan;

    bool ad_auto_play;
    bool ad_enable_cpv;
    // 下发feedproxy,定义在feedproxy接口
    uint32_t ignore_module;
    bool is_in_tu_whitelist;
    // need del end

    std::string client_idfa;
    //shoubai 经纬度
    float shoubai_longitude;
    float shoubai_latitude;
    cm::Geo_Coordinate_Standard coordinate_type;

    //deeplink信息
    //android包名
    char app_pkg_name[NORMAL_BUFFER_LEN];
    //android版本号
    char android_version[NORMAL_BUFFER_LEN];
    //android id
    char android_id[NORMAL_BUFFER_LEN];
    //标记android_id的加密方式。0:不加密，1:SHA1，2:MD5
    char android_id_encrypt_type[NORMAL_BUFFER_LEN];
    //android id md5
    char android_id_md5[NORMAL_BUFFER_LEN];
    //android id encode
    char android_id_encode[NORMAL_BUFFER_LEN];
    //ios手百版本号
    char app_version[NORMAL_BUFFER_LEN];
    //手百回传的idfa，ios为idfa，android为imei
    char device_id[NORMAL_BUFFER_LEN];
    char device_id2[NORMAL_BUFFER_LEN];
    uint32_t media_support_ability;
    std::string sdk_version;

    // 媒体app版本号
    char app_ver[NORMAL_BUFFER_LEN];

    //标记device_id的加密方式。0:不加密，1:SHA1，2:MD5
    char device_id_encrypt_type[NORMAL_BUFFER_LEN];
    //device_id使用的类型：1：imei。2：oaid，3：其他
    uint32_t device_id_type;

    //标记device_id是否使用oaid
    char device_id_is_use_oaid[NORMAL_BUFFER_LEN];

    //媒体安装包id md5
    char app_identifier_md5[NORMAL_BUFFER_LEN];

    char bundle_id[NORMAL_BUFFER_LEN];

    //idfa,imei,imei_md5不区分贴吧手百流量
    char idfa[MAX_CLIENT_IDFA_LEN];
    char imei[MAX_CLIENT_IDFA_LEN];
    char imei_md5[NORMAL_BUFFER_LEN];
    
    char is_add_anti_ck[NORMAL_BUFFER_LEN]; //判断计费串是否追加ck

    // 渠道ID
    char cp_id[NORMAL_BUFFER_LEN];
    // 广告位ID
    char place_id[NORMAL_BUFFER_LEN];
    // 频道ID
    char channel_id[NORMAL_BUFFER_LEN]; 
    // media_ID refers to tu
    uint64_t media_id; 

    char acct[NORMAL_BUFFER_LEN];
    char dc_cuid[NORMAL_BUFFER_LEN];
    char dc_req_pkg[NORMAL_BUFFER_LEN];
    char dev_tp[NORMAL_BUFFER_LEN];
    char sn[NORMAL_BUFFER_LEN];
    char prod[NORMAL_BUFFER_LEN];
    char os_id_bes[NORMAL_BUFFER_LEN];
    //huawei supid
    char supid[NORMAL_BUFFER_LEN];
    char sensitive_package[NORMAL_SENSITIVE_PACKAGE_LEN];//敏感词词包
    char beid[NORMAL_BEID_LEN];//获取同广告位不同来源的实时计费数据,例如beid=111111
    char location_type[NORMAL_LOCATION_TYPE_LEN];//值0表示gps定位，1表示ip定位
    // adx 透传给feedas的数据
    adx_trans_data::InternalMultiBidRequest adx_trans_req;
    feed::feedas::style_optimization_request::StyleCandidates style_candidates;
    std::vector<std::string> style_optimizaiton_template_pic_vec;
    std::vector<std::string> style_optimizaiton_template_video_vec;
    std::vector<uint32_t> style_optimizaiton_template_type_total_vec;
    char thread_title[FEED_MAX_QUERY_LEN];//资讯标题
    char forum_dir[FEED_MAX_QUERY_LEN];//一级目录
    char forum_second_dir[FEED_MAX_QUERY_LEN];//二级目录
    char adx_jifang[NORMAL_ADX_JIFANG_LEN];//获取adx的机房信息 比如0:others 1:yc 2:tc
    uint32_t itc_limit_miniapp; // 0表示没有被赋值
    float epvq; // 上游afd计算的曝光率模型q值
    int32_t epvq_level; // 上游计算epvq分级
    int32_t spamq_level; // 反作弊预估

    std::set<int32_t> adx_trade_blacklist; // 发布商不允许的广告行业
    std::set<std::string> adx_apk_blacklist; // 媒体禁止投放的app包名
    
    std::vector<int32_t> bes_media_group_list; // media type from bes
    std::vector<int32_t> bes_scene_group_list; // scene type from bes

    //闪投内容页信息
    uint64_t article_id;
    uint64_t author_id;
    std::vector<uint64_t> pa_product_list;
    std::vector<std::string> float_blue_word_list;

    //用户的刷新状态和刷新次数、刷新的 feed 个数
    char refresh_state[NORMAL_BUFFER_LEN];
    char refresh_count[NORMAL_BUFFER_LEN];
    char refresh_req_num[NORMAL_BUFFER_LEN];
    char session_refresh_num[NORMAL_BUFFER_LEN];
    //用户的刷新吸顶状态(是否吸顶)
    bool refresh_ceiling_state;
    //是否为新用户
    uint32_t is_new_user; // 0 非新用户 1新用户 2用户状态未知
    //是否为异步请求
    uint32_t is_feed_async_ad; // 1是异步请求, 2是阅后推异步请求
    uint32_t high_quality_async_pv_level; // 0是重量级检索1是轻量级检索
    //情景识别
    uint32_t motion_scene;//当前的状态（上述背景中描述的状态）
    uint64_t motion_ts;//上次场景识别的时间（由于无法做到实时更新，这个状态是按频率更新的，且不能阻塞）
    std::string motion_model_ver;//当前模型版本号，模型设计为支持在线更新，必须支持版本号，方便整体评估新旧模型的优劣
    uint32_t first_click_time; //用户第一次点击资讯时间，用于判断用户生命周期
    uint32_t feed_active_day; //用户历史活跃天数
    
    // crowd_tags
    std::map<uint32_t, int> adx_crowd_tags_info;

    // mt whitelist
    std::vector<uint32_t> mt_whitelist;

    // query trade list
    std::vector<uint32_t> query_trade_list;
    
    // mt filter new
    std::vector<std::string> mt_filter_list_new;

    //mt whitelist new
    std::vector<std::string> mt_whitelist_new;

    // ssp protection setting
    std::vector<uint32_t> ssp_setting_list;
    
    // iad list
    std::vector<uint64_t> iad_ex_list;
    std::string iad_ex_effective;
    
    //ronghe mid page multi querys
    std::vector<std::string> ronghe_multi_query_list;
   
    // mt style new with mulit size
    std::vector<mt_style_info> mt_group_list;
    // risk trade id list
    std::vector<uint32_t> risk_trade_id_list;

    //user_recent_active_date
    std::vector<uint32_t> feed_last_active_time;

    std::vector<uint64_t> bid_layer_info;
    float divide_ratio;
    uint64_t expected_min_cpm;
    uint32_t enable_expected_cpm;

    uint32_t enable_bidding_adcpm;
    float bidding_adcpm_ratio;

    uint32_t realtime_control_label;
    uint32_t realtime_mt_comp_bid;

    //pv win ratio
    double pre_pv_win_ratio;
    int pv_win_ratio_state;

    char content_title[FEED_MAX_QUERY_LEN];
    char news_category[FEED_MAX_QUERY_LEN];
    char news_sub_category[FEED_MAX_QUERY_LEN];
    char news_attention[FEEDAS_NEWS_ATTENTION_LEN];
    std::vector<news_attention_item> news_attention_list;

    char video_title[FEED_MAX_QUERY_LEN];
    char video_first_level_trade[FEED_MAX_QUERY_LEN];
    char video_second_level_trade[FEED_MAX_QUERY_LEN];
    char video_vid[NORMAL_BUFFER_LEN];
    char video_time_length[NORMAL_BUFFER_LEN];
    char video_tag[NORMAL_BUFFER_LEN];
    std::vector<news_attention_item> video_tag_list;

    char news_category_tag[FEED_MAX_QUERY_LEN];
    char news_category_id[FEED_MAX_QUERY_LEN];

    char bes_arti_title[FEED_MAX_QUERY_LEN];
    char bes_arti_category[FEED_MAX_QUERY_LEN];
    char bes_arti_label[FEED_MAX_QUERY_LEN];
    char bes_arti_id[FEED_MAX_QUERY_LEN];
    char bes_arti_author_id[FEED_MAX_QUERY_LEN];
    char bes_arti_source[FEED_MAX_QUERY_LEN];
    char bes_arti_ctnts_l1[FEED_MAX_QUERY_LEN];
    char bes_arti_ctnts_l2[FEED_MAX_QUERY_LEN];
    uint64_t bes_arti_chptr_num;
    uint32_t bes_arti_series_stat; // 0：连载，1:已完结，9:未知（未下发）
    uint32_t user_info_gender; // 0：unknown，1：MALE，2:FEMALE 已在afd-bes落日志
    char user_info_fav_book[FEED_MAX_QUERY_LEN]; // 已在afd-bes落日志

    std::string aigc_style;
    
    //是否需要打漏斗日志
    int32_t need_funnel_info;
    //是否需要打印simulation日志
    int32_t need_simulation_info;
    //是否需要跳过抽样，强制命中请求的simulation日志
    int32_t need_all_simulation_info;

    //是否要打印auto diagnose 日志
    int32_t need_auto_diagnose_info;
    
    int32_t is_force_video_cuid;

    // add by hubinfeng fix asq cur_time,refer 不一致
    char new_cur_time[NORMAL_BUFFER_LEN];
    char ns_refer[REFERER_SIZE];
    
    //屏幕宽度高度
    int32_t screen_width;
    int32_t screen_height;
    bsl::string screen_width_height;

    // add by hubinfeng encourage video
    uint32_t screen_direction;
    char android_imei_md5[NORMAL_BUFFER_LEN];
    char ios_idfa_md5[NORMAL_BUFFER_LEN];
    uint32_t max_video_duration;
    uint32_t video_file_size;

    uint32_t imei_src_type;
    uint32_t oaid_src_type;
    uint32_t idfa_src_type;
    uint32_t cuid_src_type;
    uint32_t deviceid_src_type;

    // huichuan 激励视频非bes流量用
    char tu[NORMAL_BUFFER_LEN];
    // huichuan
    char sdk_v[NORMAL_BUFFER_LEN];
    // 激励视频非bes流量用
    char app_sid[NORMAL_BUFFER_LEN];

    uint32_t bes_device_type;

    // 激励视频中接受百度阅读传递的小说属性字段，add by hengleike
    char reward_video_baiduyuedu_news_attention[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_news_category[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_news_sub_category[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_title[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_nid[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_author_name[NORMAL_BUFFER_LEN];
    char reward_video_baiduyuedu_author_id[NORMAL_BUFFER_LEN]; 

    //url通配符替换信息
    bsl::hashmap<std::string, std::string> aspreq_url_wildcard_map;

    // raw_sid from [afd] to aspreq_data.general_trans_data.trans_info_list
    char raw_sid[NORMAL_BUFFER_LEN];

    // bes_pic_width from [afd] aspreq_data.general_trans_data.trans_info_list
    char bes_pic_width[NORMAL_BUFFER_LEN];
    // bes_pic_height from [afd] aspreq_data.general_trans_data.trans_info_list
    char bes_pic_height[NORMAL_BUFFER_LEN];
    // min_cpm from [afd] aspreq_data.general_trans_data.trans_info_list
    uint64_t min_cpm;
    uint64_t media_min_cpm; // 描述媒体adcpm门槛
    uint64_t strategy_min_cpm; // 描述策略调整后的adcpm门槛
    //视频样式NA端串行计费标识
    uint32_t video_lp_charge_flag;
    uint32_t bes_media_level;
    // 手百极速版标志,为1则为手百极速版
    uint32_t baidulite;
    // 闪投deeplink唤起参数，为0,1024...
    int32_t action_type;

    // 是否请求 gd，1表示请求，0表示不请求，由上游 aop 平台控制
    uint32_t go_gd;
    // gd订单频控信息
    char gd_order_freq[FEEDAS_MAX_LINE_SIZE];
    // gd 行业频控信息
    char gd_trade_freq[NORMAL_BUFFER_LEN];
    // gd 扩展信息
    char gd_ext_info[FEEDAS_MAX_LINE_SIZE];
    // feed_upload_list
    char feed_upload_list[FEED_UPLOAD_LIST_MAX_LEN];
    // feed_upload_list_async
    char feed_upload_list_async[FEED_UPLOAD_LIST_MAX_LEN];
    // feed_upload_news_id
    bsl::string feed_upload_news_id;
    // feed_upload_title
    bsl::string feed_upload_title;
    // feed_upload_category
    bsl::string feed_upload_category;
    // feed_upload_category_2
    bsl::string feed_upload_category_2;
    // feed_upload_src
    bsl::string feed_upload_src;
    // feed_upload_author_id
    bsl::string feed_upload_author_id;
    // feed_upload_tag
    bsl::string feed_upload_tag;
    // feed_upload_clk
    bsl::string feed_upload_clk;
    // feed_upload_news_mt
    bsl::string feed_upload_news_mt;
    // feed_upload_show_ts
    bsl::string feed_upload_show_ts;
    // feed_upload_clk_ts
    bsl::string feed_upload_clk_ts;
    // feed_upload_refresh_count
    bsl::string feed_upload_refresh_count;
    // 记录异步请求替换的广告信息
    char last_adv_info[NORMAL_BUFFER_LEN];
    // 小程序流量入口场景
    uint64_t scene;

    // 二级行业屏蔽名单
    std::vector<uint32_t> trade2_block_list;

    // news_show_clk
    bsl::string news_show_clk;
    // news_type_show_clk
    bsl::string news_type_show_clk;
    // news_cate_show_clk
    bsl::string news_cate_show_clk;
    // news_subcate_show_clk
    bsl::string news_subcate_show_clk;
    // news_type_clked
    bsl::string news_type_clked;
    // news_cate_clked
    bsl::string news_cate_clked;
    // news_subcate_clked
    bsl::string news_subcate_clked;

    // async_news_show_clk
    bsl::string async_news_show_clk;
    // async_news_type_show_clk
    bsl::string async_news_type_show_clk;
    // async_news_cate_show_clk
    bsl::string async_news_cate_show_clk;
    // async_news_subcate_show_clk
    bsl::string async_news_subcate_show_clk;
    // async_news_type_clked
    bsl::string async_news_type_clked;
    // async_news_cate_clked
    bsl::string async_news_cate_clked;
    // async_news_subcate_clked
    bsl::string async_news_subcate_clked;
    // async_news_click_len_in_current_refresh_count
    uint32_t async_news_click_len;

    // 是否根据src_id设置矫正ctrq
    uint32_t is_set_ctrq_src_id_adjust;
    // 是否根据androidid生成补充cuid
    uint32_t is_add_cuid;

    uint32_t budget_bucket_id; //本次pv所属的预算实验框架桶id,0代表大盘组,1代表实验组,2代表对照组
    uint32_t budget_id;        //本次pv所属的预算实验框架桶id映射,8001:大盘组;8002:实验组;8003:对照组
    int64_t mri_trace_tag; //鹰眼打点标记
    // 从feedas配置src_info中读取的product_type
    int32_t as_product_type;
    int32_t video_cdn_product_type;
    int32_t is_mingshi_src_id;
    //adx dmp_info
    uint32_t adx_edu;
    std::vector<uint64_t> adx_ei_query;
    //小程序page_content_fea
    uint64_t sp_page_id;
    uint64_t sp_app_id;
    std::string sp_title;
    std::string sp_tags;
    std::string sp_url;
    std::string sp_category;
    std::string sp_sub_category;
    uint32_t sp_category_id;
    uint32_t sp_sub_category_id;
    std::string sp_web_url;
    std::string sp_wd_title;
    std::string sp_description;
    std::string sp_keywords;
    //小游戏宿主id
    uint64_t mini_app_hostid;
    std::string mini_name;
    //用户实时搜索词
    char bdapp_query[FEEDAS_LINE_SIZE];
    //小说单章价格
    uint64_t chapter_price;
    // 程序化创意基于竞胜能力的退场组合物料集合
    std::map<uint64_t, program_idea_compete_info_t> program_idea_compete_quit_map;

    // 阅后推异步pv广告混排信息
    // 异步ad的原位次rank
    int feed_async_rank; 
    // 异步ad的原positionstep 
    int feed_async_position_step; 
    // 异步ad距前一条广告的距离（非正值）
    int feed_async_pos_min_val;
    // 异步ad距下一条广告的距离（非负值）
    int feed_async_pos_max_val;
    // 异步ad上下文自然资讯newsid信息<相对位置，newsid>
    std::map<int, std::string> feed_async_pos_newid_map;
    // 异步ad上下文自然资讯layout信息<相对位置，layout>
    std::map<int, std::string> feed_async_pos_layout_map;

    // 主列表页上次pv最后一条广告后的自然资讯条数
    int feed_prev_fc;
    bool is_request_lite_kaiwu;

    // 首屏广告露出高度
    char content_area_height[NORMAL_BUFFER_LEN];

    // 付费调起用户
    char is_external_invoke[NORMAL_BUFFER_LEN];

    // 用户侧用户分类(沉默用户、敏感用户等)
    int feed_gr_user_type;
    // 用户侧允许的（列表页首屏）广告最高展现楼层
    int feed_gr_highest_allow_pos;
    // 用户侧是否允许pv内展现广告标识
    int feed_gr_allow_ads_flag;

    // 上一次pv自然资讯的总浏览时长
    double usa_browsing_time_last_pv;
    // 本次session内自然资讯的总浏览时长（截止至上次pv）
    double usa_browsing_time_session;
    // 视频物料是否自动播放
    bool is_video_autoplay;
    // bes场景划分区分厂商小说等
    uint32_t bes_scene;
    // tieba 上一刷帖子id
    std::vector<std::string> tieba_context_tid;
    // tieba上一刷帖子名
    std::vector<std::string> tieba_context_title;
    // tieba 上一刷吧名
    std::vector<std::string> tieba_context_fname;
    // tieba 上一刷摘要
    std::vector<std::string> tieba_context_abstract;
    // tieba 上一刷作者id
    std::vector<std::string> tieba_context_authorid;
    // tieba 上一刷视频时长
    std::vector<std::string> tieba_context_video_duration;

    // 好看沉浸式判断
    bool is_chenjin;

    // 小程序广告首次打开时间
    char xiaochengxu_ad_fst_clk_t[NORMAL_BUFFER_LEN];
    
    // 中间页流量的fenlei字段中的vn字段
    std::string huichuan_vn;
    // 中间页流量的fenlei字段中解析出的字段
    std::string fenlei_ssp2;
    std::string fenlei_ttp;
    std::string luranker_s;
    std::string fenlei_lus;
    std::string fenlei_lust;
    std::string fenlei_luct;
    std::string fenlei_tdid;
    std::string fenlei_appsid;
    std::string fenlei_sce;
    std::string fenlei_sg;

    char xpd_querycate[NORMAL_BUFFER_LEN];
    
    // 719 历史广告曝光信息
    std::string history_ad_infos;
    // 719 两次pv之间视频资讯信息
    std::string video_context;
    // 上下文视频资讯播放状态
    int32_t nid_qibo;
    std::string progress_all_pos_list;
    std::string progress_max_pos_list;
    std::string play_ratio_all_pos_list;
    std::string play_ratio_max_pos_list;
    std::string liked_pos_list;
    std::string finished_pos_dur_list;
    std::string replay_pos_dur_list;
    // 719 短视频和小视频入口的区分字段
    std::string entry_video_type;
    
    // 好看调起来源: 0（默认）1（push）2（H5）3（剪切板）4（设置页）
    uint32_t scheme_from;
    std::string osbranch;
    std::string submatrix;
    std::string user_activity_level;

    // 好看新用户标识 server下发字段：0否 1是
    uint32_t is_haokan_new_user;

    // openscreen material_id 网盘开屏第二次请求的资源id
    char openscreen_material_id[MAX_OPENSCREEN_UKEY_LEN];
    std::vector<std::string> openscreen_material_list;
    bool is_openscreen_src;
    bool is_rewardvideoid_black_src;

    uint32_t topview_eshow; // topview 曝光标记
    bool is_topview_placeid;

    // cache_aware
    std::vector<uint64_t> fea_sign_list_query;
    float cache_aware_weight_sum_query;

    // comp_level_aware
    std::vector<uint64_t> fea_sign_list_query_new;
    std::vector<std::string> ctrq_cal_comp_level_vec;
    std::vector<float> ctrq_cal_comp_level_weight_vec;

    // winq_aware
    std::map<uint32_t, bes_winq_feature_item> bes_winq_feature_item_map;

    // bes realtime feature expand
    std::map<std::string, bes_rtprofile_item > exposedcmatch2records;
    std::map<std::string, bes_rtprofile_item > exposedtu2records;
    std::map<std::string, bes_rtprofile_item > exposedappsid2records;
    std::map<std::string, bes_rtprofile_item > exposeduserid2records;
    std::map<std::string, bes_rtprofile_item > exposedtitle_sign2records;
    std::map<std::string, bes_rtprofile_item > exposedbrand_sign2records;
    std::map<std::string, bes_rtprofile_item > exposedideaid2records;
    std::map<std::string, bes_rtprofile_item > exposedmt_id2records;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_cmatch;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_tu;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_appsid;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_userid;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_ideaid;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_title;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_brand;
    std::vector<const bes_rtprofile_item * > bes_realtime_expand_info_mt;

    // xiutan applist appid
    std::set<uint64_t> iad_applist_appid;
    std::set<uint64_t> iad_applist_appid_all;
    std::unordered_set<uint64_t> ios_iad_effective_appid_set;
    std::map<std::string, std::vector<uint64_t>> getui_applist_info_isin_feature;
    std::map<std::string, std::map<std::string, std::string>> bes_profile_id_clknum;
    std::map<std::string, std::string> bes_profile_id_clklist;
    // cur_bes_profile
    std::map<std::string, std::map<std::string, std::string>> bes_profile_id_show_clk; 
    
    // fc app info
    uint64_t fc_app_req_type;
    std::string fc_app_req_key;
    std::string fc_app_rcm_type;

    /****** BES-原始设备id ******/
    char raw_imei[NORMAL_BUFFER_LEN];
    char raw_imei_md5[NORMAL_BUFFER_LEN];

    char raw_oaid[NORMAL_BUFFER_LEN];
    char raw_oaid_md5[NORMAL_BUFFER_LEN];

    char raw_idfa[NORMAL_BUFFER_LEN];
    char raw_idfa_md5[NORMAL_BUFFER_LEN];

    /****** BES-原始设备id ******/

    // afd 透传pass_through相关字段
    uint32_t is_nar_switch;

    // 设备ID穿透：包含device_id、oaid、imei、imei2、idfa、caid、cuid、baidu_id等id及其来源（透传/IDM）,加密类型（明文/MD5/SHA1）。
    // 字段内容只可使用和透传，请勿轻易修改！！！
    feed::BesDeviceIdInfo bes_device_id_info;

    //add content fields
    int access_pattern;
    int lock_screen;
    int flow_from;

    // 媒体回传字段:包含七猫回传时长、MTJ设备信息等字段
    uint64_t qmtimeonce;
    uint64_t qmtimeday;
    uint64_t datime;
    uint64_t astime;

    // competition data
    uint32_t compet_dsp;
    uint64_t compet_ecpm;
    uint32_t compet_log;
    uint32_t compet_cnt;
    uint32_t compet_type;
    uint32_t compet_status;
    uint32_t compet_second_cpm;
    std::string compet_brand;
    std::string compet_title;

    // bidding专项扶持
    float ori_fc_ratio;     // 原分成系数(BES透传解析)
    uint32_t ee_fc_label;   // 分成标签(BES透传解析)
    float ee_ratio; // 修正后分成系数(BES透传解析)

    // 联盟下载链路+竞品下载数据
    std::vector<std::string> mobads_info_vec;
    std::vector<std::string> compet_info_vec;

    std::vector<pursuit_mobads_info_t> pursuit_mobads_vec;
    std::vector<pursuit_compet_info_t> pursuit_compet_vec;

    //激励图集-图集数目标识
    uint32_t template_ad_num;
    bool is_contain_video;
    bool encourage_pics_return_pics;

    // 意图内部唯一标识
    std::string udwid;

    std::string union_flow_type;

    std::string sug_bid_price;
    
    sonar::interface::Context sonar_context;

    // 平台合并前 besas 平台
    std::string ori_platform;
    
    // 广告流控相关字段
    std::map<uint64_t, uint64_t> dynamic_quota;
// ========  千万不要忘记clear ============
    void clear() {
        is_request_lite_kaiwu = false;
        wepvq = -1.0f;
        qid[0] = 0;
        qid[1] = 0;
        qid_64 = 0;
        search_id = NULL;
        adx_request_id[0] = 0;
        flow_tag[0] = 0;
        query_source = 0;
        original_query[0] = 0;
        befor_minning_original_query[0] = 0;
        extend_query[0] = 0;
        user_ip = 0;
        user_ip_str[0] = 0;
        memset(user_ipv6, 0, sizeof(user_ipv6));
        user_ipv6_str[0] = 0;
        ipdx_ip = 0;
        region_idx[0] = 0;
        region_idx[1] = 0;
        is_close_personal_mode = false;
        close_personal_mode[0] = 0;
        template_name[0] = 0;
        charge_name[0] = 0;
        page_no = 0;
        baidu_id[0] = 0;
        beid[0] = 0;
        location_type[0] = 0;
        thread_title[0] = 0;
        forum_dir[0] = 0;
        forum_second_dir[0] = 0;
        sensitive_package[0] = 0;
        adx_jifang[0] = 0;
        itc_limit_miniapp = 0;
        epvq = -1.0f;
        epvq_level = -1;
        spamq_level = -1;
        passport_user_id = 0;
        src_num = 0;
        is_inner = false;
        req_print[0] = '-';
        refer[0] = '-';

        snprintf(req_print, USER_AGENT_SIZE, "%s", "-");
        snprintf(refer, REFERER_SIZE, "%s", "-");

        original_query_sign[0] = 0;
        original_query_sign[1] = 0;
        router_tag[0] = 0;
        router_ip[0] = '\0';
        eid[0] = 0;
        new_eid[0] = 0;
        gr_sid_list.clear();
        rstag = 0;
        request_time = 0;
        shown_info.clear();
        user_dislike_ad.clear();
        app_info.clear();
        crowd_package_status = 0;
        crowd_package_ids.clear();
        category_first[0] = '\0';
        category_second[0] = '\0';
        pkg_whitelist.clear();
        pkg_blacklist.clear();
        trade_whitelist.clear();
        trade_blacklist.clear();
        ideaid_blacklist.clear();
        huawei_search_info_pkg_whitelist.clear();
        huawei_search_info.clear();
        pkg_whitelist_pos.clear();
        increase_ratios.clear();

        competitor = 0;
        comp_price = 0;
        comp_bidmod = 0;
        comp_brand_name.clear();
        comp_title.clear();
        comp_desc.clear();

        // iqiyi video data
        iqiyi_album_id = 0;
        iqiyi_channel_id = 0;
        iqiyi_video_len = 0;

        uid2ts.clear();
        room2ts.clear();

        // bes media and scene data
        bes_media_group_list.clear();
        bes_scene_group_list.clear();

        //add by lixingdong
        mob_cuid[0] = 0;
        mob_ecrypted_cuid[0] = 0;
        os_id = 0;
        pt_id = 0;
        app_trade1[0] = 0;
        app_trade2[0] = 0;
        site_trade[0] = 0;
        media_cate1 = 0;
        media_cate2 = 0;
        vertical_search[0] = 0;
        adapt_pic_width[0] = 0;
        adapt_pic_height[0] = 0;
        article_nid[0] = 0;
        article_update_time[0] = 0;
        article_title[0] = 0;
        clicked_adv_title[0] = 0;
        encoded_gps[0] = 0;
        decoded_gps[0] = 0;
        mob_pbt = -1;
        nettype = 0;
        PROTOBUF_CLEAR(im::trans_data::GeneralTransData, general_trans_data);
        general_trans_list_map.clear();
        general_trans_value_map.clear();
        tieba_info.clear();
        chapter_info.clear();
        chargelog_field.clear();
        bes_stra.Clear();
        PROTOBUF_CLEAR(adx_trans_data::InternalMultiBidRequest, adx_trans_req);
        PROTOBUF_CLEAR(feed::feedas::style_optimization_request::StyleCandidates, style_candidates);
        style_optimizaiton_template_pic_vec.clear();
        style_optimizaiton_template_video_vec.clear();
        style_optimizaiton_template_type_total_vec.clear();
        adx_trade_blacklist.clear();
        adx_apk_blacklist.clear();
        caid_json[0] = 0;
        aaid_json[0] = 0;
        caid_company_group.clear();
        encoded_ua[0] = 0;
        mob_ua[0] = 0;
        encoded_ua_new[0] = 0;
        framework_ver[0] = 0;
        swan_game_ver[0] = 0;
        sdk_ver.clear();
        location[0] = 0;
        dislike_no_dsp[0] = 0;
        dislike_info_go_personalized[0] = 0;
        browser_id = 0;
        ui_url[0] = 0;
        mob_uid[0] = 0;
        browser_version[0] = 0;
        mob_speed = 0;
        phone_id = 0;
        phone_num[0] = 0;
        os_version[0] = 0;
        wgpstag = 0;        
        media_support_ability = 0;
        mob_coordinate[0] = 0;
        mob_addr[0] = 0;
        mob_gps_timestamp = 0;
        mobile_model[0] = 0;
        operator_type[0] = 0;
        iad_id = 0;
        logid = 0;
        passport_user_id_ums = 0;
        last_logid = 0;
        last_cpm = 0;
        session_id[0] = 0;
        session_refresh[0] = 0;
        last_refresh_time[0] = 0;
        immersive_play_type[0] = 0;
        device_charac[0] = 0;
        scroll_trace[0] = 0;
        afd_log_id[0] = 0;

        iad_applist = "-"; 
        is_power_saving.clear();
        cur_power.clear();
        is_power_charging.clear();
        is_link_earphone.clear();
        is_music_playing.clear();
        is_night_mode.clear();

        tot_scroll_num.clear();
        scroll_avg_v[0] = 0;
        scroll_max_v[0] = 0;
        scroll_min_v[0] = 0;
        scroll_avg_gap[0] = 0;
        scroll_max_gap[0] = 0;
        scroll_min_gap[0] = 0;
        scroll_down_num[0] = 0;
        scroll_up_num[0] = 0;

        xpd_querycate[0] = 0;
        is_app_req = false;
        is_wap_req = false;
        is_feed_vc = false;
        is_eplay_callback_dedup_src = false;
        is_shoubai_mt_profile_req = false;
        is_bes_profile_req = false;
        is_video_profile_req = false;
        set_eplayq_if_needed = false;
        is_shoubai_external_session_req = false;
        is_tieba_profile_req = false;
        is_tieba_title_individuation = false;
        is_tieba_have_original_query = false;
        is_tieba_long_title_replace = false;
        is_noval_profile = false;
        is_bes_novel_profile = false;
        is_translate_tag = false;
        is_zhidao_page_ori_query = false;
        is_pc_raw_data_item = false;
        is_video_aiqiyi = false;
        is_bes_ei_query = false;
        is_intentservice_idm = false;
        is_need_forum_name = false;
        is_force_video_profile = false;
        is_asplog_session_fp_req_additional = false;
        is_xiaochengxu_have_original_query = false;
        is_recommendforu_have_original_query = false;
        is_xiaochengxu_req = false;
        is_hudongye_req = false;
        is_no_kaiwu_req = false;
        is_no_upin_req = false;
        is_pa_req = false;
        is_bs_req = true;
        is_uas_req = true;
        is_ums_req = false;
        is_detail_page_title_branch_req = false;
        is_shoubai_mt_req = false;
        is_usercenter_req = false;  // 默认都不走，只有白名单走
        is_eplay_convq_req = false;
        upin_plugin_id = 0;
        kaiwu_client_id = 0;
        kaiwu_sdk_version.clear();
        pa_flow_type = 0;
        pa_feature_from_kaiwu4nad = 0;
        as_truncate_num = 0;
        kaiwu_read_timeout = 0;
        feedproxy_read_timeout = 0;
        feedproxy_hedge_timeout = 0;
        usercenter_read_timeout = 0;
        intentservice_read_timeout = 0;
        goldengate_rpc_usec = 0;
        gd_flow_type = 0;

        // need del start
        is_feed_shoubai = false;
        is_feed_wap = false;
        is_feed_shoubai_pb = false;
        is_feed_shoubai_shipin_pb = false;
        is_feed_wise_tuji = false;
        is_feed_app_huichuan = false;
        is_feed_wap_huichuan = false;
        is_feed_app_tieba_frs = false;
        ad_enable_cpv = false;
        ad_auto_play = false;
        is_feed_app_tieba_pb = false;
        is_feed_wap_tieba_frs = false;
        is_feed_wap_tieba_pb = false;
        is_feed_pc_tieba_frs = false;
        is_feed_pc_tieba_pb = false;
        is_feed_wap_tieba_req = false;
        is_feed_app_tieba_req = false;
        is_feed_pc_tieba_req = false;
        is_feed_app_tieba_home = false;
        
        ignore_module = 0;
        is_in_tu_whitelist = true;
        // need del end

        for (int i = 0; i < MAX_SRC_NUM; ++i) {
            src_id[i] = 0;
            req_num[i] = 0;
            deny_src[i] = 0;
            cmatch[i] = 0;
            ctr_cmatch[i] = 0;
            roiq_cmatch[i] = 0;
            eshow_convq_cmatch[i] = 0;
            chargelog[i].clear();
        }
        src_to_placeid.clear();
        place_id_list.clear();
        client_idfa.clear();
        mt_filter_list_new.clear();
        mt_whitelist.clear();
        adx_crowd_tags_info.clear();
        query_trade_list.clear();
        mt_whitelist_new.clear();
        ssp_setting_list.clear();
        iad_ex_list.clear();
        iad_ex_effective.clear();
        ronghe_multi_query_list.clear();
        mt_group_list.clear();
        risk_trade_id_list.clear();
        bid_layer_info.clear();
        feed_last_active_time.clear();
        fc_app_req_type = 0;
        fc_app_req_key.clear();
        fc_app_rcm_type.clear();
        compet_brand.clear();
        compet_title.clear();

        divide_ratio = 0.0;
        expected_min_cpm = 0;
        enable_expected_cpm = 0;
        shoubai_longitude = 0;
        shoubai_latitude = 0;
        coordinate_type = cm::Geo_Coordinate_Standard_WGS_84;

        enable_bidding_adcpm = 0;
        bidding_adcpm_ratio = 1.0;

        realtime_control_label = 0;
        realtime_mt_comp_bid = 0;

        app_pkg_name[0] = 0;
        android_version[0] = 0;
        app_version[0] = 0;
        device_id[0] = 0;
        device_id2[0] = 0;
        device_id_encrypt_type[0] = 0;
        device_id_is_use_oaid[0] = 0;
        app_identifier_md5[0] = 0;
        bundle_id[0] = 0;
        device_id_type = 0;
        android_id[0] = 0;
        android_id_encrypt_type[0] = 0;
        android_id_md5[0] = 0;
        android_id_encode[0] = 0;

        app_ver[0] = 0;

        acct[0] = 0;
        dc_cuid[0] = 0;
        dc_req_pkg[0] = 0;
        dev_tp[0] = 0;
        sn[0] = 0;
        prod[0] = 0;
        os_id_bes[0] = 0;
        supid[0] = 0;

        article_id = 0;
        author_id = 0;
        pa_product_list.clear();
        float_blue_word_list.clear();

        idfa[0] = 0;
        imei[0] = 0;
        imei_md5[0] = 0;

        mac[0] = 0;
        mac_md5[0] = 0;
        mac_nocolon.clear();
        mac_nocolon_md5[0] = 0;

        oaid[0] = 0;
        oaid_md5[0] = 0;

        oaid_r[0] = 0;
        oaid_r_md5[0] = 0;

        is_add_anti_ck[0] = 0;
        
        cp_id[0] = 0;
        place_id[0] = 0;
        channel_id[0] = 0;
        media_id = 0;

        refresh_state[0] = 0;
        refresh_count[0] = 0;
        refresh_req_num[0] = 0;
        session_refresh_num[0] = 0;
        
        refresh_ceiling_state = false;

        is_new_user = 2;
        is_feed_async_ad = 0;
        high_quality_async_pv_level = 0;// 0 high quality,1 low quality
        motion_scene = 0;
        motion_ts = 0;
        motion_model_ver.clear();
        first_click_time = 0;
        feed_active_day = 0;

        pre_pv_win_ratio = 0;
        pv_win_ratio_state = 0;

        content_title[0] = 0;
        news_category[0] = 0;
        news_sub_category[0] = 0;
        news_attention[0] = 0;
        news_attention_list.clear();

        video_title[0] = 0;
        video_first_level_trade[0] = 0;
        video_second_level_trade[0] = 0;
        video_vid[0] = 0;
        video_time_length[0] = 0;
        video_tag[0] = 0;
        video_tag_list.clear();
        aspreq_url_wildcard_map.clear();

        news_category_tag[0] = 0;
        news_category_id[0] = 0;

        bes_arti_title[0] = 0;
        bes_arti_category[0] = 0;
        bes_arti_label[0] = 0;
        bes_arti_id[0] = 0;
        bes_arti_author_id[0] = 0;
        bes_arti_source[0] = 0; 
        bes_arti_ctnts_l1[0] = 0;
        bes_arti_ctnts_l2[0] = 0;
        bes_arti_chptr_num = 0;
        bes_arti_series_stat = 9;
        user_info_gender = 0;
        user_info_fav_book[0] = 0;
        
        aigc_style.clear();
       
        need_funnel_info = 0;
        need_simulation_info = 0;
        need_all_simulation_info = 0;
        need_auto_diagnose_info = 0;
        
        is_force_video_cuid = 0;

        new_cur_time[0] = 0;
        ns_refer[0] = '-';
        ns_refer[1] = '\0';
        
        screen_width = 0;
        screen_height = 0;
        screen_width_height.clear();

        // raw_sid from [afd] to aspreq_data.general_trans_data.trans_info_list
        raw_sid[0] = 0;

        // 0:verical 1:horizontal 2:unknown
        screen_direction = 2;
        android_imei_md5[0] = 0;
        ios_idfa_md5[0] = 0;
        // 激励视频视频时长
        max_video_duration = 0;
        // 激励视频视频文件大小
        video_file_size = 0;
        imei_src_type = 0;
        oaid_src_type = 0;
        idfa_src_type = 0;
        cuid_src_type = 0;
        deviceid_src_type = 0;

        tu[0] = 0;
        sdk_v[0] = 0;
        app_sid[0] = 0;
        
        bes_device_type = 0;

        // 激励视频中接受百度阅读传递的小说属性字段，add by hengleike
        reward_video_baiduyuedu_news_attention[0] = 0;
        reward_video_baiduyuedu_news_category[0] = 0;
        reward_video_baiduyuedu_news_sub_category[0] = 0;
        reward_video_baiduyuedu_title[0] = 0;
        reward_video_baiduyuedu_nid[0] = 0;
        reward_video_baiduyuedu_author_name[0] = 0;
        reward_video_baiduyuedu_author_id[0] = 0;

        bes_pic_height[0] = 0;
        bes_pic_width[0] = 0;
        min_cpm = 0;
        media_min_cpm = 0;
        strategy_min_cpm = 0;
        video_lp_charge_flag = 0;
        bes_media_level = 0;
        baidulite = 0;
        action_type = 0;

        go_gd = 0;
        gd_order_freq[0] = 0;
        gd_trade_freq[0] = 0;
        gd_ext_info[0] = 0;
        feed_upload_list[0] = 0;
        feed_upload_list_async[0] = 0;
        feed_upload_news_id.clear();
        feed_upload_title.clear();
        feed_upload_category.clear();
        feed_upload_category_2.clear();
        feed_upload_src.clear();
        feed_upload_author_id.clear();
        feed_upload_tag.clear();
        feed_upload_clk.clear();
        feed_upload_news_mt.clear();
        feed_upload_show_ts.clear();
        feed_upload_clk_ts.clear();
        feed_upload_refresh_count.clear();
        last_adv_info[0] = 0;
        news_show_clk.clear();
        news_type_show_clk.clear();
        news_cate_show_clk.clear();
        news_subcate_show_clk.clear();
        news_type_clked.clear();
        news_cate_clked.clear();
        news_subcate_clked.clear();
        async_news_show_clk.clear();
        async_news_type_show_clk.clear();
        async_news_cate_show_clk.clear();
        async_news_subcate_show_clk.clear();
        async_news_type_clked.clear();
        async_news_cate_clked.clear();
        async_news_subcate_clked.clear();
        async_news_click_len = 0;
        sdk_version.clear();

        is_set_ctrq_src_id_adjust = 0;

        scene = 0;
        trade2_block_list.clear();
        is_add_cuid = 0;
        budget_bucket_id = 0;
        budget_id = 8001;
        mri_trace_tag = -1;
        as_product_type = 0;
        video_cdn_product_type = 100;//for default
        is_mingshi_src_id = 0;
        adx_edu = 0;
        adx_ei_query.clear();
        sp_page_id = 0;
        sp_app_id = 0;
        sp_title.clear();
        sp_tags.clear();
        sp_url.clear();
        sp_category.clear();
        sp_sub_category.clear();
        mini_name.clear();
        sp_category_id = 0;
        sp_sub_category_id = 0;
        sp_web_url.clear();
        sp_wd_title.clear();
        sp_description.clear();
        sp_keywords.clear();
        mini_app_hostid = 0;
        bdapp_query[0] = 0;
        chapter_price = 0;
        feed_async_rank = 0;
        feed_async_position_step = 0;
        feed_async_pos_min_val = 99999;
        feed_async_pos_max_val = -99999;
        feed_async_pos_newid_map.clear();
        feed_async_pos_layout_map.clear();
        feed_prev_fc = -1;
        feed_gr_user_type = -1;
        feed_gr_allow_ads_flag = -1;
        feed_gr_highest_allow_pos = -1;
        usa_browsing_time_last_pv = 0.0;
        usa_browsing_time_session = 0.0;
        program_idea_compete_quit_map.clear();
        is_video_autoplay = false;
        bes_scene = 0;
        tieba_context_tid.clear();
        tieba_context_title.clear();
        tieba_context_fname.clear();
        tieba_context_abstract.clear();
        tieba_context_authorid.clear();
        tieba_context_video_duration.clear();
        xiaochengxu_ad_fst_clk_t[0] = 0;
        huichuan_vn.clear();
        fenlei_ssp2.clear();
        fenlei_ttp.clear();
        luranker_s.clear();
        fenlei_lus.clear();
        fenlei_lust.clear();
        fenlei_luct.clear();
        fenlei_tdid.clear();
        fenlei_appsid.clear();
        fenlei_sce.clear();
        fenlei_sg.clear();
        is_chenjin = false;
        history_ad_infos.clear();
        video_context.clear();
        entry_video_type.clear();
        nid_qibo = -1;
        progress_all_pos_list.clear();
        progress_max_pos_list.clear();
        play_ratio_all_pos_list.clear();
        play_ratio_max_pos_list.clear();
        liked_pos_list.clear();
        finished_pos_dur_list.clear();
        replay_pos_dur_list.clear();
        scheme_from = 0;
        is_haokan_new_user = 0;
        osbranch.clear();
        submatrix.clear();
        user_activity_level.clear();
        openscreen_material_id[0] = '\0';
        openscreen_material_list.clear();
        is_openscreen_src = false;
        is_rewardvideoid_black_src = false;
        topview_eshow = 0;
        is_topview_placeid = false;
        fea_sign_list_query.clear();
        cache_aware_weight_sum_query = 0.0;
        fea_sign_list_query_new.clear();
        ctrq_cal_comp_level_vec.clear();
        ctrq_cal_comp_level_weight_vec.clear();
        bes_winq_feature_item_map.clear();
        exposedcmatch2records.clear();
        exposedtu2records.clear();
        exposedappsid2records.clear();
        exposeduserid2records.clear();
        exposedideaid2records.clear();
        exposedtitle_sign2records.clear();
        exposedbrand_sign2records.clear();
        exposedmt_id2records.clear();
        bes_realtime_expand_info_cmatch.clear();
        bes_realtime_expand_info_tu.clear();
        bes_realtime_expand_info_appsid.clear();
        bes_realtime_expand_info_userid.clear();
        bes_realtime_expand_info_ideaid.clear();
        bes_realtime_expand_info_title.clear();
        bes_realtime_expand_info_brand.clear();
        bes_realtime_expand_info_mt.clear();

        iad_applist_appid_all.clear();
        iad_applist_appid.clear();
        ios_iad_effective_appid_set.clear();
        getui_applist_info_isin_feature.clear();
        bes_profile_id_clknum.clear();
        bes_profile_id_clklist.clear();
        content_area_height[0] = 0;
        is_external_invoke[0] = 0;
        bes_profile_id_show_clk.clear();
       
        /****** BES-原始设备id ******/
        raw_imei[0] = 0;
        raw_imei_md5[0] = 0;
        
        raw_oaid[0] = 0;
        raw_oaid_md5[0] = 0;
        
        raw_idfa[0] = 0;
        raw_idfa_md5[0] = 0;

        /****** BES-原始设备id ******/

        is_nar_switch = 0;

        PROTOBUF_CLEAR(feed::BesDeviceIdInfo, bes_device_id_info);
        
        // content fields?
        access_pattern = 4;
        lock_screen = -1;
        flow_from = 0;

        // 媒体回传字段
        qmtimeonce = 0;
        qmtimeday = 0;
        datime = 0;
        astime = 0;

        compet_dsp = 65535;
        compet_ecpm = 0;
        compet_log = 0;
        compet_cnt = 0;
        compet_type = 65535;
        compet_status = 65535;
        compet_second_cpm = 0;

        ori_fc_ratio = 0.0;
        ee_fc_label = 0;
        ee_ratio = 0.0;

        mobads_info_vec.clear();
        compet_info_vec.clear();

        pursuit_mobads_vec.clear();
        pursuit_compet_vec.clear();

        // 激励图集-图集数目
        template_ad_num = 0;
        is_contain_video = false;
        encourage_pics_return_pics = false;

        PROTOBUF_CLEAR(sonar::interface::Context, sonar_context);

        udwid.clear();
        union_flow_type.clear();
        sug_bid_price.clear();
        ori_platform.clear();
        dynamic_quota.clear();
    }

    void print() const {
        CDEBUG_LOG("qid[%u][%u], qid_64[%lu], search_id[%s], flow_tag[%s], query_source[%u],"
                "original_query[%s], befor_minning_original_query[%s], extend_query[%s],"
                "user_ip[%u], region_idx[%d][%d], is_close_personal_mode[%d], close_personal_mode[%s], "
                "template_name[%s], charge_name[%s],"
                "page_no[%u], baidu_id[%s], passport[%lu], is_inner[%d], req_print[%s], refer[%s],"
                "original_query_sign[%u][%u],"
                "router_tag[%s], new_eid[%s], rstag[%d], shown_info[%s],user_dislike_ad[%s],"
                "mob_cuid[%s], mob_ecrypted_cuid[%s], os_id[%u],"
                "pt_id[%u], encoded_gps[%s], decoded_gps[%s], mob_pbt[%d], nettype[%u], "
                "is_feed_shoubai[%d], is_feed_wap[%d], "
                "caid_json[%s], encoded_ua[%s], mob_ua[%s], browser_id[%u], ui_url[%s], "
                "is_feed_shoubai_pb[%d], is_shoubai_mt_profile_req[%d], is_shoubai_external_session_req[%d],"
                "mob_speed[%u], shoubai_longitude[%f], shoubai_latitude[%f], "
                "coordinate_type[%d], "
                "app_pkg_name[%s], android_version[%s], app_version[%s], is_feed_pc_tieba_req[%d], "
                "device_id[%s], is_feed_shoubai_shipin_pb[%d], "
                "is_feed_app_tieba_home[%d], is_feed_wise_tuji[%d], is_feed_app_huichuan[%d], "
                "is_feed_wap_huichuan[%d], "
                "ad_enable_cpv[%d], "
                "ad_auto_play[%d], "
                "ignore_module[%u], is_in_tu_whitelist[%d], "
                "cp_id[%s], place_id[%s], channel_id[%s], "
                "android_id[%s], "
                "adapt_pic_width[%s], adapt_pic_height[%s],"
                "article_id[%lu], author_id[%lu],"
                "acct[%s], dc_cuid[%s], dc_req_pkg[%s], dev_tp[%s], sn[%s], prod[%s], os_id_bes[%s], app_trade1[%s],"
                "app_trade2[%s],site_trade[%s],screen_width[%d], screen_height[%d], "
                "raw_sid[%s], bes_pic_height[%s],bes_pic_width[%s], video_lp_charge_flag[%d],"
                "bes_media_level[%u], min_cpm[%lu],"
                "baidulite[%u], scene[%lu]"
                "action_type[%d], article_nid[%s], article_update_time[%s], article_title[%s], go_gd[%d],"
                "encoded_ua_new[%s], location[%s], dislike_no_dsp[%s], dislike_info_go_personalized[%s], "
                "is_bes_profile_req[%d], clicked_adv_title[%s],"
                "device_id2[%s],"
                "openscreen_material_id[%s], ipdx_ip[%u]",
                qid[0], qid[1], qid_64, search_id, flow_tag, query_source,
                original_query, befor_minning_original_query, extend_query,
                user_ip, region_idx[0], region_idx[1], is_close_personal_mode, close_personal_mode,
                template_name, charge_name,
                page_no, baidu_id, passport_user_id, is_inner, req_print, refer,
                original_query_sign[0], original_query_sign[1],
                router_tag, new_eid, rstag, shown_info.c_str(), user_dislike_ad.c_str(),
                mob_cuid, mob_ecrypted_cuid, os_id, pt_id,
                encoded_gps, decoded_gps, mob_pbt, nettype,
                is_feed_shoubai, is_feed_wap,
                caid_json, encoded_ua, mob_ua, browser_id, ui_url,
                is_feed_shoubai_pb, is_shoubai_mt_profile_req, is_shoubai_external_session_req,
                mob_speed, shoubai_longitude, shoubai_latitude,
                coordinate_type,
                app_pkg_name, android_version, app_version, is_feed_pc_tieba_req,
                device_id, is_feed_shoubai_shipin_pb,
                is_feed_app_tieba_home, is_feed_wise_tuji, is_feed_app_huichuan,
                is_feed_wap_huichuan,
                ad_enable_cpv, ad_auto_play, ignore_module, is_in_tu_whitelist,
                cp_id, place_id, channel_id,
                android_id,
                adapt_pic_width, adapt_pic_height,
                article_id, author_id,
                acct, dc_cuid, dc_req_pkg, dev_tp, sn, prod, os_id_bes, app_trade1,app_trade2,site_trade,
                screen_width, screen_height,
                raw_sid,
                bes_pic_height, bes_pic_width, video_lp_charge_flag, bes_media_level,
                min_cpm, baidulite, scene, action_type, article_nid, article_update_time, article_title, go_gd,
                encoded_ua_new, location, dislike_no_dsp, dislike_info_go_personalized, 
                is_bes_profile_req, clicked_adv_title, device_id2,
                openscreen_material_id, ipdx_ip);

        CDEBUG_LOG("is_app_req[%d],is_wap_req[%d],"
                "is_shoubai_mt_profile_req[%d],is_shoubai_external_session_req[%d],"
                "is_tieba_profile_req[%d],"
                "is_asplog_session_fp_req_additional[%d]"
                "is_no_kaiwu_req[%d], is_pa_req[%d], is_shoubai_mt_req[%d], is_fenrun[1],"
                "upin_plugin_id[%d], kaiwu_client_id[%d], kaiwu_sdk_version[%s],"
                "pa_flow_type[%d], "
                "pa_feature_from_kaiwu4nad[%d], as_truncate_num[%u],"
                "kaiwu_read_timeout[%u], "
                "feedproxy_read_timeout[%u], "
                "usercenter_read_timeout[%u], intentservice_read_timeout[%u], is_no_upin_req[%d], "
                "is_video_profile_req[%d],"
                " is_tieba_title_individuation[%d], gd_flow_type[%d],"
                "is_tieba_have_original_query [%d], is_noval_profile [%d], afd_log_id[%s],"
                "is_force_video_profile[%d], is_tieba_long_title_replace[%d], is_xiaochengxu_have_original_query[%d]," 
                "is_translate_tag[%d], is_zhidao_page_ori_query[%d], is_recommendforu_have_original_query[%d], is_bes_novel_profile[%d], is_pc_raw_data_item[%d],"
                "is_bes_ei_query[%d],is_intentservice_idm[%d],"
                "is_bes_profile_req[%d], is_video_aiqiyi[%d],is_need_forum_name[%d],"
                "is_xiaochengxu_req[%d],"
                "is_hudongye_req[%d]",
                is_app_req, is_wap_req,
                is_shoubai_mt_profile_req, is_shoubai_external_session_req, 
                is_tieba_profile_req,
                is_asplog_session_fp_req_additional,
                is_no_kaiwu_req, is_pa_req, is_shoubai_mt_req,
                upin_plugin_id, kaiwu_client_id, kaiwu_sdk_version.c_str(),
                pa_flow_type, pa_feature_from_kaiwu4nad,
                as_truncate_num,
                kaiwu_read_timeout,
                feedproxy_read_timeout, usercenter_read_timeout, intentservice_read_timeout, is_no_upin_req,
                is_video_profile_req,
                is_tieba_title_individuation, gd_flow_type, is_tieba_have_original_query, is_noval_profile,
                afd_log_id, is_force_video_profile, is_tieba_long_title_replace, 
                is_xiaochengxu_have_original_query, is_translate_tag, is_zhidao_page_ori_query, is_recommendforu_have_original_query, is_bes_novel_profile, is_pc_raw_data_item,
                is_bes_ei_query,is_intentservice_idm,
                is_bes_profile_req, is_video_aiqiyi,is_need_forum_name, is_xiaochengxu_req, is_hudongye_req);

        //打印tieba_info信息
        CDEBUG_LOG("tieba_info: forum_id[%s], forum_name[%s], forum_dir[%s]"
                "forum_second_dir[%s], page_name[%s], thread_title[%s], idfa[%s]"
                "sdk_version[%s], tieba_imei[%s], tieba_idfa[%s]",
                tieba_info.forum_id, tieba_info.forum_name, tieba_info.forum_dir,
                tieba_info.forum_second_dir, tieba_info.page_name,
                tieba_info.thread_title, tieba_info.idfa, tieba_info.sdk_version,
                tieba_info.imei, tieba_info.idfa);

        //打印chargelog_field信息
        CDEBUG_LOG("wi[%s],fn[%s],ctk[%s],tu[%s],adclass[%s],tm[%s],acid[%s],"
                   "sdk_v[%s],ssp[%s],td[%s],ch[%s],nttp[%s],app_sid[%s]",
                chargelog_field.wi, chargelog_field.fn, chargelog_field.ctk,
                chargelog_field.tu, chargelog_field.adclass, chargelog_field.tm, chargelog_field.acid,
                chargelog_field.sdk_v, chargelog_field.ssp, chargelog_field.td,
                chargelog_field.ch, chargelog_field.nttp, chargelog_field.app_sid);

        //打印bes_stra信息
        CDEBUG_LOG("bes_level[%u], ignore_feedas_module[%u]," 
                   "ignore_proxy_module[%u], ignore_downstream[%u],"
                   " strategy_gid[%u], ignore_bs_trigger[%u], quality_level[%u], trochi_index[%u]",
                bes_stra.bes_level, bes_stra.ignore_feedas_module,
                bes_stra.ignore_proxy_module, bes_stra.ignore_downstream, 
                bes_stra.strategy_gid, bes_stra.ignore_bs_trigger, bes_stra.quality_level, bes_stra.trochi_index);

        CDEBUG_LOG("encourage_video info: screen_direction[%d], ios_idfa_md5[%s],"
                "android_imei_md5[%s]", screen_direction, ios_idfa_md5, android_imei_md5);

        
        // 激励视频透传百度阅读小说或文章相关属性,2018-12-18,add by hengleike
        CDEBUG_LOG("reward_video_baiduyuedu info: "
                   "news_attention[%s],"
                   "news_category[%s],"
                   "news_sub_category[%s],"
                   "title[%s],"
                   "nid[%s],"
                   "author_id[%s],"
                   "author_name[%s]",
                   reward_video_baiduyuedu_news_attention,
                   reward_video_baiduyuedu_news_category,
                   reward_video_baiduyuedu_news_sub_category,
                   reward_video_baiduyuedu_title,
                   reward_video_baiduyuedu_nid,
                   reward_video_baiduyuedu_author_name,
                   reward_video_baiduyuedu_author_id);


        for (int x = 0; x < src_num; ++x) {
            CDEBUG_LOG("src_info[%d]: src_id[%d], denied[%d], req_num[%d], "
                    "cmatch[%d], ctr_cmatch[%d], roiq_cmatch[%d], ",
                    x, src_id[x], deny_src[x], req_num[x], cmatch[x], ctr_cmatch[x], 
                    roiq_cmatch[x]);
            CDEBUG_LOG("src_info[%d]: eshow_convq_cmatch[%d], ",
                    x, eshow_convq_cmatch[x]);
        }
    }

};

struct truncate_info_t {
    truncate_info_t () 
    : truncate_type(0),
    handle_time(0),
    conf_usec(0),
    num(0),
    size(0)
    { };
    uint32_t truncate_type;
    uint64_t handle_time;
    uint64_t conf_usec;
    uint32_t num;
    uint32_t size;

    void clear() {
        truncate_type = 0;
        handle_time= 0;
        conf_usec = 0;
        num = 0;
        size = 0;
    }
};

struct WordItem {
    std::string word;
    uint32_t freq;

    WordItem(const char* w, uint32_t f)
        : word(w), freq(f) {}

    bool operator <(const WordItem& item) const {
        return freq < item.freq;
    }

    bool operator >(const WordItem& item) const {
        return freq > item.freq;
    }
};

struct EntityTimePair {
    std::string entity;
    uint64_t time;

    EntityTimePair(const char* w, uint64_t f)
        :entity(w), time(f) {}

    bool operator <(const EntityTimePair& pair) const {
        return time < pair.time;
    }

    bool operator >(const EntityTimePair& pair) const {
        return time > pair.time;
    }
};

struct SignTimePair {
    std::vector<double> vec;
    uint64_t time;

    SignTimePair(const std::vector<double> vec, uint64_t f)
        :vec(vec), time(f) {}

    bool operator <(const SignTimePair& pair) const {
        return time < pair.time;
    }

    bool operator >(const SignTimePair& pair) const {
        return time > pair.time;
    }
};

struct ShownAdInfo {
    uint64_t user_id;
    uint64_t plan_id;
    uint64_t winfo_id;
    uint64_t idea_id;
    std::vector<uint64_t> product_list;
    uint32_t time;
    bool is_click;

    void clear() {
        product_list.clear();
        is_click = false;
        user_id = 0;
        plan_id = 0;
        winfo_id = 0;
        idea_id = 0;
        time = 0;
    }

    ShownAdInfo() {
        clear();
    }

    ~ShownAdInfo() {
    }
};

struct ShownAdTradeInfo {
    uint32_t trade_id;
    uint64_t time;
};

struct vertical_info_t{
        uint64_t query_sign;
        string query;
        uint32_t branch;

        void clear() {
            query_sign = 0;
            query = "";
            branch = 0;
        }

        vertical_info_t() {
            clear();
        }

        ~vertical_info_t() {
        }

        void print() {
            CDEBUG_LOG("vertical_info_t sign[%lu] query[%s] branch[%u]",
                query_sign, query.c_str(), branch);
        }
};

struct AdvProductInfo {
    uint64_t product_id;
    uint64_t trigger_channel;
    uint32_t pdsq;
    AdvProductInfo(
        const uint64_t _product_id,
        const uint64_t _trigger_channel,
        const uint32_t _pdsq) :
    product_id(_product_id),
    trigger_channel(_trigger_channel), 
    pdsq(_pdsq) {
    }

};
struct AdvStoreInfo {
    uint64_t store_id;
    uint64_t page_id;
    AdvStoreInfo(
        const uint64_t& _store_id, 
        const uint64_t& _page_id) :
    store_id(_store_id),
    page_id(_page_id) {}
};

//explore detail page
struct HighQualityAdvItem {
    uint64_t ideaid;
    uint32_t matchtype;
    uint64_t winfoid;
    uint32_t bucket;
    uint64_t time;
    uint32_t mining_type;
    uint32_t ad_type;
    uint64_t unitid;
    uint64_t planid;

    uint64_t product_set_id;
    std::vector<AdvProductInfo> product_list;
    std::vector<AdvStoreInfo> store_list;
    std::vector<uint32_t> mining_type_trigger_list;
    
    HighQualityAdvItem(uint64_t _ideaid,
        uint32_t _matchtype,
        uint64_t _winfoid,
        uint32_t _bucket,
        uint64_t _time):
        ideaid(_ideaid),
        matchtype(_matchtype),
        winfoid(_winfoid),
        bucket(_bucket),
        time(_time){
        mining_type = 0;
        ad_type = 0;
        unitid = 0;
        planid = 0;
    }

    HighQualityAdvItem(uint64_t _ideaid,
        uint32_t _matchtype,
        uint64_t _winfoid,
        uint32_t _bucket,
        uint64_t _time,
        uint32_t _mining_type):
        ideaid(_ideaid),
        matchtype(_matchtype),
        winfoid(_winfoid),
        bucket(_bucket),
        time(_time),
        mining_type(_mining_type){
        ad_type = 0;
        unitid = 0;
        planid = 0;
    }


    HighQualityAdvItem(uint64_t _ideaid,
        uint32_t _matchtype,
        uint64_t _winfoid,
        uint32_t _bucket,
        uint64_t _time,
        uint32_t _mining_type, 
        uint32_t _ad_type,
        uint64_t _unitid = 0,
        uint64_t _planid = 0) :
        ideaid(_ideaid),
        matchtype(_matchtype),
        winfoid(_winfoid),
        bucket(_bucket),
        time(_time),
        mining_type(_mining_type), 
        ad_type(_ad_type),
        unitid(_unitid),
        planid(_planid) {
    }

    HighQualityAdvItem(uint64_t _ideaid,
        uint32_t _matchtype,
        uint64_t _winfoid,
        uint32_t _bucket,
        uint64_t _time,
        uint32_t _mining_type,
        uint32_t _ad_type, 
        uint64_t _unitid,
        uint64_t _planid,
        const CacheAdvItem& adv_item):
        ideaid(_ideaid),
        matchtype(_matchtype),
        winfoid(_winfoid),
        bucket(_bucket),
        time(_time),
        mining_type(_mining_type),
        ad_type(_ad_type),
        unitid(_unitid),
        planid(_planid) {
        product_set_id = adv_item.product_set_id();
        if (adv_item.product_list_size() != 0) {
            for (int i = 0; i < adv_item.product_list_size(); ++i) {
                product_list.emplace_back(
                        adv_item.product_list(i).product_id(),
                        adv_item.product_list(i).trigger_channel(),
                        adv_item.product_list(i).pdsq());
            }
        }
        if (adv_item.store_list_size() != 0) {
            for (int i = 0; i < adv_item.store_list_size(); ++i) {
                store_list.emplace_back(
                        adv_item.store_list(i).store_id(),
                        adv_item.store_list(i).page_id());
            }
        }
    }

    void set_mining_type(uint32_t value) {
        mining_type = value;
    }

    bool operator <(const HighQualityAdvItem& pair) const {
        return time < pair.time;
    }

    bool operator >(const HighQualityAdvItem& pair) const {
        return time > pair.time;
    }
};

struct TradeFreqControlAdv {
    uint64_t ideaid;
    uint32_t userid;
    uint64_t time;

    TradeFreqControlAdv(uint64_t _ideaid,
        uint32_t _userid,
        uint64_t _time):
        ideaid(_ideaid),
        userid(_userid),
        time(_time){
    }
    
    bool operator >(const TradeFreqControlAdv& pair) const {
        return time > pair.time;
    }
};

struct AssistQUnionModelInfo {
    uint32_t assistq_type;
    int32_t model_id;
    AssistQUnionModelInfo(uint32_t assistq_type, int32_t model_id) :
        assistq_type(assistq_type), 
        model_id(model_id) {
    }
    
    bool operator< (const AssistQUnionModelInfo &model_info) const {
        if (assistq_type != model_info.assistq_type){
            return assistq_type < model_info.assistq_type;
        }
        return model_id < model_info.model_id;
    }

    std::string info_to_string() const {
        return std::to_string(assistq_type) + "_" + std::to_string(model_id);
    }
};

struct RLAdvData {
    uint32_t eshow_timestamp;
    bool is_click;
    uint32_t userid;
    uint32_t trade1;
    uint64_t title_sign;
    RLAdvData() :
        eshow_timestamp(0),
        is_click(false),
        userid(0),
        trade1(0),
        title_sign(0) {}
};

// richq_v5
struct HistoryAdvData {
    uint64_t ideaid;
    bool is_click;
    std::vector<double> *adv_vector;

    HistoryAdvData() :
        ideaid(0),
        is_click(false),
        adv_vector(NULL) {
    }
    HistoryAdvData(uint64_t _ideaid, std::vector<double> *_adv_vector) :
        ideaid(_ideaid),
        adv_vector(_adv_vector) {
    }
    void print() {}
};

struct IntentInfoAs {
    IntentInfoAs():
        query_sign(0),
        query(""),
        kg_intent(""),
        branch(0),
        time_type(0),
        rank(0),
        score(0.0),
        intent_q(0.0),
        rsq(0.0),
        pvr(0.0),
        intent_level(0),
        similarity(1.0),
        select_score(0.0),
        product_id(10),
        query_trigger("")
    {};

    uint64_t query_sign;
    string query;
    string kg_intent;
    uint32_t branch;  
    uint32_t time_type;
    uint32_t rank;
    float score;
    float intent_q;
    float rsq;
    float pvr;
    uint32_t intent_level;
    float similarity;
    float select_score;
    uint32_t product_id;
    string query_trigger;

    void print() {
        CDEBUG_LOG("IntentInfoAs query_sign[%lu] query[%s] branch[%u] time_type[%u] rank[%u] "
                "score[%f] intent_q[%f] rsq[%f] pvr[%f] intent_level[%u], similarity[%f]"
                "select_score[%f] query_trigger[%s]",
            query_sign, query.c_str(), branch, time_type, rank, 
            score, intent_q, rsq, pvr, intent_level, similarity, select_score, query_trigger.c_str());
    }
};

struct TradeIntentInfo {
    TradeIntentInfo() :
        label(""),
        branch(0),
        key("-"),
        intent_xq(0.0),
        trade_id(100),
        source(0)
    {}

    string label;
    uint32_t branch;
    string key;
    float intent_xq;
    uint32_t trade_id;
    uint32_t source;

    void print() {
        CDEBUG_LOG("TradeIntentInfo label[%s] branch[%u] key[%s] "
                "intent_xq[%f] trade_id[%u] source[%u]",
                label.c_str(), branch, key.c_str(), 
                intent_xq, trade_id, source);
    }
};

struct thompson_opt_info_t {
private:
    uint64_t eshow;
    uint64_t click;
    float cvr;
    std::string key;
public:
    void clear() {
        eshow = 0;
        click = 0;
        cvr = 1.0;
        key.clear();
    }
    void set(uint64_t _eshow, uint64_t _click, float _cvr, std::string _key) {
        eshow = _eshow;
        click = _click;
        cvr = _cvr;
        key = _key;
    }
    void set(uint64_t _eshow, uint64_t _click, std::string _key) {
        eshow = _eshow;
        click = _click;
        key = _key;
    }

    uint64_t get_eshow() {
        return eshow;
    }
    uint64_t get_click() {
        return click;
    }
    float get_cvr() {
        return cvr;
    }
    std::string get_key() {
        return key;
    }
    thompson_opt_info_t() {
        clear();
    }
    ~thompson_opt_info_t() {}
};

struct StringWithNext {
    StringWithNext() : _string(NULL), next(NULL) {}

    ~StringWithNext() {
    }

    char* _string;
    StringWithNext* next;
};

struct CacheItem {
    uint64_t timestamp;
    std::list<uint64_t> ideaid_list;
    std::list<uint64_t> unitid_list;

    CacheItem() {
        clear();
    }
    ~CacheItem() {}

    void clear() {
        timestamp = 0;
        ideaid_list.clear();
        unitid_list.clear();
    }
};

struct QCacheItem {
    uint64_t timestamp;
    uint64_t unit_id;
    uint64_t idea_id;
    uint32_t orig_ctrq;
    uint32_t deeproiq;
    uint32_t orig_roiq;
    uint32_t eplayq;

    QCacheItem() {
        clear();
    }

    ~QCacheItem() {}

    void clear() {
        timestamp = 0;
        unit_id = 0;
        idea_id = 0;
        orig_ctrq = 0;
        deeproiq = 0;
        orig_roiq = 0;
        eplayq = 0;
    }
};

struct DislikeAdvItem {
    DislikeAdvItem() {
        ideaid = 0;
        timestamp = 0;
    }
    uint64_t ideaid;
    uint64_t timestamp;
    std::vector<bsl::string> entity_names;
    bsl::string trade1_name;
    bool not_interest;
    bool quality_problem;
};

// 用户模型实体类别
enum user_intention_type {
    UIT_NONE = 0,
    UIT_MERGE = 1,
    UIT_AD = 2,
    UIT_QUERY = 3,
    UIT_UMS_SECONDARY_CATEGORY = 4,
    UIT_UMS_VIDEO_SUB_CATEGORY = 5,
    UIT_UMS_ATTENTION_VIDEO = 6,
    UIT_APP = 7,
    UIT_BES_AD = 9,
};

struct UserIntentionItem {
    // 用户模型实体
    UserIntentionItem(): entity(""), type(UIT_NONE), click(0.0), show(0.0),
        conv(0.0), show_on_click(0), click_timestamp(0), show_timestamp(0), score(0.0) {}
    std::string entity;
    user_intention_type type;
    float click;
    float show;
    float conv;
    uint32_t show_on_click; // 不衰减且不截断的show，当用户发生点击时清零；
    uint32_t click_timestamp;
    uint32_t show_timestamp;
    float score;

    bool operator<(const UserIntentionItem& other) const {
        if (score - other.score > 1e-9 || score - other.score < -1e-9) {
            return score > other.score;
        }

        else if (conv - other.conv > 1e-9 || conv - other.conv < -1e-9) {
            return conv > other.conv;
        }

        else if (click - other.click > 1e-9 || click - other.click < -1e-9) {
            return click > other.click;
        }

        else if (click_timestamp != other.click_timestamp) {
            return click_timestamp > other.click_timestamp;
        }

        return false;
    }
};

struct UserIntentRewriteItem {

    UserIntentRewriteItem(): rewrite_intent(""), timestamp(0), predict_cpm(0.0), source(im::goldengate::intent::FC_QUERY) {
        tag_ids.clear();
        branch = INTENT_QUERY_BIDWORD;
        rank = 10;
    }

    UserIntentRewriteItem(uint32_t branch): rewrite_intent(""), timestamp(0), predict_cpm(0.0), source(im::goldengate::intent::FC_QUERY) {
        tag_ids.clear();
        this->branch = branch;
        rank = 10;
    }

    UserIntentRewriteItem(uint32_t branch, im::goldengate::intent::IntentRewriteSource bidword_source): rewrite_intent(""), timestamp(0), predict_cpm(0.0) {
        tag_ids.clear();
        this->branch = branch;
        rank = 10;
        source = bidword_source;
    }

    std::string rewrite_intent;
    uint32_t timestamp;
    float predict_cpm;
    std::vector<uint64_t> tag_ids;
    uint32_t branch;
    uint32_t rank;
    im::goldengate::intent::IntentRewriteSource source;

    bool operator<(const UserIntentRewriteItem& other) const {
        
        if (timestamp != other.timestamp) {
            return timestamp > other.timestamp;
        }

        else if (predict_cpm - other.predict_cpm > 1e-9 || predict_cpm - other.predict_cpm < -1e-9) {
            return predict_cpm > other.predict_cpm;
        }

        return false;
    }
};

struct DislikeTrade1Item {
    DislikeTrade1Item() {
        trade1 = 0;
        dislike_count = 0;
        dislike_time = 0;
        filter_time_interval = 0;
    }
    DislikeTrade1Item(uint32_t dislike_count, uint64_t dislike_time)
        : dislike_count(dislike_count), dislike_time(dislike_time) {}
    uint32_t trade1;
    uint32_t dislike_count;
    uint64_t dislike_time;
    uint64_t filter_time_interval;
};

//Entity showtime and click item
struct EntityEshowClickItem {
    std::string entity;
    uint64_t eshow_time;
    bool is_click;
    
    EntityEshowClickItem(std::string _entity,
        uint64_t _eshow_time,
        bool _is_click):
        entity(_entity),
        eshow_time(_eshow_time),
        is_click(_is_click){
    }
    EntityEshowClickItem(std::string _entity,
        uint64_t _eshow_time):
        entity(_entity),
        eshow_time(_eshow_time),
        is_click(0){
    }
};

struct UserPopAdvInfo {
    int32_t sum_pop_eshow;
    int32_t sum_pop_close;

    UserPopAdvInfo() {
        clear();
    }

    UserPopAdvInfo(int32_t _sum_pop_eshow,
                   int32_t _sum_pop_close) {
        sum_pop_eshow = _sum_pop_eshow;
        sum_pop_close = _sum_pop_close;
    }

    ~UserPopAdvInfo() {}

    void clear() {
        sum_pop_eshow = 0;
        sum_pop_close = 0;
    }
};

struct RealtimeAdvInfo {
    uint32_t cmatch;
    uint64_t unitid;
    uint64_t ideaid;
    bool is_click;
    bool is_eplay;
    uint32_t play_time;
    uint32_t video_time;
    bool is_like;
    bool is_share;

    RealtimeAdvInfo() {
        clear();
    }

    RealtimeAdvInfo(uint32_t _cmatch,
                    uint64_t _unitid,
                    uint64_t _ideaid,
                    bool _is_click,
                    bool _is_eplay,
                    uint32_t _play_time,
                    uint32_t _video_time,
                    bool _is_like,
                    bool _is_share) {
        cmatch = _cmatch;
        unitid = _unitid;
        ideaid = _ideaid;
        is_click = _is_click;
        is_eplay = _is_eplay;
        play_time = _play_time;
        video_time = _video_time;
        is_like = _is_like;
        is_share = _is_share;
    }

    ~RealtimeAdvInfo() {}

    void clear() {
        cmatch = 0;
        unitid = 0;
        ideaid = 0;
        is_click = false;
        is_eplay = false;
        play_time = 0;
        video_time = 0;
        is_like = false;
        is_share = false;
    }
};

struct LocationInfo {
    uint32_t pid;
    uint32_t cid;
    uint32_t did;
    uint32_t frenquency;
    uint32_t last_timestamp;
    uint32_t confidence;
    uint32_t duration;
    void clear() {
        pid = 0;
        cid = 0;
        did = 0;
        frenquency = 0;
        last_timestamp = 0;
        confidence = 0;
        duration = 0;
    }
    LocationInfo() {
        clear();
    }
};

struct MiniVideoAdInfo {
    uint32_t position;
    uint64_t timestamp;
    uint8_t is_empty_order;
};

struct FeedVideoInfo {
    FeedVideoInfo() {
        clear();
    }
    void clear() {
        nid = "";
        duration = 0;
        progress = 0;
        liked = 0;
        finished = 0;
        replay = 1;
    }
    std::string nid;
    uint32_t duration;
    uint32_t progress;
    uint8_t liked;
    uint8_t finished;
    uint8_t replay;
};

struct AdvExposeInfo {
    uint64_t userid;
    uint64_t ideaid;
    uint64_t eshow_time;
    std::string entity;

    AdvExposeInfo() {
        clear();
    }
    void clear() {
        userid = 0;
        ideaid = 0;
        eshow_time = 0;
        entity = "";
    }
    AdvExposeInfo(uint64_t _userid,
                  uint64_t _ideaid,
                  uint64_t _eshow_time,
                  std::string _entity) {
        userid = _userid;
        ideaid = _ideaid;
        eshow_time = _eshow_time;
        entity = _entity;
    }
    ~AdvExposeInfo() {}
};

struct VideoqAdvInfo {
    uint64_t ideaid;
    uint64_t show_time;
    VideoqAdvInfo() {
        clear();
    }
    VideoqAdvInfo(uint64_t _ideaid,
                uint64_t _show_time) {
        ideaid = _ideaid;
        show_time = _show_time;
    }
    ~VideoqAdvInfo() {}
    void clear() {
        ideaid = 0;
        show_time = 0;
    }
};

struct SplayProfileItem {
    uint32_t key;
    uint32_t show;
    uint32_t splay;
    uint32_t show_coef;
    uint32_t splay_coef;
    SplayProfileItem() {
        clear();
    }
    SplayProfileItem(uint32_t _key, uint32_t _show, uint32_t _splay,
        uint32_t _show_coef, uint32_t _splay_coef) {
        key = _key;
        show = _show;
        splay = _splay;
        show_coef = _show_coef;
        splay_coef = _splay_coef;
    }
    ~SplayProfileItem() {}
    void clear() {
        key = 0;
        show = 0;
        splay = 0;
        show_coef = 0;
        splay_coef = 0;
    }
    void add_show() {
        show += 1;
    }
    void add_splay() {
        show += 1;
        splay += 1;
    }
    uint32_t get_score() const {
        return show * show_coef + splay * splay_coef;
    }
    bool operator < (const SplayProfileItem& other) const {
        return this->get_score() > other.get_score();
    }
};

enum AgileFeedbackControlType {
    AFCT_IDEAID = 1,
    AFCT_UNITID = 2,
    AFCT_PLANID = 3,
    AFCT_USERID = 4,
    AFCT_BRAND_SIGN = 5,
    AFCT_ENTITY_SIGN = 6,
    AFCT_MEG_TRADE1 = 7,
};

struct FeedRtaUserInfo {
    std::string token;
    std::string api_url;
    uint32_t timeout;
    uint64_t customer_operation;
    std::unordered_set<uint64_t> rtaid_set;
    float rta_qps_prob;
    uint32_t rta_cache_time;

    uint32_t need_device_brand_id;
    uint32_t need_os_major_version;
    uint32_t need_cuid;
    uint32_t need_union_id;
    std::string rta_custom_token;
    uint64_t cunstomer_request_format;
    uint32_t need_timestamp;
    uint32_t need_pre_fetch;

    void clear() {
        token.clear();
        api_url.clear();
        timeout = 0;
        customer_operation = 0;
        rtaid_set.clear();
        rta_qps_prob = 1.0;
        rta_cache_time = 0;

        need_device_brand_id = 0;
        need_os_major_version = 0;
        need_cuid = 0;
        need_union_id = 0;
        rta_custom_token.clear();
        cunstomer_request_format = 0;
        need_timestamp = 0;
        need_pre_fetch = 0;
    }
    FeedRtaUserInfo() {
        clear();
    }
    ~FeedRtaUserInfo() {}
};

// timer_helper_t 打点对象的存活时间到传入的bsl::string
class TimerHelper {
    im::remix::timer_t timer;
    bsl::string* str;
public:
    TimerHelper(bsl::string* s = NULL): str(s) { timer.start(); }
    ~TimerHelper() {
        timer.end();
        if (str) {
            str->appendf("%lu", timer.usec_elapsed());
        }
    }
    void set_str(bsl::string* s) {
        str = s;
    }
};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_COMMON_DATA_STRUCT_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
