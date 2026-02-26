// Copyright (C) 2018 Baidu.com, Inc. All rights reserved
// @author junxie (xiejun02@baidu.com)
// @brief 
#include "feedas_user_xbox_center_module.h"
#include <string_view>
#include "ul_sign.h"
#include "nad_liveroom.pb.h"
#include "feedas_defines.h"
#include "common_data_struct.h"
#include "feedas_gflags.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_utils.h"
#include "intent_xbox.pb.h"
#include "xbox_freq_control.pb.h"
#include "xbox_async_next_req.pb.h"
#include "xbox_haokan_cuid_tag.pb.h"
#include "xbox_brand_freq_control.pb.h"
#include "bes_user.pb.h"
#include "user_history_click.pb.h"
#include "user_history_click_entity.pb.h"
#include "shoubai_cache_bidword.pb.h"
#include "feedas_lib_md5.h"
#include "feed_graph_user_vec_xbox.pb.h"
#include "strategy_xbox.pb.h"
#include "novel_scene.pb.h"
#include "bes_interest_xbox.pb.h"
#include "bes_attention.pb.h"
#include "bes_clk_conv_profile.pb.h"
#include "bes_mtj_profile.pb.h"
#include <xbuiltin/DictV2.h>
#include "xboxcenter_process_module.h"
#include "base/string_splitter.h"
#include "feedas_thread_data.h"
#include "xbox_videoq_profile.pb.h"
#include "xbox_ue_threshold.pb.h"
#include "feed_bes_assistq_xbox.pb.h"
#include "bes_interested_term.pb.h"
#include "assist_attention.pb.h"
#include "feed_e_commerce_deepcfq_xbox.pb.h"
#include "bes_trade_game_profile.pb.h"
#include "bes_lp_sdk_profile.pb.h"
#include "bes_cuidbook.pb.h"
#include "bes_long_gs.pb.h"
#include "bes_at_cuidbook.pb.h"
#include "buy_sell.pb.h"
#include "bes_user_action.pb.h"
#include "bes_user_action_xbox.pb.h"
#include "bes_user_action_xbox_exp.pb.h"
#include "eshow_freq_control_crowds.pb.h"
#include "bes_iaa_freq_crowd.pb.h"
#include "smart_flow_util.h"

const std::string MOD_NAME = "FeedUserXboxCenterModule";

namespace feed {
namespace feedas{
MODULE_REGISTER(FeedUserXboxCenterModule);
static const uint32_t MAX_VIDEO_TIME = 180; 
static const uint32_t MIN_VIDEO_TIME = 7;
static const uint32_t BES_USER_ACTION_MAX_FIELDS_NUM = 14;

extern bool att_term_sort_by_rank_score(const attention_rank_item& item1, const attention_rank_item& item2);
extern bool occasion_sort_by_start_time(const video_occasion_t& item1, const video_occasion_t& item2);
char BES_REALTIME_QUERY_WHITELIST[] = "bes_realtime_query_whitelist";
//打印 notice 日志
void FeedUserXboxCenterQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    //在此添加需要的notice日志
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    if (g_switches_on(enable_clique_graph_user_vec_size_to_notice)) {
        if (g_switches_on(enable_clique_graph_scene_vec_from_xbox)) {
            notice_log.appendf("cgu=%d|%d ", 
                td._clique_graph_user_vectors.size(), td._clique_graph_scene_vec_vaild_cnt);
        } else {
            notice_log.appendf("cgu=%d ", td._clique_graph_user_vectors.size());
        }
    }
    if (g_switches_on(enable_u2i_mega_user_vec_size_to_notice)) {
        CDEBUG_LOG("mega_scenevec_uservec=%lu|%lu", td._mega_scenevec_cnt, td._bes_recall_u2i_mega_model_uservecs.size());
        notice_log.appendf("mega=%lu|%lu", td._mega_scenevec_cnt, td._bes_recall_u2i_mega_model_uservecs.size());
    }
    return;
}

//添加监控项
void FeedUserXboxCenterQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    FEEDAS_ADD_MONITOR(ubmonitor::FEEDAS_USER_XBOX_CENTER_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

im::remix::remix_ret_t FeedUserXboxCenterModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedUserXboxCenterModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedUserXboxCenterModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::feedbes_user_xbox_center_register_monitor(), im::remix::REMIX_ERROR, "failed to register monitor for feedas_user_xbox_center_module");
    return im::remix::REMIX_GO_ON;
}

char ESHOW_FREQ_CONTROL_DICT[] = "eshow_freq_control_dict";
char BES_EFI_DEVICE_XBOX_TU_DICT[] = "bes_efi_device_xbox_tu_dict";
im::remix::remix_ret_t FeedUserXboxCenterModule::handle_data(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("FEEDBES_XBOX HANDLE_DATA ENTER!");
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    if (q_ctx == NULL) {
        CWARNING_LOG("FeedbesXbox q_ctx is NULL");
        return im::remix::REMIX_ERROR;
    }
    FeedUserXboxCenterQueryCtx* curr_ctx = get_self_context(q_ctx);
    if (curr_ctx == NULL) {
        CWARNING_LOG("FeedbesXbox curr_ctx is NULL");
        return im::remix::REMIX_ERROR;
    }
    MriLatencyTracer mri_tracer(&FEED_USER_XBOX);
    ThreadData& td = TD(q_ctx);

    yacl::YaclConfPtr<FeedbesXboxConf>& feedbes_config = 
        PD()->feedbes_xbox_conf;
    try {
        XboxParallelRequestManager xbox_Parallel_request_manager;
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        xbox_center::BesProfileXboxRequest bes_parral_request;
        xbox_center::SdkApplistParllelRequest sdk_applist_request;
        xbox_center::HistorySearchQueryParllelRequest history_search_request;
        xbox_center::XboxFreqControlSearchParllelRequest xbox_freq_control_search_request;
        xbox_center::XboxAsyncNextReqParllelRequest xbox_async_next_req_reqest;
        xbox_center::LongTermFeaParllelRequest long_term_fea_request;
        xbox_center::XboxBrandFreqControlSearchParllelRequest xbox_brand_freq_control_search_request;
        xbox_center::VideoFeatureSearchParllelRequest video_feature_search_request;
        xbox_center::HaokanInterestFeatureSearchParllelRequest haokan_interest_feature_request;
        xbox_center::HaokanCuidTagSearchParllelRequest haokan_cuid_tag_request;
        xbox_center::FeedInterestFeatureSearchParllelRequest feed_interest_feature_request;
        xbox_center::UserModelAttentionInfoSearchParllelRequest user_model_attention_info_request;
        xbox_center::UpinUserPreferenceParallelRequest user_preference_request;
        xbox_center::NovelSceneParallelRequest novel_scene_parral_request;
        xbox_center::BesAttentionParallelRequest bes_attention_parral_request;
        xbox_center::BesClkConvProfileParallelRequest bes_clk_conv_profile_parral_request;
        xbox_center::BesMtjProfileParallelRequest bes_mtj_profile_parallel_request;
        xbox_center::BesInterestedTermParallelRequest bes_interested_term_parallel_request;
        xbox_center::BesTradeGameProfileParallelRequest bes_trade_game_profile_parallel_request;
        xbox_center::UIDEmbedParallelRequestAhead uid_request;
        xbox_center::UserEmbOfGraphParllelRequest user_emb_of_graph_request;
        xbox_center::BesInterestParallelRequest user_interest_request;
        xbox_center::FeedGraphUserVecParllelRequest feed_graph_user_vec_request;
        xbox_center::FeedGraphMaterialUserVecParllelRequest feed_graph_material_user_vec_request;
        xbox_center::VideoqProfileParallelRequest videoq_profile_parral_request;
        xbox_center::UeThresholdParallelRequest ue_threshold_parallel_request;
        xbox_center::FeedBesAssistqParllelRequest feed_bes_assistq_request;
        xbox_center::UserHistoryClickParllelRequest user_history_click_request;
        xbox_center::UserHistoryClickEntityParllelRequest user_history_click_entity_request;
        xbox_center::ShoubaiCacheBwParllelRequest shoubai_cache_bw_request;
        xbox_center::CliqueGraphUserVecParllelRequest clique_graph_user_vec_request;
        xbox_center::SortqCliqueGraphUserVecParllelRequest sortq_clique_graph_user_vec_request;
        xbox_center::UserUnderstandSignalParllelRequest user_understand_signal_request;
        xbox_center::ActiveBlacklistParllelRequest active_blacklist_request;
        xbox_center::AssistAttentionParllelRequest assist_attention_request;
        xbox_center::FeedECommerceDeepcfqUserVecParllelRequest feed_e_commerce_deepcfq_request;
        xbox_center::BesLpSdkTimeProfileParallelRequest bes_lp_sdktime_profile_parallel_request;
        xbox_center::BesCuidbookParallelRequest bes_cuidbook_parallel_request;
        xbox_center::BesAtCuidbookParallelRequest bes_at_cuidbook_parallel_request;
        xbox_center::BesDxdInfoParallelRequest bes_dxd_info_parallel_request;
        xbox_center::BesQueryParallelRequest bes_query_parallel_request;
        xbox_center::BesUserActionParallelRequest bes_user_action_parallel_request;
        xbox_center::BesUserActionNewParallelRequest bes_user_action_new_parallel_request;
        xbox_center::BesLongGsParallelRequest bes_long_gs_parallel_request;
        xbox_center::BesRecallTradeModelRequest bes_recall_trade_model_request;
        xbox_center::BesRealTimeQueryRedis bes_realtime_query_redis;
        xbox_center::BesRecallU2iMegaModelRequest bes_recall_u2i_mega_model_request;
        xbox_center::BesYifangCrowdRequest bes_yifang_crowd_request;
        xbox_center::BesEfiDeviceWhiteListRequest bes_efi_device_whitelist_request;
        xbox_center::BesIaaFreqCrowdParllelRequest bes_iaa_freq_crowd_parallel_request;

        xbox_center::EshowFreqControlCrowdsParllelRequest eshow_freq_control_crowds_parallel_request;

        {
            bes_parral_request.set_data(q_ctx, get_proc_data());
            //如果需要增加新xbox，直接在这里修改就好
            const std::string &bes_xbox_table_name = 
                feedbes_config->bes_global_conf().xbox_table_name();
            CDEBUG_LOG("register_request table_name:%s", bes_xbox_table_name.c_str());
            if (xbox_Parallel_request_manager.register_request(bes_xbox_table_name.c_str(), 
                   &bes_parral_request) < 0) {
                CWARNING_LOG("register bes_xbox_table[%s] fail", bes_xbox_table_name.c_str());
            }
        }
        
        if (g_switches_on(sdk_applist_xbox)) {
            std::string use_applist_from_sdklog_srcids = PD()->global_params_conf->use_applist_from_sdklog_srcids();
            if (is_src_in_config(use_applist_from_sdklog_srcids, src_id)) {
                sdk_applist_request.set_data(q_ctx, get_proc_data());
                const std::string &applist_table_name = 
                    feedbes_config->bes_global_conf().applist_table_name();
                if (xbox_Parallel_request_manager.register_request(applist_table_name.c_str(), 
                        &sdk_applist_request) < 0) {
                    CWARNING_LOG("register applist_table[%s] fail", applist_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s", applist_table_name.c_str());
            }
        }

        if (g_switches_on(active_blacklist_xbox)) {
            std::string active_blacklist_xbox_srcids = PD()->global_params_conf->active_blacklist_xbox_srcids();
            if (is_src_in_config(active_blacklist_xbox_srcids, src_id)) {
                active_blacklist_request.set_data(q_ctx);
                const std::string &active_blacklist_table_name = 
                    PD()->global_params_conf->active_blacklist_table_name();
                if (xbox_Parallel_request_manager.register_request(active_blacklist_table_name.c_str(), 
                        &active_blacklist_request) < 0) {
                    CWARNING_LOG("register applist_table[%s] fail", active_blacklist_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s", active_blacklist_table_name.c_str());
            }
        }

        if (g_switches_on(eshow_freq_control_xbox)) {
            std::string eshow_freq_control_crowds_xbox_srcids = PD()->global_params_conf->eshow_freq_control_crowds_xbox_srcids();
            if (is_src_in_config(eshow_freq_control_crowds_xbox_srcids, src_id)) {
                bool hit_dict = false;
                if (td.aspreq_data.device_id[0] != '\0') {
                    bsl::string deviceid_media_groupid;
                    deviceid_media_groupid.appendf("%s_%s", td.aspreq_data.device_id, td.media_groupid.c_str());
                    CDEBUG_LOG("deviceid_media_groupid is [%s]", deviceid_media_groupid.c_str());

                    const feed::feedas::new_dict::z::EshowFreqControlDict::V* result_ptr = NULL;
                    if ((result_ptr = EshowFreqControlDict::seek(deviceid_media_groupid.c_str())) != NULL) {
                        td.eshow_freq_cnt = result_ptr->eshow_freq_cnt();
                        hit_dict = true;
                        CDEBUG_LOG("hit eshow_freq_control_dict, eshow_freq_cnt[%u]", td.eshow_freq_cnt);
                    }
                }

                // not hit dict, seek xbox
                if (!hit_dict) {
                    eshow_freq_control_crowds_parallel_request.set_data(q_ctx);
                    const std::string &eshow_freq_control_crowds_table_name = 
                        PD()->global_params_conf->eshow_freq_control_crowds_table_name();
                    if (xbox_Parallel_request_manager.register_request(eshow_freq_control_crowds_table_name.c_str(), 
                            &eshow_freq_control_crowds_parallel_request) < 0) {
                        CWARNING_LOG("register eshow_freq_control_crowds_table[%s] fail", eshow_freq_control_crowds_table_name.c_str());
                    }
                    CDEBUG_LOG("register_request table_name:%s", eshow_freq_control_crowds_table_name.c_str());
                }
            }
        }

        if (g_switches_on(bes_iaa_freq_crowd_xbox)) {
            std::string bes_iaa_freq_crowd_xbox_srcids = PD()->global_params_conf->bes_iaa_freq_crowd_xbox_srcids();
            if (is_src_in_config(bes_iaa_freq_crowd_xbox_srcids, src_id)) {
                bes_iaa_freq_crowd_parallel_request.set_data(q_ctx);
                const std::string &bes_iaa_freq_crowd_table_name = 
                    PD()->global_params_conf->bes_iaa_freq_crowd_table_name();
                if (xbox_Parallel_request_manager.register_request(bes_iaa_freq_crowd_table_name.c_str(), 
                        &bes_iaa_freq_crowd_parallel_request) < 0) {
                    CWARNING_LOG("register bes_iaa_freq_crowd_table_name[%s] fail", bes_iaa_freq_crowd_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s", bes_iaa_freq_crowd_table_name.c_str());
            }
        }
        
        if (g_switches_on(bes_user_emb_of_graph_in_user_xbox_center)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            std::string graph_srcids = PD()->global_params_conf->graph_srcids();
            if (is_src_in_config(graph_srcids, src_id)) {
                user_emb_of_graph_request.set_data(q_ctx);
                const std::string& bes_user_graph_vec_xbox = PD()->global_params_conf->bes_user_graph_vec_xbox();
                if (xbox_Parallel_request_manager.register_request(
                        bes_user_graph_vec_xbox.c_str(), &user_emb_of_graph_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register bes_user_graph_vec_xbox[%s] fail", bes_user_graph_vec_xbox.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", bes_user_graph_vec_xbox.c_str());
            }
        }

        if (g_switches_on(enable_clique_graph_user_vec_from_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& clique_graph_srcids = PD()->global_params_conf->clique_graph_user_vec_srcids();
            const std::string& clique_graph_user_vec_xbox_key_list = PD()->global_params_conf->clique_graph_user_vec_xbox_key_list();
            if (clique_graph_user_vec_xbox_key_list.length() > 0 && is_src_in_config(clique_graph_srcids, src_id)) {
                clique_graph_user_vec_request.set_data(q_ctx);
                const std::string& clique_graph_user_vec_xbox_name = PD()->global_params_conf->clique_graph_user_vec_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                        clique_graph_user_vec_xbox_name.c_str(), &clique_graph_user_vec_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register clique_graph_user_vec_xbox_name[%s] fail", clique_graph_user_vec_xbox_name.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", clique_graph_user_vec_xbox_name.c_str());
            }
        }

        if (g_switches_on(enable_sortq_clique_graph_user_vec_from_xbox) && 
            (g_switches_on(enable_sortq_clique_graph_use_new_devid) || g_switches_on(enable_sortq_clique_graph_use_old_devid))) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& sortq_clique_graph_srcids = PD()->global_params_conf->sortq_clique_graph_user_vec_srcids();
            const std::string& clique_graph_user_vec_xbox_key_list = PD()->global_params_conf->clique_graph_user_vec_xbox_key_list();
            if (clique_graph_user_vec_xbox_key_list.length() > 0 && is_src_in_config(sortq_clique_graph_srcids, src_id)) {
                sortq_clique_graph_user_vec_request.set_data(q_ctx);
                const std::string& sortq_clique_graph_user_vec_xbox_name = PD()->global_params_conf->sortq_clique_graph_user_vec_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                        sortq_clique_graph_user_vec_xbox_name.c_str(), &sortq_clique_graph_user_vec_request) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec user_xbox_center, register clique_graph_user_vec_xbox_name[%s] fail", 
                        sortq_clique_graph_user_vec_xbox_name.c_str());
                }
                CDEBUG_LOG("sortq_clique_graph_user_vec user_xbox_center, register_request table_name:%s", sortq_clique_graph_user_vec_xbox_name.c_str());
            }
        }

        if (g_switches_on(enable_user_understand_signal_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& user_understand_signal_xbox_srcids = PD()->global_params_conf->user_understand_signal_xbox_srcids();
            const std::string& user_understand_signal_xbox_key_list = PD()->global_params_conf->user_understand_signal_xbox_key_list();
            if (user_understand_signal_xbox_key_list.length() > 0 && is_src_in_config(user_understand_signal_xbox_srcids, src_id)) {
                user_understand_signal_request.set_data(q_ctx);
                const std::string& user_understand_signal_xbox_name = PD()->global_params_conf->user_understand_signal_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                        user_understand_signal_xbox_name.c_str(), &user_understand_signal_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register user_understand_signal_xbox_name[%s] fail", user_understand_signal_xbox_name.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", user_understand_signal_xbox_name.c_str());
            }
        }

        if (g_switches_on(user_history_click)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& user_history_click_srcids = PD()->global_params_conf->user_history_click_srcids();
            if (is_src_in_config(user_history_click_srcids, src_id)) {
                user_history_click_request.set_data(q_ctx);
                const std::string& user_history_click_xbox = PD()->global_params_conf->user_history_click_xbox();
                if (xbox_Parallel_request_manager.register_request(
                        user_history_click_xbox.c_str(), &user_history_click_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register user_history_click_xbox[%s] fail", user_history_click_xbox.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", user_history_click_xbox.c_str());
            }
        }

        if (g_switches_on(user_history_click_entity)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& user_history_click_entity_srcids = PD()->global_params_conf->user_history_click_entity_srcids();
            if (is_src_in_config(user_history_click_entity_srcids, src_id)) {
                user_history_click_entity_request.set_data(q_ctx);
                const std::string& user_history_click_entity_xbox = PD()->global_params_conf->user_history_click_entity_xbox();
                if (xbox_Parallel_request_manager.register_request(
                        user_history_click_entity_xbox.c_str(), &user_history_click_entity_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register user_history_click_entity_xbox[%s] fail", user_history_click_entity_xbox.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", user_history_click_entity_xbox.c_str());
            }
        }

        if (g_switches_on(enable_bes_interest_not_visit_goldengate)) {
            user_interest_request.set_data(q_ctx);

            const std::string& bes_interest_xbox = PD()->global_params_conf->bes_interest_xbox();
            if (xbox_Parallel_request_manager.register_request(
                    bes_interest_xbox.c_str(), &user_interest_request) < 0) {
                CWARNING_LOG("user_xbox_center, register bes_interest_xbox[%s] fail", bes_interest_xbox.c_str());
            }
            CDEBUG_LOG("user_xbox_center, register_request table_name:%s", bes_interest_xbox.c_str());
        }

        if (g_switches_on(shoubai_cache_bw)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& shoubai_cache_bw_srcids = PD()->global_params_conf->shoubai_cache_bw_srcids();
            if (is_src_in_config(shoubai_cache_bw_srcids, src_id)) {
                shoubai_cache_bw_request.set_data(q_ctx);
                const std::string& shoubai_cache_bw_request_xbox = PD()->global_params_conf->shoubai_cache_bw_request_xbox();
                if (xbox_Parallel_request_manager.register_request(
                        shoubai_cache_bw_request_xbox.c_str(), &shoubai_cache_bw_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register shoubai_cache_bw_request_xbox[%s] fail", shoubai_cache_bw_request_xbox.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", shoubai_cache_bw_request_xbox.c_str());
            }
        }

        if (g_switches_on(use_feed_graph_user_vec)){
            CDEBUG_LOG("use_feed_graph_user_vec on");
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
            if (src_info != NULL){
                uint32_t feed_graph_user_vec_alive = src_info->src_params().feed_graph_user_vec_alive();
                if (feed_graph_user_vec_alive == 1) {
                    feed_graph_user_vec_request.set_data(q_ctx);
                    const std::string& feed_graph_user_vec_xbox = src_info->src_params().feed_graph_user_vec_xbox();
                    if (xbox_Parallel_request_manager.register_request(
                            feed_graph_user_vec_xbox.c_str(), &feed_graph_user_vec_request) < 0) {
                        CWARNING_LOG("user_xbox_center, register feed_graph_user_vec_xbox[%s] fail", feed_graph_user_vec_xbox.c_str());
                    }
                    CDEBUG_LOG("user_xbox_center, register_request table_name: %s", feed_graph_user_vec_xbox.c_str());
                }
            }
            
        }

        if (g_switches_on(use_feed_graph_material_user_vec)){
            CDEBUG_LOG("use_feed_graph_material_user_vec on");
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
            if (src_info != NULL){
                uint32_t feed_graph_material_user_vec_alive = src_info->src_params().feed_graph_material_user_vec_alive();
                if (feed_graph_material_user_vec_alive == 1) {
                    feed_graph_material_user_vec_request.set_data(q_ctx);
                    const std::string& feed_graph_material_user_vec_xbox = src_info->src_params().feed_graph_material_user_vec_xbox();
                    if (xbox_Parallel_request_manager.register_request(
                            feed_graph_material_user_vec_xbox.c_str(), &feed_graph_material_user_vec_request) < 0) {
                        CWARNING_LOG("user_xbox_center, register feed_graph_material_user_vec_xbox[%s] fail", feed_graph_material_user_vec_xbox.c_str());
                    }
                    CDEBUG_LOG("user_xbox_center, register_request table_name: %s", feed_graph_material_user_vec_xbox.c_str());
                }
            }
        }
        
        if (g_switches_on(bes_bs_assistq_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& assist_srcids = PD()->global_params_conf->bes_bs_assistq_srcids();
            if (is_src_in_config(assist_srcids, src_id)) {
                feed_bes_assistq_request.set_data(q_ctx);
                const std::string& bes_assistq_xbox_name = 
                    PD()->global_params_conf->bes_assistq_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                            bes_assistq_xbox_name.c_str(), &feed_bes_assistq_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register bes_assistq_xbox[%s] fail",
                            bes_assistq_xbox_name.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name: %s",
                        bes_assistq_xbox_name.c_str());
            }
        }

        if (!td.aspreq_data.is_no_upin_req) {
            UpinProcessModule* upin_module = GET_MODULE(UpinProcessModule);
            if (upin_module == NULL) {
                CWARNING_LOG("upin_module is NULL");
                return im::remix::REMIX_ERROR;
            }
            history_search_request.set_data(q_ctx, upin_module->get_proc_data()); 
            if (g_switches_on(conf_search_table)) {
                yacl::YaclConfPtr<conf::QueryProcessConf>& query_process_conf
                        = PD()->query_process_conf;
                const std::string& table_name = query_process_conf->search_query().search_query_table();
                if (xbox_Parallel_request_manager.register_request(table_name.c_str(), &history_search_request) < 0) {
                    CWARNING_LOG("register search_history_table[%s] fail", table_name.c_str());
                }
                CDEBUG_LOG("use conf table for history search: %s", table_name.c_str());
            } else {
                xbox_Parallel_request_manager.register_request(
                        upin_module->get_proc_data()->get_conf_search_history_table(),
                        &history_search_request);
            }
            CDEBUG_LOG("register_request table_name:%s", 
                    upin_module->get_proc_data()->get_conf_search_history_table());
            if (FLAGS_xbox_freq_control && g_switches_on(xbox_freq_control)) {
                xbox_freq_control_search_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        upin_module->get_proc_data()->get_conf_xbox_freq_control_table(),
                        &xbox_freq_control_search_request) < 0) {
                    CWARNING_LOG("register xbox_freq_control_table[%s] fail",
                            upin_module->get_proc_data()->get_conf_xbox_freq_control_table());
                }
                CDEBUG_LOG("register_request table_name:%s",
                        upin_module->get_proc_data()->get_conf_xbox_freq_control_table());
            }
            if (FLAGS_xbox_async_next_req && g_switches_on(xbox_async_next_req) &&
                    td.aspreq_data.high_quality_async_pv_level == 1) {
                xbox_async_next_req_reqest.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                    upin_module->get_proc_data()->get_conf_xbox_async_next_req_table(),
                    &xbox_async_next_req_reqest) < 0) {
                    CWARNING_LOG("register xbox_async_next_req_table[%s] fail",
                            upin_module->get_proc_data()->get_conf_xbox_async_next_req_table());
                }
                CDEBUG_LOG("register_request table_name:%s",
                    upin_module->get_proc_data()->get_conf_xbox_async_next_req_table());
        }
            const std::string& async_pv_level_list = PD()->global_params_conf->async_pv_level_list();
            if (FLAGS_xbox_async_next_req && g_switches_on(xbox_async_next_req_extend) &&
                    is_src_in_config(async_pv_level_list, td.aspreq_data.high_quality_async_pv_level)) {
                xbox_async_next_req_reqest.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        upin_module->get_proc_data()->get_conf_xbox_async_next_req_table(),
                        &xbox_async_next_req_reqest) < 0) {
                    CWARNING_LOG("register xbox_async_next_req_table[%s]",
                            upin_module->get_proc_data()->get_conf_xbox_async_next_req_table());
                }
                CDEBUG_LOG("register_request table_name:%s",
                        upin_module->get_proc_data()->get_conf_xbox_async_next_req_table());
        }
            const std::string& haokan_long_term_fea_srcids = PD()->global_params_conf->haokan_long_term_fea_srcids();
            const std::string& haokan_long_term_fea_table = PD()->global_params_conf->haokan_long_term_fea_table();
            if (FLAGS_enable_long_term_fea && g_switches_on(enable_long_term_fea)) {
                long_term_fea_request.set_data(q_ctx);
                if (is_src_in_config(haokan_long_term_fea_srcids, src_id) ) {
                    if (xbox_Parallel_request_manager.register_request(
                                haokan_long_term_fea_table.c_str(), &long_term_fea_request) < 0) {
                        CWARNING_LOG("register haokan_long_term_fea[%s] fail", haokan_long_term_fea_table.c_str());
                    }
                    CDEBUG_LOG("register haokan_long_term_fea[%s] success", haokan_long_term_fea_table.c_str());
                    CDEBUG_LOG("register_request table_name:%s", haokan_long_term_fea_table.c_str());
                } else { 
                    if (xbox_Parallel_request_manager.register_request(
                                upin_module->get_proc_data()->get_conf_long_term_fea(), &long_term_fea_request) < 0) {
                        CWARNING_LOG("register long_term_fea[%s] fail", upin_module->get_proc_data()->get_conf_long_term_fea());
                    }
                    CDEBUG_LOG("register_request table_name:%s", upin_module->get_proc_data()->get_conf_long_term_fea());
                }
            }

            if (FLAGS_xbox_brand_freq_control && g_switches_on(xbox_brand_freq_control)) {
                xbox_brand_freq_control_search_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        upin_module->get_proc_data()->get_conf_xbox_brand_freq_control_table(),
                        &xbox_brand_freq_control_search_request) < 0) {
                    CWARNING_LOG("register xbox_brand_freq_control_table[%s] fail",
                            upin_module->get_proc_data()->get_conf_xbox_brand_freq_control_table());
                }
                CDEBUG_LOG("register_request table_name:%s",
                        upin_module->get_proc_data()->get_conf_xbox_brand_freq_control_table());
            }
            if (FLAGS_enable_video_feature) {
                video_feature_search_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        upin_module->get_proc_data()->get_conf_video_feature_table(), &video_feature_search_request) < 0) {
                    CWARNING_LOG("register video_feature_table[%s] fail",
                            upin_module->get_proc_data()->get_conf_video_feature_table());
                }
                CDEBUG_LOG("register_request table_name:%s", 
                    upin_module->get_proc_data()->get_conf_video_feature_table());
            }
            const std::string& haokan_interest_srcids = PD()->global_params_conf->haokan_interest_feature_srcids();
            const std::string& haokan_interest_feature_table_name = 
                PD()->global_params_conf->haokan_interest_feature_table_name();
            if (FLAGS_enable_haokan_interest_feature && g_switches_on(haokan_interest_feature) && 
                    is_src_in_config(haokan_interest_srcids, src_id) ) {
                haokan_interest_feature_request.set_data(q_ctx);
                xbox_Parallel_request_manager.register_request(
                        haokan_interest_feature_table_name.c_str(),
                        &haokan_interest_feature_request);
                CDEBUG_LOG("register_request haokan_interest_table_name:%s",
                        haokan_interest_feature_table_name.c_str());
            }
            const std::string& haokan_cuid_tag_srcids = PD()->global_params_conf->haokan_cuid_tag_srcids();
            const std::string& haokan_cuid_tag_table_name = PD()->global_params_conf->haokan_cuid_tag_table_name();
            if (FLAGS_enable_xbox_haokan_cuid_tag 
                    && is_src_in_config(haokan_cuid_tag_srcids, src_id)) {
                haokan_cuid_tag_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        haokan_cuid_tag_table_name.c_str(), &haokan_cuid_tag_request) < 0) {
                    CWARNING_LOG("register haokan_cuid_tag_table[%s] fail", haokan_cuid_tag_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s",
                        haokan_cuid_tag_table_name.c_str());
            }

            const std::string& feed_interest_srcids = PD()->global_params_conf->feed_interest_feature_srcids();
            const std::string& interest_feature_table_name = PD()->global_params_conf->feed_interest_feature_table_name();
            if (FLAGS_enable_feed_interest_feature && g_switches_on(feed_interest_feature) && 
                    is_src_in_config(feed_interest_srcids, src_id) ) {
                feed_interest_feature_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        interest_feature_table_name.c_str(), &feed_interest_feature_request) < 0) {
                    CWARNING_LOG("register interest_feature_table[%s] fail", interest_feature_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s",
                        interest_feature_table_name.c_str());
            }
            const std::string& user_model_attention_table_name = 
                    PD()->global_params_conf->user_model_attention_table_name();
            if (FLAGS_enable_xbox_user_model_attention &&
                    g_switches_on(rank_user_model_attention)) {
                user_model_attention_info_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        user_model_attention_table_name.c_str(), &user_model_attention_info_request) < 0) {
                    CWARNING_LOG("register user_model_attention_table[%s] fail", user_model_attention_table_name.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s",
                           user_model_attention_table_name.c_str());
            }
            if (FLAGS_user_preference_trade2_freq_control &&
                    g_switches_on(user_preference_trade2_freq_control)) {
                user_preference_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                    upin_module->get_proc_data()->get_conf_user_preference_trade2_freq_control_table(),
                        &user_preference_request) < 0) {
                    CWARNING_LOG("register user_preference_trade2_freq_control_table[%s] fail",
                            upin_module->get_proc_data()->get_conf_user_preference_trade2_freq_control_table());
                }
                CDEBUG_LOG("register_request user preference trade2 table_name:%s",
                    upin_module->get_proc_data()->get_conf_user_preference_trade2_freq_control_table());
            }
        }

        if (g_switches_on(novel_scene_fea)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            std::string novel_scene_srcids = PD()->global_params_conf->novel_scene_srcids();
            if (is_src_in_config(novel_scene_srcids, src_id)) {
                novel_scene_parral_request.set_data(q_ctx);
                const std::string &novel_scene_xbox_table_name = 
                    PD()->global_params_conf->novel_scene_xbox_table_name();
                if (xbox_Parallel_request_manager.register_request(novel_scene_xbox_table_name.c_str(), 
                        &novel_scene_parral_request) < 0) {
                    CWARNING_LOG("register novel_scene_xbox_table[%s] fail", novel_scene_xbox_table_name.c_str());
                }
                CDEBUG_LOG("novel_scene table_name[%s] register succ", novel_scene_xbox_table_name.c_str());
            }

        }

        if (g_switches_on(bes_attention_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            std::string bes_attention_xbox_srcids = PD()->global_params_conf->bes_attention_xbox_srcids();
            if (is_src_in_config(bes_attention_xbox_srcids, src_id)) {
                bes_attention_parral_request.set_data(q_ctx);
                const std::string &bes_attention_xbox_table_name = 
                    feedbes_config->bes_global_conf().attention_table_name();
                if (xbox_Parallel_request_manager.register_request(bes_attention_xbox_table_name.c_str(), 
                        &bes_attention_parral_request) < 0) {
                    CWARNING_LOG("register bes_attention_xbox_table[%s] fail", bes_attention_xbox_table_name.c_str());
                }
                CDEBUG_LOG("bes_attention table_name[%s] register succ", bes_attention_xbox_table_name.c_str());
            }
        }

        if (g_switches_on(enable_videoq_profile_7days)){
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& videoq_profile_7days_srcids = PD()->global_params_conf->videoq_profile_7days_srcids();
            if (is_src_in_config(videoq_profile_7days_srcids, src_id)) {
                videoq_profile_parral_request.set_data(q_ctx);
                const std::string &videoq_profile_xboxname = PD()->global_params_conf->videoq_profile_xboxname();
                if (xbox_Parallel_request_manager.register_request(videoq_profile_xboxname.c_str(),
                        &videoq_profile_parral_request) < 0) {
                    CWARNING_LOG("register videoq_profile__xbox_table[%s] fail", videoq_profile_xboxname.c_str());
                }
                CDEBUG_LOG("videoq_profile use xbox table_name[%s]", videoq_profile_xboxname.c_str());
            }
        }

        if (g_switches_on(enable_ue_threshold)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& ue_threshold_srcids = PD()->global_params_conf->ue_threshold_srcids();
            if (is_src_in_config(ue_threshold_srcids, src_id)) {
                ue_threshold_parallel_request.set_data(q_ctx);
                const std::string& ue_threshold_xboxname = PD()->global_params_conf->ue_threshold_xboxname();
                if (xbox_Parallel_request_manager.register_request(ue_threshold_xboxname.c_str(), &ue_threshold_parallel_request) < 0) {
                    CWARNING_LOG("register ue_threshold_xbox_table[%s] fail", ue_threshold_xboxname.c_str());
                }
                CDEBUG_LOG("ue_threshold use xbox table_name[%s]", ue_threshold_xboxname.c_str());
            }
        }

        if (g_switches_on(bes_clk_conv_profile_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& bes_clk_conv_profile_xbox_srcids = PD()->global_params_conf->bes_clk_conv_profile_xbox_srcids();
            if (is_src_in_config(bes_clk_conv_profile_xbox_srcids, src_id)) {
                bes_clk_conv_profile_parral_request.set_data(q_ctx);
                const std::string &bes_clk_conv_profile_xbox_table_name =
                    feedbes_config->bes_global_conf().clk_conv_profile_table_name();
                if (xbox_Parallel_request_manager.register_request(bes_clk_conv_profile_xbox_table_name.c_str(),
                        &bes_clk_conv_profile_parral_request) < 0) {
                    CWARNING_LOG("register bes_clk_conv_profile_xbox_table[%s] fail", bes_clk_conv_profile_xbox_table_name.c_str());
                }
                CDEBUG_LOG("bes_clk_conv_profile table_name[%s] register succ", bes_clk_conv_profile_xbox_table_name.c_str());
            }
        }


        if (g_switches_on(enable_bes_mtj_profile_xbox)) {
            bes_mtj_profile_parallel_request.set_data(q_ctx);
            const std::string &bes_mtj_profile_xbox_table_name =
                feedbes_config->bes_global_conf().bes_mtj_profile_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_mtj_profile_xbox_table_name.c_str(),
                &bes_mtj_profile_parallel_request) < 0) {
                CWARNING_LOG("register bes_mtj_profile_xbox_table[%s] fail", bes_mtj_profile_xbox_table_name.c_str());
            }
            CDEBUG_LOG("bes_mtj_profile_xbox_table_name[%s] register succ", bes_mtj_profile_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_bes_interested_term_xbox)) {
            bes_interested_term_parallel_request.set_data(q_ctx);
            const std::string &bes_interested_term_xbox_table_name =
                feedbes_config->bes_global_conf().bes_interested_term_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_interested_term_xbox_table_name.c_str(),
                &bes_interested_term_parallel_request) < 0) {
                CWARNING_LOG("register bes_interested_term_xbox_table[%s] fail", bes_interested_term_xbox_table_name.c_str());
            }
            CDEBUG_LOG("bes_interested_term_xbox_table_name[%s] register succ", bes_interested_term_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_bes_trade_game_profile_xbox)) {
            bes_trade_game_profile_parallel_request.set_data(q_ctx);
            const std::string &bes_trade_game_profile_xbox_table_name =
                feedbes_config->bes_global_conf().bes_trade_game_profile_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_trade_game_profile_xbox_table_name.c_str(),
                &bes_trade_game_profile_parallel_request) < 0) {
                CWARNING_LOG("register bes_trade_game_profile_xbox_table[%s] fail", bes_trade_game_profile_xbox_table_name.c_str());
            }
            CDEBUG_LOG("bes_trade_game_profile_xbox_table_name[%s] register succ", bes_trade_game_profile_xbox_table_name.c_str());
        }

        if (g_switches_on(request_uid_emb_ahead)) {
            if (g_switches_on(enable_uid_emb_request)) {
                uid_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        PD()->global_params_conf->uid_embed_xbox_name().c_str(), 
                        &uid_request) < 0) {
                    CWARNING_LOG("dnn_vector. register uid_embed_xbox[%s] fail",
                            PD()->global_params_conf->uid_embed_xbox_name().c_str());
                }
                CDEBUG_LOG("dnn_vector. register_request uid_embed_xbox_name:%s",
                    PD()->global_params_conf->uid_embed_xbox_name().c_str());
            }
        }

        if (g_switches_on(enable_assist_attention) && td._enable_assist_attention) {
            if (td._assist_attention_term_limit > 0) {
                assist_attention_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        PD()->global_params_conf->assist_attention_xbox_name().c_str(), 
                        &assist_attention_request) < 0) {
                    CWARNING_LOG("failed to register assist attention xbox [%s]",
                            PD()->global_params_conf->assist_attention_xbox_name().c_str());
                }
                CDEBUG_LOG("assist attention register xbox [%s]",
                    PD()->global_params_conf->assist_attention_xbox_name().c_str());
            }
        }

        if (g_switches_on(e_commerce_deepcfq)){
            CDEBUG_LOG("e_commerce_deepcfq on");
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
            if (src_info != NULL){
                uint32_t feed_e_commerce_deepcfq_alive = src_info->src_params().feed_e_commerce_deepcfq_alive();
                if (feed_e_commerce_deepcfq_alive == 1) {
                    feed_e_commerce_deepcfq_request.set_data(q_ctx);
                    const std::string& feed_e_commerce_deepcfq_xbox = src_info->src_params().feed_e_commerce_deepcfq_xbox();
                    if (xbox_Parallel_request_manager.register_request(
                            feed_e_commerce_deepcfq_xbox.c_str(), &feed_e_commerce_deepcfq_request) < 0) {
                        CWARNING_LOG("user_xbox_center, register feed_e_commerce_deepcfq_xbox[%s] fail", feed_e_commerce_deepcfq_xbox.c_str());
                    }
                    CDEBUG_LOG("user_xbox_center, register_request table_name: %s", feed_e_commerce_deepcfq_xbox.c_str());
                }
            }
        }

        if (g_switches_on(enable_bes_lp_sdktime_profile)) {
            bes_lp_sdktime_profile_parallel_request.set_data(q_ctx);
            const std::string &bes_lp_sdktime_profile_xbox_table_name =
                PD()->global_params_conf->bes_lp_sdktime_profile_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_lp_sdktime_profile_xbox_table_name.c_str(),
                &bes_lp_sdktime_profile_parallel_request) < 0) {
                CWARNING_LOG("register bes_lp_sdktime_profile_xbox_table[%s] fail", bes_lp_sdktime_profile_xbox_table_name.c_str());
            }
            CDEBUG_LOG("bes_lp_sdktime_profile_xbox_table_name[%s] register succ", bes_lp_sdktime_profile_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_bes_cuidbook)) {
            bes_cuidbook_parallel_request.set_data(q_ctx);
            const std::string &bes_cuidbook_xbox_table_name =
                PD()->global_params_conf->bes_cuidbook_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_cuidbook_xbox_table_name.c_str(),
                &bes_cuidbook_parallel_request) < 0) {
                CDEBUG_LOG("register bes_cuidbook_xbox_table[%s] fail", bes_cuidbook_xbox_table_name.c_str());
             }
             CDEBUG_LOG("bes_cuidbook_xbox_table_name[%s] register succ", bes_cuidbook_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_bes_at_cuidbook) || g_switches_on(enable_qimao_competitor_feature)) {
            bes_at_cuidbook_parallel_request.set_data(q_ctx);
            const std::string &bes_at_cuidbook_xbox_table_name =
                PD()->global_params_conf->bes_at_cuidbook_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_at_cuidbook_xbox_table_name.c_str(),
                &bes_at_cuidbook_parallel_request) < 0) {
                CDEBUG_LOG("register bes_at_cuidbook_xbox_table[%s] fail", bes_at_cuidbook_xbox_table_name.c_str());
             }
             CDEBUG_LOG("bes_at_cuidbook_xbox_table_name[%s] register succ", bes_at_cuidbook_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_dxd_prod_fea)) {
            bes_dxd_info_parallel_request.set_data(q_ctx);
            const std::string &bes_at_cuidbook_xbox_table_name =
                PD()->global_params_conf->bes_at_cuidbook_xbox_table_name();
            if (xbox_Parallel_request_manager.register_request(bes_at_cuidbook_xbox_table_name.c_str(),
                &bes_dxd_info_parallel_request) < 0) {
                CDEBUG_LOG("register bes_at_cuidbook_xbox_table for dxd[%s] fail", bes_at_cuidbook_xbox_table_name.c_str());
             }
             CDEBUG_LOG("bes_at_cuidbook_xbox_table_name_for_dxd[%s] register succ", bes_at_cuidbook_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_history_query)) {
             bes_query_parallel_request.set_data(q_ctx);
             const std::string &bes_at_cuidbook_xbox_table_name =
                PD()->global_params_conf->bes_at_cuidbook_xbox_table_name();
             if (xbox_Parallel_request_manager.register_request(bes_at_cuidbook_xbox_table_name.c_str(),
                &bes_query_parallel_request) < 0) {
                CDEBUG_LOG("register bes_at_cuidbook_xbox_table for bes_query[%s] fail", bes_at_cuidbook_xbox_table_name.c_str());
             }
             CDEBUG_LOG("bes_at_cuidbook_xbox_table_name_for_bes_query[%s] register succ", bes_at_cuidbook_xbox_table_name.c_str());

        }

        if (g_switches_on(enable_bes_user_action_as_v2)) {
             bes_user_action_parallel_request.set_data(q_ctx);
             const std::string &bes_user_action_xbox_exp_table_name =
                PD()->global_params_conf->bes_user_action_xbox_exp_table_name();
             if (xbox_Parallel_request_manager.register_request(bes_user_action_xbox_exp_table_name.c_str(),
                &bes_user_action_parallel_request) < 0) {
                CDEBUG_LOG("register bes_user_action_parallel_request for bes_user_action[%s] fail", bes_user_action_xbox_exp_table_name.c_str());
             }
             CDEBUG_LOG("bes_user_action[%s] register succ", bes_user_action_xbox_exp_table_name.c_str());
        }

        if (g_switches_on(enable_bes_user_action_as_new)) {
             bes_user_action_new_parallel_request.set_data(q_ctx);
             const std::string &bes_user_action_xbox_table_name =
                PD()->global_params_conf->bes_user_action_xbox_table_name();
             if (xbox_Parallel_request_manager.register_request(bes_user_action_xbox_table_name.c_str(),
                &bes_user_action_new_parallel_request) < 0) {
                CDEBUG_LOG("register_bes_user_action_xbox:[%s] fail", bes_user_action_xbox_table_name.c_str());
             }
             CDEBUG_LOG("bes_user_action_xbox:[%s] register succ", bes_user_action_xbox_table_name.c_str());
        }

        if (g_switches_on(enable_bes_long_gs)) {
             bes_long_gs_parallel_request.set_data(q_ctx);
             const std::string &bes_long_gs_table_name =
                PD()->global_params_conf->bes_long_gs_table_name();
             if (xbox_Parallel_request_manager.register_request(bes_long_gs_table_name.c_str(),
                &bes_long_gs_parallel_request) < 0) {
                CDEBUG_LOG("register_bes_long_gs_xbox:[%s] fail", bes_long_gs_table_name.c_str());
             }
             CDEBUG_LOG("bes_long_gs_xbox:[%s] register succ", bes_long_gs_table_name.c_str());
        }

        if (g_switches_on(enable_bes_recall_trade_model_vec_from_xbox)) {
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            const std::string& recall_trade_model_srcids = PD()->global_params_conf->recall_trade_model_srcids();
            if (is_src_in_config(recall_trade_model_srcids, src_id)) {
                bes_recall_trade_model_request.set_data(q_ctx);
                const std::string& bes_recall_trade_model_vec_xbox_name = PD()->global_params_conf->bes_recall_trade_model_vec_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                        bes_recall_trade_model_vec_xbox_name.c_str(), &bes_recall_trade_model_request) < 0) {
                    CWARNING_LOG("user_xbox_center, register bes_recall_trade_model_vec_xbox_name[%s] fail", bes_recall_trade_model_vec_xbox_name.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", bes_recall_trade_model_vec_xbox_name.c_str());
            }
        }

        if (g_switches_on(enable_bes_recall_u2i_mega_model_vec_from_xbox)) {
            bes_recall_u2i_mega_model_request.set_data(q_ctx);
            const std::string& bes_recall_u2i_mega_model_vec_xbox_name = PD()->global_params_conf->bes_recall_u2i_mega_model_vec_xbox_name();
            if (xbox_Parallel_request_manager.register_request(
                    bes_recall_u2i_mega_model_vec_xbox_name.c_str(), &bes_recall_u2i_mega_model_request) < 0) {
                CWARNING_LOG("user_xbox_center, register bes_recall_u2i_mega_model_vec_xbox_name[%s] fail", bes_recall_u2i_mega_model_vec_xbox_name.c_str());
            }
            CDEBUG_LOG("user_xbox_center, register_request table_name:%s", bes_recall_u2i_mega_model_vec_xbox_name.c_str());
        }

        if (g_switches_on(enable_yifang_crowdid_from_xbox)) {
            bes_yifang_crowd_request.set_data(q_ctx);
            const std::string& bes_yifang_crowdid_xbox_name = PD()->global_params_conf->bes_yifang_crowdid_xbox_name();
            if (xbox_Parallel_request_manager.register_request(
                    bes_yifang_crowdid_xbox_name.c_str(), &bes_yifang_crowd_request) < 0) {
                CDEBUG_LOG("user_xbox_center, register bes_yifang_crowdid_xbox_name[%s] fail", bes_yifang_crowdid_xbox_name.c_str());
            }
            CDEBUG_LOG("user_xbox_center, register_request table_name:%s", bes_yifang_crowdid_xbox_name.c_str());
        }

        if (g_switches_on(bes_shows_efi_deviceid_limit)) {
            aspreq_data_t& aspreq_data = td.aspreq_data;
            const char* tu = aspreq_data.chargelog[0].tu;
            if (BesEfiDeviceXboxTuDict::seek(tu) != NULL) {
                CDEBUG_LOG("tu[%s] in bes_efi_device_xbox_tu_dict, bes_efi_device_whitelist_xbox will func", tu);

                bes_efi_device_whitelist_request.set_data(q_ctx);
                const std::string& bes_efi_device_whitelist_xbox_name 
                    = PD()->global_params_conf->bes_efi_device_whitelist_xbox_name();
                if (xbox_Parallel_request_manager.register_request(
                            bes_efi_device_whitelist_xbox_name.c_str(), &bes_efi_device_whitelist_request) < 0) {
                    CDEBUG_LOG("user_xbox_center, register bes_efi_device_whitelist_xbox_name[%s] fail",
                            bes_efi_device_whitelist_xbox_name.c_str());
                }
                CDEBUG_LOG("user_xbox_center, register_request table_name:%s", 
                        bes_efi_device_whitelist_xbox_name.c_str());
            } else {
                CDEBUG_LOG("tu[%s] not in bes_efi_device_xbox_tu_dict, whitelist_xbox will skip", tu);
            }
        }

        //业务逻辑，读取redis获取搜索实时query
        if(g_switches_on(enable_bes_query_redis) && g_switches_on(enable_trochi_query_redis)){
            bes_realtime_query_redis.set_data(q_ctx);
            uint32_t trochi_index = td.aspreq_data.bes_stra.trochi_index;
            const std::string& redis_query_trochi_ids = PD()->global_params_conf->redis_query_trochi_ids();
            if (is_src_in_config(redis_query_trochi_ids, trochi_index)) {
                CDEBUG_LOG("trochi_index[%u],begin to read redis query", trochi_index);
                bes_realtime_query_redis.read_redis();
            } else {
                CDEBUG_LOG("trochi_index[%u] is not in redis_query_trochi_ids", trochi_index);
            }
        }

        xbox_Parallel_request_manager.wait_all_done();

        //业务逻辑，搜索实时query追加写入redis
        if(g_switches_on(enable_bes_query_redis)){
            ThreadData& td = TD(q_ctx);
            if(td._ls_cache_info.realtime_query_stat_send && !td._ls_cache_info.realtime_query_stat_recv){
                td._ls_cache_info.realtime_query_stat_recv = true;
                {
                    ::im::gst::QueryEnvCaptureGuard query_env;
                    baidu::rpc::Join(td._ls_cache_info.realtime_query_controller.call_id());
                }
                CDEBUG_LOG("realtime query join buy_sell_redis_cntl");

                bes_realtime_query_redis.write_redis();
            }
        }

        return im::remix::REMIX_GO_ON;
    }AS_EXCEPT_CATCH(im::remix::REMIX_ERROR);

}
bool FeedUserXboxCenterModule::should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    if (NULL == env || NULL == q_ctx) {
        return true;
    }
    if (!g_switches_on(add_user_xbox_center)) {
        return true;
    }

    UNUSED(env);
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_FEEDBESXBOX) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore feeduserxboxcenter module",
                    TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }
    
    if (FLAGS_enable_feed_user_xbox_center) {
        return false;
    }
    CDEBUG_LOG("FeedUserXboxCenterModule is ignored");
    return true;
}
namespace xbox_center{

int BesRealTimeQueryRedis::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or params is null");
        return -1;
    }
    CDEBUG_LOG("add realtime q_ctx success");
    _q_ctx = ctx;
    return 0;
}

int BesRealTimeQueryRedis::write_redis(){
    if (_q_ctx == NULL) {
        CFATAL_LOG("user xbox center redis q_ctx is null");
        return -1;
    }
    CDEBUG_LOG("begin to write bes realtime query redis");

    //1、去掉value中过时的搜索query 2、查询词表判断是否需要将当前tu的搜索query写入redis
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* query  = aspreq_data.original_query;
    uint32_t bes_realtime_query_delay = PD()->global_params_conf->bes_realtime_query_delay();
    uint64_t cur_time = td.feedas_cur_time;
    if (FLAGS_bda_test) { cur_time = 1694600490; }

    redis::BesRealTimeQueryList& realtime_query_item_list_write = td._bes_realtime_query_list_write;
    CDEBUG_LOG("before write realtime query,ret[%s]",td._bes_realtime_query_list.ShortDebugString().c_str());

    if(td._bes_realtime_query_redis_keys.size() == 0){
        CDEBUG_LOG("redis keys is empty");
        return -1;
    }

    if(BesRealtimeQueryWhiteListDict::seek(cmatch, app_sid, tu) == NULL) {
        CDEBUG_LOG("cur cmatch[%u] app_sid[%s] tu[%s] not in bes_realtime_query_whitelist", cmatch, app_sid, tu);
        return -1;
    } else {
        CDEBUG_LOG("success seek bes_realtime_query_whitelist, cmatch=[%u] app_sid=[%s] tu=[%s]", cmatch, app_sid, tu);
        if(strcmp(query,"bes") == 0 || strcmp(query, "-") == 0 || strlen(query) == 0 || query[0] == '\0'){
            CDEBUG_LOG("cur query [%s] is not valid", query);
            return -1;
        } else {
            for(int i = 0; i < td._bes_realtime_query_list.bes_realtime_query_item_size();i++){
                const redis::BesRealTimeQueryItem& query_item = td._bes_realtime_query_list.bes_realtime_query_item(i);
                CDEBUG_LOG("check query[%s], search_time[%d] to determine delete", query_item.query().c_str(), query_item.search_time());
                if( cur_time <= query_item.search_time() + bes_realtime_query_delay){
                    CDEBUG_LOG("cur query [%s], time[%d] should write", query_item.query().c_str(), query_item.search_time());
                    redis::BesRealTimeQueryItem* add_item = realtime_query_item_list_write.add_bes_realtime_query_item();
                    add_item->CopyFrom(td._bes_realtime_query_list.bes_realtime_query_item(i));

                }
            }
            redis::BesRealTimeQueryItem* realtime_query_time = realtime_query_item_list_write.add_bes_realtime_query_item();
            if (realtime_query_time == NULL) {
                CDEBUG_LOG("pass query[%s] to bes_realtime_query_list fail", query);
                return -1;
            }
            realtime_query_time->set_query(query);
            realtime_query_time->set_tu(tu);
            realtime_query_time->set_search_time(cur_time);

            CDEBUG_LOG("add realtime query=[%s],tu=[%s],searchtime=[%d], cur query list size [%d]", 
                              query, tu, cur_time, realtime_query_item_list_write.bes_realtime_query_item_size());
            CDEBUG_LOG("cur bes_realtime_query_list [%s]",realtime_query_item_list_write.ShortDebugString().c_str());

            std::string serialize_data;
            if (!realtime_query_item_list_write.SerializeToString(&serialize_data)) {
                CWARNING_LOG("fail to serialize bes_realtime_query_list [%s] to string",
                        realtime_query_item_list_write.ShortDebugString().c_str());
                return -1;
            }

            //将序列化后的数据写入redis
            CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
            CHECK_STAT_FATAL(cache_redis_client_manager != NULL,
                    im::remix::REMIX_ERROR, "fail to get cache_redis_client_manager");
            NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BUY_SELL_REDIS_CLIENT);
            CHECK_STAT_FATAL(p_redis_client != NULL, -1,
                    "fail to get redis client instance");

            uint32_t key_ttl = PD()->redis_conf->has_bes_realtime_query_ttl() ? PD()->redis_conf->bes_realtime_query_ttl() : 0;
            CDEBUG_LOG("get realtiem query redis ttl [%d]", key_ttl);

            if (!p_redis_client->async_write_realtime_query(td._bes_realtime_query_redis_keys, serialize_data, key_ttl)) {
                CWARNING_LOG("fail to write redis, value[%s]", realtime_query_item_list_write.ShortDebugString().c_str());
                return -1;
            }
        }
    }
    return 0;
}

int BesRealTimeQueryRedis::read_redis(){
    if (_q_ctx == NULL) {
        CFATAL_LOG("user xbox center redis q_ctx is null");
        return -1;
    }

    CDEBUG_LOG("begin to read realtime redis");

    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;

    std::vector<std::string>& redis_keys = td._bes_realtime_query_redis_keys;

    if(bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id() && bes_device_id_info.oaid().id().length() > 0){
        std::string temp_str = "realtime_query_" + bes_device_id_info.oaid().id();
        CDEBUG_LOG("add realtime redis oaid [%s]", temp_str.c_str());
        redis_keys.emplace_back(temp_str);
    }
    if(bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id() && bes_device_id_info.imei().id().length() > 0){
        std::string temp_str = "realtime_query_" + bes_device_id_info.imei().id();
        CDEBUG_LOG("add realtime redis imei [%s]", temp_str.c_str());
        redis_keys.emplace_back(temp_str);
    }
    if(bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id_md5() && bes_device_id_info.idfa().id_md5().length() > 0){
        std::string temp_str = "realtime_query_" + bes_device_id_info.idfa().id();
        CDEBUG_LOG("add realtime redis idfa [%s]", temp_str.c_str());
        redis_keys.emplace_back(temp_str);
    }
    if(redis_keys.size() == 0){
        CDEBUG_LOG("redis keys is empty");
        return -1;
    }
    CDEBUG_LOG("add realtime redis key size [%d]", redis_keys.size());

    CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
    CHECK_STAT(cache_redis_client_manager != NULL, 0, "cache_redis_client_manager is null");

    NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BUY_SELL_REDIS_CLIENT);
    CHECK_STAT_FATAL(p_redis_client != NULL, 0, "fail to get redis client instance");

    if (p_redis_client->async_get_realtime_query(redis_keys,
                &td._ls_cache_info.realtime_query_request,
                &td._ls_cache_info.realtime_query_response,
                &td._ls_cache_info.realtime_query_controller,
                &td._bes_realtime_query_list)) {
        td._ls_cache_info.realtime_query_stat_send = true;
        return 0;
    } else{
        CDEBUG_LOG("bes realtime query read redis failed");
        return -1;
    }
    return 0;
}

int UIDEmbedParallelRequestAhead::set_data(im::remix::QueryContext* ctx) { 
    if (ctx == NULL) {
        CWARNING_LOG("ctx or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UIDEmbedParallelRequestAhead::fill_request(xbox::XboxHandle* handler) {
    _key_size = 0;
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("uid_embed handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", aspreq_data.mob_cuid)) {
            CWARNING_LOG("add cuid to uid_embed failed. ");
            return -1;
        }
        CDEBUG_LOG("uid_embed xbox add_key mcuid[%s]", aspreq_data.mob_cuid);
        _key_size++;
    }
    return handler->key_count();
}

int UIDEmbedParallelRequestAhead::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("uid_embed handler is null");
        return -1;
    }
    if (_key_size == 0) {
        return 0;
    }

    ThreadData& td = TD(_q_ctx);
    UIDEmbedding emb;
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    auto status = UIDEmbedding::extract(result, 0, &emb);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("uid_embed estract xbox result failed. status[%d]. ", 
                status);
        return 0;
    }

    std::vector<std::string> vec;
    string_split(vec, emb.uid_embed().data(), ' ', false);
    if (vec.size() != PD()->global_params_conf->uid_embed_dim()) {
        CDEBUG_LOG("uid_embed. dim miss-consistent[%d|%d]. ",
                vec.size(), PD()->global_params_conf->uid_embed_dim());
        return 0;
    }
   
    td.uid_embed_vec.clear();
    for (size_t j = 0; j < vec.size(); ++j) {
        try {
            auto f = boost::lexical_cast<float>(vec.at(j).c_str());
            td.uid_embed_vec.push_back(f);
        } catch (...) {
            return 0;
        }
    }

    td.uid_embed = emb.uid_embed();
    CDEBUG_LOG("uid_embed. vec[%s]. base64_str[%s]. ",
            emb.uid_embed().data(), td.uid_embed.data());
    return 0;
}
int BesProfileXboxRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (!g_switches_on(bes_profile_dont_use_cuid_baiduid)) {
        if (td.aspreq_data.baidu_id[0] != '\0') {
            if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
                CDEBUG_LOG("add baiduid key error");
            } else {
                CDEBUG_LOG("besProfile key is : %s", td.aspreq_data.baidu_id);
                _key_size++;
            }
        }
        if (td.aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("add cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("besProfile key is : %s", td.aspreq_data.mob_cuid);
            }
        }
    } else {
        CDEBUG_LOG("BesProfileXboxRequest dont use cuid and baiduid");
    }
    
    if (g_switches_on(bes_profile_use_device_id)) {
        if (td.aspreq_data.device_id[0] != '\0') {
            if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
                CDEBUG_LOG("add device_id key error");
            } else {
                CDEBUG_LOG("besProfile key is : %s", td.aspreq_data.device_id);
                _key_size++;
            }
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();

}

int BesProfileXboxRequest::set_data(im::remix::QueryContext* ctx,
        FeedUserXboxCenterProcData* bes_proc_data) {
    if (ctx == NULL || bes_proc_data == NULL) {
        CFATAL_LOG("ctx or bes_proc_data is null");
        return -1;
    }
    _q_ctx = ctx;
    _bes_proc_data = bes_proc_data;
    return 0;
}

int BesProfileXboxRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    FeedUserXboxCenterQueryCtx* curr_ctx = 
        dynamic_cast<FeedUserXboxCenterQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, FeedUserXboxCenterModule));
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in BesProfileXboxRequest");
        return -1;
    }
    for (size_t i = 0; i < _key_size; i++) {
        feedbesq_profile::BesqProfile bes_profile;
        xbox::xbox_result_status_t status = 
            feedbesq_profile::BesqProfile::extract(result, i, &bes_profile);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("feedbes extract xbox result failed.");
            continue;
        }
        CDEBUG_LOG("bes_profile_size : %u", bes_profile.profile_size());
        
        std::string sep_1 = "^A";
        std::string sep_2 = "^C";
        
        for (size_t j = 0; j < bes_profile.profile_size(); j++) {
            CDEBUG_LOG("bes_profile_str : %s", bes_profile.profile(j).c_str());
            std::vector<std::string> bes_profile_results;
            if (multichar_split(bes_profile.profile(j), sep_1, &bes_profile_results) != 0) {
                continue;
            }
            for (size_t k = 0; k < bes_profile_results.size(); k++) {
                std::vector<std::string> bes_profile_pair_list;
                if (multichar_split(bes_profile_results[k], sep_2, &bes_profile_pair_list) != 0) {
                    continue;
                }
                if (bes_profile_pair_list.size() == 2 &&
                    bes_profile_pair_list[0] != "" && bes_profile_pair_list[1] != ""){
                    curr_ctx->_bes_profiles[bes_profile_pair_list[0]] = 
                        bes_profile_pair_list[1];
                    CDEBUG_LOG("bes_profile_result : %s %s", bes_profile_pair_list[0].c_str(), 
                                bes_profile_pair_list[1].c_str());

                    if (g_switches_on(enable_get_besprofile_activeapp_isin_features)) {
                        if (bes_profile_pair_list[0] == "tu" || bes_profile_pair_list[0] == "cn" ||
                            bes_profile_pair_list[0] == "media_id" || bes_profile_pair_list[0] == "media_category" ||
                            (g_switches_on(enable_get_cur_bes_profile) && bes_profile_pair_list[0] == "ideaid")){
                            std::vector<std::string> bes_profile_split_vector;
                            if (g_switches_on(enable_besprofile_isin_features_fix)) {
                                static const std::string sep3 = "";
                                if (multichar_split(bes_profile_pair_list[1], sep3, &bes_profile_split_vector) != 0) {
                                    continue;
                                }
                            } else {
                                static const std::string sep3 = "^B";
                                if (multichar_split(bes_profile_pair_list[1], sep3, &bes_profile_split_vector) != 0) {
                                    continue;
                                }
                            }
                            std::map<std::string, std::string> tmp_bes_profile_id_clknum;
                            std::string tmp_bes_profile_id_clklist;
                            std::map<std::string, std::string> tmp_bes_profile_id_show_clk;
                            for (size_t i = 0; i < bes_profile_split_vector.size(); i++){
                                std::vector<std::string> tmp_bes_profile_splited_vector;
                                
                                boost::split(tmp_bes_profile_splited_vector, bes_profile_split_vector[i], boost::is_any_of(":-"));
                                if (tmp_bes_profile_splited_vector.size()==3) {
                                    if (g_switches_on(enable_get_cur_bes_profile)) {
                                        tmp_bes_profile_id_show_clk[tmp_bes_profile_splited_vector[0]] = tmp_bes_profile_splited_vector[1] + "-"
                                                                                                         + tmp_bes_profile_splited_vector[2];
                                    }
                                    tmp_bes_profile_id_clknum[tmp_bes_profile_splited_vector[0]] = tmp_bes_profile_splited_vector[2];
                                    if (tmp_bes_profile_splited_vector[2] != "0") {
                                        if (tmp_bes_profile_id_clklist.empty()) {
                                            tmp_bes_profile_id_clklist = base::string_printf("%s", tmp_bes_profile_splited_vector[0].c_str());
                                        } else {
                                            base::string_appendf(&tmp_bes_profile_id_clklist, ",%s", tmp_bes_profile_splited_vector[0].c_str());
                                        }
                                    }
                                }
                            }
                            td.aspreq_data.bes_profile_id_clknum[bes_profile_pair_list[0]] = std::move(tmp_bes_profile_id_clknum);
                            td.aspreq_data.bes_profile_id_clklist[bes_profile_pair_list[0]] = std::move(tmp_bes_profile_id_clklist);
                            if (g_switches_on(enable_get_cur_bes_profile)) {
                                td.aspreq_data.bes_profile_id_show_clk[bes_profile_pair_list[0]] = std::move(tmp_bes_profile_id_show_clk);
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}


int SdkApplistParllelRequest::set_data(im::remix::QueryContext* ctx,
        FeedUserXboxCenterProcData* bes_proc_data) {
    if (ctx == NULL || bes_proc_data == NULL) {
        CFATAL_LOG("ctx or bes_proc_data is null");
        return -1;
    }
    _q_ctx = ctx;
    _bes_proc_data = bes_proc_data;
    return 0;
}

int SdkApplistParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CWARNING_LOG("sdk applist handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (g_switches_on(enable_add_mtj_xbox_suffix)) {
            if (td.aspreq_data.mob_cuid[0] != '\0') {
                std::string cuid = td.aspreq_data.mob_cuid;
                std::string key = cuid + "____";
                CDEBUG_LOG("mtj xbox request key is : %s", key.c_str());
                if (handler->add_key("%s", key.c_str()) < 0) {
                    CDEBUG_LOG("add cuid key error");
                } else {
                    CDEBUG_LOG("mtj applist add cuid %s", key.c_str());
                    _key_size++;
                }
            }
        } else {
            if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("add cuid key error");
            } else {
                CDEBUG_LOG("sdk applist add cuid %s", td.aspreq_data.mob_cuid);
                _key_size++;
            }
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int SdkApplistParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CWARNING_LOG("sdk applist parse response handler is NULL");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result)) >= 0, -1, "sdk applist xbox seek failed");
    sdkapplist::SdkApplist sdk_applist;
    int i = 0;
    xbox::xbox_result_status_t status = sdkapplist::SdkApplist::extract(result, i, &sdk_applist);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("sdk applist extract xbox result failed");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < sdk_applist.applist_size(); i++) {
        td.applist_from_sdklog_vec.push_back(sdk_applist.applist(i));
        CDEBUG_LOG("sdk appid [%lu]", sdk_applist.applist(i));
    }
    return 0;
}

int HistorySearchQueryParllelRequest::set_data(im::remix::QueryContext* ctx, 
        UpinProcessProcData* upin_pid) {
    if (ctx == NULL || upin_pid == NULL) {
        CFATAL_LOG("ctx or upin_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    _upin_pid = upin_pid;
    return 0;
}

int HistorySearchQueryParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("history_search_query handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    
    if (td.aspreq_data.baidu_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
            CDEBUG_LOG("add baiduid key error");
        } else {
            _key_size++;
        }
    }
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add cuid key error");
        } else {
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int HistorySearchQueryParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in HistorySearchQueryParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
            dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }

    int max_num = _upin_pid->get_conf_max_history_query();
    int count = 0;
    for (int i = 0; i < _key_size; i++) {
        intentxbox::IntentXboxOld intent_xbox_old;
        xbox::xbox_result_status_t status = intentxbox::IntentXboxOld::extract(
                result, i, &intent_xbox_old);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("history query estract xbox result failed.");
            continue;
        }
        std::vector<std::string>* p_history_search_query = upin_ctx->get_history_search_query_mod(); 
        for (uint32_t j = 0; j < (uint32_t) intent_xbox_old.query_size() && count <= max_num; j++) {
            if (std::find(p_history_search_query->begin(),
                        p_history_search_query->end(),
                        intent_xbox_old.query(j))
                    == p_history_search_query->end()) {
                p_history_search_query->push_back(intent_xbox_old.query(j));
                count++;
            }
        }
    }
    CDEBUG_LOG("history query added %u", count);

    return 0;
}
int XboxFreqControlSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int XboxFreqControlSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("xbox_freq_control_search handler is null");
        return -1;
    }
    CDEBUG_LOG("xbox_freq_control request start");
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add cuid key error");
        } else {
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int XboxFreqControlSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    uint64_t xbox_time_interval = PD()->global_params_conf->xbox_time_interval();
    CDEBUG_LOG("xbox_time_interval is [%lu]", xbox_time_interval);
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in XboxFreqControlSearchParllelRequest");
        return -1;
    }
    std::set<uint64_t>& xbox_ideaid_dedup_set = TD(_q_ctx).xbox_ideaid_dedup_set;
    for (int i = 0; i < _key_size; i++) {
        xboxfreqcontrol::UserSession user_session;
        xbox::xbox_result_status_t status = xboxfreqcontrol::UserSession::extract(
            result, i, &user_session);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("xbox freq control estract xbox result failed.");
            continue;
        }
        for (int j = 0; j < user_session.sessionlog_size(); j++) {
            uint64_t ideaid = user_session.sessionlog(j).ideaid();
            uint64_t eshow_time = user_session.sessionlog(j).time();
            if ((time(NULL) - eshow_time) > xbox_time_interval) {
                CDEBUG_LOG("adv[%lu] is filtered by xbox_time_interval", ideaid);
                continue;
            }
            xbox_ideaid_dedup_set.insert(ideaid);
        }
    }
    return 0;
}
int XboxAsyncNextReqParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or upin_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int XboxAsyncNextReqParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("xbox_async_next_req__search handler is null");
        return -1;
    }
    CDEBUG_LOG("xbox_async_next_request start");
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add cuid key error");
        } else {
            _key_size++;
        }
}
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int XboxAsyncNextReqParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in XboxAsyncNextReqParllelRequest");
        return -1;
    }
    uint32_t async_adv_num = 0;
    for (int i = 0; i < _key_size; i++) {
        asyncreq::Async_Req_Next async_req_next;
        xbox::xbox_result_status_t status = asyncreq::Async_Req_Next::extract(
            result, i, &async_req_next);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("xbox async req next estract xbox result failed.");
            continue;
        }
        for (int j = 0; j < async_req_next.async_req_next_list_size(); j++) {
            uint64_t ideaid = 0;
            uint32_t matchtype_bucketid = async_req_next.async_req_next_list(j).matchtype_bucketid();
            uint32_t bucketid = matchtype_bucketid % 100;
            uint32_t matchtype = matchtype_bucketid / 100;
            uint64_t winfoid = async_req_next.async_req_next_list(j).winfoid();
            ThreadData& td = TD(_q_ctx);
            td._high_quality_advs.push_back(HighQualityAdvItem(ideaid,
                matchtype, winfoid, bucketid, 0));
            CDEBUG_LOG("insert xbox async req next ideaid[%lu], match_type[%u],winfoid[%lu], bucket[%u]", 
                    ideaid, matchtype, winfoid, bucketid);
            async_adv_num++;
        }
    }
    

    return 0;
}

int LongTermFeaParllelRequest::set_data(im::remix::QueryContext* ctx) {
    CDEBUG_LOG("LongTermFeaParllelRequest::set_data");
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int LongTermFeaParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("LongTermFeaParllelRequest long_term_fea handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("LongTermFeaParllelRequest::fill_request");

    if (td.aspreq_data.baidu_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
            CDEBUG_LOG("LongTermFeaParllelRequest add baiduid key error");
        }
        else {
            _key_size++;
            CDEBUG_LOG("LongTermFeaParllelRequest baidu_id=%s", td.aspreq_data.baidu_id);
        }
    }
    else {
        CDEBUG_LOG("LongTermFeaParllelRequest baidu_id is NULL");
    }

    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("LongTermFeaParllelRequest add cuid key error");
        }
        else {
            _key_size++;
            CDEBUG_LOG("LongTermFeaParllelRequest mob_cuid=%s", td.aspreq_data.mob_cuid);
        }
    }
    else {
        CDEBUG_LOG("LongTermFeaParllelRequest mob_cuid is NULL");
    }
    if (_key_size < 1) {
        CDEBUG_LOG("LongTermFeaParllelRequest _key_size<1");
        return -1;
    }
    return handler->key_count();
}

int LongTermFeaParllelRequest::parse_response(xbox::XboxHandle* handler) {
    CDEBUG_LOG("LongTermFeaParllelRequest::parse_response");
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in LongTermFeaParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }
    for (int i = 0; i < _key_size; i++) {
        CDEBUG_LOG("LongTermFeaParllelRequest::parse_response");
        longtermfea::LongTermFeaXbox long_term_fea_xbox;
        xbox::xbox_result_status_t status = longtermfea::LongTermFeaXbox::extract(
            result, i, &long_term_fea_xbox);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("LongTermFeaParllelRequest parse failed");
            continue;
        }
        if (long_term_fea_xbox.fea_size() != 3) {
            CDEBUG_LOG("LongTermFeaParllelRequest long_term_fea_xbox.fea_size() != 3");
            continue;
        }

        upin_ctx->set_long_term_fea_search(long_term_fea_xbox.fea(0).c_str());
        upin_ctx->set_long_term_fea_browse(long_term_fea_xbox.fea(1).c_str());
        upin_ctx->set_long_term_fea_ad(long_term_fea_xbox.fea(2).c_str());
        CDEBUG_LOG("long_term_fea_search=%s", long_term_fea_xbox.fea(0).c_str());
        CDEBUG_LOG("long_term_fea_browse=%s", long_term_fea_xbox.fea(1).c_str());
        CDEBUG_LOG("long_term_fea_ad=%s", long_term_fea_xbox.fea(2).c_str());
    }
    return 0;
}

int XboxBrandFreqControlSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int XboxBrandFreqControlSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("xbox_brand_freq_control_search handler is null");
        return -1;
    }
    CDEBUG_LOG("xbox_brand_freq_control request start");
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add cuid key error");
        } else {
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int XboxBrandFreqControlSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    uint64_t xbox_brand_freq = PD()->global_params_conf->xbox_brand_freq();
    CDEBUG_LOG("xbox_brand_freq is [%lu]", xbox_brand_freq);
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in XboxBrandFreqControlSearchParllelRequest");
        return -1;
    }
    std::set<uint64_t>& xbox_brand_sign_dedup_set = TD(_q_ctx).xbox_brand_sign_dedup_set;
    for (int i = 0; i < _key_size; i++) {
        xboxfreqcontrol::UserSessionBrand user_session_brand;
        xbox::xbox_result_status_t status = xboxfreqcontrol::UserSessionBrand::extract(
            result, i, &user_session_brand);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("xbox brand freq control estract xbox result failed.");
            continue;
        }
        for (int j = 0; j < user_session_brand.brand_info_size(); j++) {
            uint64_t brand_sign = user_session_brand.brand_info(j).sign();
            uint64_t freq = user_session_brand.brand_info(j).freq();
            if (freq < xbox_brand_freq) {
                CDEBUG_LOG("brand_sign[%lu] is filtered by xbox_brand_freq", brand_sign);
                continue;
            }
            xbox_brand_sign_dedup_set.insert(brand_sign);
            CDEBUG_LOG("brand_sign[%lu] insert into xbox_brand_sign_dedup_set", brand_sign);
        }
    }
    return 0;
}

int VideoFeatureSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int VideoFeatureSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("video_feature_search_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    uint32_t version = PD()->global_params_conf->video_feature_version();
    if (td.aspreq_data.video_vid[0] != '\0') {
        if (handler->add_key("%s_%u", td.aspreq_data.video_vid, version) < 0) {
            CDEBUG_LOG("add video_vid key error");
        } else {
            CDEBUG_LOG("add video_vid key [%s]", td.aspreq_data.video_vid);
            ++_key_size;
        }
    }
    if (td.aspreq_data.video_time_length[0] != '\0') {
        uint32_t video_time_length = atoi(td.aspreq_data.video_time_length);
        if (video_time_length > MAX_VIDEO_TIME) {
            video_time_length = MAX_VIDEO_TIME + 1;
            CDEBUG_LOG("video_time_length is [%u], more than [%u]", video_time_length, MAX_VIDEO_TIME);
        }
        if (video_time_length >= MIN_VIDEO_TIME) {
            if (handler->add_key("%u_%u", video_time_length, version) < 0) {
                CDEBUG_LOG("add video_time_length key error");
            } else {
                CDEBUG_LOG("add video_time_length key [%u]", video_time_length);
                ++_key_size;
            }
        }
        else {
            CDEBUG_LOG("video_time_length is [%u], less than [%u]", video_time_length, MIN_VIDEO_TIME);
        }
    }

    return handler->key_count();
}
int VideoFeatureSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("video_feature_search_request handler is null");
        return -1;
    }
    xbox::RawResultSet result; 
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in VideoFeatureSearchParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);

    video::feature::VideoFeature video_feature_result;
    for (int i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = video::feature::VideoFeature::extract(
                result, i, &video_feature_result);

        if (status == xbox::XBOX_RESULT_OK) {
            break;
        }
    }
    
    video_feature_t& video_feature = upin_ctx->get_video_feature();
    for (int j = 0; j < video_feature_result.occasions_size(); ++j) {
       video_occasion_t video_occasion;
       video_occasion.position_x = video_feature_result.occasions(j).position_x();
       video_occasion.position_y = video_feature_result.occasions(j).position_y();
       video_occasion.start_time = video_feature_result.occasions(j).start_time();
       video_occasion.duration = video_feature_result.occasions(j).duration();
       video_occasion.type = video_feature_result.occasions(j).type();
       if (video_occasion.start_time < MIN_VIDEO_TIME) {
           CDEBUG_LOG("video occasion is illegal start time [%u]", video_occasion.start_time);
           continue;
       }
       video_feature.occasion_vector.push_back(video_occasion);
       CDEBUG_LOG("occasion value position_x [%u], position_y [%u], start_time [%u], duration [%u] type [%u]", 
               video_occasion.position_x, video_occasion.position_y, 
               video_occasion.start_time, video_occasion.duration, video_occasion.type);

    }
    std::sort(video_feature.occasion_vector.begin(), 
            video_feature.occasion_vector.end(), 
            occasion_sort_by_start_time);
    return 0;
}

int HaokanInterestFeatureSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int HaokanInterestFeatureSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("haokan_interest_feature_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("haokan_interest_feature_request add cuid key error");
        } else {
            CDEBUG_LOG("haokan_interest_feature_request add cuid key [%s]", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int HaokanInterestFeatureSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("haokan_interest_feature_request handler is null");
        return -1;
    }
    xbox::RawResultSet result; 
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in HaokanInterestFeatureSearchParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);

    haokan::interest::HaokanInterestIds haokan_interest_result;
    for (int i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = haokan::interest::HaokanInterestIds::extract(
                result, i, &haokan_interest_result);

        if (status == xbox::XBOX_RESULT_OK) {
            break;
        } else {
            CDEBUG_LOG("haokan_interest_table estract xbox result failed.");
            continue;
        }
    }
    
    std::vector<haokan_interest_t>& haokan_interest_vec = upin_ctx->get_haokan_interest_feature();
    CDEBUG_LOG("haokan_interest_table xbox result size:[%u]", haokan_interest_result.interest_ids_size());
    for (uint32_t j = 0; j < haokan_interest_result.interest_ids_size(); ++j) {
        haokan_interest_t interest_item;
        interest_item.id     = haokan_interest_result.interest_ids(j).id();
        interest_item.weight = haokan_interest_result.interest_ids(j).weight();
        haokan_interest_vec.push_back(interest_item);
        CDEBUG_LOG("insert haokan xbox interest_id:[%lu], weight[%u]", 
                interest_item.id, interest_item.weight);
    }
   
    return 0;
}

int HaokanCuidTagSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int HaokanCuidTagSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("haokan_cuid_tag_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    
    if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("haokan_cuid_tag_request add cuid key error");
        } else {
            CDEBUG_LOG("haokan_cuid_tag_request add cuid key [%s]", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int HaokanCuidTagSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("haokan_cuid_tag_request handler is null");
        return -1;
    }
    xbox::RawResultSet result; 
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in HaokanCuidTagSearchParllelRequest");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    haokan::cuid_tag::HaokanCuidTag haokan_cuid_tag_result;
    for (int i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = haokan::cuid_tag::HaokanCuidTag::extract(
                result, i, &haokan_cuid_tag_result);
        if (status == xbox::XBOX_RESULT_OK) {
            td.cuid_tag_new = haokan_cuid_tag_result.tag();
            td.cuid_tag = td.cuid_tag_new & HAOKAN_CUID_TAG_ORI_MASK;
            CDEBUG_LOG("get tag:[%u] by cuid:[%s] from haokan_cuid_tag_xbox success, set ori_tag[%u] by MASK[%u]", 
                    td.cuid_tag_new,
                    td.aspreq_data.mob_cuid,
                    td.cuid_tag,
                    HAOKAN_CUID_TAG_ORI_MASK);
            break;
        } else {
            CDEBUG_LOG("haokan_cuid_tag_table extract xbox result failed.");
            continue;
        }
    }
    return 0;
}

int FeedInterestFeatureSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int FeedInterestFeatureSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("feed_interest_feature_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    
    if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("feed_interest_feature_request add cuid key error");
        } else {
            CDEBUG_LOG("feed_interest_feature_request add cuid key [%s]", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    }
    if (td.aspreq_data.is_wap_req && td.aspreq_data.baidu_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
            CDEBUG_LOG("feed_interest_feature_request add baidu_id key error");
        } else {
            CDEBUG_LOG("feed_interest_feature_request add baidu_id key [%s]", td.aspreq_data.baidu_id);
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size is [%u]", _key_size);
    return handler->key_count();
}

int FeedInterestFeatureSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("feed_interest_feature_request handler is null");
        return -1;
    }
    xbox::RawResultSet result; 
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in FeedInterestFeatureSearchParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    
    int count = 0;
    haokan::interest::HaokanInterestIds feed_interest_result;
    for (int i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = haokan::interest::HaokanInterestIds::extract(
                result, i, &feed_interest_result);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("xbox feed interest extract xbox result failed.");
            continue;
        } 
    
    
    std::vector<haokan_interest_t>& feed_interest_vec = upin_ctx->get_feed_interest_feature();
    CDEBUG_LOG("feed_interest_table xbox result size:[%u]", feed_interest_result.interest_ids_size());
    for (uint32_t j = 0; j < feed_interest_result.interest_ids_size(); ++j) {
        haokan_interest_t interest_item;
        interest_item.id     = feed_interest_result.interest_ids(j).id();
        interest_item.weight = feed_interest_result.interest_ids(j).weight();
        feed_interest_vec.push_back(interest_item);
        count++;
        CDEBUG_LOG("insert feed xbox interest_id:[%lu], weight[%u]", 
                interest_item.id, interest_item.weight);
    }
    }
    CDEBUG_LOG("feedInterest added interest %u", count);
   
    return 0;
}

int UserModelAttentionInfoSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}
int UserModelAttentionInfoSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_model_attention_info_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != '\0') {
        if (g_switches_on(user_model_attention_xbox_small_flow_flag)) {
            if (g_switches_on(user_model_attention_xbox_multi_small_flow_flag)) {
                std::vector<std::string> multi_small_flow_flag;
                split_string_to_vec(PD()->global_params_conf->user_model_attention_multi_xbox_flag().c_str(), 
                        ',', &multi_small_flow_flag);
                for (auto flag : multi_small_flow_flag) {
                    std::string mob_cuid = td.aspreq_data.mob_cuid;
                    std::string cuid_key = mob_cuid + "_" + flag;
                    if (handler->add_key("%s", cuid_key.c_str()) < 0) {
                        CDEBUG_LOG("multi_user_model_attention_info_request add small_flow_flag cuid key error");
                    } else {
                        CDEBUG_LOG("multi_user_model_attention_info_request add small_flow_flag cuid key [%s]", cuid_key.c_str());
                        _key_size++;
                    }

                }
            } else {
                std::string small_flow_flag = PD()->global_params_conf->user_model_attention_xbox_flag();
                std::string mob_cuid = td.aspreq_data.mob_cuid;
                std::string cuid_key = mob_cuid + "_" + small_flow_flag;
                if (handler->add_key("%s", cuid_key.c_str()) < 0) {
                    CDEBUG_LOG("user_model_attention_info_request add small_flow_flag cuid key error");
                } else {
                    CDEBUG_LOG("user_model_attention_info_request add small_flow_flag cuid key [%s]", cuid_key.c_str());
                    _key_size++;
                }
            }
        } else {
            if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("user_model_attention_info_request add cuid key error");
            } else {
                CDEBUG_LOG("user_model_attention_info_request add cuid key [%s]", td.aspreq_data.mob_cuid);
                _key_size++;
            }
        }
    }
    if (td.aspreq_data.is_wap_req && td.aspreq_data.baidu_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
            CDEBUG_LOG("user_model_attention_info_request add baidu_id key error");
        } else {
            CDEBUG_LOG("user_model_attention_info_request add baidu_id key [%s]", td.aspreq_data.baidu_id);
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size is [%u]", _key_size);
    return handler->key_count();
}
int UserModelAttentionInfoSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_model_attention_info_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in UserModelAttentionInfoSearchParllelRequest");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    std::vector<user_model_attention::UserModelAttention> uma_result_list;
    uma_result_list.reserve(_key_size);
    for (int i = 0; i < _key_size; i++) {
        user_model_attention::UserModelAttention user_model_attention_result;
        xbox::xbox_result_status_t status = user_model_attention::UserModelAttention::extract(
                result, i, &user_model_attention_result);
        if (status == xbox::XBOX_RESULT_OK) {
            uma_result_list.emplace_back(user_model_attention_result);
            CDEBUG_LOG("xbox user model attention info extract xbox result seccess");
            if (g_switches_on(enable_attention_info_search_multi_result)) {
                CDEBUG_LOG("xbox user model attention info extract xbox result, keep going");
            } else {
                CDEBUG_LOG("xbox user model attention info extract xbox result, only get first");
                break;
            }
        } else {
            CDEBUG_LOG("user_model_attention_table estract xbox result failed.");
            continue;
        }
    }
    std::vector<attention_rank_item>& attention_rank_info_vec = td.attention_rank_info_vec;
    float weight_coe = 0.0;
    float score_coe = 0.0;
    if (PD()->global_params_conf->has_user_model_attention_weight_coe()) {
        weight_coe = PD()->global_params_conf->user_model_attention_weight_coe();
    }
    if (PD()->global_params_conf->has_user_model_attention_score_coe()) {
        score_coe = PD()->global_params_conf->user_model_attention_score_coe();
    }
    CDEBUG_LOG("get user model attention coefficient, weight_coe[%f], score_coe[%f]",
                     weight_coe, score_coe);
    for (const auto& user_model_attention_result : uma_result_list) {
        for (size_t uma_result_list_index = 0; 
                uma_result_list_index < user_model_attention_result.att_set_size(); uma_result_list_index++) {
            const user_model_attention::AttentionItem& attItem = 
                    user_model_attention_result.att_set(uma_result_list_index);
            float weight = attItem.weight();
            float score = attItem.score();
            // calc rank_score
            float rank_score = weight_coe * weight + score_coe * score;
            attention_rank_item ari;
            ari.term = attItem.att_term();
            ari.rank_score = rank_score;
            attention_rank_info_vec.emplace_back(ari);
            CDEBUG_LOG("insert user model attention xbox term:[%s], rank_score[%f]",
                       ari.term.c_str(), ari.rank_score);
        }
    }
    // rank by rank_score in attention_rank_item
    std::sort(attention_rank_info_vec.begin(),
              attention_rank_info_vec.end(),
              att_term_sort_by_rank_score);
    // truncate num from global_params
    std::vector<string>& attention_result_term_vec = td.attention_result_term_vec;
    uint32_t user_model_attention_nums = 0;
    if (PD()->global_params_conf->has_user_model_attention_nums()) {
        user_model_attention_nums = PD()->global_params_conf->user_model_attention_nums();
    }
    uint32_t cnt = 0;
    for (uint32_t i = 0; i < attention_rank_info_vec.size(); i++) {
        if (cnt >= user_model_attention_nums) {
            break;
        }
        attention_result_term_vec.push_back(attention_rank_info_vec[i].term);
        cnt++;
        CDEBUG_LOG("insert term[%s] into attention_result_term_vec", attention_rank_info_vec[i].term.c_str());
    }
    return 0;
}

int UpinUserPreferenceParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UpinUserPreferenceParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_preference_ctrl_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    if (!cuid.empty()){
        if ( handler->add_key("%s", cuid.c_str()) < 0) {
            CDEBUG_LOG("add cuid error to user preference xbox");
            return -1;
        }
        CDEBUG_LOG("user preference xbox add_key mcuid[%s]", cuid.c_str());
        _key_size++;
    }
    return handler->key_count();
}

int UpinUserPreferenceParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("user_preference_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    uint32_t count = 0;
    for (int i = 0; i < _key_size; i++) {
        strategyxbox::UserPreferenceAdInfoDict user_exit_ads;
        xbox::xbox_result_status_t status = strategyxbox::UserPreferenceAdInfoDict::extract(result, i, &user_exit_ads);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("cuid exit ads estract xbox result failed.");
            continue;
        }
        for (int j = 0; j < user_exit_ads.exit_ad_info().size(); j++) {
            std::string id = user_exit_ads.exit_ad_info(j).id();
            uint32_t id_type = user_exit_ads.exit_ad_info(j).id_type();
            if (id_type == EXIT_AD_TYPE_DISLIKE_TRADE2) {
                try {
                    uint32_t trade2_id = boost::lexical_cast<uint32_t>(id);
                    CDEBUG_LOG("user_preference_exit_trade2: exit add trade2 %u", trade2_id);
                    td.user_preference_not_trade_set.insert(trade2_id);
                } catch (const boost::bad_lexical_cast &e) {
                    CFATAL_LOG("exception:%s", e.what());
                    continue;
                }
            }
            if (g_switches_on(user_trade_eshow_ratio_control)) {
                if (g_switches_on(esh_cntrl_use_meg_trade))  {
                    if (id_type == EXIT_TYPE_USER_TAG_OF_MEG_TRADE2) {
                        CDEBUG_LOG("user tag info of meg trade %s", id.c_str());
                        td._user_tag_of_trade2_set.insert(id);
                    }
                } else {
                    if (id_type == EXIT_TYPE_USER_TAG_OF_TRADE2) {
                        CDEBUG_LOG("user tag info of trade %s", id.c_str());
                        td._user_tag_of_trade2_set.insert(id);
                    }
                }
            }
            count++;
        }
    }
    CDEBUG_LOG("user preference exit ads added from xbox %u", count);
    return 0;
}

int NovelSceneParallelRequest::set_data(
        im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int NovelSceneParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (handler->add_key("%s", td.aspreq_data.content_title) < 0) {
        CDEBUG_LOG("add content_title key error");
    } else {
        CDEBUG_LOG("content_title key is : %s", td.aspreq_data.content_title);
        _key_size++;
    }

    if (handler->add_key("%s", td.aspreq_data.bes_arti_title) < 0) {
        CDEBUG_LOG("add bes_arti_title key error");
    } else {
        CDEBUG_LOG("bes_arti_title key is : %s", td.aspreq_data.bes_arti_title);
        _key_size++;
    }

    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int NovelSceneParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("novel_scene_parallel_request parse_response handler is null");
        return -1;
    }

    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    for (size_t i = 0; i < _key_size; i++) {
        novel_scene::NovelScene novel_scene_fea;
        xbox::xbox_result_status_t status =
            novel_scene::NovelScene::extract(result, i, &novel_scene_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("novel_scene extract xbox result failed.");
            continue;
        } else {
            ThreadData& td = TD(_q_ctx);
            td.ns_gid = novel_scene_fea.gid();
            td.ns_penname = novel_scene_fea.penname().c_str();
            td.ns_site = novel_scene_fea.site().c_str();
            td.ns_description = novel_scene_fea.description().c_str();
            td.ns_chaptercount = novel_scene_fea.chaptercount();
            td.ns_category = novel_scene_fea.category().c_str();
            td.ns_tagname = novel_scene_fea.tagname().c_str();
            td.ns_bookstatus = novel_scene_fea.bookstatus();
            td.ns_word_sum = novel_scene_fea.word_sum();
            td.ns_price_status = novel_scene_fea.price_status();
            td.ns_book_type = novel_scene_fea.book_type();
            td.ns_bookemb = novel_scene_fea.bookemb().c_str();
            td.ns_pretrain_emb1 = novel_scene_fea.pretrain_emb1().c_str();
            td.ns_pretrain_emb2 = novel_scene_fea.pretrain_emb2().c_str();
            td.ns_placeholder1 = novel_scene_fea.placeholder1();
            td.ns_placeholder2 = novel_scene_fea.placeholder2();

            CDEBUG_LOG("novel_scene ns_description[%s].", td.ns_description.c_str());
            break;
        }

    }

    return 0;
}

int BesAttentionParallelRequest::set_data(
        im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesAttentionParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);

    if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
        CDEBUG_LOG("add device_id key error");
    } else {
        CDEBUG_LOG("device_id key is : %s", td.aspreq_data.device_id);
        _key_size++;
    }

    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int BesAttentionParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("novel_scene_parallel_request parse_response handler is null");
        return -1;
    }

    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    for (size_t i = 0; i < _key_size; i++) {
        bes_attention::BesAttention bes_attention_fea;
        xbox::xbox_result_status_t status =
            bes_attention::BesAttention::extract(result, i, &bes_attention_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("bes_attention extract xbox result failed.");
            continue;
        }

        ThreadData& td = TD(_q_ctx);
        td.bes_refresh_state = bes_attention_fea.bes_refresh_state().c_str();
        td.bes_refresh_count = bes_attention_fea.bes_refresh_count().c_str();
        td.bes_category_profile = bes_attention_fea.bes_category_profile().c_str();
        td.bes_site_profile = bes_attention_fea.bes_site_profile().c_str();
        td.bes_feed_attention_video = bes_attention_fea.bes_feed_attention_video().c_str();
        td.bes_feed_attention_short_attentions = bes_attention_fea.bes_feed_attention_short_attentions().c_str();
        td.bes_realtime_total_status = bes_attention_fea.bes_realtime_total_status().c_str();
        td.bes_realtime_ideaid_status = bes_attention_fea.bes_realtime_ideaid_status().c_str();
        td.bes_realtime_mtid_status = bes_attention_fea.bes_realtime_mtid_status().c_str();

        CDEBUG_LOG("bes_category_profile[%s].", td.bes_category_profile.c_str());

    }

    return 0;
}

int VideoqProfileParallelRequest::set_data(
        im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int VideoqProfileParallelRequest::fill_request(xbox::XboxHandle* handler) {
    _key_size = 0;
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("videoq profile handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
            CWARNING_LOG("add cuid to videoq profile xbox failed. ");
            return -1;
        }
        CDEBUG_LOG("videoq profile xbox add_key cuid[%s]", aspreq_data.mob_cuid);
        _key_size++;
    }
    return handler->key_count();
}

int VideoqProfileParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("videoq profile handler is null");
        return -1;
    }
    if (_key_size == 0) {
        return 0;
    }
    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    videoq_xbox::VideoProfile7day profile_result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    auto status = videoq_xbox::VideoProfile7day::extract(result, 0, &profile_result);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("videoq_profile estract xbox result failed. status[%d]. ", 
                status);
        return 0;
    }
    CDEBUG_LOG("videoq profile xbox response[%s]", profile_result.DebugString().c_str());
    td.history_shows_7day = profile_result.history_shows_7day();
    td.history_fplays_7day = profile_result.history_fplays_7day();
    td.history_clks_7day = profile_result.history_clks_7day();
    td.seqs_time_bucket_clk_7day = profile_result.seqs_time_bucket_clk_7day();
    td.history_splays_7day = profile_result.history_splays_7day();
    td.profile_hour_show_splay_7day = profile_result.profile_hour_show_splay_7day();
    td.profile_time_bucket_show_clk_3day = profile_result.profile_time_bucket_show_clk_3day();
    td.profile_video_url_sign_show_clk_7day = profile_result.profile_video_url_sign_show_clk_7day();
    td.profile_trade2_kuaihua_clk_7day = profile_result.profile_trade2_kuaihua_clk_7day();
    td.profile_mt_id_kuaihua_clk_7day = profile_result.profile_mt_id_kuaihua_clk_7day();
    td.profile_brand_kuaihua_clk_7day = profile_result.profile_brand_kuaihua_clk_7day();
    td.profile_hour_show_clk_7day = profile_result.profile_hour_show_clk_7day();
    //td.haokan_emb = profile_result.haokan_emb().c_str();
    if (g_switches_on(enable_set_haokanemb)) {
        std::vector<std::string> embedding_vec;
        uint32_t embed_vec_size = PD()->global_params_conf->haokanemb_vec_size();
        embedding_vec.reserve(embed_vec_size);
        string_split(embedding_vec, profile_result.haokan_emb().data(), ',', false);
        if (embedding_vec.size() != embed_vec_size) {
            CDEBUG_LOG("haokan_embed_vec_size. dim miss-consistent[%d|%d].",
                embedding_vec.size(), embed_vec_size);
            return 0;
        }
        td.haokan_emb_vec.resize(embed_vec_size);
        for (uint32_t embed_index = 0; embed_index < embed_vec_size; ++embed_index) {
            try {
                float value = boost::lexical_cast<float>(embedding_vec[embed_index].c_str());
                td.haokan_emb_vec[embed_index] = value;
            } catch (...) {
                td.haokan_emb_vec.clear();
                return 0;
            }
        }
    }
    return 0;
}

int UeThresholdParallelRequest::set_data(
        im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UeThresholdParallelRequest::fill_request(xbox::XboxHandle* handler) {
    _key_size = 0;
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("ue_threshold profile handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mob_cuid[0] != '\0') {
        if (g_switches_on(enable_ue_threshold_xbox_tag)) {
            bsl::string tag;
            const SrcInfoDesc* src_info = PD()->get_src_info_conf(aspreq_data.src_id[0]);
            if (src_info != NULL) {
                const SrcParams& src_params = src_info->src_params();
                for (size_t tag_idx = 0; tag_idx < src_params.ue_threshold_xbox_tag_size(); tag_idx++) {
                    const PlaceidsTag& place_tag_item = src_params.ue_threshold_xbox_tag(tag_idx);
                    if (!place_tag_item.tag().empty() && is_string_in_config(place_tag_item.placeids(), aspreq_data.place_id)) {
                        tag.appendf("#%s", place_tag_item.tag().c_str());
                        CDEBUG_LOG("ue_threshold tag: placeid[%s], tag[%s]", aspreq_data.place_id, tag.c_str());
                        break;
                    }
                }
            }
            if (handler->add_key("%s#%d%s", aspreq_data.mob_cuid, aspreq_data.src_id[0], tag.c_str()) < 0) {
                CWARNING_LOG("add cuid#src_id#tag to ue_threshold xbox failed.");
                return -1;
            }
            CDEBUG_LOG("ue_threshold xbox add_key cuid#src_id#tag[%s#%d%s]", aspreq_data.mob_cuid, aspreq_data.src_id[0], tag.c_str());
        } else {
            if (handler->add_key("%s#%d", aspreq_data.mob_cuid, aspreq_data.src_id[0]) < 0) {
                CWARNING_LOG("add cuid#src_id to ue_threshold xbox failed. ");
                return -1;
            }
            CDEBUG_LOG("ue_threshold xbox add_key cuid#src_id[%s#%d]", aspreq_data.mob_cuid, aspreq_data.src_id[0]);
        }
        _key_size++;
    }
    return handler->key_count();
}

int UeThresholdParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("ue_threshold handler is null");
        return -1;
    }
    if (_key_size == 0) {
        return 0;
    }
    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    xbox_ue_threshold::UeThreshold ue_threshold_result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    auto status = xbox_ue_threshold::UeThreshold::extract(result, 0, &ue_threshold_result);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("ue_threshold estract xbox result failed. status[%d]. ", status);
        return 0;
    }
    CDEBUG_LOG("ue_threshold xbox response[%s]", ue_threshold_result.DebugString().c_str());
    std::map<std::string, uint32_t>& ue_entity_threshold_map = TD(_q_ctx).ue_entity_threshold_map;
    std::map<std::uint32_t, float>& ue_trade_threshold_map = TD(_q_ctx).ue_trade_threshold_map;
    for (size_t item_idx = 0; item_idx < ue_threshold_result.entity_items_size(); ++item_idx) {
        const std::string& entity = ue_threshold_result.entity_items(item_idx).entity();
        uint32_t entity_thr = ue_threshold_result.entity_items(item_idx).thr();
        ue_entity_threshold_map[entity] = entity_thr;
        CDEBUG_LOG("put [%s:%d] into ue_entity_threshold_map.", entity.c_str(), entity_thr);
    }
    CDEBUG_LOG("ue_entity_threshold_map size[%d]", ue_entity_threshold_map.size());
    for (size_t item_idx = 0; item_idx < ue_threshold_result.meg_trade_items_size(); ++item_idx) {
        uint32_t trade2 = ue_threshold_result.meg_trade_items(item_idx).trade2();
        float trade2_thr = ue_threshold_result.meg_trade_items(item_idx).thr();
        ue_trade_threshold_map[trade2] = trade2_thr;
        CDEBUG_LOG("put [%d:%f] into ue_trade_threshold_map.", trade2, trade2_thr);
    }
    CDEBUG_LOG("ue_trade_threshold_map size[%d]", ue_trade_threshold_map.size());
    return 0;
}

int BesClkConvProfileParallelRequest::set_data(
        im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesClkConvProfileParallelRequest::multichar_split(const std::string &ori_str,
        std::vector<std::string> *result) {
    CHECK_STAT_FATAL(result != NULL, -1, "bes_clk_conv_profile result is null");
    try {
        for (base::StringSplitter s(ori_str.c_str(), '|'); s; ++s) {
            result->emplace_back(s.field(), s.length());
        }
        return 0;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
}

int BesClkConvProfileParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
        CDEBUG_LOG("add device_id key error");
    } else {
        CDEBUG_LOG("device_id key is : %s", td.aspreq_data.device_id);
        _key_size++;
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int BesClkConvProfileParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_clk_conv_profile_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    for (size_t i = 0; i < _key_size; i++) {
        bes_clk_conv_profile::BesClkConvProfile bes_clk_conv_profile_fea;
        xbox::xbox_result_status_t status =
            bes_clk_conv_profile::BesClkConvProfile::extract(result, i, &bes_clk_conv_profile_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        ThreadData& td = TD(_q_ctx);
        const std::string& bes_clk_conv_profile_day30 = bes_clk_conv_profile_fea.bes_clk_conv_profile_day30();
        const std::string& bes_clk_conv_profile_day7 = bes_clk_conv_profile_fea.bes_clk_conv_profile_day7();
        if (multichar_split(bes_clk_conv_profile_day30, &td.bes_clk_conv_profile_day30_results) != 0) {
            continue;
        }
        if (multichar_split(bes_clk_conv_profile_day7, &td.bes_clk_conv_profile_day7_results) != 0) {
            continue;
        }
        if g_switches_on(enable_dev_entity_clk_conv_1m_profile_address_log) {
            td.dev_entity_clk_1m_cate_profile = bes_clk_conv_profile_fea.dev_entity_clk_1m_cate_profile();
            td.dev_entity_clk_1m_profile = bes_clk_conv_profile_fea.dev_entity_clk_1m_profile();
            td.dev_entity_cv_1m_cate_profile = bes_clk_conv_profile_fea.dev_entity_cv_1m_cate_profile();
            td.dev_entity_cv_1m_profile = bes_clk_conv_profile_fea.dev_entity_cv_1m_profile();
            td.bes_address_level = bes_clk_conv_profile_fea.bes_address_level();
            CDEBUG_LOG("succ parse, bes_address_level:[%s], "
                            "dev_entity_clk_1m_profile:[%s], dev_entity_clk_1m_cate_profile::[%s], "
                            "dev_entity_cv_1m_profile:[%s], dev_entity_cv_1m_cate_profile::[%s], ",
                            td.bes_address_level.c_str(),
                            td.dev_entity_clk_1m_profile.c_str(), td.dev_entity_clk_1m_cate_profile.c_str(),
                            td.dev_entity_cv_1m_profile.c_str(), td.dev_entity_cv_1m_cate_profile.c_str());
        }

    }
    return 0;
}


int BesMtjProfileParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}
                   
int BesMtjProfileParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (handler->add_key("%s", td.aspreq_data.mob_ecrypted_cuid) < 0) {
        CDEBUG_LOG("bes_mtj_profile_parallel_request add cuid key error");
    } else { 
        CDEBUG_LOG("bes_mtj_profile_parallel_request cuid is : %s", td.aspreq_data.mob_ecrypted_cuid);
        _key_size++;
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();

}


int BesMtjProfileParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_mtj_profile_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    for (size_t i = 0; i < _key_size; i++) {
        bes_mtj_profile::BesMtjProfile bes_mtj_profile_fea;
        xbox::xbox_result_status_t status =
            bes_mtj_profile::BesMtjProfile::extract(result, i, &bes_mtj_profile_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        ThreadData& td = TD(_q_ctx);
        td.bes_mtj_title_term_7day_profile = bes_mtj_profile_fea.bes_mtj_title_term_7day_profile();
        if (g_switches_on(enable_bes_k_entity_profile_log)){
            td.bes_k_entity = bes_mtj_profile_fea.bes_k_entity();
            td.bes_k_root_cate = bes_mtj_profile_fea.bes_k_root_cate();
            td.bes_k_leaf_cate = bes_mtj_profile_fea.bes_k_leaf_cate();
            CDEBUG_LOG("succ parse, bes_k_entity:[%s],bes_k_root_cate:[%s], bes_k_leaf_cate:[%s]",
            bes_mtj_profile_fea.bes_k_entity().c_str(), bes_mtj_profile_fea.bes_k_root_cate().c_str(), bes_mtj_profile_fea.bes_k_leaf_cate().c_str());
        }
    }
    return 0;
}

int BesInterestedTermParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesInterestedTermParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    // bes term use dev_md5 first
    if (aspreq_data.idfa[0] != '\0') {
        char idfa_md5[NORMAL_BUFFER_LEN];
        MDString(idfa_md5, aspreq_data.idfa);
        if (handler->add_key("%s__bes", idfa_md5) >= 0 ) {
            _status.emplace_back("bes");
            _key_size++;
            CDEBUG_LOG("bes interested term add [bes] xbox key. idfa [%s] idfa_md5 [%s]", 
                aspreq_data.idfa, idfa_md5);
        } else {
            CWARNING_LOG("Fail to bes nterested term add [bes] xbox key. idfa [%s] idfa_md5 [%s]", 
                aspreq_data.idfa, idfa_md5);
        }

    } else if (aspreq_data.imei_md5[0] != '\0') {
        if (handler->add_key("%s__bes", aspreq_data.imei_md5) >= 0 ) {
            _status.emplace_back("bes");
            _key_size++;
            CDEBUG_LOG("bes interested term add [bes] xbox key. imei [%s], imei_md5 [%s]", 
                aspreq_data.imei, aspreq_data.imei_md5);
        } else {
            CWARNING_LOG("Fail to bes interested term add [bes] xbox key. imei [%s], imei_md5 [%s]", 
                aspreq_data.imei, aspreq_data.imei_md5);
        }

    } else if (aspreq_data.mob_ecrypted_cuid[0] != '\0') {
        if (handler->add_key("%s__bes", aspreq_data.mob_ecrypted_cuid) >= 0 ) {
            _status.emplace_back("bes");
            _key_size++;
            CDEBUG_LOG("bes interested term add [bes] xbox key. mob_ecrypted_cuid [%s]", 
                aspreq_data.mob_ecrypted_cuid);
        } else {
            CWARNING_LOG("Fail to bes interested term add xbox [bes] key. mob_ecrypted_cuid [%s]", 
                aspreq_data.mob_ecrypted_cuid);
        }
    }
    // mtj term use cuid first
    if (aspreq_data.mob_ecrypted_cuid[0] != '\0') {
        if (handler->add_key("%s__mtj", aspreq_data.mob_ecrypted_cuid) >= 0 ) {
            _status.emplace_back("mtj");
            _key_size++;
            CDEBUG_LOG("bes interested term add [mtj] xbox key. mob_ecrypted_cuid [%s]", 
                aspreq_data.mob_ecrypted_cuid);
        } else {
            CWARNING_LOG("Fail to bes interested term add xbox [mtj] key. mob_ecrypted_cuid [%s]", 
                aspreq_data.mob_ecrypted_cuid);
        }
    } else if (aspreq_data.idfa[0] != '\0') {
        char idfa_md5[NORMAL_BUFFER_LEN];
        MDString(idfa_md5, aspreq_data.idfa);
        if (handler->add_key("%s__mtj", idfa_md5) >= 0 ) {
            _status.emplace_back("mtj");
            _key_size++;
            CDEBUG_LOG("bes interested term add [mtj] xbox key. idfa [%s] idfa_md5 [%s]", 
                aspreq_data.idfa, idfa_md5);
        } else {
            CWARNING_LOG("Fail to bes nterested term add [mtj] xbox key. idfa_md5 [%s]", 
                aspreq_data.idfa, idfa_md5);
        }
    } else if (aspreq_data.imei_md5[0] != '\0') {
        if (handler->add_key("%s__mtj", aspreq_data.imei_md5) >= 0 ) {
            _status.emplace_back("mtj");
            _key_size++;
            CDEBUG_LOG("bes interested term add [mtj] xbox key. imei [%s], imei_md5 [%s]", 
                aspreq_data.imei, aspreq_data.imei_md5);
        } else {
            CWARNING_LOG("Fail to bes interested term add [mtj] xbox key. imei [%s], imei_md5 [%s]", 
                aspreq_data.imei, aspreq_data.imei_md5);
        }
    }


    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();

}

int BesInterestedTermParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_interest_term_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    bes_interested_term::BesInterestedTerm bes_intersted_term_res;
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = 
            bes_interested_term::BesInterestedTerm::extract(
                    result, i, &bes_intersted_term_res);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        if (_status[i] == "bes") {
            td.clks_pattern_bes = bes_intersted_term_res.clks_pattern();
            td.main_interest_2day_bes = bes_intersted_term_res.main_interest_2day();
            td.general_interest_2day_bes = bes_intersted_term_res.general_interest_2day();
            td.main_interest_7day_bes = bes_intersted_term_res.main_interest_7day();
            td.general_interest_7day_bes = bes_intersted_term_res.general_interest_7day();
            td.main_interest_14day_bes = bes_intersted_term_res.main_interest_14day();
            td.general_interest_14day_bes = bes_intersted_term_res.general_interest_14day();
            td.main_interest_30day_bes = bes_intersted_term_res.main_interest_30day();
            td.general_interest_30day_bes = bes_intersted_term_res.general_interest_30day();
            CDEBUG_LOG("bes interested term  result, clks_pattern_bes[%s], main_interest_2day_bes[%s]," 
                    "general_interest_2day_bes[%s], main_interest_7day_bes[%s], general_interest_7day_bes[%s]," 
                    "main_interest_14day_bes[%s], general_interest_14day_bes[%s], main_interest_30day_bes[%s],"
                    "general_interest_30day_bes[%s]",  
                    td.clks_pattern_bes.c_str(), td.main_interest_2day_bes.c_str(), td.general_interest_2day_bes.c_str(), 
                    td.main_interest_7day_bes.c_str(), td.general_interest_7day_bes.c_str(), td.main_interest_14day_bes.c_str(), 
                    td.general_interest_14day_bes.c_str(), td.main_interest_30day_bes.c_str(), td.general_interest_30day_bes.c_str());
        }
        if (_status[i] == "mtj") {
            td.clks_pattern_mtj = bes_intersted_term_res.clks_pattern();
            td.main_interest_2day_mtj = bes_intersted_term_res.main_interest_2day();
            td.general_interest_2day_mtj = bes_intersted_term_res.general_interest_2day();
            td.main_interest_7day_mtj = bes_intersted_term_res.main_interest_7day();
            td.general_interest_7day_mtj = bes_intersted_term_res.general_interest_7day();
            td.main_interest_14day_mtj = bes_intersted_term_res.main_interest_14day();
            td.general_interest_14day_mtj = bes_intersted_term_res.general_interest_14day();
            td.main_interest_30day_mtj = bes_intersted_term_res.main_interest_30day();
            td.general_interest_30day_mtj = bes_intersted_term_res.general_interest_30day();
            CDEBUG_LOG("bes interested term  result, clks_pattern_mtj[%s], main_interest_2day_mtj[%s],"
                    "general_interest_2day_mtj[%s], main_interest_7day_mtj[%s], general_interest_7day_mtj[%s],"
                    "main_interest_14day_mtj[%s], general_interest_14day_mtj[%s], main_interest_30day_mtj[%s],"
                    "general_interest_30day_mtj[%s]",  
                    td.clks_pattern_mtj.c_str(), td.main_interest_2day_mtj.c_str(), td.general_interest_2day_mtj.c_str(), 
                    td.main_interest_7day_mtj.c_str(), td.general_interest_7day_mtj.c_str(), td.main_interest_14day_mtj.c_str(), 
                    td.general_interest_14day_mtj.c_str(), td.main_interest_30day_mtj.c_str(), td.general_interest_30day_mtj.c_str());
        }
    }
    return 0;
}


int BesTradeGameProfileParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesTradeGameProfileParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.device_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
            CDEBUG_LOG("bes_trade_game_profile add device_id key error");
        } else {
            CDEBUG_LOG("bes_trade_game_profile add device_id key is : %s", td.aspreq_data.device_id);
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();

}

int BesTradeGameProfileParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_trade_game_profile_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    bes_trade_game_profile::DevIdGameProfile bes_trade_game_profile_res;
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = 
            bes_trade_game_profile::DevIdGameProfile::extract(
                    result, i, &bes_trade_game_profile_res);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        td.game_query_profile = bes_trade_game_profile_res.game_query_profile();
        td.game_title_profile = bes_trade_game_profile_res.game_title_profile();
        td.game_gt_profile = bes_trade_game_profile_res.gt_game_profile();
        td.game_tag_profile = bes_trade_game_profile_res.game_tag_profile();
        td.game_mtj_title_profile = bes_trade_game_profile_res.mtj_title_profile();
        td.game_entity_profile = bes_trade_game_profile_res.entity_profile();
        td.game_tieba_profile = bes_trade_game_profile_res.tieba_profile();
        td.game_attention = bes_trade_game_profile_res.game_attention();
        CDEBUG_LOG("bes trade game profile result, game_query_profile[%s], game_title_profile[%s]," 
                "game_gt_profile[%s], game_tag_profile[%s], game_mtj_title_profile[%s]," 
                "game_entity_profile[%s], game_tieba_profile[%s], game_attention[%s]",
                td.game_query_profile.c_str(), td.game_title_profile.c_str(), td.game_gt_profile.c_str(), 
                td.game_tag_profile.c_str(), td.game_mtj_title_profile.c_str(), td.game_entity_profile.c_str(), 
                td.game_tieba_profile.c_str(), td.game_attention.c_str());
    }
    return 0;
}

int FeedBesAssistqParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int FeedBesAssistqParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("FeedBesAssistqParllelRequest handler is null");
        return -1;
    }
    
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    // get md5_device_id
    char md5_deviceid[NORMAL_BUFFER_LEN];
    snprintf(md5_deviceid, NORMAL_BUFFER_LEN, "%s", td.aspreq_data.device_id);
    CharToLowerASCII(md5_deviceid);
    if (strlen(md5_deviceid) != 32) {
        char tmp_str[NORMAL_BUFFER_LEN];
        tmp_str[0] = '\0';
        MDString(tmp_str, md5_deviceid);
        snprintf(md5_deviceid, NORMAL_BUFFER_LEN, "%s", tmp_str);
    }
    
    CDEBUG_LOG("trans device_id[%s] into md5[%s]",
            td.aspreq_data.device_id, md5_deviceid);

    if (handler->add_key("%s", md5_deviceid) < 0) {
        CDEBUG_LOG("add device_id key error");
    } else {
        CDEBUG_LOG("device_id key is : %s", md5_deviceid);
        _key_size++;
    }
    
    if (_key_size < 1) {
        return -1;
    }
    
    return handler->key_count();
}

int FeedBesAssistqParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        feed_bes_assistq_xbox::BesBsAssistq bes_bs_assistq;
        xbox::xbox_result_status_t status = feed_bes_assistq_xbox::BesBsAssistq::extract(
                result, i, &bes_bs_assistq);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("FeedBesAssistqParllelRequest extract xbox result failed");
            continue;
        }
        
        // set assistq
        for (int idx = 0; idx < bes_bs_assistq.assistq_size(); ++idx) {
            td.bes_bs_assistq_vector.emplace_back(bes_bs_assistq.assistq(idx));
        }
        
        CDEBUG_LOG("FeedBesAssistqParllelRequest get bes_bs_assistq_size[%u] for device[%s]",
                td.bes_bs_assistq_vector.size(), td.aspreq_data.device_id);
    }
    
    return 0;
}

int BesInterestParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("BesInterestParallelRequest ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesInterestParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (NULL == handler) {
        CWARNING_LOG("transas BesInterestParallelRequest handler is null");
        return 0;
    }

    ThreadData& td = TD(_q_ctx);
    // deviceid first
    std::string key = td.aspreq_data.device_id;

    const std::string& bes_interest_deviceid_suffix = PD()->global_params_conf->bes_interest_deviceid_suffix();
    if (!key.empty()) {
        std::string xbox_key = key;

        if (!bes_interest_deviceid_suffix.empty()) {
            xbox_key = xbox_key +  "____" + bes_interest_deviceid_suffix;
        }
        CDEBUG_LOG("transas user2interest xbox deviceid req key[%s]", xbox_key.c_str());
        if (handler->add_key("%s", xbox_key.c_str()) < 0) {
            CWARNING_LOG("transas user2interest xbox add deviceid key failed, key: %s", xbox_key.c_str());
        } else {
            _key_size++;
        }
    }

    std::string cuid = td.aspreq_data.mob_cuid;
    if (!cuid.empty()) {
        key = cuid;

        if (!bes_interest_deviceid_suffix.empty()) {
            key += "____" + bes_interest_deviceid_suffix;
        }
        CDEBUG_LOG("transas user2interest xbox key: %s", key.c_str());
        if (handler->add_key("%s", key.c_str()) < 0) {
            CWARNING_LOG("transas user2interest xbox add cuid key failed, key: %s", key.c_str());
        } else {
            _key_size++;
        }
    }

    std::vector<std::string> query_list;
    query_list.reserve(td.user_query_bidword_list.size() + td.user_title_bidword_list.size());
    for (vector<UserIntentRewriteItem>::const_iterator it = td.user_query_bidword_list.begin();
        it != td.user_query_bidword_list.end(); it++) {
        query_list.push_back(it->rewrite_intent);
    }
    for (vector<UserIntentRewriteItem>::const_iterator it = td.user_title_bidword_list.begin();
        it != td.user_title_bidword_list.end(); it++) {
        query_list.push_back(it->rewrite_intent);
    }

    // add xbox key
    std::string key_suffix = "";

    const std::string& bes_interest_query_suffix = PD()->global_params_conf->bes_interest_query_suffix();
    if (!bes_interest_query_suffix.empty()) {
        key_suffix += "____" + bes_interest_query_suffix;
    }
    uint32_t bes_interest_query_key_limit = PD()->global_params_conf->bes_interest_query_key_limit();
    uint32_t i = 0;
    for (std::vector<std::string>::const_iterator it = query_list.begin();
            it != query_list.end() && i < bes_interest_query_key_limit; ++it, ++i) {
        std::string xbox_key = (*it) + key_suffix;
        CDEBUG_LOG("transas query2interest xbox key[%s]", xbox_key.c_str());
        if (handler->add_key("%s", xbox_key.c_str()) < 0) {
            CWARNING_LOG("transas query2interest xbox add query key failed, key: %s", xbox_key.c_str());
        } else {
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int BesInterestParallelRequest::parse_response(xbox::XboxHandle* handler) {

    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) != 0) {
        CWARNING_LOG("transas xbox handler get result failed in user2interest");
        return -1;
    }

    const static uint32_t DEFAULT_INTEREST_LIMIT_NUM = 7;
    const static uint32_t INTEREST_BY_FEEDS = 4;
    uint32_t bes_interest_max_limit = PD()->global_params_conf->bes_interest_max_limit();

    std::set<uint64_t> interest_dedup_set_second_level;
    std::set<uint64_t> interest_dedup_set;
    td._interest_list.clear();
 
    for (int i = 0; i < _key_size; ++i) {
        bes::interest::BesInterestIds interest_result;
        xbox::xbox_result_status_t status = bes::interest::BesInterestIds::extract(raw_result, i, &interest_result);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("transas BesInterestParallelRequest extract xbox result failed.");
            if (status == xbox::XBOX_RESULT_ERROR) {
                CWARNING_LOG("transas BesInterestParallelRequest extract xbox failed status xbox::XBOX_RESULT_ERROR");
            }
            continue;
        }

        for (uint32_t j = 0; j < interest_result.interest_ids_size(); ++j) {
            CDEBUG_LOG("transas BesInterestParallelRequest user2interest interest id[%d]", interest_result.interest_ids(j).id());
            if (td._interest_list.size() > bes_interest_max_limit) {
                CDEBUG_LOG("transas interest_list size[%d] exceeds the limit, truncate", td._interest_list.size());
                break;
            }
            uint64_t interest_id = interest_result.interest_ids(j).id();
            // interest id of old product
            if (interest_id < 1000000) {
                if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()){
                    CDEBUG_LOG("transas interest dedup, id [%lu]", interest_id);
                    continue;
                } else {
                    interest_dedup_set.insert(interest_id);
                }
            } else {
                // interest id of old product
                uint64_t interest_id_second_level = interest_id / 10000;
                if (interest_dedup_set_second_level.find(interest_id_second_level)
                        != interest_dedup_set_second_level.end()) {
                    CDEBUG_LOG("transas dedup interest, id [%lu]", interest_id);
                    continue;
                } else {
                    interest_dedup_set_second_level.insert(interest_id_second_level);
                }
            }

            interest_t interest_item;
            interest_item.id = interest_id;
            interest_item.weight = interest_result.interest_ids(j).weight();
            if (interest_result.interest_ids(j).has_source() && interest_result.interest_ids(j).source() < DEFAULT_INTEREST_LIMIT_NUM) {
                CDEBUG_LOG("transas user2interest interest xbox_source[%d]", interest_result.interest_ids(j).source());
                interest_item.source = interest_result.interest_ids(j).source();
            } else {
                interest_item.source = INTEREST_BY_FEEDS;
            }
            CDEBUG_LOG("transas user2interest interest source[%d]",interest_item.source);

            td._interest_list.push_back(interest_item);
            interest_item.print();
        }
        CDEBUG_LOG("transas user2interest interest length[%d]", td._interest_list.size());
    }

    return 0;
}

int FeedGraphUserVecParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int FeedGraphUserVecParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("FeedGraphUserVecParllelRequest handler is null");
        return -1;
    }
    
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    if (!cuid.empty()){
        if ( handler->add_key("%s", cuid.c_str()) < 0) {
            CDEBUG_LOG("add cuid error to user FeedGraphUserVec xbox");
            return -1;
        }
        CDEBUG_LOG("xbox FeedGraphUserVec add_key mcuid[%s]", cuid.c_str());
        _key_size++;
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox FeedGraphUserVec add key_size[%lu]", _key_size);
    return handler->key_count();
}

int FeedGraphUserVecParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        feed_graph_user_vec_xbox::FeedGraphUserVec xbox_user_vec;
        xbox::xbox_result_status_t status = feed_graph_user_vec_xbox::FeedGraphUserVec::extract(
                result, i, &xbox_user_vec);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("FeedGraphUserVecParllelRequest extract xbox result failed");
            continue;
        }

        td._feed_graph_user_vec.set_version(xbox_user_vec.version());
        td._feed_graph_user_vec.set_dim(xbox_user_vec.dim());
        
        for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.weight_size(); j++) {
            td._feed_graph_user_vec.add_weight(xbox_user_vec.weight(j));
        }

        td._is_feed_graph_user_vec_valid = true;
        CDEBUG_LOG("parse xbox FeedGraphUserVec");
    }
    return 0;
}

int FeedGraphMaterialUserVecParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int FeedGraphMaterialUserVecParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("FeedGraphMaterialUserVecParllelRequest handler is null");
        return -1;
    }
    
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mob_cuid[0] != '\0'){
        if ( handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add cuid error to user FeedGraphMtrUserVec xbox");
            return -1;
        }
        CDEBUG_LOG("xbox FeedGraphMtrUserVec add_key mcuid[%s]", aspreq_data.mob_cuid);
        _key_size++;
    }

    CDEBUG_LOG("xbox FeedGraphMtrUserVec add key_size[%lu]", _key_size);
    return handler->key_count();
}

int FeedGraphMaterialUserVecParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        feed_graph_user_vec_xbox::FeedGraphUserVec xbox_user_vec;
        xbox::xbox_result_status_t status = feed_graph_user_vec_xbox::FeedGraphUserVec::extract(
                result, i, &xbox_user_vec);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("FeedGraphMtrUserVecParllelRequest extract xbox result failed");
            continue;
        }

        td._feed_graph_material_user_vec.set_version(xbox_user_vec.version());
        td._feed_graph_material_user_vec.set_dim(xbox_user_vec.dim());
        
        for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.weight_size(); j++) {
            td._feed_graph_material_user_vec.add_weight(xbox_user_vec.weight(j));
        }

        td._is_feed_graph_material_user_vec_valid = true;
        CDEBUG_LOG("parse xbox FeedGraphMtrUserVec");
    }
    return 0;
}



int UserHistoryClickParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("UserHistoryClickParllelRequest, ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UserHistoryClickParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserHistoryClickParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (aspreq_data.imei_md5[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.imei_md5) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add imei_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key imei_md5 is : %s", aspreq_data.imei_md5);
            }
        }
        if (aspreq_data.imei[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.imei) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key imei is : %s", aspreq_data.imei);
            }
        }
        if (aspreq_data.oaid_md5[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.oaid_md5) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add oaid_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key oaid_md5 is : %s", aspreq_data.oaid_md5);
            }
        }
        if (aspreq_data.oaid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.oaid) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key oaid is : %s", aspreq_data.oaid);
            }
        }
        if (aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add mob_cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key mob_cuid is : %s", aspreq_data.mob_cuid);
            }
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (aspreq_data.idfa[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.idfa) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key idfa is : %s", aspreq_data.idfa);
            }
        }
        if (aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("UserHistoryClickParllelRequest add mob_cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickParllelRequest key mob_cuid is : %s", aspreq_data.mob_cuid);
            }
        }
    }
    if (_key_size < 1) {
        CDEBUG_LOG("UserHistoryClickParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("UserHistoryClickParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    return -1;
}

int UserHistoryClickParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserHistoryClickParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);

    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("UserHistoryClickParllelRequest, get results failed");
        return -1;
    }

    CHECK_WARNING_RETURN(PD() != NULL);
    const uint32_t& user_history_click_truncate_num = PD()->global_params_conf->user_history_click_truncate_num();
    uint32_t results_count =0;

    for (uint32_t i = 0; i < _key_size; ++i) {
        user_history_click::UserHistoryClickResults user_history_click_results;
        xbox::xbox_result_status_t status = user_history_click::UserHistoryClickResults::extract(
            result, i, &user_history_click_results);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("UserHistoryClickParllelRequest, extract results failed");
            continue;
        }

        for (uint32_t j =0; j < user_history_click_results.query_size() && results_count < user_history_click_truncate_num; ++j) {
            td.user_history_click_unitid_set.insert(user_history_click_results.query(j));
            results_count = td.user_history_click_unitid_set.size();
        }
    }
    CDEBUG_LOG("UserHistoryClickParllelRequest, parse results size[%lu]", td.user_history_click_unitid_set.size());

    return 0;
}

int UserHistoryClickEntityParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("UserHistoryClickEntityParllelRequest, ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UserHistoryClickEntityParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserHistoryClickEntityParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    CHECK_WARNING_RETURN(PD() != NULL);
    const std::string& user_history_click_entity_prefix = PD()->global_params_conf->user_history_click_entity_prefix();

    if (aspreq_data.device_id[0] != '\0') {
        if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.device_id) < 0) {
            CDEBUG_LOG("UserHistoryClickEntityParllelRequest add device_id key error");
        } else {
            _key_size++;
            CDEBUG_LOG("UserHistoryClickEntityParllelRequest key device_id is : %s", aspreq_data.device_id);
        }
    }
    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (aspreq_data.oaid[0] != '\0') {
            if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.oaid) < 0) {
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest key oaid is : %s", aspreq_data.oaid);
            }
        }
        if (aspreq_data.oaid_md5[0] != '\0') {
            if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.oaid_md5) < 0) {
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest add oaid_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest key oaid_md5 is : %s", aspreq_data.oaid_md5);
            }
        }
        if (aspreq_data.imei[0] != '\0') {
            if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.imei) < 0) {
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest key imei is : %s", aspreq_data.imei);
            }
        }
        if (aspreq_data.imei_md5[0] != '\0') {
            if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.imei_md5) < 0) {
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest add imei_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest key imei_md5 is : %s", aspreq_data.imei_md5);
            }
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (aspreq_data.idfa[0] != '\0') {
            if (handler->add_key("%s_%s", user_history_click_entity_prefix.c_str(), aspreq_data.idfa) < 0) {
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserHistoryClickEntityParllelRequest key idfa is : %s", aspreq_data.idfa);
            }
        }
    }
    if (_key_size < 1) {
        CDEBUG_LOG("UserHistoryClickEntityParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("UserHistoryClickEntityParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    return -1;
}

int UserHistoryClickEntityParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserHistoryClickEntityParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);

    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("UserHistoryClickEntityParllelRequest, get results failed");
        return -1;
    }

    CHECK_WARNING_RETURN(PD() != NULL);
    const uint32_t& user_history_click_entity_truncate_num = PD()->global_params_conf->user_history_click_entity_truncate_num();
    uint32_t results_count =0;

    for (uint32_t i = 0; i < _key_size; ++i) {
        user_history_click_entity::BesAdClickEntityList user_history_click_entity_results;
        xbox::xbox_result_status_t status = user_history_click_entity::BesAdClickEntityList::extract(
            result, i, &user_history_click_entity_results);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("UserHistoryClickEntityParllelRequest, extract results failed");
            continue;
        }

        if (!user_history_click_entity_results.has_bes_ad_click_entity_list()) {
            continue;
        }

        for (auto item : user_history_click_entity_results.bes_ad_click_entity_list().entity_agg_180days()) {
            if (results_count >= user_history_click_entity_truncate_num) {
                break;
            }
            UserIntentionItem new_item;
            new_item.entity = item.key();
            new_item.type = UIT_BES_AD;
            new_item.click = item.click();
            new_item.show = item.shows();
            new_item.conv = item.conv();
            new_item.click_timestamp = item.click_time();
            new_item.show_timestamp = item.show_time();
            new_item.show_on_click = item.show_on_click();
            td.user_intention_ad_list.emplace_back(new_item);
            results_count += 1;
        }
    }
    std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
    CDEBUG_LOG("UserHistoryClickEntityParllelRequest, parse results size[%lu]", td.user_intention_ad_list.size());

    return 0;
}

int ShoubaiCacheBwParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ShoubaiCacheBwParllelRequest, ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int ShoubaiCacheBwParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ShoubaiCacheBwParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (aspreq_data.imei_md5[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.imei_md5) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add imei_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key imei_md5 is : %s", aspreq_data.imei_md5);
            }
        }
        if (aspreq_data.imei[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.imei) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key imei is : %s", aspreq_data.imei);
            }
        }
        if (aspreq_data.oaid_md5[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.oaid_md5) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add oaid_md5 key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key oaid_md5 is : %s", aspreq_data.oaid_md5);
            }
        }
        if (aspreq_data.oaid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.oaid) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key oaid is : %s", aspreq_data.oaid);
            }
        }
        if (aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add mob_cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key mob_cuid is : %s", aspreq_data.mob_cuid);
            }
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (aspreq_data.idfa[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.idfa) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key idfa is : %s", aspreq_data.idfa);
            }
        }
        if (aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest add mob_cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("ShoubaiCacheBwParllelRequest key mob_cuid is : %s", aspreq_data.mob_cuid);
            }
        }
    }
    if (_key_size < 1) {
        CDEBUG_LOG("ShoubaiCacheBwParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("ShoubaiCacheBwParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    return -1;
}

int ShoubaiCacheBwParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ShoubaiCacheBwParllelRequest, handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CHECK_WARNING_RETURN(_q_ctx != NULL);

    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("ShoubaiCacheBwParllelRequest, get results failed");
        return -1;
    }

    CHECK_WARNING_RETURN(PD() != NULL);
    CDEBUG_LOG("parse, xbox ShoubaiCacheBwParllelRequest add key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        shoubai_cache_bidword::ShoubaiCacheBwResults xbox_results;
        xbox::xbox_result_status_t status = shoubai_cache_bidword::ShoubaiCacheBwResults::extract(
                result, i, &xbox_results);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ShoubaiCacheBwParllelRequest query extract xbox result failed.");
            continue;
        }

        for (uint32_t j = 0; j < xbox_results.query_size(); ++j) {
            IntentInfoAs intent_info;
            uint32_t sign_tmp[2];
            creat_sign_fs64((char*)xbox_results.query(j).c_str(), xbox_results.query(j).length(), &sign_tmp[0], &sign_tmp[1]);
            uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];
            // default cpm is 0.0
            intent_info.query_sign = sign;
            intent_info.query = xbox_results.query(j);
            intent_info.branch = 33;
            td.query_list.emplace_back(intent_info);
            intent_info.print();
        }
    }
    CDEBUG_LOG("ShoubaiCacheBwParllelRequest, parse results size[%lu]", td.query_list.size());

    return 0;
}

int CliqueGraphUserVecParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int CliqueGraphUserVecParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("CliqueGraphUserVecParllelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& clique_graph_user_vec_xbox_tag = PD()->global_params_conf->clique_graph_user_vec_xbox_tag();
    if (clique_graph_user_vec_xbox_tag.length() > 0) {
        key_tag.append("___").append(clique_graph_user_vec_xbox_tag);
        CDEBUG_LOG("clique_graph_user_vec_xbox_tag[%s]", key_tag.c_str());
    }
    
    // clique_graph_user_vec_xbox_key_list取值范围 {imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first],{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv}
    const std::string& clique_graph_user_vec_xbox_key_list = 
        PD()->global_params_conf->clique_graph_user_vec_xbox_key_list();
    bool oaid_first = (clique_graph_user_vec_xbox_key_list.find("[oaid_first]") != std::string::npos);
    if (clique_graph_user_vec_xbox_key_list.length() > 0) {
        // 为可能存在热key的tu等类型数据，附加随机值。
        struct timeval cur_time;
        gettimeofday(&cur_time, NULL);
        uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
        uint32_t random_num = 0;
        uint32_t clique_graph_userkey_random_size = PD()->global_params_conf->clique_graph_userkey_random_size();
        if (clique_graph_userkey_random_size > 0 && !FLAGS_bda_test) {
            random_num = rand_r(&seed) % clique_graph_userkey_random_size;
        }

        // 用户向量（设备id粒度）
        if (g_switches_on(enable_clique_graph_use_new_devid)) {
        /******* 使用device_id_v2  begin *********/
        const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id_md5()
                    && bes_device_id_info.oaid().id_md5().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                    && bes_device_id_info.oaid().id().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id_md5()
                    && bes_device_id_info.imei().id_md5().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{imei_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key imei_md5 is : %s%s.", 
                        bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                    && bes_device_id_info.imei().id().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{imei}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key imei is : %s%s.", 
                        bes_device_id_info.imei().id().c_str(), key_tag.c_str());
                }
            }
            if (!oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id_md5()
                    && bes_device_id_info.oaid().id_md5().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (!oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                    && bes_device_id_info.oaid().id().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id_md5()
                    && bes_device_id_info.idfa().id_md5().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{idfa_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add idfa_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key idfa_md5 is : %s%s.", 
                        bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                    && bes_device_id_info.idfa().id().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{idfa}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key idfa is : %s%s.", 
                        bes_device_id_info.idfa().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id_md5()
                    && bes_device_id_info.caid().id_md5().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{caid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add caid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key caid_md5 is : %s%s.", 
                        bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                    && bes_device_id_info.caid().id().length() > 0
                    && clique_graph_user_vec_xbox_key_list.find("{caid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add caid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key caid is : %s%s.", 
                        bes_device_id_info.caid().id().c_str(), key_tag.c_str());
                }
            }
        } // os_id end
        if (bes_device_id_info.has_cuid() && bes_device_id_info.cuid().has_id()
                && bes_device_id_info.cuid().id().length() > 0
                && clique_graph_user_vec_xbox_key_list.find("{cuid}") != std::string::npos) {
            if (handler->add_key("%s%s", bes_device_id_info.cuid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cuid is : %s%s.", 
                    bes_device_id_info.cuid().id().c_str(), key_tag.c_str());
            }
        }
        /******* 使用device_id_v2 end *********/ 
        } else {
        /******* 使用旧的device_id begin *********/ 
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (oaid_first && aspreq_data.oaid_md5[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        aspreq_data.oaid_md5, key_tag.c_str());
                }
            }
            if (oaid_first && aspreq_data.oaid[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        aspreq_data.oaid, key_tag.c_str());
                }
            }
            if (aspreq_data.imei_md5[0] != '\0' && 
                    clique_graph_user_vec_xbox_key_list.find("{imei_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.imei_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key imei_md5 is : %s%s.", 
                        aspreq_data.imei_md5, key_tag.c_str());
                }
            }
            if (aspreq_data.imei[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{imei}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.imei, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key imei is : %s%s.", 
                        aspreq_data.imei, key_tag.c_str());
                }
            }
            if (!oaid_first && aspreq_data.oaid_md5[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        aspreq_data.oaid_md5, key_tag.c_str());
                }
            }
            if (!oaid_first && aspreq_data.oaid[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        aspreq_data.oaid, key_tag.c_str());
                }
            }
            if (aspreq_data.mob_cuid[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{mob_cuid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (aspreq_data.idfa[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{idfa}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.idfa, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key idfa is : %s%s.", 
                        aspreq_data.idfa, key_tag.c_str());
                }
            }
            if (aspreq_data.idfa[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{idfa_md5}") != std::string::npos) {
                char idfa_md5[NORMAL_BUFFER_LEN];
                MDString(idfa_md5, aspreq_data.idfa);
                if (handler->add_key("%s%s", idfa_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add idfa_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key idfa_md5 is : %s%s.", 
                        idfa_md5, key_tag.c_str());
                }
            }
            if (aspreq_data.mob_cuid[0] != '\0' &&
                    clique_graph_user_vec_xbox_key_list.find("{mob_cuid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        } // os_id end
        /******* 使用旧的device_id end *********/ 
        } // enable_clique_graph_use_new_devid end
        static_assert(sizeof(aspreq_data.cmatch) > 0, "aspreq_data.cmatch is not valid");
        static_assert(sizeof(aspreq_data.chargelog) > 0, "aspreq_data.chargelog is not valid");
        static_assert(sizeof(aspreq_data.dc_req_pkg) > 1, "aspreq_data.dc_req_pkg is not valid");
        static_assert(sizeof(aspreq_data.dev_tp) > 1, "aspreq_data.dev_tp is not valid");
        CDEBUG_LOG("CliqueGraphUserVecParllelRequest cmatch[%d] tu[%s] dev_tp[%s]", 
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dev_tp);
        // 用户向量补余（少量无设备id、新设备或无信号覆盖的设备，用 <cmatch,package_name,tu,devtp>, <cmatch,tu,devtp>, <cmatch, tu>等粗粒度用户兴趣均值补余）
        if (clique_graph_user_vec_xbox_key_list.find("{cptm}") != std::string::npos) {
            bsl::string key("cptm:");
            key.appendf("%d", aspreq_data.cmatch[0]);
            // media_apk_name有值且长度大于1，则添加media_apk_name作为key
            if (aspreq_data.dc_req_pkg[0] != '\0' && aspreq_data.dc_req_pkg[1] != '\0') {
                key.appendf(":%s", aspreq_data.dc_req_pkg);
            } else {
                key.appendf(":-");
            }
            // tu有值且长度大于1，则添加tu作为key
            if (aspreq_data.chargelog[0].tu[0] != '\0' && aspreq_data.chargelog[0].tu[1] != '\0') {
                key.appendf(":%s", aspreq_data.chargelog[0].tu);
            } else {
                key.appendf(":-");
            }
            // dev_tp有值且长度大于1，则添加dev_tp作为key
            if (aspreq_data.dev_tp[0] != '\0' && aspreq_data.dev_tp[1] != '\0') {
                key.appendf(":%s", aspreq_data.dev_tp);
            } else {
                key.appendf(":-");
            }
            if (handler->add_key("%s%s", key.c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cmatch_pkgname_tu_model key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cmatch_pkgname_tu_model is : %s%s.", 
                    key.c_str(), key_tag.c_str());
            }
        }
        if (clique_graph_user_vec_xbox_key_list.find("{cpt}") != std::string::npos) {
            bsl::string key;
            key.appendf("%d", aspreq_data.cmatch[0]);
            // media_apk_name有值且长度大于1，则添加media_apk_name作为key
            if (aspreq_data.dc_req_pkg[0] != '\0' && aspreq_data.dc_req_pkg[1] != '\0') {
                key.appendf(":%s", aspreq_data.dc_req_pkg);
            } else {
                key.appendf(":-");
            }
            // tu有值且长度大于1，则添加tu作为key
            if (aspreq_data.chargelog[0].tu[0] != '\0' && aspreq_data.chargelog[0].tu[1] != '\0') {
                key.appendf(":%s", aspreq_data.chargelog[0].tu);
            } else {
                key.appendf(":-");
            }
            if (handler->add_key("cpt%d:%s%s", random_num, key.c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cmatch_pkgname_tu key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cmatch_pkgname_tu is : cpt%d:%s%s.", 
                    random_num, key.c_str(), key_tag.c_str());
            }
        }
        if (clique_graph_user_vec_xbox_key_list.find("{cp}") != std::string::npos
                && aspreq_data.dc_req_pkg[0] != '\0' && aspreq_data.dc_req_pkg[1] != '\0') {
            // media_apk_name有值且长度大于1，则添加media_apk_name作为key
            bsl::string key;
            key.appendf("%d", aspreq_data.cmatch[0]);
            key.appendf(":%s", aspreq_data.dc_req_pkg);
            if (handler->add_key("cp%d:%s%s", random_num, key.c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cmatch_pkgname key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cmatch_pkgname is : cp%d:%s%s.", 
                    random_num, key.c_str(), key_tag.c_str());
            }
        }
        if (aspreq_data.dev_tp[0] != '\0' && aspreq_data.chargelog[0].tu[0] != '\0' && 
                clique_graph_user_vec_xbox_key_list.find("{ctm}") != std::string::npos) {
            if (handler->add_key("ctm:%d_%s_%s%s", 
                        aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dev_tp, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cmatch_tu_model key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cmatch_tu_model is : ctm:%d_%s_%s%s.", 
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dev_tp, key_tag.c_str());
            }
        }
        if (aspreq_data.chargelog[0].tu[0] != '\0' && 
                clique_graph_user_vec_xbox_key_list.find("{cmtu}") != std::string::npos) {
            if (handler->add_key("cm_tu%d:%d_%s%s", random_num, 
                        aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("CliqueGraphUserVecParllelRequest add cmatch_tu key error");
            } else {
                _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key cmatch_tu is : cm_tu%d:%d_%s%s.", 
                    random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
            }
        }

        // 场景向量
        if (aspreq_data.chargelog[0].tu[0] != '\0' &&
                clique_graph_user_vec_xbox_key_list.find("{scene}") != std::string::npos) {
            if (handler->add_key("scene%d:%d_%s%s", random_num,
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene key error");
            } else {
                _scene_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene is : scene%d:%d_%s%s.", 
                    random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
            }
        }
        if (aspreq_data.chargelog[0].tu[0] != '\0' &&
                clique_graph_user_vec_xbox_key_list.find("{scene_clk}") != std::string::npos) {
            if (handler->add_key("scene_clk%d:%d_%s%s", random_num, 
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene_clk key error");
            } else {
                _scene_clk_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene_clk is : scene_clk%d:%d_%s%s.", 
                    random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
            }
        }
        if (aspreq_data.chargelog[0].tu[0] != '\0' &&
                clique_graph_user_vec_xbox_key_list.find("{scene_conv}") != std::string::npos) {
            if (handler->add_key("scene_conv%d:%d_%s%s", random_num, 
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene_conv key error");
            } else {
                _scene_conv_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene_conv is : scene_conv%d:%d_%s%s.", 
                    random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
            }
        }
        if (aspreq_data.chargelog[0].tu[0] != '\0' &&
                clique_graph_user_vec_xbox_key_list.find("{scene_deepconv}") != std::string::npos) {
            if (handler->add_key("scene_deepconv%d:%d_%s%s", random_num, 
                    aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene_deepconv key error");
            } else {
                _scene_deepconv_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene_deepconv is : scene_deepconv%d:%d_%s%s.", 
                    random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
            }
        }
        if (clique_graph_user_vec_xbox_key_list.find("{scene_cpt}") != std::string::npos) {
            bsl::string key;
            key.appendf("%d", aspreq_data.cmatch[0]);
            // media_apk_name有值且长度大于1，则添加media_apk_name作为key
            if (aspreq_data.dc_req_pkg[0] != '\0' && aspreq_data.dc_req_pkg[1] != '\0') {
                key.appendf(":%s", aspreq_data.dc_req_pkg);
            } else {
                key.appendf(":-");
            }
            // tu有值且长度大于1，则添加tu作为key
            if (aspreq_data.chargelog[0].tu[0] != '\0' && aspreq_data.chargelog[0].tu[1] != '\0') {
                key.appendf(":%s", aspreq_data.chargelog[0].tu);
            } else {
                key.appendf(":-");
            }
            if (handler->add_key("scene_cpt%d:%s%s", random_num, key.c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene_cmatch_pkgname_tu key error");
            } else {
                _scene_cpt_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene_cmatch_pkgname_tu is : scene_cpt%d:%s%s.", 
                    random_num, key.c_str(), key_tag.c_str());
            }
        }
        if (clique_graph_user_vec_xbox_key_list.find("{scenek_cpt}") != std::string::npos) {
            bsl::string key;
            key.appendf("%d", aspreq_data.cmatch[0]);
            // media_apk_name有值且长度大于1，则添加media_apk_name作为key
            if (aspreq_data.dc_req_pkg[0] != '\0' && aspreq_data.dc_req_pkg[1] != '\0') {
                key.appendf(":%s", aspreq_data.dc_req_pkg);
            } else {
                key.appendf(":-");
            }
            // tu有值且长度大于1，则添加tu作为key
            if (aspreq_data.chargelog[0].tu[0] != '\0' && aspreq_data.chargelog[0].tu[1] != '\0') {
                key.appendf(":%s", aspreq_data.chargelog[0].tu);
            } else {
                key.appendf(":-");
            }
            if (handler->add_key("scenek_cpt%d:%s%s", random_num, key.c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add scene_cmatch_pkgname_tu key error");
            } else {
                _scenek_cpt_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key scene_cmatch_pkgname_tu is : scenek_cpt%d:%s%s.", 
                    random_num, key.c_str(), key_tag.c_str());
            }
        }
    }

    // queryq
    while (g_switches_on(enable_clique_graph_queryq) && aspreq_data.befor_minning_original_query[0] != '\0') {
        // tu白名单  example:"b796c8553e384053925d43ee1e3f23ac,1.24.4.15,1.24.4.12,oppo1021212933"
        const std::string& clique_graph_shangdian_queryq_tu_list = 
            PD()->global_params_conf->clique_graph_shangdian_queryq_tu_list();
        if (aspreq_data.chargelog[0].tu[0] == '\0' || clique_graph_shangdian_queryq_tu_list.length() == 0) {
            break; 
        }
        bool is_in_white_list = false;
        do {
            // tu在白名单中
            size_t pos = clique_graph_shangdian_queryq_tu_list.find(aspreq_data.chargelog[0].tu);
            if (pos == std::string::npos) {                                           // tu须在白名单中存在
                break;
            }
            if (pos > 0 && clique_graph_shangdian_queryq_tu_list[pos - 1] != ',') {   // 须占第一个字符或者前一个字符是","
                break; 
            }
            size_t tu_str_end_pos = std::strlen(aspreq_data.chargelog[0].tu) + pos;
            if (tu_str_end_pos < clique_graph_shangdian_queryq_tu_list.size() 
                    && clique_graph_shangdian_queryq_tu_list[tu_str_end_pos] != ',') { // 须占最后一个字符或者后一个字符是","
                break; 
            }
            is_in_white_list = true;
        } while(0);
        do {
            // 或者trochi_index在白名单中
            std::string trochi_index = std::to_string(td.aspreq_data.bes_stra.trochi_index);
            size_t pos = clique_graph_shangdian_queryq_tu_list.find(trochi_index);
            if (pos == std::string::npos) {                                           // troch_index须在白名单中存在
                break;
            }
            if (pos > 0 && clique_graph_shangdian_queryq_tu_list[pos - 1] != ',') {   // 须占第一个字符或者前一个字符是","
                break; 
            }
            size_t tu_str_end_pos = trochi_index.length() + pos;
            if (tu_str_end_pos < clique_graph_shangdian_queryq_tu_list.size() 
                    && clique_graph_shangdian_queryq_tu_list[tu_str_end_pos] != ',') { // 须占最后一个字符或者后一个字符是","
                break; 
            }
            is_in_white_list = true;
        } while(0);
        if (!is_in_white_list) {
            break;
        }

        // 添加query key
        const std::string& clique_graph_query_cliquetype_name = 
            PD()->global_params_conf->clique_graph_query_cliquetype_name();
        if (clique_graph_query_cliquetype_name.length() > 0) {
            if (handler->add_key("%s:%s%s", clique_graph_query_cliquetype_name.c_str(), 
                    aspreq_data.befor_minning_original_query, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add shangdian_query key error");
            } else {
                _query_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key is : %s:%s%s.", 
                    clique_graph_query_cliquetype_name.c_str(), aspreq_data.befor_minning_original_query, 
                    key_tag.c_str());
            }
        } else {
            if (handler->add_key("shangdian_query:%s%s", aspreq_data.befor_minning_original_query, key_tag.c_str()) < 0) {
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest add shangdian_query key error");
            } else {
                _query_key_idx = _key_size++;
                CDEBUG_LOG("CliqueGraphUserVecParllelRequest key shangdian_query is : shangdian_query:%s%s.", 
                    aspreq_data.befor_minning_original_query, key_tag.c_str());
            }
        }

        // done  
        break;
    };

    if (_key_size < 1) {
        CDEBUG_LOG("xbox CliqueGraphUserVecParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("xbox CliqueGraphUserVecParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    
    CDEBUG_LOG("xbox CliqueGraphUserVecParllelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int CliqueGraphUserVecParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in CliqueGraphUserVecParllelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("parse, xbox CliqueGraphUserVecParllelRequest key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        bes_user::CliqueGraphUserqRes xbox_user_vec;
        xbox::xbox_result_status_t status = bes_user::CliqueGraphUserqRes::extract(
                result, i, &xbox_user_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("CliqueGraphUserVecParllelRequest query extract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("parse, xbox user_vector length [%lu]", xbox_user_vec.user_vector_size());
        CDEBUG_LOG("xbox response[%s]", xbox_user_vec.DebugString().c_str());

        // 场景向量独立存储。此处vec的各维度的weight必须依次填入，不可乱序。
        if (g_switches_on(enable_clique_graph_scene_vec_from_xbox)) {
            feeduserq_if::FeedUserqRes* sceneq_ptr = nullptr;
            const char* scene_name_ptr = nullptr;
            if (i == _scene_key_idx) {
                sceneq_ptr = &(td._clique_graph_scene_vector);
                scene_name_ptr = "scene";
            } else if (i == _scene_clk_key_idx) {
                sceneq_ptr = &(td._clique_graph_scene_vector_clk);
                scene_name_ptr = "scene_clk";
            } else if (i == _scene_conv_key_idx) {
                sceneq_ptr = &(td._clique_graph_scene_vector_conv);
                scene_name_ptr = "scene_conv";
            } else if (i == _scene_deepconv_key_idx) {
                sceneq_ptr = &(td._clique_graph_scene_vector_deepconv);
                scene_name_ptr = "scene_deepconv";
            } else if (g_switches_on(enable_clique_graph_queryq) && i == _query_key_idx) {
                sceneq_ptr = &(td._clique_graph_queryq);
                scene_name_ptr = "queryq";
            } else if (g_switches_on(enable_clique_graph_attn_xbox_key) && i == _scene_cpt_key_idx) {
                sceneq_ptr = &(td._clique_graph_scene_vector_cpt);
                scene_name_ptr = "scene_cpt";
            } else if (g_switches_on(enable_clique_graph_attn_xbox_key) && i == _scenek_cpt_key_idx) {
                sceneq_ptr = &(td._clique_graph_scenek_vector_cpt);
                scene_name_ptr = "scenek_cpt";
            }
            if (sceneq_ptr != nullptr) {
                if (sceneq_ptr->user_vector_size() > 0 || sceneq_ptr->vec_len() > 0) {
                    CDEBUG_LOG("scene[%s] already exist, skip.", scene_name_ptr);
                    continue;
                }
                sceneq_ptr->set_vec_len(xbox_user_vec.user_vector_size());
                for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.user_vector_size(); j++) {
                    feeduserq_if::UserVector* user_vector = sceneq_ptr->add_user_vector();
                    if (user_vector == nullptr) {
                        continue;
                    }
                    user_vector->set_idx(j);
                    user_vector->set_weight(xbox_user_vec.user_vector(j));
                    CDEBUG_LOG("res vector[%d], scene[%s]: [%f]", j, scene_name_ptr, xbox_user_vec.user_vector(j));
                }
                td._clique_graph_scene_vec_vaild_cnt++;
                continue; // 场景向量，不用加到 _clique_graph_user_vectors 中
            }
        }

        // 用户向量按顺序存储到vector中。此处vec的各维度的weight必须依次填入，不可乱序。
        feeduserq_if::FeedUserqRes res_t;
        res_t.set_vec_len(xbox_user_vec.user_vector_size());
        for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.user_vector_size(); j++) {
            feeduserq_if::UserVector* user_vector = res_t.add_user_vector();
            if (user_vector == nullptr) {
                continue;
            }
            user_vector->set_idx(j);
            user_vector->set_weight(xbox_user_vec.user_vector(j));
            CDEBUG_LOG("user vector[%d]: [%f]", j, xbox_user_vec.user_vector(j));
        }
        td._clique_graph_user_vectors.emplace_back(res_t);

        if (g_switches_on(enable_clique_graph_use_similar_users)) {
            if (xbox_user_vec.similar_users_size() > 0 && td._clique_graph_user_info.similar_users_size() == 0) {
                td._clique_graph_user_info.mutable_similar_users()->CopyFrom(xbox_user_vec.similar_users());
            }
            if (xbox_user_vec.user_tags_size() > 0 && td._clique_graph_user_info.user_tags_size() == 0) {
                td._clique_graph_user_info.mutable_user_tags()->CopyFrom(xbox_user_vec.user_tags());
            }
            if (xbox_user_vec.user_labels_size() > 0 && td._clique_graph_user_info.user_labels_size() == 0) {
                td._clique_graph_user_info.mutable_user_labels()->CopyFrom(xbox_user_vec.user_labels());
            }
            if (xbox_user_vec.user_profiles_size() > 0 && td._clique_graph_user_info.user_profiles_size() == 0) {
                td._clique_graph_user_info.mutable_user_profiles()->CopyFrom(xbox_user_vec.user_profiles());
            }
            CDEBUG_LOG("clique_graph_user_info[%s]",
                td._clique_graph_user_info.ShortDebugString().c_str());
        }
        td._is_clique_graph_user_res_valid = true;
    }
    return 0;
}




int SortqCliqueGraphUserVecParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}



int SortqCliqueGraphUserVecParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& sortq_clique_graph_user_vec_xbox_tag = PD()->global_params_conf->sortq_clique_graph_user_vec_xbox_tag();
    if (sortq_clique_graph_user_vec_xbox_tag.length() > 0) {
        key_tag.append("___").append(sortq_clique_graph_user_vec_xbox_tag);
        CDEBUG_LOG("sortq_clique_graph_user_vec clique_graph_user_vec_xbox_tag[%s]", key_tag.c_str());
    }
    
    // sortq_clique_graph_user_vec_xbox_key_list取值范围 {imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]
    const std::string& sortq_clique_graph_user_vec_xbox_key_list = 
        PD()->global_params_conf->sortq_clique_graph_user_vec_xbox_key_list();
    bool oaid_first = (sortq_clique_graph_user_vec_xbox_key_list.find("[oaid_first]") != std::string::npos);
    if (sortq_clique_graph_user_vec_xbox_key_list.length() > 0) {
        // 用户向量（设备id粒度）
        if (g_switches_on(enable_sortq_clique_graph_use_new_devid)) {
        /******* 使用device_id_v2  begin *********/
        const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id_md5()
                    && bes_device_id_info.oaid().id_md5().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                    && bes_device_id_info.oaid().id().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id_md5()
                    && bes_device_id_info.imei().id_md5().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{imei_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key imei_md5 is : %s%s.", 
                        bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                    && bes_device_id_info.imei().id().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{imei}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key imei is : %s%s.", 
                        bes_device_id_info.imei().id().c_str(), key_tag.c_str());
                }
            }
            if (!oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id_md5()
                    && bes_device_id_info.oaid().id_md5().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (!oaid_first && bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                    && bes_device_id_info.oaid().id().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id_md5()
                    && bes_device_id_info.idfa().id_md5().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{idfa_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add idfa_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa_md5 is : %s%s.", 
                        bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                    && bes_device_id_info.idfa().id().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{idfa}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa is : %s%s.", 
                        bes_device_id_info.idfa().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id_md5()
                    && bes_device_id_info.caid().id_md5().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{caid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add caid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key caid_md5 is : %s%s.", 
                        bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                    && bes_device_id_info.caid().id().length() > 0
                    && sortq_clique_graph_user_vec_xbox_key_list.find("{caid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id().c_str(), key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add caid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key caid is : %s%s.", 
                        bes_device_id_info.caid().id().c_str(), key_tag.c_str());
                }
            }
        } // os_id end
        if (bes_device_id_info.has_cuid() && bes_device_id_info.cuid().has_id()
                && bes_device_id_info.cuid().id().length() > 0
                && sortq_clique_graph_user_vec_xbox_key_list.find("{cuid}") != std::string::npos) {
            if (handler->add_key("%s%s", bes_device_id_info.cuid().id().c_str(), key_tag.c_str()) < 0) {
                CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key cuid is : %s%s.", 
                    bes_device_id_info.cuid().id().c_str(), key_tag.c_str());
            }
        }
        /******* 使用device_id_v2 end *********/ 
        } 
        if (g_switches_on(enable_sortq_clique_graph_use_old_devid)) {
        /******* 使用旧的device_id begin *********/ 
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (oaid_first && aspreq_data.oaid_md5[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid_md5, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        aspreq_data.oaid_md5, key_tag.c_str());
                }
            }
            if (oaid_first && aspreq_data.oaid[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        aspreq_data.oaid, key_tag.c_str());
                }
            }
            if (aspreq_data.imei_md5[0] != '\0' && 
                    sortq_clique_graph_user_vec_xbox_key_list.find("{imei_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.imei_md5, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key imei_md5 is : %s%s.", 
                        aspreq_data.imei_md5, key_tag.c_str());
                }
            }
            if (aspreq_data.imei[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{imei}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.imei, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key imei is : %s%s.", 
                        aspreq_data.imei, key_tag.c_str());
                }
            }
            if (!oaid_first && aspreq_data.oaid_md5[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid_md5, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid_md5 is : %s%s.", 
                        aspreq_data.oaid_md5, key_tag.c_str());
                }
            }
            if (!oaid_first && aspreq_data.oaid[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.oaid, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid is : %s%s.", 
                        aspreq_data.oaid, key_tag.c_str());
                }
            }
            if (aspreq_data.mob_cuid[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{mob_cuid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (aspreq_data.idfa[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{idfa}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.idfa, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa is : %s%s.", 
                        aspreq_data.idfa, key_tag.c_str());
                }
            }
            if (aspreq_data.idfa[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{idfa_md5}") != std::string::npos) {
                char idfa_md5[NORMAL_BUFFER_LEN];
                MDString(idfa_md5, aspreq_data.idfa);
                if (handler->add_key("%s%s", idfa_md5, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add idfa_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa_md5 is : %s%s.", 
                        idfa_md5, key_tag.c_str());
                }
            }
            if (aspreq_data.mob_cuid[0] != '\0' &&
                    sortq_clique_graph_user_vec_xbox_key_list.find("{mob_cuid}") != std::string::npos) {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CWARNING_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        } // os_id end
        /******* 使用旧的device_id end *********/ 
        } // enable_clique_graph_use_new_devid end
    }
    if (_key_size < 1) {
        CDEBUG_LOG("sortq_clique_graph_user_vec xbox CliqueGraphUserVecParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("sortq_clique_graph_user_vec xbox CliqueGraphUserVecParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    
    CDEBUG_LOG("sortq_clique_graph_user_vec xbox CliqueGraphUserVecParllelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}


int SortqCliqueGraphUserVecParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("sortq_clique_graph_user_vec handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("sortq_clique_graph_user_vec xbox get_result failed in CliqueGraphUserVecParllelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("sortq_clique_graph_user_vec parse, xbox CliqueGraphUserVecParllelRequest key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        bes_user::CliqueGraphUserqRes xbox_user_vec;
        xbox::xbox_result_status_t status = bes_user::CliqueGraphUserqRes::extract(
                result, i, &xbox_user_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest query extract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("sortq_clique_graph_user_vec parse, xbox user_vector length [%lu]", xbox_user_vec.user_vector_size());
        CDEBUG_LOG("sortq_clique_graph_user_vec xbox response[%s]", xbox_user_vec.DebugString().c_str());

        // 用户向量按顺序存储到vector中。此处vec的各维度的weight必须依次填入，不可乱序。
        feeduserq_if::FeedUserqRes res_t;
        res_t.set_vec_len(xbox_user_vec.user_vector_size());
        for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.user_vector_size(); j++) {
            feeduserq_if::UserVector* user_vector = res_t.add_user_vector();
            if (user_vector == nullptr) {
                continue;
            }
            user_vector->set_idx(j);
            user_vector->set_weight(xbox_user_vec.user_vector(j));
            CDEBUG_LOG("sortq_clique_graph_user_vec user vector[%d]: [%f]", j, xbox_user_vec.user_vector(j));
        }
        td._sortq_clique_graph_user_vectors.emplace_back(res_t);

        td._is_sortq_clique_graph_user_res_valid = true;
    }
    return 0;
}

int ActiveBlacklistParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

#define ADD_DEVICE_ID(device_id_num, device_id_name) \
    do { \
        if (active_blacklist_req_bits & (1 << device_id_num) > 0) { \
            std::string id_key = aspreq_data.device_id_name; \
            if (id_key.size() > 0 && device_ids.find(id_key) == device_ids.end()) { \
                if (handler->add_key("%s", id_key.c_str()) < 0) { \
                    CDEBUG_LOG("add "#device_id_name" %s to active-blacklist fail", id_key.c_str()); \
                } \
                else { \
                    device_ids.insert(id_key); \
                    _key_size++; \
                    CDEBUG_LOG("add "#device_id_name" %s to active-blacklist succ", id_key.c_str()); \
                } \
            } \
        } \
    } while(0)

#define ADD_DEVICE_ID_TRANS(device_id_num, device_id_name, func_num, func_name) \
    do { \
        if ((active_blacklist_req_bits & (1 << device_id_num) > 0) && \
                (active_blacklist_func_bits & (1 << func_num) > 0) && \
                strlen(aspreq_data.device_id_name) > 5) { \
            char tmp_buf[NORMAL_BUFFER_LEN]; \
            func_name(tmp_buf, aspreq_data.device_id_name); \
            std::string id_key(tmp_buf); \
            if (id_key.size() > 0 && device_ids.find(id_key) == device_ids.end()) { \
                if (handler->add_key("%s", id_key.c_str()) < 0) { \
                    CDEBUG_LOG("add "#device_id_name" %s to active-blacklist fail", id_key.c_str()); \
                } \
                else { \
                    device_ids.insert(id_key); \
                    _key_size++; \
                    CDEBUG_LOG("add "#device_id_name" %s to active-blacklist succ", id_key.c_str()); \
                } \
            } \
        } \
    } while(0)


int ActiveBlacklistParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ActiveBlacklistParllelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    CDEBUG_LOG("ActiveBlacklistParllelRequest fill_request");
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::unordered_set<std::string> device_ids;

    uint32_t active_blacklist_req_bits = PD()->global_params_conf->active_blacklist_req_bits();
    uint32_t active_blacklist_func_bits = PD()->global_params_conf->active_blacklist_func_bits();

    CDEBUG_LOG("conf: req[%u] func[%u] "
            "device_id[%s] imei[%s] oaid[%s] idfa[%s] cuid[%s]",
            active_blacklist_req_bits, active_blacklist_func_bits,
            aspreq_data.device_id, aspreq_data.imei, aspreq_data.oaid, aspreq_data.idfa, aspreq_data.mob_cuid);
    {
        ADD_DEVICE_ID(0, device_id);
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            ADD_DEVICE_ID(1, imei);
            ADD_DEVICE_ID(2, oaid);
        }
        else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            ADD_DEVICE_ID(3, idfa);
        }
        ADD_DEVICE_ID(4, mob_cuid);
    }

    return handler->key_count();
}
#undef ADD_DEVICE_ID_TRANS
#undef ADD_DEVICE_ID

int ActiveBlacklistParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in ActiveBlacklistParllelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    CDEBUG_LOG("ActiveBlacklistParllelRequest parse_response");

    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::unordered_set<uint32_t> &userids = td.active_blacklist_userids;

    for (int i = 0; i < _key_size; i++) {
        buy_sell::ActiveBlacklist res;
        xbox::xbox_result_status_t status = buy_sell::ActiveBlacklist::extract(
                result, i, &res);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ActiveBlacklistParllelRequest query extract xbox result failed.");
            continue;
        }
        for (uint32_t j = 0; j < res.userids().size(); j++) {
            userids.insert(res.userids(j));
        }
        CDEBUG_LOG("ActiveBlacklistParllelRequest return [%u] values", res.userids().size());
    }
    return 0;
}

int EshowFreqControlCrowdsParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int EshowFreqControlCrowdsParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == nullptr) {
        CFATAL_LOG("eshow_freq_control_crowds_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.device_id[0] != '\0') {
        bsl::string deviceid_media_groupid;
        deviceid_media_groupid.appendf("%s_%s", td.aspreq_data.device_id, td.media_groupid.c_str());
        if (handler->add_key("%s", deviceid_media_groupid.c_str()) < 0) {
            CDEBUG_LOG("add show_freq_control_crowds deviceid_media_groupid key error");
        } else {
            CDEBUG_LOG("show_freq_control_crowds key is : [%s]", deviceid_media_groupid.c_str());
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size is [%u]", _key_size);
    return handler->key_count();
}

int EshowFreqControlCrowdsParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == nullptr) {
        CFATAL_LOG("eshow_freq_control_crowds_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in EshowFreqControlCrowdsParllelRequest");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        eshow_freq_control_crowds::EshowFreqControlCrowds res;
        xbox::xbox_result_status_t status = eshow_freq_control_crowds::EshowFreqControlCrowds::extract(
                result, i, &res);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("eshow_freq_control_crowds extract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("eshow_freq_control_crowds xbox response[%s]", res.DebugString().c_str());
        td.eshow_xbox_succ = true;
        if (res.has_eshow_freq_cnt()) {
            td.eshow_freq_cnt = res.eshow_freq_cnt();
        }         
        CDEBUG_LOG("eshow_freq_control_crowds xbox eshow_xbox_succ:[%d], eshow_freq_cnt[%u]",
                td.eshow_xbox_succ, td.eshow_freq_cnt);
    }

    return 0;
}


int BesIaaFreqCrowdParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesIaaFreqCrowdParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_iaa_freq_crowd_parallel_request handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.device_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
            CDEBUG_LOG("add bes_iaa_freq_crowd_parallel_request deviceid key error");
        } else {
            CDEBUG_LOG("bes_iaa_freq_crowd_parallel_request key is : [%s]", td.aspreq_data.device_id);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_iaa_freq_crowd_parallel_request add key_size[%lu]", _key_size);
    return handler->key_count();

}

int BesIaaFreqCrowdParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == nullptr) {
        CFATAL_LOG("bes_iaa_freq_crowd_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in BesIaaFreqCrowdParllelRequest");
        return -1;
    }

    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        bes_iaa_freq_crowd::BesIaaFreqCrowd res;
        xbox::xbox_result_status_t status = bes_iaa_freq_crowd::BesIaaFreqCrowd::extract(
                result, i, &res);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("bes_iaa_freq_crowd extract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("bes_iaa_freq_crowd xbox response[%s]", res.DebugString().c_str());
        if (res.has_shuaci_pv()) {
            td.iaa_shuaci_pv = res.shuaci_pv();
        }         
        CDEBUG_LOG("bes_iaa_freq_crowd xbox shuaci_pv[%u]", td.iaa_shuaci_pv);
    }

    return 0;
}

int UserUnderstandSignalParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UserUnderstandSignalParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserUnderstandSignalParllelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& user_understand_signal_xbox_tag = PD()->global_params_conf->user_understand_signal_xbox_tag();
    if (user_understand_signal_xbox_tag.length() > 0) {
        key_tag.append("___").append(user_understand_signal_xbox_tag);
        CDEBUG_LOG("user_understand_signal_xbox_tag[%s]", key_tag.c_str());
    }
    
    // user_understand_signal_xbox_key_list取值范围 {imei},{imei_md5},{oaid},{oaid_md5},{cuid},{idfa},{idfa_md5},{caid},{caid_md5}
    const std::string& user_understand_signal_xbox_key_list = 
        PD()->global_params_conf->user_understand_signal_xbox_key_list();
    if (user_understand_signal_xbox_key_list.length() > 0) {
        const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;
        feed::BesDeviceId_IdType used_device_id_type = feed::BesDeviceId::IDTYPE_NONE;
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id_md5()
                    && bes_device_id_info.oaid().id_md5().length() > 0
                    && user_understand_signal_xbox_key_list.find("{oaid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key oaid_md5 is : %s%s.", 
                        bes_device_id_info.oaid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                    && bes_device_id_info.oaid().id().length() > 0
                    && user_understand_signal_xbox_key_list.find("{oaid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key oaid is : %s%s.", 
                        bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id_md5()
                    && bes_device_id_info.imei().id_md5().length() > 0
                    && user_understand_signal_xbox_key_list.find("{imei_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key imei_md5 is : %s%s.", 
                        bes_device_id_info.imei().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                    && bes_device_id_info.imei().id().length() > 0
                    && user_understand_signal_xbox_key_list.find("{imei}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.imei().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key imei is : %s%s.", 
                        bes_device_id_info.imei().id().c_str(), key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id_md5()
                    && bes_device_id_info.idfa().id_md5().length() > 0
                    && user_understand_signal_xbox_key_list.find("{idfa_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add idfa_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key idfa_md5 is : %s%s.", 
                        bes_device_id_info.idfa().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                    && bes_device_id_info.idfa().id().length() > 0
                    && user_understand_signal_xbox_key_list.find("{idfa}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.idfa().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key idfa is : %s%s.", 
                        bes_device_id_info.idfa().id().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id_md5()
                    && bes_device_id_info.caid().id_md5().length() > 0
                    && user_understand_signal_xbox_key_list.find("{caid_md5}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add caid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key caid_md5 is : %s%s.", 
                        bes_device_id_info.caid().id_md5().c_str(), key_tag.c_str());
                }
            }
            if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                    && bes_device_id_info.caid().id().length() > 0
                    && user_understand_signal_xbox_key_list.find("{caid}") != std::string::npos) {
                if (handler->add_key("%s%s", bes_device_id_info.caid().id().c_str(), key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest add caid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserUnderstandSignalParllelRequest key caid is : %s%s.", 
                        bes_device_id_info.caid().id().c_str(), key_tag.c_str());
                }
            }
        } // os_id end
        if (bes_device_id_info.has_cuid() && bes_device_id_info.cuid().has_id()
                && bes_device_id_info.cuid().id().length() > 0
                && user_understand_signal_xbox_key_list.find("{cuid}") != std::string::npos) {
            if (handler->add_key("%s%s", bes_device_id_info.cuid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("UserUnderstandSignalParllelRequest add cuid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("UserUnderstandSignalParllelRequest key cuid is : %s%s.", 
                    bes_device_id_info.cuid().id().c_str(), key_tag.c_str());
            }
        }
    }

    if (_key_size < 1) {
        CDEBUG_LOG("xbox UserUnderstandSignalParllelRequest add key failed");
        return -1;
    } else {
        CDEBUG_LOG("xbox UserUnderstandSignalParllelRequest add key_size[%lu]", _key_size);
        return handler->key_count();
    }
    
    CDEBUG_LOG("xbox UserUnderstandSignalParllelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int UserUnderstandSignalParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in UserUnderstandSignalParllelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("parse, xbox UserUnderstandSignalParllelRequest key_size[%lu]", _key_size);
    uint32_t key_found_cnt = 0;
    uint32_t key_not_found_cnt = 0;
    uint32_t key_fail_cnt = 0;
    for (int i = 0; i < _key_size; i++) {
        bes_user::UserUnderstandSignal xbox_singal_res;
        xbox::xbox_result_status_t status = bes_user::UserUnderstandSignal::extract(
                result, i, &xbox_singal_res);

        if (status == xbox::XBOX_RESULT_NOT_FOUND) {
            key_not_found_cnt++;
            CDEBUG_LOG("UserUnderstandSignalParllelRequest query extract xbox result not_found.");
            continue;
        } else if (status != xbox::XBOX_RESULT_OK) {
            key_fail_cnt++;
            CDEBUG_LOG("UserUnderstandSignalParllelRequest query extract xbox result failed.");
            continue;
        }
        key_found_cnt++;

        CDEBUG_LOG("xbox response[%s]", xbox_singal_res.DebugString().c_str());
        time_t now_time;
        time(&now_time);
        if (FLAGS_bda_test) {
            now_time = 1669535691; // 2022-11-27 15:55:45
        }
        uint32_t now_date = (now_time + 28800) / 86400;
        if (xbox_singal_res.has_first_pv_date() && xbox_singal_res.first_pv_date() < now_date) {
            td._device_first_pv_date = xbox_singal_res.first_pv_date();
            td._device_first_pv_interval_days = now_date - td._device_first_pv_date;
        }
        if (xbox_singal_res.has_last_pv_date() && xbox_singal_res.last_pv_date() < now_date) {
            td._device_last_pv_date = xbox_singal_res.last_pv_date();
            td._device_last_pv_interval_days = now_date - td._device_last_pv_date;
        }
        if (xbox_singal_res.wangzhuan_statistics_size() > 0) {
            td._wangzhuan_statistics_data.CopyFrom(xbox_singal_res.wangzhuan_statistics(0));
        }
        for (int idx = 0; idx < xbox_singal_res.hierarchy_trigger_signals_size(); idx++) {
            const bes_user::HierarchyTriggerSignals& trigger_signals_item = xbox_singal_res.hierarchy_trigger_signals(idx);
            if (!trigger_signals_item.has_signal_type() || trigger_signals_item.signal_type().length() == 0 
                    || trigger_signals_item.signals_size() == 0) {
                CDEBUG_LOG("UserUnderstandSignalParllelRequest check trigger_signals_item failed.");
                continue;
            }
            feed::HierarchyTriggerSignals trigger_signals_item_new;
            trigger_signals_item_new.set_signal_type(trigger_signals_item.signal_type());
            trigger_signals_item_new.mutable_signals()->CopyFrom(trigger_signals_item.signals());
            td._hierarchy_trigger_signals.emplace_back(trigger_signals_item_new);
        }

        // 只解析第一个有效查询结果
        break;
    }

    // 判断是否新设备
    if (key_found_cnt == 0 && key_fail_cnt == 0 && key_not_found_cnt > 0) {
        td._device_first_pv_date = 0;
        td._device_first_pv_interval_days = 0;
        td._device_last_pv_date = 0;
        td._device_last_pv_interval_days = 0;
        CDEBUG_LOG("UserUnderstandSignalParllelRequest set new_device");
    }
    CDEBUG_LOG("UserUnderstandSignalParllelRequest get device_first_pv_date[%d], device_first_pv_interval_days[%d], "
        "device_last_pv_date[%d], device_last_pv_interval_days[%d].", 
        td._device_first_pv_date, td._device_first_pv_interval_days, 
        td._device_last_pv_date, td._device_last_pv_interval_days);
    CDEBUG_LOG("UserUnderstandSignalParllelRequest get wangzhuan_statistics:{%s}",
        td._wangzhuan_statistics_data.ShortDebugString().c_str());
    return 0;
}

int AssistAttentionParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == nullptr) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int AssistAttentionParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == nullptr) {
        CFATAL_LOG("assist_attention_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != '\0') {
        std::vector<std::string> assist_attention_key_suffix_vec;
        split_string_to_vec(PD()->global_params_conf->assist_attention_key_suffix_list().c_str(), 
                ',', &assist_attention_key_suffix_vec);
        for (auto flag : assist_attention_key_suffix_vec) {
            const std::string& mob_cuid = td.aspreq_data.mob_cuid;
            bsl::string cuid_key;
            cuid_key.appendf("%s_%s", mob_cuid.c_str(), flag.c_str());
            if (handler->add_key("%s", cuid_key.c_str()) < 0) {
                CDEBUG_LOG("assist_attention_request add cuid key error");
            } else {
                CDEBUG_LOG("assist_attention_request add cuid key [%s]", cuid_key.c_str());
                _key_size++;
            }
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size is [%u]", _key_size);
    return handler->key_count();
}

int AssistAttentionParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == nullptr) {
        CFATAL_LOG("assist_attention_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in AssistAttentionParllelRequest");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    std::vector<attention_rank_item>& attention_rank_info_vec = td.assist_attention_rank_info_vec;
    for (int i = 0; i < _key_size; i++) {
        AssistAttention assist_attention_result;
        xbox::xbox_result_status_t status = AssistAttention::extract(
                result, i, &assist_attention_result);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("assist_attention extract xbox result failed.");
            continue;
        }

        for (size_t item_idx = 0; item_idx < assist_attention_result.items_size(); item_idx++) {
            AssistItem item = assist_attention_result.items(item_idx);
            attention_rank_item ari;
            ari.term = item.term();
            ari.rank_score = td._assist_attention_weight_coe * item.weight() + td._assist_attention_score_coe * item.score();
            attention_rank_info_vec.emplace_back(ari);
            CDEBUG_LOG("insert assist model attention xbox term:[%s], rank_score[%.2f]",
                   ari.term.c_str(), ari.rank_score);
        }
    }

    // rank by rank_score in attention_rank_item
    std::sort(attention_rank_info_vec.begin(),
              attention_rank_info_vec.end(),
              att_term_sort_by_rank_score);
    if (td._assist_attention_term_limit < attention_rank_info_vec.size()) {
        attention_rank_info_vec.resize(td._assist_attention_term_limit);
    }
    CDEBUG_LOG("assist model attention xbox limit [%u]", td._assist_attention_term_limit);
    return 0;
}

int FeedECommerceDeepcfqUserVecParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int FeedECommerceDeepcfqUserVecParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("FeedECommerceDeepcfqUserVecParllelRequest handler is null");
        return -1;
    }
    
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const std::string& cuid = aspreq_data.mob_cuid;
    if (!cuid.empty()){
        if ( handler->add_key("%s", cuid.c_str()) < 0) {
            CDEBUG_LOG("add cuid error to user FeedECommerceDeepcfqUserVec xbox");
            return -1;
        }
        CDEBUG_LOG("xbox FeedECommerceDeepcfqUserVec add_key mcuid[%s]", cuid.c_str());
        _key_size++;
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox FeedECommerceDeepcfqUserVec add key_size[%lu]", _key_size);
    return handler->key_count();
}

int FeedECommerceDeepcfqUserVecParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    ThreadData& td = TD(_q_ctx);
    for (size_t key_idx = 0; key_idx < _key_size; key_idx++) {
        feed_e_commerce_deepcfq_xbox::FeedECommerceDeepcfq xbox_user_vec;
        xbox::xbox_result_status_t status = feed_e_commerce_deepcfq_xbox::FeedECommerceDeepcfq::extract(
                result, key_idx, &xbox_user_vec);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("FeedECommerceDeepcfqUserVecParllelRequest extract xbox result failed");
            continue;
        }

        td._e_commerce_deepcfq_res.set_version(xbox_user_vec.version());
        td._e_commerce_deepcfq_res.set_dim(xbox_user_vec.dim());
        
        for (size_t user_vec_idx = 0; user_vec_idx < xbox_user_vec.weight_size(); user_vec_idx++) {
            td._e_commerce_deepcfq_res.add_weight(xbox_user_vec.weight(user_vec_idx));
        }

        td._is_e_commerce_deepcfq_valid = true;
        CDEBUG_LOG("parse xbox FeedECommerceDeepcfqUserVec");
    }
    return 0;
}

int BesLpSdkTimeProfileParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesLpSdkTimeProfileParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.device_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.device_id) < 0) {
            CDEBUG_LOG("add bes_lp_sdktime_profile deviceid key error");
        } else {
            CDEBUG_LOG("bes_lp_sdktime_profile key is : [%s]", td.aspreq_data.device_id);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_lp_sdktime_profile add key_size[%lu]", _key_size);
    return handler->key_count();

}


int BesLpSdkTimeProfileParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_mtj_profile_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    ThreadData& td = TD(_q_ctx);
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status =
            bes_lp_sdktime_profile::BesLpSdkTimeProfile::extract(result, i, &td.bes_lptime_profile_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        CDEBUG_LOG("bes trade lptime profile result, bes_lptime_cmatch_profile[%s], bes_lptime_mtid_profile[%s]," 
                "bes_lptime_userid_profile[%s], bes_lptime_company_profile[%s], bes_lptime_brand_profile[%s]," 
                "bes_lptime_transtype_profile[%s], bes_lptime_title_profile[%s], bes_lptime_wnettype_profile[%s], bes_lptime_atflag_profile[%s]",
                td.bes_lptime_profile_fea.cmatch_lptime_profile().c_str(), td.bes_lptime_profile_fea.mt_id_lptime_profile().c_str(), td.bes_lptime_profile_fea.userid_lptime_profile().c_str(), 
                td.bes_lptime_profile_fea.company_lptime_profile().c_str(), td.bes_lptime_profile_fea.brand_lptime_profile().c_str(), td.bes_lptime_profile_fea.trans_type_lptime_profile().c_str(), 
                td.bes_lptime_profile_fea.title_lptime_profile().c_str(), td.bes_lptime_profile_fea.wnettype_lptime_profile().c_str(),td.bes_lptime_profile_fea.at_flag_lptime_profile().c_str());
    }
    return 0;
}


int BesCuidbookParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesCuidbookParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add bes_cuidbook mob_cuid key error");
        } else {
            CDEBUG_LOG("bes_cuidbook key is : [%s]", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_cuidbook add key_size[%lu]", _key_size);
    return handler->key_count();

}


int BesCuidbookParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_cuidbook_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status =
            bes_cuidbook::BesCuidbook::extract(result, i, &td.bes_cuidbook_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        CDEBUG_LOG("bes cuidbook result, bes_game_pay_name[%s], bes_game_pay_name_count[%s], "
                "bes_game_pay_name_value[%s], bes_game_pay_category[%s], bes_game_clk_name[%s], "
                "bes_game_clk_name_count[%s], bes_game_clk_category[%s], bes_game_activate_name[%s], "
                "bes_game_activate_name_count[%s], bes_game_activate_category[%s], bes_game_query_name[%s], "
                "bes_game_query_name_count[%s], bes_game_query_category[%s], "
                "bes_game_applist_name_install_longdays[%s], bes_game_applist_name_install_longdays_count[%s], "
                "bes_game_applist_category_install_longdays[%s], bes_game_ry_fh_game_label_weight_longdays[%s]",
                td.bes_cuidbook_fea.game_pay_name().c_str(), td.bes_cuidbook_fea.game_pay_name_count().c_str(), 
                td.bes_cuidbook_fea.game_pay_name_value().c_str(), td.bes_cuidbook_fea.game_pay_category().c_str(), 
                td.bes_cuidbook_fea.game_clk_name().c_str(), td.bes_cuidbook_fea.game_clk_name_count().c_str(), 
                td.bes_cuidbook_fea.game_clk_category().c_str(), td.bes_cuidbook_fea.game_activate_name().c_str(), 
                td.bes_cuidbook_fea.game_activate_name_count().c_str(), td.bes_cuidbook_fea.game_activate_category().c_str(), 
                td.bes_cuidbook_fea.game_query_name().c_str(), td.bes_cuidbook_fea.game_query_name_count().c_str(), 
                td.bes_cuidbook_fea.game_query_category().c_str(), td.bes_cuidbook_fea.game_applist_name_install_longdays().c_str(), 
                td.bes_cuidbook_fea.game_applist_name_install_longdays_count().c_str(), 
                td.bes_cuidbook_fea.game_applist_category_install_longdays().c_str(), 
                td.bes_cuidbook_fea.game_ry_fh_game_label_weight_longdays().c_str());
    }
    return 0;
}


int BesAtCuidbookParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesAtCuidbookParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CDEBUG_LOG("add bes_at_cuidbook mob_cuid key error");
        } else {
            CDEBUG_LOG("bes_at_cuidbook key is : [%s]", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_at_cuidbook add key_size[%lu]", _key_size);
    return handler->key_count();

}


int BesAtCuidbookParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_at_cuidbook_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status =
            bes_at_cuidbook::BesAtCuidbook::extract(result, i, &td.bes_at_cuidbook_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        CDEBUG_LOG("bes all trade cuidbook result, pay_name[%s], "
                "pay_category[%s], clk_name[%s], clk_name_count[%s], clk_category[%s], active_name[%s], "
                "active_name_count[%s], active_category[%s], query_name[%s], query_name_count[%s], query_name_category[%s], "
                "game_applist_name_install_longdays[%s], game_applist_category_install_longdays[%s], "
                "game_ry_fh_game_label_weight_longdays[%s], game_gdt_result_pay_label_months[%s], game_gdt_result_pay_class_months[%s], "
                "game_name_app_stay_times[%s], game_name_app_stay_times_count[%s], game_cate_app_stay_times[%s], "
                "game_name_app_start_up[%s], game_name_app_start_up_count[%s], game_cate_app_start_up[%s], "
                "game_sdk_total_profile[%s], game_sdk_cmatch_profile[%s], game_sdk_trade_profile[%s], "
                "game_sdk_brand_profile[%s], game_sdk_apppkg_profile[%s], game_sdk_gamename_profile[%s], "
                "game_sdk_gametag_profile[%s], qimao_fea0[%s], qimao_fea1[%s], qimao_fea2[%s], qimao_fea3[%s], "
                "commerce_pay_name[%s], commerce_pay_name_count[%s], commerce_pay_category[%s], "
                "commerce_collect_name[%s], commerce_collect_name_count[%s], commerce_collect_category[%s], "
                "commerce_add_name[%s], commerce_add_name_count[%s], commerce_add_category[%s]",
                td.bes_at_cuidbook_fea.pay_name().c_str(), td.bes_at_cuidbook_fea.pay_category().c_str(), 
                td.bes_at_cuidbook_fea.clk_name().c_str(), td.bes_at_cuidbook_fea.clk_name_count().c_str(), 
                td.bes_at_cuidbook_fea.clk_category().c_str(), td.bes_at_cuidbook_fea.active_name().c_str(), 
                td.bes_at_cuidbook_fea.active_name_count().c_str(), td.bes_at_cuidbook_fea.active_category().c_str(), 
                td.bes_at_cuidbook_fea.query_name().c_str(), td.bes_at_cuidbook_fea.query_name_count().c_str(), 
                td.bes_at_cuidbook_fea.query_name_category().c_str(), td.bes_at_cuidbook_fea.game_applist_name_install_longdays().c_str(), 
                td.bes_at_cuidbook_fea.game_applist_category_install_longdays().c_str(), 
                td.bes_at_cuidbook_fea.game_ry_fh_game_label_weight_longdays().c_str(),
                td.bes_at_cuidbook_fea.game_gdt_result_pay_label_months().c_str(), 
                td.bes_at_cuidbook_fea.game_gdt_result_pay_class_months().c_str(), 
                td.bes_at_cuidbook_fea.game_name_app_stay_times().c_str(), 
                td.bes_at_cuidbook_fea.game_name_app_stay_times_count().c_str(), 
                td.bes_at_cuidbook_fea.game_cate_app_stay_times().c_str(), 
                td.bes_at_cuidbook_fea.game_name_app_start_up().c_str(), 
                td.bes_at_cuidbook_fea.game_name_app_start_up_count().c_str(), 
                td.bes_at_cuidbook_fea.game_cate_app_start_up().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_total_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_cmatch_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_trade_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_brand_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_apppkg_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_gamename_profile().c_str(), 
                td.bes_at_cuidbook_fea.game_sdk_gametag_profile().c_str(),
                td.bes_at_cuidbook_fea.qimao_competitor_adcpm().c_str(),
                td.bes_at_cuidbook_fea.qimao_competitor_count().c_str(),
                td.bes_at_cuidbook_fea.qimao_competitor_brand_list().c_str(),
                td.bes_at_cuidbook_fea.qimao_competitor_term_list().c_str(),
                td.bes_at_cuidbook_fea.commerce_pay_name().c_str(), 
                td.bes_at_cuidbook_fea.commerce_pay_name_count().c_str(), 
                td.bes_at_cuidbook_fea.commerce_pay_category().c_str(), 
                td.bes_at_cuidbook_fea.commerce_collect_name().c_str(), 
                td.bes_at_cuidbook_fea.commerce_collect_name_count().c_str(), 
                td.bes_at_cuidbook_fea.commerce_collect_category().c_str(), 
                td.bes_at_cuidbook_fea.commerce_add_name().c_str(), 
                td.bes_at_cuidbook_fea.commerce_add_name_count().c_str(),
                td.bes_at_cuidbook_fea.commerce_add_category().c_str());
    }
    return 0;
}

int BesDxdInfoParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesDxdInfoParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    if (td.aspreq_data.device_id[0] != '\0') {
        if (handler->add_key("devId_%s", td.aspreq_data.device_id) < 0) {
            CDEBUG_LOG("add bes_dxd pa_device_id key error");
        } else {
            CDEBUG_LOG("bes_dxd key is : [%s]", td.aspreq_data.device_id);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_dxd add key_size[%lu]", _key_size);
    return handler->key_count();

}


int BesDxdInfoParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_dxd_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status =
            bes_at_cuidbook::BesAtCuidbook::extract(result, i, &td.bes_dxd_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        CDEBUG_LOG("bes_dxd result, catelist: [%s]", td.bes_dxd_fea.dxd_catelist().c_str()); 
    }
    return 0;
}

int BesQueryParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesQueryParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    char key[NORMAL_BUFFER_LEN];
    const feed::BesDeviceIdInfo& bes_device_id_info_src = td.aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_oaid() && bes_device_id_info_src.oaid().has_id() 
             && bes_device_id_info_src.oaid().id().length() > 0) {
        snprintf(key, NORMAL_BUFFER_LEN, "%s", bes_device_id_info_src.oaid().id().c_str());
    } else {
        snprintf(key, NORMAL_BUFFER_LEN, "%s", td.aspreq_data.device_id);
    }
    if (key[0] != '\0') {
        if (handler->add_key("oaim_%s", key) < 0) {
            CDEBUG_LOG("add bes_history_query key error");
        } else {
            CDEBUG_LOG("bes_history_query key is : [%s]", key);
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_history_query add key_size[%lu]", _key_size);
    return handler->key_count();

}


int BesQueryParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_query_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    for (size_t i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status =
            bes_at_cuidbook::BesAtCuidbook::extract(result, i, &td.bes_history_query_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            continue;
        }
        CDEBUG_LOG("bes_history_query result, history query: [%s], applist: [%s]", td.bes_history_query_fea.history_query().c_str(), td.bes_history_query_fea.history_query_applist().c_str()); 
    }
    return 0;
}

int BesUserActionParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesUserActionParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    const feed::BesDeviceIdInfo& bes_device_id_info_src = td.aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id() 
        && bes_device_id_info_src.device_id().id().length() > 0) {
	CDEBUG_LOG("has deviceId v2: [%s]", bes_device_id_info_src.device_id().id().c_str());
	if (handler->add_key("%s", bes_device_id_info_src.device_id().id().c_str()) < 0) {
            CDEBUG_LOG("add bes_user_action key error");
        } else {
            CDEBUG_LOG("add bes_user_action key succ:[v2_%s]", bes_device_id_info_src.device_id().id().c_str());
            _key_size++;
	}
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_user_action add key_size[%lu]", _key_size);
    return handler->key_count();

}

int BesUserActionParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_user_action_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    if (_key_size == 1) {
        xbox::xbox_result_status_t status =
            bes_user_action_xbox_exp::BesUserVisitAction::extract(result, 0, &td.bes_user_visit_action);
        if (status != xbox::XBOX_RESULT_OK) {
            return 0;
        }
        CDEBUG_LOG("succ_parse, appsid_visit_count:[%s], appsid_visit_days_last_week:[%s], "
                         "appsid_visit_hours_last_week:[%s], appsid_top_freq_visit_hour:[%s], "
                         "appsid_visit_hours_by_weekday_size:[%d], appsid_visit_gap_first_days:[%s], "
                         "appsid_visit_gap_last_days:[%s], novel_visit_days_lastweek:[%s], "
                         "novel_visit_hours_lastweek:[%s], novel_visit_seq_last_week_by_time:[%s], "
                         "novel_visit_hours_by_weekday:[%s], novel_visit_gap_first_days:[%s], "
                         "video_visit_hours_lastweek:[%s], online_earning_visit_hours_lastweek:[%s], "
                         "shop_visit_days:[%s], shop_visit_hours:[%s], shop_visit_hours_lastweek:[%s], "
                         "other_visit_hours_by_weekday_size:[%d], other_top_freq_visit_hour:[%s], "
                         "other_visit_gap_first_days:[%s], trade_visit_count:[%s], visit_list:[%s]",
                         td.bes_user_visit_action.appsid_visit_count().c_str(), td.bes_user_visit_action.appsid_visit_days_last_week().c_str(), 
                         td.bes_user_visit_action.appsid_visit_hours_last_week().c_str(), td.bes_user_visit_action.appsid_top_freq_visit_hour().c_str(), 
                         td.bes_user_visit_action.appsid_visit_hours_by_weekday_size(), td.bes_user_visit_action.appsid_visit_gap_first_days().c_str(), 
                         td.bes_user_visit_action.appsid_visit_gap_last_days().c_str(), td.bes_user_visit_action.novel_visit_days_last_week().c_str(), 
                         td.bes_user_visit_action.novel_visit_hours_last_week().c_str(), td.bes_user_visit_action.novel_visit_seq_last_week_by_time().c_str(), 
                         td.bes_user_visit_action.novel_visit_hours_by_weekday().c_str(), td.bes_user_visit_action.novel_visit_gap_first_days().c_str(), 
                         td.bes_user_visit_action.video_visit_hours_last_week().c_str(), td.bes_user_visit_action.online_earning_visit_hours_last_week().c_str(), 
                         td.bes_user_visit_action.shop_visit_days().c_str(), td.bes_user_visit_action.shop_visit_hours().c_str(), 
                         td.bes_user_visit_action.shop_visit_hours_last_week().c_str(), 
                         td.bes_user_visit_action.other_visit_hours_by_weekday_size(), td.bes_user_visit_action.other_top_freq_visit_hour().c_str(), 
                         td.bes_user_visit_action.other_visit_gap_first_days().c_str(), td.bes_user_visit_action.trade_visit_count().c_str(), td.bes_user_visit_action.visit_list().c_str());
    }
    return 0;
}

int BesUserActionNewParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesUserActionNewParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    const feed::BesDeviceIdInfo& bes_device_id_info_src = td.aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id() 
        && bes_device_id_info_src.device_id().id().length() > 0) {
        CDEBUG_LOG("has deviceId v2: [%s]", bes_device_id_info_src.device_id().id().c_str());
        if (handler->add_key("v2_%s", bes_device_id_info_src.device_id().id().c_str()) < 0) {
            CDEBUG_LOG("add bes_user_action key error");
        } else {
            CDEBUG_LOG("add bes_user_action key succ:[%s]", bes_device_id_info_src.device_id().id().c_str());
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_user_action add key_size[%lu]", _key_size);
    return handler->key_count();

}

int BesUserActionNewParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_user_action_new_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    const std::string& app_sid = td.aspreq_data.chargelog[0].app_sid;
    // app_sid, bqt, media_type...
    std::unordered_set<std::string> data_type_set{app_sid};
    CDEBUG_LOG("before_parse_user_action, appsid:[%s]", app_sid.c_str());

    static const char sep1 = ';'; // different appsids

    bes_user_action_xbox::BesUserAction bes_user_action_fea; 

    // has deviceId, key_size is 1, else 0
    if (_key_size == 1) {
        xbox::xbox_result_status_t status =
            bes_user_action_xbox::BesUserAction::extract(result, 0, &bes_user_action_fea);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesUserAction XBOX_RESULT_NOT_OK");
            return 0;
        }
        
        // parse v3
        if (g_switches_on(enable_bes_user_action_as_v3)) {
            CDEBUG_LOG("UserActionV3 appsid visit count:[%s]", bes_user_action_fea.k_appsid_visit_count());
            td.bes_user_k_action = bes_user_action_fea;
            if (g_switches_on(enable_bes_pay_action)) {
                CDEBUG_LOG("PayAction gs_pay_trade2_fea:[%s]", bes_user_action_fea.gs_pay_trade2_fea().c_str());
            }
        }

        // for aspLog 
        td.bes_user_action_str_intent = "";
        CDEBUG_LOG("bes_user_action_data_size: [%u]", bes_user_action_fea.user_action_data().size());

        int parse_succ_size = 0;
        for (size_t i = 0; i < bes_user_action_fea.user_action_data_size(); ++i) {
            const auto& user_action_data = bes_user_action_fea.user_action_data(i);
            const std::string& data_type = user_action_data.data_type();
            if (td.bes_user_action_str_intent != "") {
                td.bes_user_action_str_intent += sep1;
            }
            base::string_appendf(&td.bes_user_action_str_intent, "%s#%s#%s#%s#%s#%s#%s#%s#%s#%s#%s#%s#%s#%s", 
                                user_action_data.visit_days().c_str(),
                                user_action_data.visit_days_last_week().c_str(),
                                user_action_data.visit_seq_last_week_by_weekday().c_str(),
                                user_action_data.visit_seq_last_week_by_time().c_str(),
                                user_action_data.visit_hours().c_str(),
                                user_action_data.visit_hours_last_week().c_str(),
                                user_action_data.visit_hours_holiday().c_str(),
                                user_action_data.visit_hours_1day_ago_holiday().c_str(),
                                user_action_data.visit_hours_1day_later_holiday().c_str(),
                                user_action_data.top_freq_visit_hour().c_str(),
                                user_action_data.top_freq_visit_weekday().c_str(),
                                user_action_data.visit_hours_by_weekday().c_str(),
                                user_action_data.data_date().c_str(),
                                user_action_data.data_type().c_str());
            
            if (data_type_set.find(data_type) == data_type_set.end()) {
                CDEBUG_LOG("skip data_type:[%s], [%s]", data_type.c_str(), app_sid.c_str());
                continue;
            }

            // get cur appsid visit info
            if (data_type == app_sid) {
                td.bes_appsid_user_action.set_visit_days(user_action_data.visit_days());
                td.bes_appsid_user_action.set_visit_days_last_week(user_action_data.visit_days_last_week());
                td.bes_appsid_user_action.set_visit_seq_last_week_by_weekday(user_action_data.visit_seq_last_week_by_weekday());
                td.bes_appsid_user_action.set_visit_seq_last_week_by_time(user_action_data.visit_seq_last_week_by_time());
                td.bes_appsid_user_action.set_visit_hours(user_action_data.visit_hours());
                td.bes_appsid_user_action.set_visit_hours_last_week(user_action_data.visit_hours_last_week());
                td.bes_appsid_user_action.set_visit_hours_holiday(user_action_data.visit_hours_holiday());
                td.bes_appsid_user_action.set_visit_hours_1day_ago_holiday(user_action_data.visit_hours_1day_ago_holiday());
                td.bes_appsid_user_action.set_visit_hours_1day_later_holiday(user_action_data.visit_hours_1day_later_holiday());
                td.bes_appsid_user_action.set_top_freq_visit_hour(user_action_data.top_freq_visit_hour());
                td.bes_appsid_user_action.set_top_freq_visit_weekday(user_action_data.top_freq_visit_weekday());
                td.bes_appsid_user_action.set_visit_hours_by_weekday(user_action_data.visit_hours_by_weekday());
                td.bes_appsid_user_action.set_data_date(user_action_data.data_date());
                td.bes_appsid_user_action.set_data_type(data_type);
            }
            CDEBUG_LOG("data_type:[%s], visit_days:[%s]", data_type.c_str(), td.bes_appsid_user_action.visit_days().c_str());
            parse_succ_size++;
        }
        CDEBUG_LOG("user_action recv_size:[%d], succ_parse_size:[%d]", bes_user_action_fea.user_action_data_size(), parse_succ_size);
    }
    return 0;
}

int BesLongGsParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesLongGsParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    const feed::BesDeviceIdInfo& bes_device_id_info_src = td.aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id() 
        && bes_device_id_info_src.device_id().id().length() > 0) {
        CDEBUG_LOG("gs has deviceId v2: [%s]", bes_device_id_info_src.device_id().id().c_str());
        if (handler->add_key("%s", bes_device_id_info_src.device_id().id().c_str()) < 0) {
            CDEBUG_LOG("add bes_long_gs key error");
        } else {
            CDEBUG_LOG("add bes_long_gs key succ:[%s]", bes_device_id_info_src.device_id().id().c_str());
            _key_size++;
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("xbox bes_long_gs add key_size[%lu]", _key_size);
    return handler->key_count();

}

int BesLongGsParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("bes_long_gs_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);

    // has deviceId, key_size is 1, else 0
    if (_key_size == 1) {
        xbox::xbox_result_status_t status =
            bes_long_gs::BesLongGs::extract(result, 0, &td.bes_long_gs);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesLongGs XBOX_RESULT_NOT_OK");
            return 0;
        }
        CDEBUG_LOG("bes_long_gs result, clk_session_cmatch:[%s], clk_session_trade2:[%s], "
                         "clk_session_entity:[%s], clk_session_brand:[%s], clk_session_cate2:[%s], "
                         "clk_session_actor_seller:[%s], cv_session_cmatch:[%s], cv_session_trade2:[%s], "
                         "cv_session_entity:[%s], cv_session_brand:[%s], cv_session_cate2:[%s], "
                         "cv_session_actor_seller:[%s], cv_session_cv_type:[%s]", td.bes_long_gs.clk_session_cmatch().c_str(),
                         td.bes_long_gs.clk_session_trade2().c_str(), td.bes_long_gs.clk_session_entity().c_str(), td.bes_long_gs.clk_session_brand().c_str(),
                         td.bes_long_gs.clk_session_cate2().c_str(), td.bes_long_gs.clk_session_actor_seller().c_str(), td.bes_long_gs.cv_session_cmatch().c_str(),
                         td.bes_long_gs.cv_session_trade2().c_str(), td.bes_long_gs.cv_session_entity().c_str(), td.bes_long_gs.cv_session_brand().c_str(),
                         td.bes_long_gs.cv_session_cate2().c_str(), td.bes_long_gs.cv_session_actor_seller().c_str(), td.bes_long_gs.cv_session_cv_type().c_str());
    }
    return 0;
}

int BesRecallTradeModelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesRecallTradeModelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesRecallTradeModelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& bes_recall_trade_model_vec_xbox_tag = PD()->global_params_conf->bes_recall_trade_model_vec_xbox_tag();
    if (bes_recall_trade_model_vec_xbox_tag.length() > 0) {
        key_tag.append("___").append(bes_recall_trade_model_vec_xbox_tag);
        CDEBUG_LOG("bes_recall_trade_model_vec_xbox_tag[%s]", key_tag.c_str());
    }
    struct timeval cur_time;
    gettimeofday(&cur_time, NULL);
    uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
    uint32_t random_num = 0;
    uint32_t recall_trade_model_vec_key_random_size = PD()->global_params_conf->recall_trade_model_vec_key_random_size();
    if (recall_trade_model_vec_key_random_size > 0) {
        random_num = rand_r(&seed) % recall_trade_model_vec_key_random_size;
    }
    const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;

    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                && bes_device_id_info.oaid().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallTradeModelRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallTradeModelRequest key oaid is : %s%s.", 
                    bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
            }
        }
        if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                && bes_device_id_info.imei().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.imei().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallTradeModelRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallTradeModelRequest key imei is : %s%s.", 
                    bes_device_id_info.imei().id().c_str(), key_tag.c_str());
            }
        }

    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {

        if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                && bes_device_id_info.idfa().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.idfa().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallTradeModelRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallTradeModelRequest key idfa is : %s%s.", 
                    bes_device_id_info.idfa().id().c_str(), key_tag.c_str());
            }
        }
        if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                && bes_device_id_info.caid().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.caid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallTradeModelRequest add caid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallTradeModelRequest key caid is : %s%s.", 
                    bes_device_id_info.caid().id().c_str(), key_tag.c_str());
            }
        }
    } // os_id end
    if (bes_device_id_info.has_cuid() && bes_device_id_info.cuid().has_id()
            && bes_device_id_info.cuid().id().length() > 0) {
        if (handler->add_key("%s%s", bes_device_id_info.cuid().id().c_str(), key_tag.c_str()) < 0) {
        } else {
            CDEBUG_LOG("BesRecallTradeModelRequest key cuid is : %s%s.", 
                    bes_device_id_info.cuid().id().c_str(), key_tag.c_str());
            _key_size++;
        }
    }

    
    if (aspreq_data.chargelog[0].tu[0] != '\0') {
        if (handler->add_key("scene%d:%d_%s%s", random_num,
                aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
            CDEBUG_LOG("BesRecallTradeModelRequest add scene key error");
        } else {
            _scene_key_idx = _key_size++;
            CDEBUG_LOG("BesRecallTradeModelRequest key scene is : scene%d:%d_%s%s.", 
                random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
        }
    }

    if (_key_size < 1) {
        return -1;
    }

    CDEBUG_LOG("xbox BesRecallTradeModelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int BesRecallTradeModelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CDEBUG_LOG("xbox get_result failed in BesRecallTradeModelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("parse, xbox BesRecallTradeModelRequest key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        bes_user::BesRecallModelVector xbox_user_vec;
        xbox::xbox_result_status_t status = bes_user::BesRecallModelVector::extract(result, i, &xbox_user_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesRecallTradeModelRequest query extract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("xbox response[%s]", xbox_user_vec.DebugString().c_str());

        int u2i_model_vector_size = xbox_user_vec.model_vector_size();

        for(int j = 0; j < u2i_model_vector_size; j++){
            feeduserq_if::FeedUserqRes vectorq_ptr;
            vectorq_ptr.set_vec_len(xbox_user_vec.model_vector(j).vector_size());

            for (uint32_t k = 0; k < (uint32_t) xbox_user_vec.model_vector(j).vector_size(); k++) {
                feeduserq_if::UserVector* user_vector = vectorq_ptr.add_user_vector();
                if (user_vector == nullptr) {
                    continue;
                }
                CDEBUG_LOG("model_name=[%s], model idx[%d], weight=[%f]", xbox_user_vec.model_vector(j).q_name().c_str(), k, xbox_user_vec.model_vector(j).vector(k));
                user_vector->set_idx(k);
                user_vector->set_weight(xbox_user_vec.model_vector(j).vector(k));
            }
            if(g_switches_on(enable_bes_recall_trade_model_scene_vec_from_xbox) && xbox_user_vec.model_vector(j).qtype() == "0"){
                td._bes_recall_trade_model_scenes[xbox_user_vec.model_vector(j).q_name()].emplace_back(vectorq_ptr);
            } else if(xbox_user_vec.model_vector(j).qtype() == "1"){
                td._bes_recall_trade_model_uservecs[xbox_user_vec.model_vector(j).q_name()].emplace_back(vectorq_ptr);
            }
        }

    }
    CDEBUG_LOG("user vector size[%d], scene vector size[%d]", td._bes_recall_trade_model_uservecs.size(), td._bes_recall_trade_model_scenes.size());
    return 0;
}

int BesRecallU2iMegaModelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or bes_recall_u2i_mega_model_request ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesYifangCrowdRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or bes_yifang_crow_request ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BesYifangCrowdRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;
    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                && bes_device_id_info.oaid().id().length() > 0) {
            if (handler->add_key("%s", bes_device_id_info.oaid().id().c_str()) < 0) {
                CDEBUG_LOG("BesYifangCrowdRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesYifangCrowdRequest key oaid is : %s", 
                    bes_device_id_info.oaid().id().c_str());
            }
        }
        if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                && bes_device_id_info.imei().id().length() > 0) {
            if (handler->add_key("%s", bes_device_id_info.imei().id().c_str()) < 0) {
                CDEBUG_LOG("BesYifangCrowdRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesYifangCrowdRequest key imei is : %s", 
                    bes_device_id_info.imei().id().c_str());
            }
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                && bes_device_id_info.idfa().id().length() > 0) {
            if (handler->add_key("%s", bes_device_id_info.idfa().id().c_str()) < 0) {
                CDEBUG_LOG("BesYifangCrowdRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesYifangCrowdRequest key idfa is : %s", 
                    bes_device_id_info.idfa().id().c_str());
            }
        }
        if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                && bes_device_id_info.caid().id().length() > 0) {
            if (handler->add_key("%s", bes_device_id_info.caid().id().c_str()) < 0) {
                CDEBUG_LOG("BesYifangCrowdRequest add caid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesYifangCrowdRequest key caid is : %s", 
                    bes_device_id_info.caid().id().c_str());
            }
        }
    } 

    CDEBUG_LOG("xbox BesYifangCrowdRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int BesYifangCrowdRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesYifangCrowdRequest parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");


    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    
    for (int i = 0; i < _key_size; i++){
        bes_user::YifangCrowdDeviceid bes_yifang_crowdid; 
        xbox::xbox_result_status_t status =
            bes_user::YifangCrowdDeviceid::extract(result, i, &bes_yifang_crowdid);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesYifangCrowdRequest query extract xbox result failed.");
            continue;
        }
        CDEBUG_LOG("xbox response size[%d], data=[%s]",  bes_yifang_crowdid.crowdid_size(), bes_yifang_crowdid.DebugString().c_str());

        for (int j = 0; j < bes_yifang_crowdid.crowdid_size() && j < PD()->global_params_conf->bes_yifang_crowdid_size_limit(); j++) {
            td.yifang_crowdid_list.push_back(bes_yifang_crowdid.crowdid(j));
            CDEBUG_LOG("res vector[%d], scene:[%lu]", j, bes_yifang_crowdid.crowdid(j));
        }
    }

    return 0;
}

int BesEfiDeviceWhiteListRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or bes_efi_device_whitelist_request ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int BesEfiDeviceWhiteListRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    const feed::BesDeviceIdInfo& bes_device_id_info_src = td.aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id() 
            && bes_device_id_info_src.device_id().id().length() > 0) {
        CDEBUG_LOG("has deviceId v2: [%s]", bes_device_id_info_src.device_id().id().c_str());
        if (handler->add_key("%s", bes_device_id_info_src.device_id().id().c_str()) < 0) {
            CDEBUG_LOG("add bes_effectvie_inter_device_whitelist key error");
        } else {
            CDEBUG_LOG("add bes_effectvie_inter_device_whitelist key succ:[v2_%s]",
                    bes_device_id_info_src.device_id().id().c_str());
            _key_size++;
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    
    CDEBUG_LOG("xbox BesEfiDeviceWhiteListRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int BesEfiDeviceWhiteListRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesEfiDeviceWhiteListRequest parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");


    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    
    for (int i = 0; i < _key_size; ++i){
        bes_user::BesDeviceEntityList bes_efi_entity_list;
        xbox::xbox_result_status_t status =
            bes_user::BesDeviceEntityList::extract(result, i, &bes_efi_entity_list);
        
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesEfiDeviceWhiteListRequest query extract xbox result failed.");
            continue;
        }
        CDEBUG_LOG("xbox response size[%d], data=[%s]", bes_efi_entity_list.entity_id_size(),
                bes_efi_entity_list.DebugString().c_str());
        
        for (int j = 0; j < bes_efi_entity_list.entity_id_size() 
                && j < PD()->global_params_conf->bes_efi_device_white_entity_limit(); ++j) {
            td.bes_efi_shows_white_entity_set.insert(bes_efi_entity_list.entity_id(j));
            CDEBUG_LOG("res index[%d] entity_id[%lu]", j,
                    bes_efi_entity_list.entity_id(j));
        }
    }
    
    return 0;
}

int BesRecallU2iMegaModelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesRecallU2iMegaModelRequest handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& bes_recall_u2i_mega_model_vec_xbox_tag = PD()->global_params_conf->bes_recall_u2i_mega_model_vec_xbox_tag();
    if (bes_recall_u2i_mega_model_vec_xbox_tag.length() > 0) {
        key_tag.append("___").append(bes_recall_u2i_mega_model_vec_xbox_tag);
        CDEBUG_LOG("bes_recall_u2i_mega_model_vec_xbox_tag[%s]", key_tag.c_str());
    }
    struct timeval cur_time;
    gettimeofday(&cur_time, NULL);
    uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
    uint32_t random_num = 0;
    uint32_t bes_recall_u2i_mega_model_vec_key_random_size = PD()->global_params_conf->bes_recall_u2i_mega_model_vec_key_random_size();
    if (bes_recall_u2i_mega_model_vec_key_random_size > 0) {
        random_num = rand_r(&seed) % bes_recall_u2i_mega_model_vec_key_random_size;
    }
    const feed::BesDeviceIdInfo& bes_device_id_info = aspreq_data.bes_device_id_info;

    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (bes_device_id_info.has_oaid() && bes_device_id_info.oaid().has_id()
                && bes_device_id_info.oaid().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.oaid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add oaid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallU2iMegaModelRequest key oaid is : %s%s.", 
                    bes_device_id_info.oaid().id().c_str(), key_tag.c_str());
            }
        }
        if (bes_device_id_info.has_imei() && bes_device_id_info.imei().has_id()
                && bes_device_id_info.imei().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.imei().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add imei key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallU2iMegaModelRequest key imei is : %s%s.", 
                    bes_device_id_info.imei().id().c_str(), key_tag.c_str());
            }
        }

    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {

        if (bes_device_id_info.has_idfa() && bes_device_id_info.idfa().has_id()
                && bes_device_id_info.idfa().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.idfa().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add idfa key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallU2iMegaModelRequest key idfa is : %s%s.", 
                    bes_device_id_info.idfa().id().c_str(), key_tag.c_str());
            }
        }
        if (bes_device_id_info.has_caid() && bes_device_id_info.caid().has_id()
                && bes_device_id_info.caid().id().length() > 0) {
            if (handler->add_key("%s%s", bes_device_id_info.caid().id().c_str(), key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add caid key error");
            } else {
                _key_size++;
                CDEBUG_LOG("BesRecallU2iMegaModelRequest key caid is : %s%s.", 
                    bes_device_id_info.caid().id().c_str(), key_tag.c_str());
            }
        }
    } // os_id end
    if (bes_device_id_info.has_cuid() && bes_device_id_info.cuid().has_id()
            && bes_device_id_info.cuid().id().length() > 0) {
        if (handler->add_key("%s%s", bes_device_id_info.cuid().id().c_str(), key_tag.c_str()) < 0) {
        } else {
            _key_size++;
            CDEBUG_LOG("BesRecallU2iMegaModelRequest key cuid is : %s%s.", 
            bes_device_id_info.cuid().id().c_str(), key_tag.c_str());
            
        }
    }
    //用户向量补余，两种方式，一个是根据cmatch×tu×apk_name下的用户聚类补余，一个是根据设备型号×cid×pid补余
    if(g_switches_on(enable_bes_recall_u2i_mega_model_cluster)){
        if(aspreq_data.chargelog[0].tu[0] != '\0'){
            if(aspreq_data.dc_req_pkg[0] == '\0' || strlen(aspreq_data.dc_req_pkg) <= 2){
                if (handler->add_key("ctc%d:%d_%s_-%s", random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster is :ctc:%d_%s_-%s", aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
                }
            } else {
                if (handler->add_key("ctc%d:%d_%s_%s%s", random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dc_req_pkg, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster is : ctc:%d_%s_%s%s", aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dc_req_pkg, key_tag.c_str());
                }
            }
        }
    } else{
        if( aspreq_data.dev_tp[0] != '\0'){
            if(handler->add_key("mcp:%s_%u_%u%s", aspreq_data.dev_tp, aspreq_data.region_idx[1], aspreq_data.region_idx[0], key_tag.c_str()) < 0) {
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add model_pic_cid key error");
            } else{
                _key_size++;
                CDEBUG_LOG("BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster is : mcp:%s_%u_%u%s", aspreq_data.dev_tp, aspreq_data.region_idx[1], aspreq_data.region_idx[0], key_tag.c_str());
            }
        }
    }

    //场景向量，根据 cmatch×tu×media_apk_name 查询，若查不到根据 cmatch×tu兜底
    if(aspreq_data.chargelog[0].tu[0] != '\0' && (aspreq_data.dc_req_pkg[0] != '\0' || strlen(aspreq_data.dc_req_pkg) > 2)){
        if (handler->add_key("scene_mta%d:%d_%s_%s%s", random_num,
                aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dc_req_pkg, key_tag.c_str()) < 0) {
            CDEBUG_LOG("BesRecallU2iMegaModelRequest add scene cmatch_tu_apkname key error");
        } else {
            _key_size++;
            CDEBUG_LOG("BesRecallU2iMegaModelRequest key scene cmatch_tu_apkname is : scene%d:%d_%s_%s%s", 
                random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, aspreq_data.dc_req_pkg, key_tag.c_str());
        }
    }
    if(aspreq_data.chargelog[0].tu[0] != '\0') {
        if (handler->add_key("scene_mt%d:%d_%s%s", random_num,
                aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str()) < 0) {
            CDEBUG_LOG("BesRecallU2iMegaModelRequest add scene cmatch_tu key error");
        } else {
             _key_size++;
            CDEBUG_LOG("BesRecallU2iMegaModelRequest key scene cmatch_tu is : scene%d:%d_%s%s.", 
                random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].tu, key_tag.c_str());
        }
    }
    if(aspreq_data.chargelog[0].app_sid[0] != '\0') {
        if (handler->add_key("scene_mapp%d:%d_%s%s", random_num,
                aspreq_data.cmatch[0], aspreq_data.chargelog[0].app_sid, key_tag.c_str()) < 0) {
            CDEBUG_LOG("BesRecallU2iMegaModelRequest add scene cmatch_appsid key error");
        } else {
             _key_size++;
            CDEBUG_LOG("BesRecallU2iMegaModelRequest key scene cmatch_appsid is : scene_mapp%d:%d_%s%s.", 
                random_num, aspreq_data.cmatch[0], aspreq_data.chargelog[0].app_sid, key_tag.c_str());
        }
    }

    if (_key_size < 1) {
        return -1;
    }

    CDEBUG_LOG("xbox BesRecallU2iMegaModelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int BesRecallU2iMegaModelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CDEBUG_LOG("xbox get_result failed in BesRecallU2iMegaModelRequest");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("parse, xbox BesRecallU2iMegaModelRequest key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        bes_user::BesRecallModelVector xbox_user_vec;
        xbox::xbox_result_status_t status = bes_user::BesRecallModelVector::extract(result, i, &xbox_user_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("BesRecallU2iMegaModelRequest query extract xbox result failed.");
            continue;
        }

        int u2i_model_vector_size = xbox_user_vec.model_vector_size();
        CDEBUG_LOG("xbox response size[%d], data=[%s]", u2i_model_vector_size, xbox_user_vec.DebugString().c_str());


        //用户向量和场景向量按顺序存储到vector中
        for(int j = 0; j < u2i_model_vector_size; j++){
            if(g_switches_on(enable_bes_recall_u2i_mega_model_scene_vec_from_xbox) && xbox_user_vec.model_vector(j).qtype() == "0"){
                td._mega_scenevec_cnt++;
                feeduserq_if::FeedUserqRes* sceneq_ptr = &(td._bes_recall_u2i_mega_model_scenevecs);
                if(sceneq_ptr != nullptr){
                    if(sceneq_ptr->vec_len() > 0 || sceneq_ptr->user_vector_size() > 0){
                        CDEBUG_LOG("scene vec has exit, skip");
                    } else {
                        sceneq_ptr->set_vec_len(xbox_user_vec.model_vector(j).vector_size());
                        for (uint32_t k = 0; k < (uint32_t) xbox_user_vec.model_vector(j).vector_size(); k++) {
                            feeduserq_if::UserVector* user_vector = sceneq_ptr->add_user_vector();
                            if (user_vector == nullptr) {
                                continue;
                            }
                            user_vector->set_idx(k);
                            user_vector->set_weight(xbox_user_vec.model_vector(j).vector(k));
                            CDEBUG_LOG("res vector[%d], scene:[%f]", k, xbox_user_vec.model_vector(j).vector(k));
                        }
                    }
                }
            }
            if(xbox_user_vec.model_vector(j).qtype() == "1"){
                feeduserq_if::FeedUserqRes vectorq_ptr;
                vectorq_ptr.set_vec_len(xbox_user_vec.model_vector(j).vector_size());
                for (uint32_t k = 0; k < (uint32_t) xbox_user_vec.model_vector(j).vector_size(); k++) {
                    feeduserq_if::UserVector* user_vector = vectorq_ptr.add_user_vector();
                    if (user_vector == nullptr) {
                        continue;
                    }
                    CDEBUG_LOG("model_name=[%s], model idx[%d], weight=[%f]", xbox_user_vec.model_vector(j).q_name().c_str(), k, xbox_user_vec.model_vector(j).vector(k));
                    user_vector->set_idx(k);
                    user_vector->set_weight(xbox_user_vec.model_vector(j).vector(k));
                }
                td._bes_recall_u2i_mega_model_uservecs.emplace_back(vectorq_ptr);
            }
            break;
        }

    }
    CDEBUG_LOG("user vector size[%d]", td._bes_recall_u2i_mega_model_uservecs.size());
    return 0;
}



}
}// namespace feedas
}// namespace feed

/* vim: set ts=4 sw=4 sts=4 tw=100 */
