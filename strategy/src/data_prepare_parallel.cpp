// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: data_prepare_parallel.cpp
// Create time: 2022-04-25
// Description: 

#include "data_prepare.h"
#include "data_prepare_parallel.h"
#include "data_manager_module.h"
#include "predict_schema_defines.h"
#include "strategy_xbox.h"
#include "strategy_process_module.h"
#include "litesearch_redis_process_module.h"

// name : data_prepare
// plugin_name : set_user_trade_new
// alive : 1
// plugin_name : set_status_before_predictor
// alive : 1

namespace feed::feedas {

namespace ubmonitor {
int record_adv_monitor(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        int reason,
        int num);
}

using im::remix::QueryContext;

extern const char* FEEDDNNIMAGEQ_NAME ;
extern const char* FEEDDNNIMAGEQV_NAME ;
extern const char* FEEDDNNIMAGEQ_SMALL_NAME ;

int set_k12flq_ad(im::remix::QueryContext* q_ctx, iterator& iter, const std::set<int> & support_transtype_set);
int set_roiq_predict_transtype(iterator& iter, 
        std::map<uint32_t, uint32_t>& predict_transtype_mapping_dict, uint32_t roiq_hack_transtype);
int set_target_roiq_model_id(QueryContext* q_ctx, const PluginParams* params, 
        iterator& iter, std::map<uint32_t, int>&);
int set_ocpc_feedback_params(QueryContext* q_ctx, const PluginParams* params, 
        iterator& iter, std::set<int>& feedback_mod_set);
int set_bes_antiq_strategy_params(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_vvq_strategy_params(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_vvq_new_strategy_params(QueryContext* q_ctx, const PluginParams* params, iterator& iter);

int set_aid_trade_src_mt_ratio(QueryContext* q_ctx, uint64_t gid,
                const PluginParams* params, iterator& iter, void* extra_params, int run_level);

int set_is_bes_tag_target_ad(iterator& iter);
int set_is_remarket_adv(iterator& iter);
int set_is_bes_tag_target_ad(iterator& iter);
int seek_ltvq_multi_class_dict(iterator& iter);
int seek_pricedist_profile(iterator& iter);
int seek_adv_dca_info(iterator& iter);
int seek_sdpa_union_feature_info(iterator& iter);
int seek_sdpa_union_feature_info_fix(iterator& iter);
int set_is_get_bs_mtq(iterator& iter);

int set_user_trade_new_set_status(adv_list_t* advlist);

int set_new_adv_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_remaindeeproiq_gx_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_winq_gx_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_remarketq_gx_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_dislikeq_based_ctr_thr(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_reverse_exp_as(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int all_tag_adv_compute(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_rigq_cpm_thr(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_default_clkq(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_roi_smartbid_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int get_deeproiq_coec_info(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_deep_trade_id(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_avg_convq_new(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpm_cmatch_feedback_params(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpm_feedback_params(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_lp_title_keyword(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_download_lp_info(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_unitid_attention(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_plus_strategy_enable(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_transid(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_videoroiq_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_storeroiq_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_mt_transform_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_openscreen_mt_transform_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_topview_mt_transform_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_deep_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_deeproiq_gx_bitmap(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bv(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_adv_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ltvq_multi_class_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_optimize_deepcvr_ads_new(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_mt_process_info(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_deep_his(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_ocpc_deep_ad_bid_coef(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_gbdt_deeproiq_fea_value(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int predict_gbdt_deeproiq(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_gbdt_scvrq_fea_value(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int predict_gbdt_scvrq(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int video_adv_compute(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_vitical_adjust_support_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_adjust_support_ratio_with_miningtype(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_adjust_support_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_bes_antou_adjust_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int bes_compet_boost_shuaci_func(QueryContext* q_ctx, const PluginParams* params);
int set_rrate(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int seek_preconvq_dict(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int seek_preconvq_dict(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_need_reshow(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int seek_feedpayq_dict(QueryContext* q_ctx, const PluginParams* params, iterator& iter);

int set_target_url_roomid(QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params);
int crowd_package_parallel_filter(QueryContext* q_ctx, adv_list_t* advlist);

int set_unitid_history_cvr(im::remix::QueryContext* q_ctx, iterator& iter);
int special_control_ocpx_feedback(im::remix::QueryContext* q_ctx, iterator& iter);
int set_roiq_idmapping_feature(im::remix::QueryContext* q_ctx, iterator& iter);
int get_deeproiq_coec_info(im::remix::QueryContext* q_ctx, iterator& iter);
int set_optimize_deepcvr_ads(im::remix::QueryContext* q_ctx, iterator& iter);
int set_deep_ocpx_readjust_info(im::remix::QueryContext* q_ctx, iterator& iter);
int set_roiq_ecommerce_goodinfo(im::remix::QueryContext* q_ctx, iterator& iter);
int set_bes_idmapping_feature(im::remix::QueryContext* q_ctx, iterator& iter);
int set_cold_boot_ucf_roiq_idmapping(im::remix::QueryContext* q_ctx, iterator& iter);
int set_bes_third_adx_price_bid_ratio(im::remix::QueryContext* q_ctx, iterator& iter);
int seek_bes_feedpayq_bucket_dict(im::remix::QueryContext* q_ctx, iterator& iter);

int set_feedroiq_predictor_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_k12flq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_slideq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_vc_novelcvrq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_vc_rewardcvrq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_vc_tbcvrq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_examq_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_feedasq_ad_model_predictor_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_feedasq_ad_model_predictor_new_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_feedeplayq_predictor_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_eplay_convq_predictor_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_sort_cache_advlist_truncate(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_eshow_freq_control_prepare(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);
int set_skip_cache_advlist(QueryContext* q_ctx, const PluginParams* params, adv_list_t* advlist);

bool feedbesroiq_condition(QueryContext* q_ctx);
bool rewardvideoroiq_condition(im::remix::QueryContext* q_ctx);
bool feedbesroihq_ori_condition(im::remix::QueryContext* q_ctx);
bool videoroiq_condition(im::remix::QueryContext* q_ctx);
bool set_dt_interest_info(im::remix::QueryContext* q_ctx);
bool seek_sdk_profile(im::remix::QueryContext* q_ctx);
bool cuid_interest_in_game(im::remix::QueryContext* q_ctx);

int set_user_trade_tag_based_thr_adj_ratio(QueryContext* q_ctx, const PluginParams* params);

uint32_t adapt_pw_ph_gcd(uint32_t pw_ratio, uint32_t ph_ratio);

int set_besctrq_cache_stat(QueryContext* q_ctx);
int parse_besctrq_cache_stat_response(int& besctrq_cache_stat,
        bsl::string& redis_key, baidu::rpc::RedisResponse& redis_response);

struct set_user_trade_new_t : public ParallelStrategyPluginBase {
    int process(
        uint64_t gid, const PluginParams* params, int shard_num,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt);
};

REGISTER_PARALLEL_STRATEGY_PLUGIN(set_user_trade_new, set_user_trade_new_t);
REGISTER_PARALLEL_STRATEGY_PLUGIN(set_status_before_predictor, set_status_before_predictor_t);

int set_user_trade_new_t::process(
        uint64_t gid, const PluginParams* params, int shard_num,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt) {

    return set_user_trade_new(q_ctx, gid, params, advlist, NULL, GID_LEVEL);
}

char PID_CID_MAP[] = "pid_cid_map";
int set_status_before_predictor_t::preprocess(
        uint64_t gid, const PluginParams* params,
        QueryContext* q_ctx, ParallelStrategyPluginRuntime* p_plg_rt) {

    plugin_data_t& plugin_data = *reinterpret_cast<plugin_data_t*>(p_plg_rt->plugin_data);
    if (g_switches_on(roiq_model_support_new_transtype)) {
        roiq_predict_transtype_map(plugin_data.predict_transtype_mapping_dict);
    }

    if (g_switches_on(seperate_roiq_model)) {
        get_transtype_model_id_mapping(plugin_data.transtype_model_id_mapping_dict);
        ThreadData& td = TD(q_ctx);
        td.need_request_besroiq = (feedbesroiq_condition(q_ctx) || rewardvideoroiq_condition(q_ctx));
        if (g_switches_on(enable_feedbesroihq)) {
            td.need_request_besroihq = feedbesroihq_ori_condition(q_ctx);
        }
    }

    if (g_switches_on(enable_bes_winq_request)){
        set_request_winq(q_ctx);
    }
    
    if (g_switches_on(enable_videoroiq)) {
        ThreadData& td = TD(q_ctx);
        td.need_request_videoroiq = videoroiq_condition(q_ctx);
    }

    if (g_switches_on(bes_mvp_trade_new)) {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        int32_t p_id = aspreq_data.region_idx[0];
        int32_t c_id = aspreq_data.region_idx[1];
        std::tuple<int32_t, int32_t> keys[] = {
            {p_id, c_id},
            {p_id, -1},
        };
        PidCidMap::seek_any(keys, [&](const auto* item) {
            td.virtual_pcid = item->new_id();
            CDEBUG_LOG("pid[%d] cid[%d] map to new id[%d]", p_id, c_id, td.virtual_pcid);
            return true;
        });
    }

    plugin_data.is_need_preconvq = false;
    if (g_switches_on(use_adv_need_request_preconvq)) {
        if (g_switches_on(enable_preconvq) && PD()->global_params_conf->preconvq_usage_type() != 0) {
            ThreadData& td = TD(q_ctx);
            // preconvqÃ¤Â½ÂÃ§ÂÂ¨Ã¤ÂºÂÃ¨Â¢Â«Ã¥ÂÂcmatchÃ§ÂÂÃ¥Â®ÂÃ¥ÂÂÃ§ÂÂ¨Ã¦ÂÂ·
            if (predict::preconvq_condition(q_ctx) && td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                parse_string_into_int_set(PD()->global_params_conf->preconvq_transtype_list(), td.need_request_preconvq);
                plugin_data.is_need_preconvq = true;
            }
        }
    } else if (g_switches_on(enable_preconvq)) {
        ThreadData& td = TD(q_ctx);
        parse_string_into_int_set(PD()->global_params_conf->preconvq_transtype_list(), td.need_request_preconvq);
    }

    ThreadData& td1 = TD(q_ctx);
    parse_string_into_int_set(PD()->global_params_conf->k12flq_transtype_list(), td1.transtype_need_request_k12flq);

    set_dt_interest_info(q_ctx);

    plugin_data.pre_eplayq_cond = (params->is_needed_eplayq() || 
            (params->is_wifi_needed_eplayq() 
             && TD(q_ctx).aspreq_data.nettype == MOB_NET_TYPE_WIFI));
    
    if (g_switches_on(enable_unit_grayscale_release)) {
        std::string para_str = PD()->global_params_conf->feedback_unitid_mod_list();
        parse_string_into_int_set(para_str, plugin_data.feedback_mod_set);
        CDEBUG_LOG("feedback_unitid_mod_list is %s", para_str.c_str());
    }

    plugin_data.roiq_hack_transtype = 0;
    
    if (g_switches_on(roiq_activate_tower_tag)) {
        ThreadData& td = TD(q_ctx);
        td.global_tower_tag = 0;
        if (is_src_in_config(PD()->global_params_conf->roiq_activate_ios_srcids(), 
                    td.aspreq_data.src_id[0]) || td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            td.global_tower_tag = 1;
        }
        CDEBUG_LOG("set global_tower_tag[%d]", td.global_tower_tag);
    }

    // Â»Ã±ÃÂ¡boostÂ²ÃÃÃÂµÂ±ÃÂ°ÃÂ±Â¿Ãpv_ratio
    if (g_switches_on(boost_budget_control_ctcvr_thr)) {
        // Â»Ã±ÃÂ¡ÂµÂ±ÃÂ°Â·ÃÃÃÃÂ±Â¿Ã
        time_t now_time;
        struct tm _tm;
        struct tm* timeinfo = NULL;
        time(&now_time);
        timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&now_time, &_tm) : localtime(&now_time));
        uint32_t hour = timeinfo->tm_hour;
        uint32_t minute = timeinfo->tm_min;
        uint32_t curr_minute = hour * 60 + minute;
        CDEBUG_LOG("boost strategy get curr minute time[%u]", curr_minute);
        // Â²Ã©Â´ÃÂ±Ã­Â»Ã±ÃÂ¡ÂµÂ±ÃÂ°Â·ÃÃÃÃÂ±Â¿Ãpv_ratio
        uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
        const feed::feedas::new_dict::z::BoostTimePvRatioDict::V* dict_res_ptr = NULL;
        if ((dict_res_ptr = BoostTimePvRatioDict::seek(src_id, curr_minute)) != NULL) {
            TD(q_ctx)._boost_time_pv_ratio = dict_res_ptr->pv_ratio();
            CDEBUG_LOG("src_id[%u] set thread data boost_time_pv_ratio[%.4f]", src_id, TD(q_ctx)._boost_time_pv_ratio);
        }
    }
 
    // ÃÃ¨ÃÃÃÂ¸Â¶Â¨ÃÂªÂ»Â¯ÃÃ ÃÃÃÃÂµÃÃÃ·ÃÂ¿Â°ÃÃÃ»ÂµÂ¥,ÃÃÂ±ÃÂ°ÃÃÃ»ÂµÂ¥ÃÃÃÃ¢ÂµÃÂ¹Ã£Â¸Ã¦ 
    if (g_switches_on(enable_feedroiq_transtype_control)) {
        uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
        uint32_t conf_size = PD()->feedroiq_transtype_control_conf->roiq_transtype_conf_size();

        plugin_data.is_in_whitelist_vec.resize(conf_size, true); // not filter by default
    }

    // bes_assistq å´è¶£é¨æ§
    if (g_switches_on(enable_bes_assistq) && g_switches_on(enable_bes_assistq_with_interest_threshold)) {
        const std::string& bes_assistq_interest_list = PD()->global_params_conf->bes_assistq_interest_list();
        ThreadData& td = TD(q_ctx);
        CDEBUG_LOG("bes_assistq_with_interest_threshold interest_list size [%lu]", td._interest_list.size());
        std::vector<interest_t> query2interest_vec = td._interest_list;
        for (uint32_t idx = 0; idx < query2interest_vec.size(); idx++) {
            uint64_t interest_id = query2interest_vec[idx].id;
            if (is_src_in_config(bes_assistq_interest_list, interest_id)) {
                td.bes_assistq_hit_interest = true;
                CDEBUG_LOG("bes_assistq_hit_interest [%lu]", interest_id);
                break;
            } 
        } 
    }

    // seek sdk profile
    if (g_switches_on(enable_pricedist_sdk_profile)) {
        seek_sdk_profile(q_ctx);
    }

    plugin_data.need_request_unified_feedroiq_novel = false;
    if (g_switches_on(enable_unified_feedroiq_novel)) {
        const std::string& novel_srcid_str = PD()->global_params_conf->unified_feedroiq_novel_srcids();
        uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
        if (is_src_in_config(novel_srcid_str, src_id)) {
            plugin_data.need_request_unified_feedroiq_novel = true;
        }
    }

    if (g_switches_on(parse_iadid_ex_for_besroiq_model_fix)) {
        std::vector<uint64_t> tmp_iad_ex_list;
        aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
        aspreq_data.iad_applist_appid_all.clear();
        aspreq_data.iad_applist_appid.clear();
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

        // 解析嗅探有效性，用来构造ios当前媒体可嗅探的appid
        // 此时app是否安装的逻辑应该为：
        // 1. 若app_id在aspreq_data.iad_applist_appid中，则为已安装；
        // 2. 否则，若app_id在aspreq_data.ios_iad_effective_appid_set中，则为未安装；
        // 3. 否则为未知
        std::vector<uint64_t> iad_ex_effective_vec;
        if (g_switches_on(ios_active_add_na_url) && aspreq_data.os_id == MOB_OS_ID_IPHONE && !aspreq_data.iad_ex_effective.empty()) {
            parse_string_into_uint64_vector(aspreq_data.iad_ex_effective, iad_ex_effective_vec);
            CDEBUG_LOG("iad_ex_effective_vec size[%u]", iad_ex_effective_vec.size());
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

            if (g_switches_on(ios_active_add_na_url) 
                    && index_of_iad_ex < iad_ex_effective_vec.size() && (iad_ex_effective_vec[index_of_iad_ex] >> index_of_iad_bit) & 1 == 1) {
                aspreq_data.ios_iad_effective_appid_set.insert(app_id);
                CDEBUG_LOG("ios_iad_effective_appid_set add app_id[%llu]", app_id);
            }
        }
        CDEBUG_LOG("iad applist appid all size:[%d], iad applist appid :[%d]", aspreq_data.iad_applist_appid_all.size(),aspreq_data.iad_applist_appid.size());
    }

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    
    plugin_data.need_set_unified_feedroiq_livevideo_prod_status = false;
    const std::string& unified_feedroiq_livevideo_prod_srcids = PD()->global_params_conf->unified_feedroiq_livevideo_prod_srcids();
    if (is_src_in_config(unified_feedroiq_livevideo_prod_srcids, src_id)) {
        plugin_data.need_set_unified_feedroiq_livevideo_prod_status = true;
    }

    if (params->is_set_original_query_hack()) {
        CDEBUG_LOG("set_original_query_hack");
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        if (aspreq_data.original_query[0] == 0 ||
            (strlen(aspreq_data.original_query) == 1 && aspreq_data.original_query[0] == '-')) {
            CDEBUG_LOG("aspreq_data.original_query before is:[%s]", aspreq_data.original_query);
            char* query_hack = "hack";
            snprintf(aspreq_data.original_query, FEED_MAX_QUERY_LEN, query_hack);
            CDEBUG_LOG("aspreq_data.original_query is hacked:[%s]", aspreq_data.original_query);
        }
    }

    ThreadData& td = TD(q_ctx);
    bool is_immersive_play = td.aspreq_data.is_chenjin;
    if (params->is_immersive()) {
        is_immersive_play = true;
    }
    td.is_immersive_play = is_immersive_play;
    CDEBUG_LOG("is_immersive_play is %d", td.is_immersive_play);


    if (g_switches_on(enable_besctrq_cache_stat) && 
            td._ls_cache_info.besctrq_cache_stat_send) {
        set_besctrq_cache_stat(q_ctx);
    }

    if (g_switches_on(buy_sell_interact_with_redis)) {
        prepare_buy_sell(q_ctx);
    }

    if (g_switches_on(buy_sell_asp_log_v8)) {
        std::string temp;
        uint32_t reply_size = td.iaa_buy_redis.get_response()->reply_size();
        if (reply_size > 0) {
            get_redis_reply_text(td.iaa_buy_redis.get_response()->reply(0), temp);
        }

        base::string_appendf(&td.iaa_buy_redis_read_info, "%u|%u|%u|%u|%s", 
                td.iaa_buy_redis.redis_recv_stat, // 是否join
                td.iaa_buy_redis.get_cntl()->Failed(), // 请求是否成功
                td.iaa_buy_redis.redis_response_value, // redis返回值
                reply_size, // redis实际返回数量
                temp.c_str() // redis第一个返回值
            );
    }

    return 0;
}

int set_status_before_predictor_t::postprocess(
        uint64_t gid, const PluginParams* params,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt) {

    if (g_switches_on(enable_cache_interact_q_truncate)) {
        set_sort_cache_advlist_truncate(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_eshow_freq_control)) {
        // deviceid eshow freq control set status
        set_eshow_freq_control_prepare(q_ctx, params, advlist);
    }

    if (g_switches_on(move_plugin_to_data_prepare_parallel)) {
        if (g_switches_on(enable_skip_cache)) {
            set_skip_cache_advlist(q_ctx, params, advlist);
        }
    }
    
    set_feedroiq_predictor_advlist(q_ctx, params, advlist);

    set_k12flq_advlist(q_ctx, params, advlist);

    if (g_switches_on(enable_slideq)) {
        set_slideq_advlist(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_vc_novelcvrq)) {
        set_vc_novelcvrq_advlist(q_ctx, params, advlist);
    }
    
    if (g_switches_on(enable_vc_rewardcvrq)) {
        set_vc_rewardcvrq_advlist(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_vc_tbcvrq)) {
        set_vc_tbcvrq_advlist(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_examq_rank_idea_filter)) {
        TD(q_ctx).examq_cur_rank = 1;
        set_examq_advlist(q_ctx, params, advlist);
    }
    if (g_switches_on(enable_examq_rank_refresh_dict_idea_filter)) {
        TD(q_ctx).examq_cur_rank = 1;
        set_examq_advlist(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_feedasq_ad_model_split)) {
        set_feedasq_ad_model_predictor_advlist(q_ctx, params, advlist);
    }
    
    if (g_switches_on(enable_split_eplayq_adv_list) && ( 
            !(g_switches_on(enable_videofeedasq_feedeplayq) && predict::videofeedasq_condition(q_ctx)) ||
            params->is_access_single_eplayq())) {
        set_feedeplayq_predictor_advlist(q_ctx, params, advlist);
    }
    
    set_eplay_convq_predictor_advlist(q_ctx, params, advlist);
    

    if (g_switches_on(autobid_strategy)) {
        send_autobid_redis_mget(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_one_click_lift)) {
        send_one_click_lift_redis(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_aigc_product_title)) {
        read_agic_product_title(q_ctx, params, advlist);
        CDEBUG_LOG("aigc_pro_tit_2 run read_agic_product_title in data_prepare_parallel");
    }

    if (!g_switches_on(move_plugin_to_data_prepare_parallel)) {
        if (g_switches_on(enable_skip_cache)) {
            set_skip_cache_advlist(q_ctx, params, advlist);
        }
    }
    
    plugin_data_t& plugin_data = *reinterpret_cast<plugin_data_t*>(p_plg_rt->plugin_data);
    for (auto&& advs : plugin_data.transtype_control_advs) {
        for (auto&& adv : advs) {
            RECORD_ADV_MONITOR(q_ctx, adv, TRANSTYPE_CONTROL_FLT_NUM, -1);
        }
    }

    for (auto&& advs: plugin_data.iaa_self_filter_advs) {
        for (auto&& adv : advs) {
            RECORD_ADV_MONITOR(q_ctx, adv, IAA_SELF_FLT_NUM, -1);
            CDEBUG_LOG("delete adv[%u] for iaa_self_filter", adv->user_id);
        }
    }

    for (auto&& advs: plugin_data.dirty_device_filter_advs) {
        for (auto&& adv : advs) {
            RECORD_ADV_MONITOR(q_ctx, adv, DIRTY_DEVICE_FLT_NUM, -1);
            CDEBUG_LOG("delete adv[%u] for dirty_device_filter", adv->user_id);
        }
    }
    if (g_switches_on(enable_bes_click_freq) && g_switches_on(bes_click_freq_fix_record)) {
        for (auto&& advs: plugin_data.clk_freq_filter_advs) {
            for (auto&& adv : advs) {
                RECORD_ADV_MONITOR(q_ctx, adv, BES_CLICK_FREQ_FIL_NUM, -1);
                CDEBUG_LOG("delete adv[%u] for clk_freq_filter_advs", adv->user_id);
            }
        }
    }
    
    return 0;
}

int set_status_before_predictor_t::process(
        uint64_t gid, const PluginParams* params, int shard_num,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt) {

    plugin_data_t& plugin_data = *reinterpret_cast<plugin_data_t*>(p_plg_rt->plugin_data);
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    // bsl::ResourcePool pool;

    if (g_switches_on(enable_feedbesroihq_coldboost_level)) {
        adv_coldboost(q_ctx, advlist);
    } 
    
    if (g_switches_on(autobid_reset)) {
        reset_autobid(q_ctx, advlist);
    }

    if (g_switches_on(autobid_with_budget_exp_framwork)) {
        set_enable_autobid(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_retreat_trade_adcpm_support)) {
        retreat_trade_adcpm_support(q_ctx, params, advlist);
    }

    if (g_switches_on(adjust_adcpm_ratio_beforehead)) {
        // adjust_adcpm_ratio_beforehead
        set_adjust_adcpm_ratio_beforehead(q_ctx, params, advlist);
    }

    if (g_switches_on(enable_adcpm_ratio_traced)) {
        // flow adcpm_ratio traced
        set_trace_adcpm_ratio(q_ctx, params, advlist);
    }

    // ÈËÈº·ÖÁ÷¹¦ÄÜ, »á¹ýÂËÂú×ãÌõ¼þµÄÒ»Ð©¹ã¸æ, ¸Ã¹¦ÄÜ½öÓÃÓÚ²¿·Ö¿Í»§µÄÈËÈº°üA/BÊµÑé
    // Ô¤¼Æ2022-09-01Ç°¹¦ÄÜ»áÇåÀíµô,ÈçÓÐÑÓÆÚÐèÒªÇëÁªÏµzhangxuepei or wujianwei
    if (g_switches_on(enable_crowd_package_parallel)){
        crowd_package_parallel_filter(q_ctx, advlist);
    }

    // ÃÃ¨ÃÃÃÂ¸Â¶Â¨ÃÂªÂ»Â¯ÃÃ ÃÃÃÃÂµÃÃÃ·ÃÂ¿Â°ÃÃÃ»ÂµÂ¥,ÃÃÂ±ÃÂ°ÃÃÃ»ÂµÂ¥ÃÃÃÃ¢ÂµÃÂ¹Ã£Â¸Ã¦ 
    if (g_switches_on(enable_feedroiq_transtype_control)) {
        uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
        uint32_t conf_size = PD()->feedroiq_transtype_control_conf->roiq_transtype_conf_size();

        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            bool is_filter = false;
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                for (int i = 0; i < conf_size; ++i) {
                    const FeedroiqTranstypeConf& t_conf = PD()->feedroiq_transtype_control_conf->roiq_transtype_conf(i);
                    if (adv->trans_type == t_conf.trans_type()) {
                        if (t_conf.has_src_id_range()){
                            string srcid_whitelist = t_conf.src_id_range();
                            is_filter = is_filter || !is_src_in_config(srcid_whitelist, src_id);
                        }
                        if (t_conf.has_pay_type_range()) {
                            string paytype_whitelist = t_conf.pay_type_range();
                            is_filter = is_filter || !is_src_in_config(paytype_whitelist, adv->pay_type);
                        }
                        break;
                    }
                }
            }
            if (is_filter) {
                CDEBUG_LOG("transtype_control: filter adv, ideaid[%lu] src_id[%u] trans_type[%u] pay_type[%u]",
                    adv->idea_id, src_id, adv->trans_type, adv->pay_type);
                DEBUG_RECORD_DELETED_ADV(adv, "transtype control filter");
                plugin_data.transtype_control_advs[shard_num].push_back(adv);
                iter = advlist->delete_adv(iter, TRANSTYPE_CONTROL_FLT_NUM);
            } else {
                ++iter;
                CDEBUG_LOG("transtype_control: skip adv, ideaid[%lu] src_id[%u] trans_type[%u] pay_type[%u]",
                    adv->idea_id, src_id, adv->trans_type, adv->pay_type);
            }
        }

    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        
        ThreadData& td = TD(q_ctx);

        // iaa 过滤逻辑
        {
            advt_data_t* adv = *iter;
            int32_t filter_id = set_baseinfo(q_ctx, iter);
            if (filter_id > 0) {
                advlist->delete_adv_new(iter, filter_id);
                if (filter_id == IAA_SELF_FLT_NUM) {
                    plugin_data.iaa_self_filter_advs[shard_num].push_back(adv);
                } else if (filter_id == DIRTY_DEVICE_FLT_NUM) {
                    plugin_data.dirty_device_filter_advs[shard_num].push_back(adv);
                } else {
                    plugin_data.iaa_self_filter_advs[shard_num].push_back(adv); // 兜底
                }
                continue;
            } else if (filter_id < 0) {
                continue;
            }
        }

        // 点击频控过滤, 当前部分圈选生效
        if (g_switches_on(enable_bes_click_freq)) {
            advt_data_t* adv = *iter;
            int32_t filter_id = check_clk_freq_status(q_ctx, iter);
            if(filter_id > 0) {
                CDEBUG_LOG("delete adv[%u] for click freq control", adv->user_id);
                advlist->delete_adv_new(iter, filter_id);
                if (g_switches_on(bes_click_freq_fix_record)) {
                    plugin_data.clk_freq_filter_advs[shard_num].push_back(adv); 
                }
                continue;
            } else if (filter_id < 0) {
                continue;
            }
        }

        set_k12flq_ad(q_ctx, iter, td.transtype_need_request_k12flq);
        if (g_switches_on(add_deeproiq_coec_info)) {
            CDEBUG_LOG("get deeproiq coec info");
            get_deeproiq_coec_info(q_ctx, iter);
        }
        CDEBUG_LOG("set wconvq before predictor");
        set_convq_unable(q_ctx, params, iter);
        set_is_bes_tag_target_ad(iter);
        set_is_remarket_adv(iter);
        if (g_switches_on(roiq_model_support_new_transtype)) {
            set_roiq_predict_transtype(iter, plugin_data.predict_transtype_mapping_dict, plugin_data.roiq_hack_transtype);
        }
        if (g_switches_on(seperate_roiq_model)) {
            set_target_roiq_model_id(q_ctx, params, iter, plugin_data.transtype_model_id_mapping_dict);
        }
        if (params->is_set_avg_convq()) {
            if (g_switches_on(ocpc_click)) {
                set_avg_convq_new(q_ctx, params, iter);
            } else {
                set_avg_convq(q_ctx, params, iter);
            }
        }
        CDEBUG_LOG("set ocpc trans before predictor");
        set_ocpc_trans(q_ctx, params, iter);
        if (g_switches_on(enable_splay_profile)) {
            CDEBUG_LOG("set splay_profile for adv");
            advt_data_t* adv = *iter;
            uint32_t trade2_meg_tem = adv->trade2_meg;
            if (trade2_meg_tem != 0) {
                if (td.rt_trade2_playtimes_map.find(trade2_meg_tem) != td.rt_trade2_playtimes_map.end()) {
                    parse_uint32_vector_into_string_withindex(td.rt_trade2_playtimes_map[trade2_meg_tem], 
                        adv->trade2_playtime_list);
                    CDEBUG_LOG("get trade2_playtime_list[%s], ideaid[%lu]", adv->trade2_playtime_list.c_str(), adv->idea_id);
                }
            }
            uint64_t brand_sign_tem = adv->brand_sign;
            if (brand_sign_tem != 0) {
                if (td.rt_brandsign_playtimes_map.find(brand_sign_tem) != td.rt_brandsign_playtimes_map.end()) {
                    parse_uint32_vector_into_string_withindex(td.rt_brandsign_playtimes_map[brand_sign_tem], 
                        adv->brand_playtime_list);
                    CDEBUG_LOG("get brand_playtime_list[%s], ideaid[%lu]", adv->brand_playtime_list.c_str(), adv->idea_id);
                }
            }
        }

        if (g_switches_on(ocpc_feedback)) {
            CDEBUG_LOG("ocpc bid and jifeibi feedback"); 
            set_ocpc_feedback_params(q_ctx, params, iter, plugin_data.feedback_mod_set);
        }
        
        if (g_switches_on(bes_enable_antiq_func)) {
            CDEBUG_LOG("set bes antiq strategy info");
            set_bes_antiq_strategy_params(q_ctx, params, iter);
        }
        
        if (g_switches_on(bes_enable_vvq_func)) {
            CDEBUG_LOG("set bes vvq strategy info");
            if (g_switches_on(bes_enable_vvq_func_roiq)) {
                set_bes_vvq_new_strategy_params(q_ctx, params, iter);
            } else {
                set_bes_vvq_strategy_params(q_ctx, params, iter);
            }
        }

        if (g_switches_on(optimize_deepcvr_v2)) {
            std::string optimize_deepcvr_deep_transtypes = \
                    PD()->global_params_conf->optimize_deepcvr_deep_transtypes();
            if (is_src_in_config(optimize_deepcvr_deep_transtypes, (*iter)->deep_trans_type)) {
                set_optimize_deepcvr_ads_new(q_ctx, params, iter);
            }
        } else if (g_switches_on(enable_optimize_deepcvr)) {
            std::string optimize_deepcvr_deep_transtypes = \
                    PD()->global_params_conf->optimize_deepcvr_deep_transtypes();
            if (is_src_in_config(optimize_deepcvr_deep_transtypes, (*iter)->deep_trans_type)) {
                set_optimize_deepcvr_ads(q_ctx, iter);
            }
        }

        if (g_switches_on(ocpm_cmatch_feedback)) {
            set_ocpm_cmatch_feedback_params(q_ctx, params, iter);
        } else {
            if (g_switches_on(ocpm_feedback)) {
                CDEBUG_LOG("ocpm bid and jifeibi feedback"); 
                set_ocpm_feedback_params(q_ctx, params, iter);
            }
        }

        if (g_switches_on(set_deep_ocpx_readjust_info)) {
            CDEBUG_LOG("set deep ocpx ad's reajust info");
            set_deep_ocpx_readjust_info(q_ctx, iter);
        }
        if (g_switches_on(lp_title_keyword)) {
            CDEBUG_LOG("landing page title and keywords"); 
            set_lp_title_keyword(q_ctx, params, iter);
        }
        if (g_switches_on(download_lp_dict)) {
            CDEBUG_LOG("download landing page information dict"); 
            set_download_lp_info(q_ctx, params, iter);
        }
        if (g_switches_on(unitid_attention)) {
            CDEBUG_LOG("unitid attention dict");
            set_unitid_attention(q_ctx, params, iter);
        }
        if (g_switches_on(set_ocpc_plus_strategy_enable)) {
            set_ocpc_plus_strategy_enable(q_ctx, params, iter);
        }

        CDEBUG_LOG("g_switches_on set_ocpc_transid");
        set_ocpc_transid(q_ctx, params, iter);

        if (g_switches_on(enable_ocpc_manual_bidratio)) {
            CDEBUG_LOG("g_switches_on enable_ocpc_manual_bidratio");
            set_ocpc_manual_bidratio(q_ctx, params, iter);
        }

        if (g_switches_on(en_ocpc_level_bid_ratio)) {
            CDEBUG_LOG("g_switches_on en_ocpc_level_bid_ratio");
            set_ocpc_level_bid_ratio(q_ctx, params, iter);
        }

        if (g_switches_on(enable_adv_dca_info_dict)) {
            seek_adv_dca_info(iter);
        }

        if (g_switches_on(enable_sdpa_union_feature_info)) {
            seek_sdpa_union_feature_info(iter);
        }

        if (g_switches_on(enable_sdpa_union_feature_info_fix)) {
            seek_sdpa_union_feature_info_fix(iter);
        }

        if (g_switches_on(adapt_picture_replace) && params->replace_picture_in_cmatch()){
            advt_data_t* adv = *iter;
            ThreadData& td = TD(q_ctx);
            aspreq_data_t& aspreq_data = td.aspreq_data;
            uint32_t cmatch = aspreq_data.cmatch[0];
            //CDEBUG_LOG("image_type output cmatch[%u] adpt_width[%s] adapt_heigt[%s]",
            //cmatch,aspreq_data.adapt_pic_width,aspreq_data.adapt_pic_height); 
            const feed::feedas::new_dict::z::AdaptPictureImageTypeDict::V* image_type_res_ptr = NULL;
            if ((image_type_res_ptr = AdaptPictureImageTypeDict::seek(
                cmatch, aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height)) != NULL){
                adv->image_type = image_type_res_ptr->image_type();
                CDEBUG_LOG("image_type seek cmatch[%u] adpt_width[%s] adapt_heigt[%s] image_type[%u]",
                cmatch, aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height,
                image_type_res_ptr->image_type());
            }
            else if ((image_type_res_ptr = AdaptPictureImageTypeDict::seek(
                0, aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height)) != NULL){
                adv->image_type = image_type_res_ptr->image_type();
                CDEBUG_LOG("image_type seek adpt_width[%s] adapt_heigt[%s] image_type[%u]",
                aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height,
                image_type_res_ptr->image_type());
            }
            else{
                //image_type default value : 0
                adv->image_type = 0;
                CDEBUG_LOG("do not get the corresponding image_type");
            }
        }
        else{
            CDEBUG_LOG("not open the switch:image_type");
        }

        if (params->enable_cpv_open_eplayq()
                && ((*iter)->bid_type == CPV_BID_TYPE)) {
            (*iter)->pre_eplayq_cond = true;
        } else {
            (*iter)->pre_eplayq_cond = plugin_data.pre_eplayq_cond;
        }
        if ((*iter)->pre_eplayq_cond) {
            (*iter)->default_eplayq = params->default_eplayq();
        }
        set_predictor_mt_id(q_ctx, params, iter);
        if (g_switches_on(enable_new_scvr_model)) {
            set_scvrq_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_e2eq)) {
            set_e2eq_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_eshow_convq)) { 
            set_eshow_convq_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq)) {
            set_unified_feedroiq_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_assist)) {
            set_unified_feedroiq_assist_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_grade)) {
            set_unified_feedroiq_grade_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_ltv)) {
            set_unified_feedroiq_ltv_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_novel) && plugin_data.need_request_unified_feedroiq_novel) {
            set_unified_feedroiq_novel_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_dislikeasnnq)) {
            set_feeddislikeasnnq_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_roiq_model_for_ocpm_only)) {
           set_feedroiq_ocpm_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_videoroiq)) {
            CDEBUG_LOG("set videoroiq bitmap");
            set_videoroiq_bitmap(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_credit)) {
            set_unified_feedroiq_credit_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_livevideo)) {
            set_unified_feedroiq_livevideo_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_turnup)) {
            set_unified_feedroiq_turnup_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_store_link)) {
            set_unified_feedroiq_store_link_status(q_ctx, params, iter);
        }
        if (g_switches_on(enable_unified_feedroiq_livevideo_prod) 
                && plugin_data.need_set_unified_feedroiq_livevideo_prod_status) {
            set_unified_feedroiq_livevideo_prod_status(q_ctx, params, iter);
        }
   
        if (TD(q_ctx).bes_mt_transform_need == 1) {
            set_bes_mt_transform_status(q_ctx, params, iter);
            CDEBUG_LOG("enable set_bes_mt_transform_status[%u]",
                (*iter)->bes_mt_transform_flag);
        }
        if (g_switches_on(open_screen_cut_bes_only)) {
            if ((g_switches_on(bes_open_screen_size_adapt_v2) && !TD(q_ctx).skip_splice_open_screen)
                    || g_switches_on(enable_extract_url_apk_videoid_from_json)) {
                set_bes_open_screen_size_adapt_status(q_ctx, iter, nullptr);
            }
        } else {
            if ((g_switches_on(bes_open_screen_size_adapt_v2) && !TD(q_ctx).skip_splice_open_screen)
                    || g_switches_on(enable_extract_url_apk_videoid_from_json)) {
                set_bes_open_screen_size_adapt_status(q_ctx, iter, nullptr);
            }
        }
        if (g_switches_on(enable_openscreen_mt_transform) && TD(q_ctx).aspreq_data.is_openscreen_src) {
            set_openscreen_mt_transform_status(q_ctx, params, iter);
        }
        if (g_switches_on(topview_add_pic_mt) && TD(q_ctx).aspreq_data.is_topview_placeid) {
            set_topview_mt_transform_status(q_ctx, params, iter);
        }
        
        if (g_switches_on(enable_seperate_deeproiq_model)
                || g_switches_on(enable_bes_deeproiq_model) || g_switches_on(enable_bes_paydeeproiq_model)
                || g_switches_on(enable_bes_rawdeeproiq_model)) { 
            set_ocpc_deep_status(q_ctx, params, iter);
            CDEBUG_LOG("set_ocpc_deep_status before predictor adv[%lu],is_ocpc_deep[%u]",
                            (*iter)->idea_id, (*iter)->is_ocpc_deep);
            set_deeproiq_gx_bitmap(q_ctx, params, iter);
            CDEBUG_LOG("set_deeproiq_gx_bitmap before predictor adv[%lu], model_bitmap[%x]",
                            (*iter)->idea_id, (*iter)->model_bitmap);
        }
        
        if (g_switches_on(enable_bes_remaindeeproiq_framework)) {
            set_remaindeeproiq_gx_bitmap(q_ctx, params, iter);
        }

        if (g_switches_on(enable_bes_winq_request) && TD(q_ctx).need_request_beswinq) {
            set_winq_gx_bitmap(q_ctx, params, iter);
        }

        if (g_switches_on(enable_bes_remarketq_framework)) {
            set_remarketq_gx_bitmap(q_ctx, params, iter);
        }

        if (g_switches_on(enable_bes_assistq)) {
            set_bes_assistq_status(q_ctx, params, iter);
        }

        if (g_switches_on(enable_set_bv)) {
            set_bv(q_ctx, params, iter);
        }
        if (g_switches_on(enable_set_adv_status)) {
            set_adv_status(q_ctx, params, iter);
        }

        if (g_switches_on(add_roiq_unitid_history_cvr)) {
            int ret = set_unitid_history_cvr(q_ctx, iter);
            if (ret != 0){
                CWARNING_LOG("unitid:%lu set_unitid_history_cvr failed!", 
                    (*iter)->unit_id);
            }
            int tmp_idx = 0;
            for (auto i = (*iter)->unitid_history_cvr_vec.begin(); i != (*iter)->unitid_history_cvr_vec.end(); i++) {
                CDEBUG_LOG("unit_id:%lu history_cvr_ele_%d=[%.6g]", 
                (*iter)->unit_id, tmp_idx, *i);
                tmp_idx ++;
            }
        }

        if (g_switches_on(add_ecommerce_good_fea)) {
            int ret = set_roiq_ecommerce_goodinfo(q_ctx, iter);
            if (ret != 0){
                CWARNING_LOG("ideaid:%lu unitid:%lu set_ecommerce_good_fea failed!", 
                    (*iter)->unit_id, (*iter)->idea_id);
            }
            CDEBUG_LOG("idea_id:%lu spu_id=[%s] spu_price:[%s] spu_product_name=[%s]", 
                (*iter)->idea_id, (*iter)->spu_id.c_str(), 
                (*iter)->spu_price.c_str(), (*iter)->spu_product_name.c_str());
        }

        if (g_switches_on(enable_bes_idmapping)) {
            // bes idmapping
            int ret = set_bes_idmapping_feature(q_ctx, iter);
            CDEBUG_LOG("bes idmapping feature: userid:[%u] planid:[%lu] unitid:[%lu] ideaid:[%lu]",
                    (*iter)->user_id, (*iter)->plan_id, (*iter)->unit_id, (*iter)->idea_id);

            if (ret != 0) {
                CWARNING_LOG("bes idmappping failed: userid:%u planid:%lu unitid:%lu ideaid:%lu", 
                        (*iter)->user_id, (*iter)->plan_id, (*iter)->unit_id, (*iter)->idea_id);
            }
            CDEBUG_LOG("bes idmapping success: userid[%u] planid[%lu] unitid[%lu] ideaid[%lu] transid[%u] mtid[%u] " \
                "brand[%s] title[%s]: mp_userid[%u] mp_planid[%lu] mp_unitid[%lu] " \
                "mp_ideaid[%lu] mp_transid[%u] mp_mtid[%u] mp_brand[%s] mp_title[%s] mp_transtype[%u] mp_deeptranstype[%u]", 
                (*iter)->user_id, (*iter)->plan_id, (*iter)->unit_id, (*iter)->idea_id, (*iter)->trans_id,
                (*iter)->mt_id, (*iter)->brand.c_str(), (*iter)->title.c_str(), (*iter)->mp_userid, 
                (*iter)->mp_planid, (*iter)->mp_unitid, (*iter)->mp_ideaid, (*iter)->mp_transid, 
                (*iter)->mp_mtid, (*iter)->mp_brand.c_str(), (*iter)->mp_title.c_str(), (*iter)->mp_transtype, (*iter)->mp_deeptranstype);
        }

        // ÃÃÂ¹Ã£Â¸Ã¦ÃÃ¤ÃÃ´Â¶Â¯UCF-idmappingÂ²ÃÃÃ·Â£Â¬ÃÃ«Â¶Ãocpc_common_tagÃÃ4Â»Ã²8
        if (g_switches_on(cold_boot_ucf_roiq_idmapping)) {
            if (((*iter)->ocpc_common_tag & COLD_BOOT_UCF) == COLD_BOOT_UCF
                    || ((*iter)->ocpc_common_tag & COLD_BOOT_UCF_XBOX) == COLD_BOOT_UCF_XBOX) {
                CDEBUG_LOG("adv[%lu] ocpc_common_tag[%u] hit ucf-idmapping strategy", (*iter)->idea_id, (*iter)->ocpc_common_tag);

                int ret = set_cold_boot_ucf_roiq_idmapping(q_ctx, iter);
                if (ret != 0){
                    CWARNING_LOG("adv:[%lu] set cold boot ucf roiq idmapping feature failed!", (*iter)->idea_id);
                }
                CDEBUG_LOG("adv[%lu] ocpc_common_tag[%u], mp_userid[%u] mp_planid[%lu] mp_unitid[%lu] " \
                        "mp_ideaid[%lu] mp_transid[%u] mp_mtid[%u] mp_brand[%s] mp_title[%s]", (*iter)->idea_id, 
                        (*iter)->ocpc_common_tag, (*iter)->mp_userid, (*iter)->mp_planid, (*iter)->mp_unitid, 
                        (*iter)->mp_ideaid, (*iter)->mp_transid, (*iter)->mp_mtid, (*iter)->mp_brand.c_str(), 
                        (*iter)->mp_title.c_str());
            }
        }

        if (g_switches_on(use_adv_need_request_preconvq)) {
            if (g_switches_on(enable_preconvq) && plugin_data.is_need_preconvq) {
                advt_data_t* adv = *iter;
                ThreadData& td = TD(q_ctx);
                // preconvqÃ¤Â½ÂÃ§ÂÂ¨Ã¤ÂºÂÃ¨Â¢Â«Ã¥ÂÂtrans_typeÃ§ÂÂoCPCÃ¤ÂºÂÃ©ÂÂ¶Ã¦Â®ÂµÃ¥Â¹Â¿Ã¥ÂÂ
                if (adv->bid_type == OCPC_BID_TYPE
                    && (adv->ocpc_level == OCPC_SECOND_LEVEL)
                    && td.need_request_preconvq.find(adv->trans_type) != td.need_request_preconvq.end()) {
                    adv->need_request_preconvq = true;
                }
            }
        }

        // set feedpayq model bitmap for mingtou & roi optimize
        if (g_switches_on(pay_roi_optimize_mingtou)) {
            advt_data_t* adv = *iter;
            const std::string& feedpayq_roi_bid_srcids = PD()->global_params_conf->feedpayq_roi_bid_srcids();
            const std::string& feedpayq_roi_bid_transtype_list = PD()->global_params_conf->feedpayq_roi_bid_transtype_list();
            const int src_id = TD(q_ctx).aspreq_data.src_id[0];
            if (adv->ocpc_level == OCPC_SECOND_LEVEL
                    && g_switches_on(parse_roi_info)
                    && is_src_in_config(feedpayq_roi_bid_srcids, src_id)
                    && is_src_in_config(feedpayq_roi_bid_transtype_list, adv->trans_type)
                    && adv->use_roi == 1
                    && adv->roi_ratio > 0) {
                adv->model_bitmap |= FEEDPAYQ_MODEL;
                adv->feedpayq_roi_optimize_mingtou_flag = 1;
                CDEBUG_LOG(
                        "adv[%lu] src_id[%d], trans_type[%d], use_roi[%d], roi_ratio[%d], hit "
                        "pay_roi_optimize_mingtou",
                        adv->idea_id,
                        src_id,
                        adv->trans_type,
                        adv->use_roi,
                        adv->roi_ratio);
            }
        }

        if (g_switches_on(enable_feedpayroiq) && g_switches_on(enable_feedpayroiq_new)) {
            set_feedpayroiq_status(q_ctx, params, iter);
        }

        if (g_switches_on(enable_ltvq_multi_class) && seek_ltvq_multi_class_dict(iter)) {
            set_ltvq_multi_class_status(q_ctx, params, iter);
        }

        if (g_switches_on(enable_pricedist_sdk_profile)) {
            seek_pricedist_profile(iter);
        }

        // Ã¥Â®Â¢Ã¦ÂÂ·Ã¤Â½ÂÃ©ÂªÂÃ¥Â¯Â¹Ã¦ÂÂ°Ã¥Â®Â¢Ã¦ÂÂ·Ã¨Â®Â¾Ã§Â½Â®new_adv_flagÃ¥Â­ÂÃ¦Â®Âµ
        if (g_switches_on(set_new_adv_flag)) {
            set_new_adv_status(q_ctx, params, iter);
        }

        if (g_switches_on(use_mapped_deep_trans_type) || g_switches_on(enable_deep_trade_id)) {
            set_deep_trade_id(q_ctx, params, iter);
        }

        if (g_switches_on(deserialize_json_if_bs_miss)) {
            deserialize_json_if_bs_miss(q_ctx, params, iter, nullptr);
        }

        if (g_switches_on(enable_video_quality_score_ratio_set_before_query_predict)
                && params->set_video_quality_score_ratio()) {
            set_video_quality_score_ratio(q_ctx, params, iter, nullptr);
        }
        if (g_switches_on(get_videoid_from_bs)) {
            modify_videoid_from_bs(q_ctx, params, iter);
        }

        if (g_switches_on(get_videourl_from_bs)) {
            modify_videourl_from_bs(q_ctx, params, iter);
        }
        
        if (g_switches_on(get_duration_from_bs)) {
            modify_duration_from_bs(q_ctx, params, iter);
        }

        if (g_switches_on(bes_open_screen_size_adapt_user_whitelist)) {
            set_bes_open_screen_flag_by_user(q_ctx, iter);
        }
        if (g_switches_on(enable_video_content_tag_profile)) {
            seek_video_content_tag(q_ctx, params, iter);
        }
        
        if (g_switches_on(enable_game_category)) {
            seek_game_category(iter);
        }

        if (g_switches_on(enable_bes_app_pair)) {
            seek_ad_app_pair(q_ctx, iter);
        }
        set_buy_sell(q_ctx, iter);

        if (g_switches_on(iap_support_v1)) {
            set_iap_info(q_ctx, iter);
        }
        // set newtrade userid profile
        if (g_switches_on(enable_new_trade_profile_v1)) {
            set_newtrade_userid_profile(q_ctx, params, iter);
        }

        {
            set_user_info(q_ctx, iter);
        }

    }

    advlist->compact_list();
    return 0;
}

} // namespace feed::feedas
