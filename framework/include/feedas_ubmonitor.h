/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file include/feedas_ubmonitor.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/08 11:13:32
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UBMONITOR_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UBMONITOR_H

#include "remix_pub.h"
#include "feedas_adv_data.h"
#include "data_manager_module.h"
#include "feedas_defines.h"

namespace feed {
namespace feedas {
namespace ubmonitor {
enum dimension_type {
    SRC = 0,
    SRC_BRANCH = 1,
    SRC_MATYPE = 2,
};
typedef adv_list_t::iterator iterator;
/* ============ 监控项添加区域 ========== */

// 请求流量大小，按时间平均
const char FLOW_AVG[] = "FEEDAS.FLOW_AVG";
const char FEEDPROXY_ADV_NUM[] = "FEEDAS.FEEDPROXY_ADV_NUM";
const char RTA_ADV_NUM[] = "FEEDAS.RTA_ADV_NUM";

// upin userid去重个数
const char UPIN_USERID_DEDUP_NUM[] = "FEEDAS.UPIN_USERID_DEDUP_NUM";
const char UPIN_IDEAID_DEDUP_NUM[] = "FEEDAS.UPIN_IDEAID_DEDUP_NUM";
const char UPIN_PLANID_DEDUP_NUM[] = "FEEDAS.UPIN_PLANID_DEDUP_NUM";

//age gender 网络类型，设备类型，地域
const char UPIN_AGE_ID_MONITOR[] = "upin_age_id";
const char UPIN_GENDER_ID_MONITOR[] = "upin_gender_id";
const char NET_TYPE_MONITOR[] = "net_type";
const char DEVICE_TYPE_MONITOR[] = "device_type";

// req_process响应时间，按流量平均
const char REQ_PROCESS_TIME[] = "FEEDAS.REQ_PROCESS_TIME";
// prepare_process响应时间，按流量平均
const char PREPARE_PROCESS_TIME[] = "FEEDAS.PREPARE_PROCESS_TIME";
// uas_process响应时间，按流量平均
const char UAS_PROCESS_TIME[] = "FEEDAS.UAS_PROCESS_TIME";
// uas 网络耗时
const char UAS_IT_TIME[] = "FEEDAS.UAS_IT_TIME";
// upin响应时间，按流量平均
const char UPIN_PROCESS_TIME[] = "FEEDAS.UPIN_PROCESS_TIME";
// kaiwu_process响应时间，按流量平均
const char KAIWU_PROCESS_TIME[] = "FEEDAS.KAIWU_PROCESS_TIME";
//lite_kaiwu_process响应时间，按流量平均
const char LITE_KAIWU_PROCESS_TIME[] = "FEEDAS.LITE_KAIWU_PROCESS_TIME";
// adrest_process响应时间，按流量平均
const char ADREST_PROCESS_TIME[] = "FEEDAS.ADREST_PROCESS_TIME";
// adrest 网络耗时
const char ADREST_IT_TIME[] = "FEEDAS.ADREST_IT_TIME";
// ann_search响应时间，按流量平均
const char ANN_SEARCH_TIME[] = "FEEDAS.ANN_SEARCH_TIME";
// query_process响应时间，按流量平均
const char QUERY_PROCESS_TIME[] = "FEEDAS.QUERY_PROCESS_TIME";
// query_process query队列最终query个数
const char QUERY_PROCESS_NUM[] = "FEEDAS.QUERY_PROCESS_NUM";
// feedproxy_process响应时间
const char FEEDPROXY_PROCESS_TIME[] = "FEEDAS.FEEDPROXY_PROCESS_TIME";
// rta_process响应时间
const char RTA_PROCESS_TIME[] = "FEEDAS.RTA_PROCESS_TIME";
// usercenter_process响应时间
const char USERCENTER_PROCESS_TIME[] = "FEEDAS.USERCENTER_PROCESS_TIME";
// predictor_process_process响应时间，按流量平均
const char PREDICTOR_PROCESS_TIME[] = "FEEDAS.PREDICTOR_PROCESS_TIME";
// strategy_process响应时间，按流量平均
const char STRATEGY_PROCESS_TIME[] = "FEEDAS.STRATEGY_PROCESS_TIME";
// post_process_process响应时间，按流量平均
const char POST_PROCESS_TIME[] = "FEEDAS.POST_PROCESS_TIME";
// response_process_process响应时间，按流量平均
const char RESPONSE_PROCESS_TIME[] = "FEEDAS.RESPONSE_PROCESS_TIME";
// user_embedding_process响应时间，按流量平均
const char USER_EMBEDDING_PROCESS_TIME[] = "FEEDAS.USER_EMBEDDING_PROCESS_TIME";
// searchkeyword_process响应时间，按流量平均
const char SEARCHKEYWORD_PROCESS_TIME[] = "FEEDAS.SEARCHKEYWORD_PROCESS_TIME";
// audience_retarget_process响应时间，按流量平均
const char AUDIENCE_RETARGET_PROCESS_TIME[] = "FEEDAS.AUDIENCE_RETARGET_PROCESS_TIME";
// 整体响应时间
const char TOTAL_PROCESS_TIME[] = "FEEDAS.TOTAL_PROCESS_TIME";
// eureka_process响应时间，按流量平均
const char EUREKA_PROCESS_TIME[] = "FEEDAS.EUREKA_PROCESS_TIME";
// feedbes_xbox响应时间，按流量平均
const char FEEDBES_XBOX_PROCESS_TIME[] = "FEEDAS.FEEDBES_XBOX_PROCESS_TIME";
// feedas_user_xbox_center响应时间，按流量平均
const char FEEDAS_USER_XBOX_CENTER_PROCESS_TIME[] = "FEEDAS.FEEDBES_USER_XBOX_CENTER_PROCESS_TIME";
// redis_process响应时间，按流量平均
const char REDIS_PROCESS_TIME[] = "FEEDAS.REDIS_PROCESS_TIME";
// lite search redis_process响应时间，按流量平均
const char LITESEARCH_REDIS_PROCESS_TIME[] = "FEEDAS.LITESEARCH_REDIS_PROCESS_TIME";
// xboxcenter_process响应时间，按流量平均
const char XBOXCENTER_PROCESS_TIME[] = "FEEDAS.XBOXCENTER_PROCESS_TIME";
// redis_cluster_process响应时间，按流量平均
const char REDIS_CLUSTER_PROCESS_TIME[] = "FEEDAS.REDIS_CLUSTER_PROCESS_TIME";

// adrest_xbox响应时间，按流量平均
const char ADREST_XBOX_PROCESS_TIME[] = "FEEDAS.ADREST_XBOX_PROCESS_TIME";
// intentservice_process响应时间，按流量平均
const char INTENTSERVICE_PROCESS_TIME[] = "FEEDAS.INTENTSERVICE_PROCESS_TIME";
// pa_pre_process响应时间
const char PA_PRE_PROCESS_TIME[] = "FEEDAS.PA_PRE_PROCESS_TIME";
// pa_bdrp_process响应时间
const char PA_BDRP_PROCESS_TIME[] = "FEEDAS.PA_BDRP_PROCESS_TIME";
// pa_post_process响应时间
const char PA_POST_PROCESS_TIME[] = "FEEDAS.PA_POST_PROCESS_TIME";
// pat_process 响应时间
const char PAT_PROCESS_TIME[] = "FEEDAS.PAT_PROCESS_TIME";
// redis_cluster_post_process响应时间
const char REDIS_CLUSTER_POST_PROCESS_TIME[] = "FEEDAS.REDIS_CLUSTER_POST_PROCESS_TIME";
// pa_adrest_process响应时间
const char PA_ADREST_PROCESS_TIME[] = "FEEDAS.PA_ADREST_PROCESS_TIME";
// pa_adrest 网络耗时
const char PA_ADREST_IT_TIME[] = "FEEDAS.PA_ADREST_IT_TIME";

// unionid_process响应时间，按流量平均
const char UNIONID_PROCESS_TIME[] = "FEEDAS.UNIONID_PROCESS_TIME";

// req monitor item
const char PV_MONITOR[] = "pv_monitor";
const char SHOW_WINFO_SET[] = "show_winfo_set";
const char SHOW_IDEA_SET[] = "show_idea_set";
const char SHOW_USER_SET[] = "show_user_set";
const char SHOW_DISLIKE_SET[] = "show_dislike_set";
const char SHOW_DISLIKE_ENTITY_SET[] = "show_dislike_entity_set";
const char SHOW_FDMC_SET[] = "show_fdmc_set";

// upin monitor item
const char DT_INTEREST[] = "dt_interest";
const char DT_INTENT[] = "dt_intent";
const char UPIN_USER_SET[] = "upin_user_dedup_set";
const char UPIN_IDEA_SET[] = "upin_ideaid_dedup_set";
const char UPIN_PLAN_SET[] = "upin_planid_dedup_set";
const char UPIN_MATCH_TYPE11_SET[] = "upin_match_type11_dedup_set";
const char UPIN_DSTREAM_TIMEOUT_NUM[] = "upin_dstream_timeout_num";
const char UPIN_MINOS_TIMEOUT_NUM[] = "upin_minos_timeout_num";
const char UPIN_DSTREAM_TIME_AVG[] = "upin_dstream_time_avg";
const char UPIN_MINOS_TIME_AVG[] = "upin_minos_time_avg";

const char UPIN_KEY_WISE_DIRECTIONAL_CROWD[] = "msa-erised";

// kaiwu monitor item
const char KW_EI_QUERY[] = "kaiwu_ei_query_list";
const char KW_PAL_QUERY[] = "kaiwu_partial_query_list";
const char KW_QP_QUERY[] = "kaiwu_qp_intent_list";
const char KW_QUERY[] = "kaiwu_query_list";
const char KW_INTEREST[] = "kaiwu_interest_list";
const char KW_LT_INTENT[] = "lt_intent_crowds";
const char KW_CUR_LT[] = "user_current_locations";
const char KW_HISTORY_LT[] = "user_historical_locations";
const char KW_APP[] = "app_infos";
const char KW_LOOKLIKE[] = "looklike_crowds";
const char KW_PA_RT[] = "pa_rt_tags";
const char KW_PA_IT[] = "pa_it_tags";
const char KW_PA_KT[] = "pa_kt_list";
const char KW_PA_USER_PROF[] = "pa_user_profile_list";
const char KW_PA_PC_QUERY[] = "pa_pc_query";
const char KW_PA_WISE_QUERY[] = "pa_wise_query";

// ums monitor item
const char UMS_SHORT_ATTENTION[] = "ums_attention_short_attentions_list";
const char UMS_SHORT_DISLICK_ATTENTION[] = "ums_attention_short_dislike_attention_list";
const char UMS_SHORT_RECENT_CLICK[] = "ums_attention_short_recent_click_list";
const char UMS_NES_SUB_CATEGORY[] = "ums_news_sub_category_list";
const char UMS_ATTENTION_STATICS_CLICK_SHOW[] = "ums_attention_statics_click_show_list";
const char UMS_NRES_CATEGORY[] = "ums_news_category_list";
const char UMS_ATTENTION_VIDEO[] = "ums_attention_video_list";
const char UMS_SHORT_ATTENTION_SIZE[] = "ums_short_attention_size";
const char UMS_ATTENTION_VIDEO_SIZE[] = "ums_attention_video_size";

// query monitor item
const char ORI_QUERY_KEY[] = "ori_num";
const char NO_CPM_TRADE_FILTER_KEY[] = "no_cpm_trade";
const char CPM_FILTER_KEY[] = "cpm_flt";
const char TRADE_FILTER_KEY[] = "trade_flt";
const char INTENTQ_FILTER_KEY[] = "intentq_flt";
const char SELF_DEDUP_KEY[] = "self_dedup";
const char SHOWNINFO_DEDUP_KEY[] = "show_dedup";
const char UPIN_DEDUP_KEY[] = "upin_dedup";
const char FORUM_BLACKLIST_NUM[] = "forum_blacklist";
const char REMAIN_QUERY_KEY[] = "remain_num";

// pa monitor item
const char PA_PAT_RT_FEA_NUM[] = "pa_pat_rt_fea_num";

// strategy monitor item
const char AUTHENTIC_KEY[] = "authentic";
const char UNAUTHENTIC_KEY[] = "unauthentic";

const char ORI_KEY[] = "ori_num";
const char DISLIKE_USERID_FLT_KEY[] = "dislike_userid_flt";
const char DISLIKE_FLT_KEY[] = "dislike_flt";
const char DISLIKE_TRADE2_FLT_KEY[] = "dislike_trade2_flt";
const char DISLIKE_HIGH_LEVEL_TRADE2_FLT_KEY[] = "dislike_high_level_trade2_flt";
const char RICHQ_FLT_KEY[] = "richq_flt";
const char RICHQ_IDEAID_FLT_KEY[] = "richq_ideaid_flt";
const char RICHQ_TRADEID_FLT_KEY[] = "richq_tradeid_flt";
const char RICHQ_TITLE_FLT_KEY[] = "richq_title_flt";
const char RICHQ_BRAND_FLT_KEY[] = "richq_brand_flt";
const char RICHQ_PICSIGN_FLT_KEY[] = "richq_picsign_flt";
const char RICHQ_USERID_FLT_KEY[] = "richq_userid_flt";
const char RICHQ_SUBJECT_FLT_KEY[] = "richq_subject_flt";
const char SHOW_WINFO_FLT_KEY[] = "show_winfo_flt";
const char UPIN_WINFO_FLT_KEY[] = "upin_winfo_flt";
const char SHOW_USER_FLT_KEY[] = "show_user_flt";
const char UPIN_USER_FLT_KEY[] = "upin_user_flt";
const char SHOW_IDEA_FLT_KEY[] = "show_idea_flt";
const char UPIN_IDEA_FLT_KEY[] = "upin_idea_flt";
const char XBOX_IDEA_FLT_KEY[] = "xbox_idea_flt";
const char XBOX_BRAND_FLT_KEY[] = "xbox_brand_flt";
const char UPIN_PLAN_FLT_KEY[] = "upin_plan_flt";
const char BS_TRUNCATE_KEY[] = "bs_truncate";
const char TOTAL_IDEA_LIMIT_FLT_KEY[] = "total_idea_limit_flt";
const char MATCHTYPE_IDEA_LIMIT_FLT_KEY[] = "matchtype_idea_limit_flt";
const char TRADE2_BL_FLT_KEY[] = "trade2_bl_flt";
const char USER_BL_FLT_KEY[] = "user_bl_flt";
const char PLAN_BL_FLT_KEY[] = "plan_bl_flt";
const char IDEA_BL_FLT_KEY[] = "idea_bs_flt";
const char WINFO_BL_FLT_KEY[] = "winfo_bl_flt";
const char MINBID_FLT_KEY[] = "minbid_flt";
const char URL_MINBID_FLT_KEY[] = "url_minbid_flt";
const char CTR_FLT_KEY[] = "ctr_flt";
const char CPM_FLT_KEY[] = "cpm_flt";
const char BRAND_FREQ_CPM_FLT_KEY[] = "brand_freq_cpm_flt";
const char USER_DEDUP_KEY[] = "user_dedup";
const char UNIT_DEDUP_KEY[] = "unit_dedup";
const char PLAN_DEDUP_KEY[] = "plan_dedup";
const char AS_TRUNCATE_KEY[] = "as_truncate";
const char ADV_REAMIN_KEY[] = "adv_remain";
const char CONSTANT_SPEED_FLT_KEY[] = "constant_speed_flt";
const char OVER_CHARGE_FLT_KEY[] = "over_charge_flt";
const char SUBJECT_DEDUP_KEY[] = "subject_dedup";
const char BRAND_DEDUP_KEY[] = "brand_dedup";
const char TITLE_DEDUP_KEY[] = "title_dedup";
const char TRADE2_DEDUP_KEY[] = "trade2_dedup";
const char UPIN_SUBJECT_FLT_KEY[] = "upin_subject_flt";
const char UPIN_BRAND_FLT_KEY[] = "upin_brand_flt";
const char ROIQ_THRD_FLT_KEY[] = "roiq_thrd_flt";
const char DYNAMIC_VCG_FLT_KEY[] = "dynamic_vcg_flt";
const char WCONVQ_THRD_FLT_KEY[] = "wconvq_thrd_flt";
const char PROCESS_MT_3_TO_1_FLT_KEY[] = "process_mt_3_to_1_flt";
const char OC_BT_FLT_KEY[] = "oc_bt_flt";
const char BUDGET_PACING_FLT_KEY[] = "budget_pacing_flt_key";
const char OC_VC_FLT_KEY[] = "oc_vc_flt";
const char BID_KEY[] = "bid";
const char PRICE_KEY[] = "price";
const char CHARGE_RATE_KEY[] = "charge_rate";
const char CTRQ_KEY[] = "ctrq";
const char CLOSEQ_KEY[] = "closeq";
const char UPIN_TITLE_SIM_FLT_KEY[] = "upin_title_sim_flt";
const char UPIN_TRADE2_FLT_KEY[] = "upin_trade2_flt";
const char SHOW_TRADE2_FLT_KEY[] = "show_trade2_flt";
const char TOTAL_SAME_USER_IDEA_LIMIT_FLT_KEY[] = "total_same_user_idea_limit_flt";
const char MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_KEY[] = "matchtype_same_user_idea_limit_flt";
const char UPIN_MT_FLT_KEY[] = "upin_mt_flt";
const char CHANNEL_TRADE_BL_FLT_KEY[] = "channel_trade_bl_flt";
const char OCPC_ANN_WHITE_LIST_DEL_KEY[] = "ocpc_ann_white_list_del_flt";
const char SRC_BID_TYPE_FLT_KEY[] = "src_bid_type_flt";
const char CPM_ADV_VERSION_CONTROL_FLT_KEY[] = "cpm_adv_version_control_flt";
const char OCPC_PLUS_RELEVANCE_DEL_KEY[] = "ocpc_plus_relavance_del_flt";
const char UBMQ_TRUNCATE_KEY[] = "ubmq_truncate";
const char ADVQ_THRD_FLT_KEY[] = "advq_thrd_flt";
const char RIGQ_MINBID_FLT_KEY[] = "rigq_minbid_flt";
const char RIGQ_FLT_KEY[] = "rigq_flt";
const char RIGQ_CPM_FLT_KEY[] = "rigq_cpm_flt";
const char CLOSEQ_FLT_KEY[] = "closeq_flt";
const char PIC_TRANSFER_FLT_KEY[] = "pic_transfer_flt";
const char EPLAYQ_KEY[] = "eplayq";
const char EPLAYQ_FLT_KEY[] = "eplayq_flt";
const char OCPC_SEC_MINOBID_FLT_KEY[] = "ocpc_sec_minobid_flt";
const char PARA_RIGQ_FLT_KEY[] = "para_rigq_flt";
const char PARA_POS_FLT_KEY[] = "para_pos_flt";
const char PARA_NID_FLT_KEY[] = "para_nid_flt";
const char FINAL_MT_FIL_KEY[] = "final_mt_flt";
const char REFRESH_STATE_COUNT_BLK_FLT_KEY[] = "refresh_state_count_blk_flt";
const char NOVEL_COMB_FLT_KEY[] = "novel_comb_flt";
const char PIC_BIG_TRANSFER_SMALL_FLT_KEY[] = "pic_big_transfer_small_flt";
const char FINAL_REFRESH_STATE_COUNT_BLK_FLT_KEY[] = "final_refresh_state_count_blk_flt";

// roiq 分trans_type维度监控
const char ROIQ[] = "roiq";
const int OCPC_LEVEL_SIZE = 3;
const int TRANS_TYPE_SIZE = 6;

//wconvq monitor
const char WCONVQ[] = "wconvq";
const int OCPC_CLICK_MODE_SIZE = 4;

//BESROIQ
const char BESROIQ[] = "besroiq";

//VIDEOROIQ
const char VIDEOROIQ[] = "videoroiq";

// besroideepq
const char BESROIDEEPQ[] = "besroideepq";

const char COVER[] = "cover";
const char AVG[] = "avg";
int req_process_register_monitor();
int uas_process_register_monitor();
int upin_process_register_monitor();
int kaiwu_process_register_monitor();
int lite_kaiwu_process_register_monitor();
int litesearch_redis_process_register_monitor();
int unionid_process_register_monitor();
int adrest_process_register_monitor();
int ann_search_register_monitor();
int feedproxy_process_register_monitor();
int rta_process_register_monitor();
int pat_process_register_monitor();
int usercenter_process_register_monitor();
int strategy_process_register_monitor();
int post_process_register_monitor();
int response_process_register_monitor();
int user_embedding_process_register_monitor();
int audience_retarget_process_register_monitor();
int feedbes_xbox_register_monitor();
int feedbes_user_xbox_center_register_monitor();
int redis_process_register_monitor();
int adrest_xbox_register_monitor();
int xboxcenter_process_register_monitor();
int intentservice_process_register_monitor();
int pa_pre_process_register_monitor();
int pa_post_process_register_monitor();
int pa_adrest_process_register_monitor();
int pa_bdrp_process_register_monitor();
int redis_cluster_process_register_monitor();
int redis_cluster_post_process_register_monitor();
// register monitor
int register_monitor_item(const char* name);

int register_monitor_item(
        const char* src_id,
        const char* name,
        std::vector<bsl::string>& item_vector,
        const char* tag);

int register_monitor_item(
        const char* src_id,
        const char* name,
        std::vector<bsl::string>& type_vector,
        std::vector<bsl::string>& item_vector,
        const char* tag);
//register roiq monitor
int register_roiq_monitor_item(const char* name);

// register wconvq monitor
int register_wconvq_monitor_item(const char* name);

int register_monitor_item_format(char* format, ...);

int add_monitor_item(int value, char* format, ...);
int record_adv_monitor(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        int reason,
        int num);

int record_adv_info_monitor(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist);

int check_adv_type(advt_data_t* adv);
uint32_t check_match_type(advt_data_t* adv);

int monitor_record_q(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        const char* q_name,
        uint32_t q_value,
        uint32_t advlist_size);

int mapping_ecom_monitor_idx(uint32_t trans_type);

int monitor_record_ecom_q(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        const char* q_name,
        uint32_t q_value,
        const std::vector<uint32_t>& ecom_advlist);

int monitor_record_q_advlist(
        im::remix::QueryContext* q_ctx,
        const std::vector<std::string>& q_names,
        uint32_t advlist_size);

int monitor_record_q_value(
        im::remix::QueryContext* q_ctx,
        const char* q_name,
        uint32_t q_value);

int monitor_record_general_value(
        im::remix::QueryContext* q_ctx,
        const float general_value,
        const char* general_small_name,
        const char* general_big_name);

int record_src_adv_funnel_info(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        int src_id_idx,
        int reason,
        int num);
}
}
}

#define GET_MONITOR_ITEM(name, src_id, item_vector, key) \
    do\
    {\
        const MonitorDesc* monitor_desc = PD()->get_monitor_desc(name);\
        CHECK_STAT((monitor_desc != NULL), -1, "module[%s] monitor desc is null", name);\
        const SrcDesc* src_desc = PD()->get_monitor_src_desc(monitor_desc, src_id);\
        char item_list[FEEDAS_MAX_LINE_SIZE] = {0};\
        if (src_desc == NULL) {\
            snprintf(item_list, sizeof(item_list), "%s", monitor_desc->key##_default().c_str());\
            CDEBUG_LOG("module[%s] src[%s] use default %s[%s]", \
                    name, src_id, #key, monitor_desc->key##_default().c_str());\
        } else {\
            snprintf(item_list, sizeof(item_list), "%s", src_desc->key().c_str());\
            CDEBUG_LOG("module[%s] src[%s] use config %s[%s]", \
                    name, src_id, #key, src_desc->key().c_str());\
        }\
        if (0 != strcmp("", item_list)) {\
            boost::split(item_vector, item_list, boost::is_any_of(","));\
        }\
    } while (0)

#define FEEDAS_ADD_MONITOR_CHECK(path, value)\
{\
    if (PD()->monitor_item_set.find(path) != PD()->monitor_item_set.end()) {\
        bsl::string key = path;\
        if (key.find(COVER) != std::string::npos) {\
            FEEDAS_ADD_MONITOR_FLOAT(path, value);\
            CDEBUG_LOG("item[%s] FEEDAS_ADD_MONITOR_FLOAT", path);\
        } else if (key.find(AVG) != std::string::npos) {\
            FEEDAS_ADD_MONITOR(path, value);\
            CDEBUG_LOG("item[%s] FEEDAS_ADD_MONITOR", path);\
        } else {\
            CDEBUG_LOG("item[%s] not valid", path);\
        }\
    } else {\
        CDEBUG_LOG("item[%s] not in monitor_item_set", path);\
    }\
}\

#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UBMONITOR_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
