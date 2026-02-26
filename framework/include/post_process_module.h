
/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/post_process_module.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/02 19:09:39
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_POST_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_POST_PROCESS_MODULE_H

#include "remix_pub.h"
#include "feedas_adv_data.h"
#include "feedas_rcv_url.h"
#include "xbox_parallel_request_manager.h"
#include "style_plugin_manager.h"
#include "feed_title_wildcard_dict.pb.h"
#include "feed_ideaid_title_map.pb.h"
#include "feed_ideaid_image_map.pb.h"
#include "pic_3to1_cmatch_info_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "feed_trade_name_dict.pb.h"
#include "trade_user_portrait_dict.pb.h"
#include "feed_intent_title_map.pb.h"
#include "andersen_white_list.pb.h"
#include "programmatic_creative_cmatch_mt_info_conf.yacl.h"
#include "feed_storyline_dict.pb.h"
#include "xbox_material_content.pb.h"
#include "proq_fea_conf.yacl.h"
#include "pc_window_trans.pb.h"
#include "dynamic_ads.pb.h"
#include "bes_media_max_cpm_dict.pb.h"
#include "feed_novel_webp_material_xbox.pb.h"
#include "style_optimization_ctrq_xbox.pb.h"

namespace feed {
namespace feedas {
// rcv缓冲区大小
static const uint32_t MAX_RCV_BUF_LEN = 1024 * 1024;
static const uint32_t K_FIELD_BUF_LEN = 3 * 1024;
static const uint32_t MAX_NEWSTYLE_PRIORIY = 9999;
static const int MAX_IM_STRREP_LEN = 4096;
static const uint32_t MAX_URL_MAP_VALUE_LEN = 1024;
static const char* URL_WILDCARD_DEEPLINK_URL = "{{DEEPLINK_URL}}";//deeplink_url na_url
static const char* MZ_URL_WILDCARD_DEEPLINK_URL = "__DEEPLINK_URL__";//deeplink_url na_url
static const char* URL_WILDCARD_IDEA_ID = "{{IDEA_ID}}"; // 创意ID
static const char* URL_WILDCARD_UNIT_ID = "{{UNIT_ID}}"; // 单元ID
static const char* URL_WILDCARD_UNIT_NAME = "{{UNIT_NAME}}"; // 单元名称
static const char* MZ_URL_WILDCARD_UNIT_NAME = "__UNIT_NAME__";
static const char* URL_WILDCARD_PLAN_ID = "{{PLAN_ID}}"; // 计划ID
static const char* URL_WILDCARD_PLAN_NAME = "{{PLAN_NAME}}";//计划名称
static const char* MZ_URL_WILDCARD_PLAN_NAME = "__PLAN_NAME__";
static const char* URL_WILDCARD_KEYWORD = "{{KEYWORD}}"; // 广告主监控关键字, matchtype=1, 2, 10时回填
static const char* URL_WILDCARD_USER_ID = "{{USER_ID}}"; // 广告主ID
static const char* URL_WILDCARD_CMATCH_ID = "{{CMATCH_ID}}"; //cmatch
static const char* URL_WILDCARD_MATCH_TYPE = "{{MATCH_TYPE}}"; //match_type
static const char* URL_WILDCARD_AD_TYPE = "{{AD_TYPE}}"; //ad_type
static const char* URL_WILDCARD_MT_ID = "{{MT_ID}}"; //mt_id
static const char* URL_WILDCARD_SRC_ID = "{{SRC_ID}}"; //src_id
static const char* URL_WILDCARD_TRANS_FORM = "{{TRANS_FORM}}"; //trans_form 1:api, 2:移动营销页, 0:默认
static const char* URL_WILDCARD_BID_TYPE = "{{BID_TYPE}}"; //1:cpc, 2:cpm, 3:ocpc
static const char* URL_WILDCARD_TRANS_TYPE = "{{TRANS_TYPE}}"; //1:咨询, 2:电话, 3:表单, 4:激活, 0:默认
static const char* URL_WILDCARD_OCPC_LEVEL = "{{OCPC_LEVEL}}"; //ocpc第几阶段，非ocpc为0
static const char* URL_WILDCARD_BD_VID = "{{BD_VID}}"; //用于并行计费下ocpc线索API数据回传，由searchid_cmatch_rank_product拼接后base64编码
static const char* URL_WILDCARD_COMBID = "{{COMBID}}";
static const char* MZ_URL_WILDCARD_COMBID = "__COMBID__";
static const char* URL_WILDCARD_COMIDEAID = "{{COMIDEAID}}";
static const char* MZ_URL_WILDCARD_COMIDEAID = "__COMIDEAID__";
static const char* URL_RTA_CONVS_CONTROL = "{{RTA_CONVS_CONTROL}}";//rta convs control
static const char* MZ_URL_RTA_CONVS_CONTROL = "__RTA_CONVS_CONTROL__";
static const char* URL_BUNDLE_ID = "{{BUNDLE_ID}}";//bundle id
static const char* MZ_URL_BUNDLE_ID = "__BUNDLE_ID__";
static const char* URL_RTA_CACHE_SID = "{{RTA_CACHE_SID}}"; //rta缓存qid
static const char* MZ_URL_RTA_CACHE_SID = "__RTA_CACHE_SID__";
static const char* URL_RTA_PAID = "{{PAID}}"; // 拼多多ios归因id
static const char* MZ_URL_RTA_PAID = "__PAID__";
static const char* URL_RTA_BID_TYPE = "{{RTA_BID_TYPE}}}"; //rta出价广告类型：1:出价 2:溢价 3:二次出价
static const char* MZ_URL_RTA_BID_TYPE = "__RTA_BID_TYPE__";
static const char* URL_RTA_CUSTOM_EXP_ID = "{{CUSTOM_EXP_ID}}"; // rta客户自定义实验id
static const char* MZ_RTA_CUSTOM_EXP_ID = "__CUSTOM_EXP_ID__"; // rta客户自定义实验id
static const char* URL_PRODCUT_ID = "{{PRODUCT_ID}}"; // product_id 
static const char* MZ_URL_PRODCUT_ID = "__PRODUCT_ID__"; // product_id

static const char* URL_OUTER_ID = "{{OUTER_ID}}"; // outer_id 
static const char* MZ_URL_OUTER_ID = "__OUTER_ID__"; // outer_id

static const char* URL_WILDCARD_RTA_EXPID = "{{RTA_EXPID}}"; // rta实验号

// K12联邦, 圈定单元下发实验分组信息
static const char* URL_WILDCARD_KEID = "{{KEID}}";
static const char* MZ_URL_WILDCARD_KEID = "__KEID__";

// 京东广告部特殊
static const char* URL_WILDCARD_DEVICE_ID = "{{DEVICE_ID}}";
static const char* URL_WILDCARD_DEVICE_ID_TYPE = "{{DEVICE_ID_TYPE}}";
const std::string URL_WILDCARD_CLICK_ID = "{{CLICK_ID}}";

static const char* PRODUCT_FOR_BDVID = "3000"; //用于并行计费下ocpc线索API数据回传，feed固定为3000
static const char* SCENE_FOR_SPID = "11010020"; //用于基木鱼标识，原生cpc广告为11010020
static const char* QUERY_FOR_SPID = "0"; //积木鱼所需的query字段，为保持格式设为0

//秒针通配符兼容
static const char* MZ_URL_WILDCARD_RTA_EXPID = "__RTA_EXPID__"; // rta实验号兼容秒针
static const char* MZ_URL_WILDCARD_BD_VID = "__BD_VID__"; //用于并行计费下ocpc线索API数据回传，由searchid_cmatch_rank_product拼接后base64编码
static const char* MZ_URL_WILDCARD_MATCH_TYPE = "__MATCH_TYPE__"; //match_type
static const char* MZ_URL_WILDCARD_CMATCH_ID = "__CMATCH_ID__"; //cmatch
static const char* MZ_URL_WILDCARD_IDEA_ID = "__IDEA_ID__"; // 创意ID
static const char* MZ_URL_WILDCARD_UNIT_ID = "__UNIT_ID__"; // 单元ID
static const char* MZ_URL_WILDCARD_PLAN_ID = "__PLAN_ID__"; // 计划ID
static const char* MZ_URL_WILDCARD_USER_ID = "__USER_ID__"; // 广告主ID
static const char* MZ_URL_WILDCARD_KEYWORD = "__KEYWORD__"; // 广告主监控关键字, matchtype=1, 2, 10时回填

static const char* FEED_TITLE_AGE_WILDCARD = "#{年龄}";
static const char* FEED_TITLE_REGION_WILDCARD = "#{地域}";
static const char* FEED_TITLE_TIME_WILDCARD = "#{日期}"; // old 时间
static const char* FEED_TITLE_COLLEGE_WILDCARD = "#{学校名}";
static const char* FEED_TITLE_TRADE_WILDCARD = "#{所在行业}";
static const char* FEED_TITLE_INCOME_WILDCARD = "#{收入水平}";
static const char* FEED_TITLE_CONSTELLATION_WILDCARD = "#{星座}";
static const char* FEED_TITLE_GENDER_WILDCARD = "#{性别}";
static const char* FEED_TITLE_EDU_WILDCARD = "#{教育水平}";
static const char* FEED_TITLE_OS_WILDCARD = "#{手机操作系统}";
static const char* FEED_TITLE_WDAY_WILDCARD = "#{星期}";
static const char* FEED_TITLE_OS_NEW_WILDCARD = "#{手机系统}";
static const char* FEED_TITLE_STAGE_WILDCARD = "#{学生阶段}";
static const char* FEED_TITLE_BUSINESS_AREA_WILDCARD = "#{商圈}";
static const char* FEED_TITLE_DISTRICT_WILDCARD = "#{行政区}";
static const char* FEED_TITLE_ANTI_SEX_WILDCARD = "#{反向性别}";
static const char* FEED_TITLE_WORK_PLACE_WILDCARD = "#{工作地}";
static const char* FEED_TITLE_HOT_GAME_WILDCARD = "#{热门游戏}";
static const char* FEED_TITLE_CLOSE_PERSON_WILDCARD = "#{亲密人群}";
static const char* FEED_TITLE_MONEY_SCENE_WILDCARD = "#{用钱场景}";
static const char* FEED_TITLE_SUBWAY_STATION_WILDCARD = "#{地铁站}";
static const char* FEED_TITLE_SOCIAL_CIRCLE_WILDCARD = "#{社交圈}";
static const char* FEED_TITLE_MALL_WILDCARD = "#{商场}";
static const char* FEED_TIEBA_TITLE_WILDCARD = "#{贴吧称谓}";
static const char* FEED_TITLE_MEAL_TYPE = "#{用餐类型}";
static const char* FEED_TITLE_MONTH = "#{月份}";
static const char* FEED_TITLE_FESTIVAL = "#{节日}";
static const char* FEED_TITLE_NETTYPE = "#{网络环境}";
static const char* FEED_TITLE_PROVINCE = "#{省份}";
static const char* FEED_TITLE_OPERATOR_TYPE = "#{运营商}";
//替换默认词
static const char* FEED_TITLE_AGE_DEFAULT = "年轻人";
static const char* FEED_TITLE_REGION_DEFAULT = "本地";
static const char* FEED_TITLE_COLLEGE_DEFAULT = "高校";
static const char* FEED_TITLE_TRADE_NEW_DEFAULT = "各行业";
static const char* FEED_TITLE_INCOME_NEW_DEFAULT = "工薪族";
static const char* FEED_TITLE_CONSTELLATION_NEW_DEFAULT = "这星座";
static const char* FEED_TITLE_GENDER_DEFAULT = "本地人";
static const char* FEED_TITLE_EDU_NEW_DEFAULT = "年轻人";
static const char* FEED_TITLE_OS_DEFAULT = "手机用户";
static const char* FEED_TITLE_WDAY_DEFAULT = "周末";
static const char* FEED_TITLE_STAGE_DEFAULT = "学生";
static const char* FEED_TITLE_BUSINESS_AREA_DEFAULT = "本区";
static const char* FEED_TITLE_DISTRICT_DEFAULT = "本区";
static const char* FEED_TITLE_ANTI_SEX_DEFAULT = "朋友";
static const char* FEED_TITLE_WORK_PLACE_DEFAULT = "单位";
static const char* FEED_TITLE_HOT_GAME_DEFAULT = "农药";
static const char* FEED_TITLE_CLOSE_PERSON_DEFAULT = "朋友";
static const char* FEED_TITLE_MONEY_SCENE_DEFAULT = "买买买";
static const char* FEED_TITLE_SUBWAY_STATION_DEFAULT = "本地";
static const char* FEED_TITLE_SOCIAL_CIRCLE_DEFAULT = "朋友圈";
static const char* FEED_TITLE_MALL_DEFAULT = "商场";
static const char* FEED_TIEBA_TITLE_DEFAULT = "贴吧吧友";
static const char* FEED_TITLE_MEAL_TYPE_DEFAULT = "晚餐";
static const char* FEED_TITLE_FESTIVAL_DEFAULT = "节日";
static const char* FEED_TITLE_NETTYPE_DEFAULT = "4G/3G";
static const char* FEED_TITLE_PROVINCE_DEFAULT = "本省";
static const char* FEED_TITLE_OPERATOR_TYPE_DEFAULT = "移动";

static const char* FEED_APP_JUMP_URL_PREFIX = "https://mobile.baidu.com/item?docid=";
static const char* FEED_APP_COVER_URL_PREFIX = "https://cover.baidu.com/cover/deeplink_android?downloadUrl=";
static const char* CIP_URL_HEAD1 = "isite.baidu.com";
static const char* CIP_URL_HEAD2 = "sjh.baidu.com";
static const bsl::string INTENT_TITLE_ALL = "match_all";

static const char* anti_ck_wildcard = "&ck=__CPC_ANTI_CK__";

static const size_t ADV_MAP_LEN = 128;

static uint32_t MAX_CIRCLE_TIMES = 100000;

static double EPSILON = 0.05;

static double D_MIN = 1e-8;

static const char* STRATEGY_NAME = "thompson";

static const int MAX_FEA_KEY = 1024;

static const uint32_t ORDER_LIST_SIZE = 6;

static const uint32_t REWARD_VIDEO_TRUN = 15;

const size_t pic3_select_order_array[] = {0x000, 0x012, 0x120, 0x222, 0x201, 0x111};

static const int SJH_APPID_DEFAULT = 255;

static const int K_FIELD_KEY_MAX_LEN = 3;

static const uint32_t F_TYPE_BES = 4;

static const char user_tag_novel[] = "小说阅读";
const static uint32_t GOV_TAG_COUNT = 3;
static const char* GOV_GBK_SUBTAG[GOV_TAG_COUNT] = {
    " ", // 空格,0号index
    "宣传", // gbk编码, 1号index
    "政府名片" // gbk编码, 2号index
};

static const std::map<std::string, std::string> REPLACE_HONOR_OAID = {
    {"{{OAID}}", "{{HUAWEI_OAID}}"},
    {"{{OAID_MD5}}", "{{HUAWEI_OAID_MD5}}"},
    {"__OAID__", "__HUAWEI_OAID__"},
    {"__OAID_MD5__", "__HUAWEI_OAID_MD5__"}
};

//样式处理插件ID
enum MtProcId {
    SB_COMM_PROC    = 1,
    TB_COMM_PROC    = 2,
    VIDEO_PROC      = 3,
    DOWNLOAD_PROC   = 4,
    PIC3_TO_PIC1    = 5,
    BIG_VIDEO_TRANSFER  = 6,
    BIG_VIDEO_DOWNLOAD_TRANSFER = 7,
    BIG_PIC_TRANSFER = 8,
    PIC3_TRANSFER = 9,
};

enum Pic3to1Strategy {
    SELECT_FIRST_PIC    = 0,
    SELECT_SECOND_PIC   = 1,
    SELECT_THIRD_PIC    = 2,
    SELECT_RANDOM_PIC   = 3,
    SELECT_OPT_PIC      = 4,
    PIC3_TO_BIG_PIC     = 5,
    PIC3_TO_BIG_PIC_OPT = 6,
};

enum ImageQType {
    RECOMMEND_IMAGE = 0,
    SELF_IMAGE      = 1,
    MIX_IMAGE       = 2,
};

// 高级组合样式插件
enum AdvancedMtPlugId {
    VANGOGH = 1,
    ANIMATE = 2,
    AI_INTERACTIVE = 3,
};

//k域中要区分流量场景打点，目前只需要区分bes和非bes
enum KfieldFlowType {
    KFIELD_FLOW_TYPE_BES = 1,
};

enum AdvLevelType {
    USERID_LEVEL = 1,
    UNITID_LEVEL = 2,
    PLANID_LEVEL = 3,
    IDEAID_LEVEL = 4,
};

enum ThreeImgMt {
    THREE_IMG_DOWNLOAD_MT = 16511,
    THREE_IMG_LINK_MT     = 3176,
};

enum RcvUrlType {
    RCV_CPM_CLICK = 1,
    RCV_CPM_ESHOW = 2,
    RCV_CPV_EPLAY = 3,
};

enum RcvUrlKiType {
    FORM_BUTTION_CLICK = 1,
};

class PostProcessProcData : public im::remix::ModBaseProcData {
public:
//===== 词表、配置、各种进程级别数据成员定义区域====
    ul_logstat_t logstat;
public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
};

class PostProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
//===== 数据成员定义区域 ====




public:
    virtual int init_context() {
        CTRACE_LOG("post process query ctx init context");

        //clear();
        return 0;
    }

    // 添加Notice日志
    void record_notice_log(im::remix::QueryContext *q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

};

class PostProcessModule : public im::remix::FilterModule { 

private:
// =========== 自定义函数区域 =============

    //样式处理策略要实现插件化
    im::remix::remix_ret_t run_style_process_plugins(
            im::remix::QueryContext *q_ctx);

/*********样式相关****************/
    im::remix::remix_ret_t pack_newstyle(
            im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    // 准备样式物料，分为adv级和mt级，对于mt_id执行可配置化的样式处理插件
    int prepare_material_new(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    // mt级处理逻辑：adv-mt_json
    int prepare_mt_material(im::remix::QueryContext *q_ctx, advt_data_t& adv_data, bool&
    rec_reason_lastad_has_recreason, uint32_t rec_reason_show_ad_idx, bool is_use_suffix, bool is_pawpaw_reason_src, bool is_pawpaw_show_control_src);

    // 处理new_json中的计费串
    int handle_newstyle_rcv_url(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    int build_newstyle_rcv_url(im::remix::QueryContext *q_ctx, advt_data_t& adv_data);
    // 样式json打包，如果需要样式能点击，还包括点击串拼接
    int pack_newstyle_json(im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    int add_animation_info_to_json(
            im::remix::QueryContext* q_ctx,
            advt_data_t& adv_data,
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp);

    void mt_json_pictures_debug(
            bsl::var::IVar& pic_array,
            std::string debug_info);

    int dynamic_rec_reason(
            im::remix::QueryContext *q_ctx,
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            advt_data_t& adv_data,
            bool& rec_reason_lastad_has_recreason,
            uint32_t rec_reason_show_ad_idx);
    int dynamic_paw_reason(
            im::remix::QueryContext *q_ctx,
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            advt_data_t& adv_data,
            bool is_use_suffix,
            bool is_pawpaw_show_control_src);
    int add_json_tag_for_recreason(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data);
    int add_hot_tag(
            im::remix::QueryContext *q_ctx,
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            advt_data_t& adv_data);
    bool is_skip_hot_tag(advt_data_t& adv_data,
            const bool& pv_has_hot_tag,
            std::map<uint64_t, uint32_t>& freq_map,
            const uint32_t max_eshows);
    bool is_need_rec_reason(
        im::remix::QueryContext *q_ctx,
        const std::string& conditions,
        advt_data_t& adv_data,
        std::set<uint64_t>& freq_control_set,
        const std::string& reason);
    bool analyzing_condition(
        im::remix::QueryContext *q_ctx,
        const std::string& conditions,
        advt_data_t& adv_data);
    std::string select_recreason_thompson_opt_stra(
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            advt_data_t& adv_data,
            std::vector<std::string>& candidate_recreason_list,
            std::vector<thompson_opt_info_t>& recreason_thompson_opt_info_list);
    uint32_t recreason_thompson_opt(
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            std::vector<thompson_opt_info_t>& thompson_opt_info_list,
            int confi_eshow,
            int confi_click,
            double epsilon,
            int material_info_size);
    int feed_title_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& ori_title,
            std::string& show_title);
    int feed_title_age_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_trade_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_income_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_constellation_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_gender_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_edu_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_os_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_os_new_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    /*商圈*/
    int feed_title_business_area_wildcard(
            im::remix::QueryContext *q_ctx, 
            std::string& proc_title);
    
    /*行政区*/
    int feed_title_district_wildcard(
            im::remix::QueryContext *q_ctx, 
            std::string& proc_title);

    int feed_title_wday_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_stu_stage_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_region_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_time_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    int feed_title_college_wildcard(
            im::remix::QueryContext *q_ctx,
            std::string& proc_title);
    void replace_title_wildcard(
        std::string in_title,
        std::string& out_title,
        std::string& desc,
        const char*& wildcard);

    int select_pic_with_epsilon_opt (
            bool *cold_boot, int idx,
            int pic_num, double epsilon);
    int live_adtag_white(
            im::remix::QueryContext *q_ctx,
            bsl::var::IVar& json_dict,
            bsl::ResourcePool* p_rp,
            advt_data_t& adv_data);
    double beta (uint64_t eshow, uint64_t click);

    double gamma (uint64_t alpha);

    double gauss ();

    double uniform ();

    std::string find_best_material_key(advt_data_t& adv_data);

    void replace_target_url(
            advt_data_t &adv_data,
            const char *new_target_url);

    //样式兜底过滤
    int final_mt_filter(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist);
    bool hit_blacklist_mt(im::remix::QueryContext* q_ctx,
        bsl::string& adv_mts,
        int src_id);
    bool hit_whitelist_mt(im::remix::QueryContext* q_ctx,
        bsl::string& adv_mts);

    int newstyle_mt_adv_degrade_by_position_new(
        im::remix::QueryContext* q_ctx, 
        adv_list_t* advlist, 
        uint32_t src_id);
        
    int final_rank_position_control(
        im::remix::QueryContext* q_ctx, 
        adv_list_t* advlist, 
        uint32_t src_id);
        
    int final_change_adv_position(
        im::remix::QueryContext* q_ctx, 
        advt_data_t* adv, 
        int rank, uint32_t src_id);
    
    int final_change_adv_position_new(
        im::remix::QueryContext* q_ctx, 
        advt_data_t* adv, 
        int rank, uint32_t src_id);

/*********点击串相关****************/

    // 包装展现广告的点击串
    im::remix::remix_ret_t pack_rcv_url(
            im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    // 计算i域
    int build_rcv_url_i(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf,
            uint32_t rcv_type);
    // 设置i域字段
    int set_url_i_v6_field(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf,
            uint32_t rcv_type);

    // 计算mac校验值
    int rcv_url_make_mac(rcv_mac_t& rcv_mac, uint64_t winfo_id, uint32_t cur_idx);
    // 计算crc
    int rcv_url_make_i_v6_checksum(rcv_fc_url_v6_i_t& rcv_url_i);
    // 加密i域,base编码
    int encode_url_i_field(rcv_url_buf_t& url_buf, im::remix::QueryContext *q_ctx);
    // 计算j域，支持自定义target_url
    int build_general_rcv_url_j( 
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf,
            std::string general_target_url);

    // 设置j域字段，支持自定义target_url
    int set_general_url_j_field(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_buf,
            std::string general_target_url);
    //  j域添加字段
    int set_param_j_field(rcv_buf_t& rcv_url_buf, 
            const char* param_name, const char* param_value);
    // base64编码
    int encode_url_j_field(rcv_url_buf_t& url_buf);
    // 计算k域
    int build_rcv_url_k(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data);

    // 自定义透传拓扑模块计费串信息
    int try_set_rcv_pass_through(
        im::remix::QueryContext* q_ctx,
        advt_data_t& adv_data,
        rcv_url_buf_t& general_url_buf,
        const rcv_url_name_t& rcv_url_name);

    // 计算general计费串,不包含额外透传字段设置
    int build_general_rcv_url_internal(
            im::remix::QueryContext *q_ctx,
            advt_data_t& adv_data,
            rcv_url_buf_t& general_url_buf,
            std::string general_url_head,
            std::string general_target_url,
            bsl::string ext_k_field,
            uint32_t rcv_type,
            std::string& general_rcv_url);

    // 计算general计费串,包含额外透传字段设置
    int build_general_rcv_url(
            im::remix::QueryContext *q_ctx,
            advt_data_t& adv_data,
            rcv_url_buf_t& general_url_buf,
            std::string general_url_head,
            std::string general_target_url,
            bsl::string ext_k_field,
            uint32_t rcv_type,
            std::string& general_rcv_url,
            const rcv_url_name_t& rcv_url_name);
    
    //打点k域用的专用函数
    int general_add_k_field(
            im::remix::QueryContext *q_ctx,
            bsl::string& kstr_list,  
            std::string key,
            bsl::string value_str);

    int create_form_prepose_rcv_url_show(im::remix::QueryContext *q_ctx, advt_data_t* adv_data);
    // 包装general计费串
    int pack_general_rcv_url(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, 
            rcv_url_buf_t& general_url_buf, std::string general_url_head, 
            bsl::string ext_k_field, std::string& general_rcv_url);
    // 包装cpm计费串
    int pack_cpm_rcv_url(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf);
    im::remix::remix_ret_t pack_form_rcv_url(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    im::remix::remix_ret_t pack_video_target_rcv_url(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    // 添加cpm计费串
    im::remix::remix_ret_t pack_newstyle_rcv_url(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    // 大图选项卡样式做物料处理
    int handle_options_card_mt(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    int replace_adv_wildcard_url_with_map(
            im::remix::QueryContext *q_ctx, advt_data_t& adv_data, char* target_url);
    //生成bcp转化回传用的xst参数
    std::string generate_xst_for_bcp(im::remix::QueryContext *q_ctx, advt_data_t& adv_data);
    std::string generate_fid(im::remix::QueryContext *q_ctx, advt_data_t& adv_data);

    //GD合并到返回广告队列
    im::remix::remix_ret_t merge_geed_cpc_advertise(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    //针对bes流量，GD强制挤占cpc逻辑
    im::remix::remix_ret_t geed_force_occupy_cpc_advertise(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    // 分 userid/实体 生成爱迪生实验精准标识，并填充到广告 ad_ovlexp_id_list 中
    im::remix::remix_ret_t generate_accurate_ovlexp_id(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    
    // iaa广告的后处理
    im::remix::remix_ret_t buy_sell_logic(im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    // 样式控制 & 降级逻辑 兜底
    im::remix::remix_ret_t final_control_degrade(im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    
public:
    PostProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PostProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PostProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

private:
// =============请勿定义数据成员==========

};

//橱窗流量转置xbox
class PcWindowTransParallelRequest : public XboxParallelRequest {
public:
    PcWindowTransParallelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~PcWindowTransParallelRequest() {};
    int fill_request(xbox::XboxHandle* handle);
    int parse_response(xbox::XboxHandle* handle);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

// 样式通投物料内容词典xbox
class MaterialParllelRequest : public XboxParallelRequest {
    public:
        MaterialParllelRequest () :
            _key_size(0),
            _q_ctx(NULL) {};
        ~MaterialParllelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

// 样式优选xbox
class StyleOptimizationCtrqParllelRequest : public XboxParallelRequest {
    public:
        StyleOptimizationCtrqParllelRequest () :
            _key_size(0),
            _q_ctx(NULL) {};
        ~StyleOptimizationCtrqParllelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

// 小说webp伪视频物料xbox
class NovelWebpMaterialParllelRequest : public XboxParallelRequest {
    public:
        NovelWebpMaterialParllelRequest () :
            _key_size(0),
            _q_ctx(NULL) {};
        ~NovelWebpMaterialParllelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

#define PIC3_SELECT_ORDER_SHIFT_BASE    4

#define TIEBA_TITLE_HAS_WILDCARD(wildcard) \
    ori_tieba_title.find(wildcard) != std::string::npos

#define TITLE_HAS_WILDCARD(wildcard) \
    proc_title.find(wildcard) != std::string::npos

#define MAP_HAS_WILDCARD(wildcard) \
    cibao_wildcard_map.find(wildcard) != cibao_wildcard_map.end()

#define WILDCARD_NEED_REPLACE(wildcard) \
    TITLE_HAS_WILDCARD(wildcard) && MAP_HAS_WILDCARD(wildcard)

#define CLEAR_WILDCARD(wildcard) \
    std::map<std::string, cibao_info_t>::iterator it = cibao_wildcard_map.find(wildcard); \
    if (it != cibao_wildcard_map.end()) { \
        (it->second).replace_words = ""; \
    } 

#define FILL_CIBAO_GENERAL_MAP(q_ctx, key, wildcard, replace_wors)\
    {\
        bsl::string key_info;\
        std::stringstream out;\
        std::vector<bsl::string> key_vec;\
        out << key;\
        key_info = out.str().c_str();\
        key_vec.push_back(key_info);\
        fill_cibao_general_map(q_ctx, wildcard, replace_wors, key_vec);\
    }\

}
}

#endif  //APP_ECOM_FEED_FEEDAS_POST_PROCESS_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
