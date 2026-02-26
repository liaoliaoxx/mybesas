/***************************************************************************
 *
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file src/xboxcenter_process_module.cpp
 * @author menjunyi(com@baidu.com)
 * @date 2019-10-12 18:40:14
 * @brief interact with xbox
 *
 **/

#include <base/string_splitter.h>

#include "xboxcenter_process_module.h"
#include <algorithm>
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "feedas_ubmonitor.h"
#include "attention_conv.pb.h"
#include "item_to_item.pb.h"
#include "bes_user.pb.h"
#include "agile_feedback.pb.h"
#include "usercenter_process_module.h"
#include "kaiwu_process_module.h"
#include "strategy_xbox.pb.h"
#include "common.pb.h"
#include "boost_xbox.pb.h"
#include "acg_credit_score.pb.h"
#include "assistq_union_model.pb.h"
#include "game_crowd.pb.h"
#include "eplay_ideaid_30days.pb.h"
#include "feedas_dict.h"

namespace feed {
namespace feedas {

char ASSISTQ_UNION_MODEL_DICT[] = "assistq_union_model_dict";
char NEW_ASSISTQ_UNION_MODEL_DICT[] = "new_assistq_union_model_dict";

MODULE_REGISTER(XboxCenterProcessModule);

//===================XboxCenterProcessProcData 区域================
int XboxCenterProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    CHECK_STAT_FATAL(module_conf_unit != NULL, -1, "xboxcenter module_conf_unit is null");
    if (FLAGS_enable_item2item) {
        if (module_conf_unit->get_conf_cstr("item_to_item_ad_vec",
                _conf_item_to_item_advec, sizeof(_conf_item_to_item_advec)) != 0) {
            CWARNING_LOG("failed to load search_item_to_item_advec");
            return -1;
        }
    }

    if (module_conf_unit->get_conf_cstr("agile_feedback_control_table",
            _conf_agile_feedback_control_table, sizeof(_conf_agile_feedback_control_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_agile_feedback_control_table fail");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("positionq_user_info_xbox_table",
            _conf_positionq_user_info_xbox_table, sizeof(_conf_positionq_user_info_xbox_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_positionq_user_info_xbox_table fail");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("boost_pv_xbox_table",
            _conf_boost_pv_xbox_table, sizeof(_conf_boost_pv_xbox_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_boost_pv_xbox_table fail");
        return -1;
    }
    if (module_conf_unit->get_conf_cstr("acg_credit_score_xbox_table",
            _conf_acg_credit_score_xbox_table, sizeof(_conf_acg_credit_score_xbox_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_acg_credit_score_xbox_table fail");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("game_crowd_xbox_table",
            _conf_game_crowd_xbox_table, sizeof(_conf_game_crowd_xbox_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_game_crowd_xbox_table fail");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("eplay_ideaid_30days_table",
            _conf_eplay_ideaid_30days_table, sizeof(_conf_eplay_ideaid_30days_table)) != 0) {
        CWARNING_LOG("load XboxCenter _conf_eplay_ideaid_30days_table fail");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("assistq_union_model_xbox_table",
            _assistq_union_model_xbox_table, sizeof(_assistq_union_model_xbox_table)) != 0) {
        CWARNING_LOG("load XboxCenter _assistq_union_model_xbox_table fail");
        return -1;
    }

    return 0;
}

//===================XboxCenterProcessQueryContext 区域================
int XboxCenterProcessQueryCtx::init_context() {
    CDEBUG_LOG("xboxcenter process query ctx init context");

    clear();
    return 0;
}

int XboxCenterProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    CHECK_STAT_FATAL(mempool != NULL, -1, "xboxcenter mempool is null");
    return 0;
}

int XboxCenterProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    //_attention_conv_map.clear();
    attention_video_convprofile.clear();
    short_attentions_convprofile.clear();
    attention_statics_convprofile.clear();
    secondary_cate_convprofile.clear();
    video_subcate_convprofile.clear();
    news_style_convprofile.clear();
    short_recent_convprofile.clear();
    age_gender_convprofile.clear();
    refresh_convprofile.clear();
    _key_size = 0;
    _res_key_size = 0;

    intention_query2records.clear();
    xbox_added_intention_query.clear();
    xbox_returned_query_entities.clear();

    boost_pv_type_from_xbox = feed::BOOST_PV_TYPE_NONE_SUPPORT;

    CDEBUG_LOG("xboxcenter process query ctx clear");
    return 0;
}

void XboxCenterProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("xc_st=%u|%u ", _key_size, _res_key_size);

    XboxCenterProcessQueryCtx* xc_ctx =
        dynamic_cast<XboxCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, XboxCenterProcessModule));
    CHECK_NULL_VOID(xc_ctx != NULL);

    if (g_switches_on(enable_boost_pv_notice_exp)) {
        notice_log.appendf("bpv=(%u|%u|%u|%u) ", td.boost_pv_type, xc_ctx->boost_pv_type_from_xbox, td.feed_charge_level, td.feed_eshow_level);
    }
    return;
}

void XboxCenterProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::XBOXCENTER_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

//===================XboxCenterProcess区域================
im::remix::remix_ret_t XboxCenterProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t XboxCenterProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t XboxCenterProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::xboxcenter_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for xboxcenter_process");
    return im::remix::REMIX_GO_ON;
}

bool XboxCenterProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    if (!FLAGS_enable_xboxcenter || !g_switches_on(enable_xboxcenter)) {
        CDEBUG_LOG("enable_xboxcenter is off, xboxcenter module is ignore");
        return true;
    }
    if (!aspreq.is_ums_req) {
        if (g_switches_on(add_user_xbox_center) && g_switches_on(set_no_upin_srcids) 
            && g_switches_on(feed_online_interest_feature)) {
            if (!td.aspreq_data.is_no_upin_req) {
                return false;
            }
        }
    }
    CDEBUG_LOG("xboxcenter is go on");
    return false;
}

im::remix::remix_ret_t XboxCenterProcessModule::handle_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&XBOX_CENTER);

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    XboxCenterProcessProcData* proc_data = get_proc_data();
    CHECK_WARNING_RETURN_REMIX( proc_data != NULL);
    XboxCenterProcessQueryCtx* curr_ctx = dynamic_cast<XboxCenterProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    BEGIN_FUNC_TIME_TRACKER(q_ctx, "xboxcenter_wait_all_xbox");
    XboxParallelRequestManager xbox_Parallel_request_manager;
    //注册之后会自动调用fill_request函数
    xbox_center::FeedOnlineInterestFeatureSearchParllelRequest feed_online_interest_feature_request;
    xbox_center::ItemToItemAdVecSearchParllelRequest item_to_item_advec_search_request;
    xbox_center::AgileFeedbackControlParallelRequest agile_feedback_control_request;
    xbox_center::UserEmbOfGraphParllelRequest user_emb_of_graph_request;
    xbox_center::BoostPvParallelRequest boost_pv_request;
    xbox_center::AcgCreditScoreParallelRequest acg_credit_score_request;
    xbox_center::GameCrowdParallelRequest game_crowd_request;
    xbox_center::EplayIdeaid30daysParllelRequest eplay_ideaid_30days_request;
    xbox_center::AssistqUnionModelParallelRequest assistq_union_model_request;

    ThreadData& td = TD(q_ctx);

    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_WARNING_RETURN_REMIX(upin_ctx != NULL);
    if (g_switches_on(add_uas_stage_to_invest_will)) {
        uint64_t old_stage_id = upin_ctx->get_wise_dt_attr_info().stage_id;
        td._invest_will |= add_uas_stage_to_invest_will(old_stage_id, td._invest_will);
        CDEBUG_LOG("add_uas_stage_to_invest_will, stage_id[%llu], invest_will[%llu]", old_stage_id, td._invest_will);
    }
    if ((g_switches_on(add_stage_id_from_intent) && upin_ctx->get_wise_dt_attr_info().stage_id == UINT64_MAX) ||
            g_switches_on(cover_stage_id_from_intent)) {
        wise_dt_attr_info_t* upin_dt_res = &(upin_ctx->get_wise_dt_attr_info());
        CHECK_WARNING_RETURN_REMIX(upin_dt_res != NULL);
        uint64_t new_stage_id = change_stage_id_from_intent(td._invest_will);
        if (new_stage_id > 0) {
            upin_dt_res->stage_id = new_stage_id;
        }
        CDEBUG_LOG("after add or cover in xboxcenter process, stage_id value [%lu]", upin_ctx->get_wise_dt_attr_info().stage_id);
    }
    if (g_switches_on(add_uas_asset_to_invest_will)) {
        uint64_t old_asset_id = upin_ctx->get_wise_dt_attr_info().asset_id;
        td._invest_will |= add_uas_asset_to_invest_will(old_asset_id);
        CDEBUG_LOG("add_uas_asset_to_invest_will, asset_id[%llu], invest_will[%llu]", old_asset_id, td._invest_will);
    }

    if (!td.aspreq_data.is_no_upin_req && g_switches_on(feed_online_interest_feature)) {
        UpinProcessModule* upin_module = GET_MODULE(UpinProcessModule);
        if (upin_module == NULL) {
            CWARNING_LOG("upin_module is NULL");
            return im::remix::REMIX_ERROR;
        }
        int src_id = td.aspreq_data.src_id[0];
        std::string feed_online_interest_srcids = PD()->global_params_conf->feed_online_interest_srcids();
        if (FLAGS_enable_feed_online_interest_feature && g_switches_on(feed_online_interest_feature) &&
                is_src_in_config(feed_online_interest_srcids, src_id) ) {
            feed_online_interest_feature_request.set_data(q_ctx);
            if (xbox_Parallel_request_manager.register_request(
                upin_module->get_proc_data()->get_conf_feed_query_to_interest_table(),
                &feed_online_interest_feature_request) < 0) {
                CWARNING_LOG("register feed_query_to_interest_table[%s] fail",
                        upin_module->get_proc_data()->get_conf_feed_query_to_interest_table());
            }
            CDEBUG_LOG("register feed_interest_online request table_name:%s",
                upin_module->get_proc_data()->get_conf_feed_query_to_interest_table());
        }
    }

    if (FLAGS_enable_item2item && g_switches_on(item2item)) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        std::string item2item_srcids = PD()->global_params_conf->item2item_srcids();
        if (is_src_in_config(item2item_srcids, src_id)) {
            XboxCenterProcessProcData* proc_data = get_proc_data();
            CHECK_WARNING_RETURN_REMIX(proc_data != NULL);
            item_to_item_advec_search_request.set_data(q_ctx, proc_data);
            if (g_switches_on(add_item2item_xbox)) {
                const std::string& item2item_ad_vec_xbox = PD()->global_params_conf->item2item_ad_vec_xbox();
                if (xbox_Parallel_request_manager.register_request(
                        item2item_ad_vec_xbox.c_str(), &item_to_item_advec_search_request) < 0) {
                    CWARNING_LOG("register item_to_item_advec[%s] fail", item2item_ad_vec_xbox.c_str());
                }
                CDEBUG_LOG("register_request table_name:%s", item2item_ad_vec_xbox.c_str());
            } else {
                if (xbox_Parallel_request_manager.register_request(
                        proc_data->get_conf_item_to_item_advec(), &item_to_item_advec_search_request) < 0) {
                    CWARNING_LOG("register item_to_item_advec[%s] fail", proc_data->get_conf_item_to_item_advec());
                }
                CDEBUG_LOG("register_request table_name:%s", proc_data->get_conf_item_to_item_advec());
            }
        }
    }


    if (g_switches_on(agile_feedback_control)) {
        if (g_switches_on(enable_agile_cmatch_check)) {
            std::set<int> agile_enabled_cmatches;
            parse_string_into_int_set(PD()->global_params_conf->agile_xbox_request_cmatch_list(),
                    agile_enabled_cmatches);
            if (agile_enabled_cmatches.count(td.aspreq_data.cmatch[0]) != 0) {
                agile_feedback_control_request.set_data(q_ctx);
                if (xbox_Parallel_request_manager.register_request(
                        proc_data->get_conf_agile_feedback_control_table(), &agile_feedback_control_request) < 0) {
                    CWARNING_LOG("register agile_feedback_control_request[%s] fail", proc_data->get_conf_agile_feedback_control_table());
                }
            }
        } else {
            agile_feedback_control_request.set_data(q_ctx);
            if (xbox_Parallel_request_manager.register_request(
                    proc_data->get_conf_agile_feedback_control_table(), &agile_feedback_control_request) < 0) {
                CWARNING_LOG("register agile_feedback_control_request[%s] fail", proc_data->get_conf_agile_feedback_control_table());
            }
        }
        CDEBUG_LOG("register_request table_name: %s", proc_data->get_conf_agile_feedback_control_table());
    }

    if ((g_switches_on(enable_boost_pv) || g_switches_on(enable_src_level_boost_pv)) && 
            g_switches_on(enable_boost_pv_from_xbox) && td.src_info &&
            (BoostPvTypeDeterminer(PD()->global_params_conf->boost_pv_type_determiner()) == BoostPvTypeDeterminer::XBOX ||
             BoostPvTypeDeterminer(td.src_info->src_params().boost_pv_type_determiner()) == BoostPvTypeDeterminer::XBOX)) {
        boost_pv_request.set_data(q_ctx);
        if (xbox_Parallel_request_manager.register_request(
            proc_data->get_conf_boost_pv_xbox_table(), &boost_pv_request) < 0) {
            CWARNING_LOG("register boost_pv_xbox_table[%s] fail", proc_data->get_conf_boost_pv_xbox_table());
        }
        CDEBUG_LOG("register_request table_name: %s", proc_data->get_conf_boost_pv_xbox_table());
    }

    if (g_switches_on(enable_acg_credit_score)) {
        acg_credit_score_request.set_data(q_ctx);
        if (xbox_Parallel_request_manager.register_request(
            proc_data->get_conf_acg_credit_score_xbox_table(), &acg_credit_score_request) < 0) {
            CWARNING_LOG("register acg_credit_score_xbox_table[%s] fail", proc_data->get_conf_acg_credit_score_xbox_table());
        }
        CDEBUG_LOG("register_request table_name: %s", proc_data->get_conf_acg_credit_score_xbox_table());
    }

    if (g_switches_on(enable_xbox_union_model)) {
        assistq_union_model_request.set_data(q_ctx);
        if (xbox_Parallel_request_manager.register_request(
            proc_data->get_assistq_union_model_xbox_table(), &assistq_union_model_request) < 0) {
            CWARNING_LOG("register assistq_union_model_xbox_table[%s] fail", proc_data->get_assistq_union_model_xbox_table());
        }
        CDEBUG_LOG("register_request table_name: %s", proc_data->get_assistq_union_model_xbox_table());
    }

    if (g_switches_on(enable_game_crowd)) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        const std::string& game_crowd_srcids = PD()->global_params_conf->game_crowd_srcids();
        if (is_src_in_config(game_crowd_srcids, src_id)) {
            game_crowd_request.set_data(q_ctx);
            if (xbox_Parallel_request_manager.register_request(
                    proc_data->get_conf_game_crowd_xbox_table(), &game_crowd_request) < 0) {
                CWARNING_LOG("register game_crowd_xbox_table[%s] fail", proc_data->get_conf_game_crowd_xbox_table());
            }
            CDEBUG_LOG("register_request table_name: %s", proc_data->get_conf_game_crowd_xbox_table());
        }
    }

    if (g_switches_on(enable_quant_mmdict)) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        const std::string& quant_mmdict_srcids = PD()->global_params_conf->quant_mmdict_srcids();
        if (is_src_in_config(quant_mmdict_srcids, src_id)) {
            eplay_ideaid_30days_request.set_data(q_ctx);
            if (xbox_Parallel_request_manager.register_request(
                    proc_data->get_conf_eplay_ideaid_30days_table(), &eplay_ideaid_30days_request) < 0) {
                CWARNING_LOG("register eplay_ideaid_30days_table[%s] fail", proc_data->get_conf_eplay_ideaid_30days_table());
            }
            CDEBUG_LOG("register_request table_name: %s", proc_data->get_conf_eplay_ideaid_30days_table());
        }
    }

    //wait_all_done会调用parse_response函数
    xbox_Parallel_request_manager.wait_all_done();
    END_FUNC_TIME_TRACKER(q_ctx, "xboxcenter_wait_all_xbox");
    CDEBUG_LOG("get attention_video_convprofile[%s]", curr_ctx->get_attention_video_convprofile().c_str());
    CDEBUG_LOG("get short_attentions_convprofile[%s]", curr_ctx->get_short_attentions_convprofile().c_str());
    CDEBUG_LOG("get attention_statics_convprofile[%s]", curr_ctx->get_attention_statics_convprofile().c_str());
    CDEBUG_LOG("get secondary_cate_convprofile[%s]", curr_ctx->get_secondary_cate_convprofile().c_str());
    CDEBUG_LOG("get video_subcate_convprofile[%s]", curr_ctx->get_video_subcate_convprofile().c_str());
    CDEBUG_LOG("get news_style_convprofile[%s]", curr_ctx->get_news_style_convprofile().c_str());
    CDEBUG_LOG("get short_recent_convprofile[%s]", curr_ctx->get_short_recent_convprofile().c_str());
    CDEBUG_LOG("get age_gender_convprofile[%s]", curr_ctx->get_age_gender_convprofile().c_str());
    CDEBUG_LOG("get refresh_convprofile[%s]", curr_ctx->get_refresh_convprofile().c_str());

    if (g_switches_on(enable_boost_pv) || g_switches_on(enable_src_level_boost_pv)) {
        int boost_pv_threshold;
        double boost_pv_prob;
        BoostPvTypeDeterminer boost_pv_type_determiner;

        if (g_switches_on(enable_boost_pv)) {
            boost_pv_threshold = PD()->global_params_conf->boost_pv_threshold();
            boost_pv_prob = PD()->global_params_conf->boost_pv_prob();
            boost_pv_type_determiner = BoostPvTypeDeterminer(PD()->global_params_conf->boost_pv_type_determiner());
        }
        
        if (g_switches_on(enable_src_level_boost_pv) && td.src_info) {
            boost_pv_threshold = td.src_info->src_params().boost_pv_threshold();
            boost_pv_prob = td.src_info->src_params().boost_pv_prob();
            boost_pv_type_determiner = BoostPvTypeDeterminer(td.src_info->src_params().boost_pv_type_determiner());
        }

        double cur_pv_boost_prob = std::rand() / (double)RAND_MAX;
        if (FLAGS_bda_test) {
            cur_pv_boost_prob = 0.0;
        }
        if (boost_pv_type_determiner == BoostPvTypeDeterminer::XBOX && curr_ctx->boost_pv_type_from_xbox == feed::BOOST_PV_TYPE_EXPLORE_SUPPORT ||
            boost_pv_type_determiner == BoostPvTypeDeterminer::CHARGE_LEVEL && td.feed_charge_level >= boost_pv_threshold && cur_pv_boost_prob < boost_pv_prob ||
            boost_pv_type_determiner == BoostPvTypeDeterminer::ESHOW_LEVEL && td.feed_eshow_level >= boost_pv_threshold && cur_pv_boost_prob < boost_pv_prob)
        {
            td.boost_pv_type = feed::BOOST_PV_TYPE_EXPLORE_SUPPORT;
            CDEBUG_LOG("boost_pv_type was set to %u according to boost_pv_type_determiner[%u] feed_charge_level[%u] feed_eshow_level[%u] boost_pv_threshold[%u]", td.boost_pv_type, boost_pv_type_determiner, td.feed_charge_level, td.feed_eshow_level, boost_pv_threshold);
        } else {
            td.boost_pv_type = feed::BOOST_PV_TYPE_MATURE_SUPPORT;
            CDEBUG_LOG("boost_pv_type was set to %u as none of the aforementioned conditions satisfy", td.boost_pv_type);
        }
    }

    return im::remix::REMIX_GO_ON;
}

namespace xbox_center{

int FeedOnlineInterestFeatureSearchParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("feed_query_to_interest ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

std::vector<std::string> FeedOnlineInterestFeatureSearchParllelRequest::get_history_search_list( ) {
    std::vector<std::string> keylist;
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return keylist;
    }
    // fill with seven_history_query
    if (upin_ctx->get_history_search_query().size() > 0) {
        for (uint32_t i = 0; i < upin_ctx->get_history_search_query().size(); i++) {
            CDEBUG_LOG("history_search_data index[%u] word[%s] push into keylist", i, upin_ctx->get_history_search_query().at(i).c_str()); 
            keylist.push_back(upin_ctx->get_history_search_query()[i]);
        }
    }
    
    return keylist;
}
int FeedOnlineInterestFeatureSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("feed_online_interest_feature_request handler is null");
        return -1;
    }
    uint32_t max_num_of_search_query = 0;
    if (PD()->global_params_conf->has_max_num_of_search_query()) {
        max_num_of_search_query = PD()->global_params_conf->max_num_of_search_query();
    }
    vector<std::string> history_query_list = get_history_search_list();
    vector<std::string> keylist;
    for (size_t i = 0; i < history_query_list.size(); ++i) {
        if (_key_size >= max_num_of_search_query) {
            CDEBUG_LOG("_key_size has reachced max_num_of_search_query:[%u]", max_num_of_search_query);
            break;
        } 
        if (history_query_list[i].size() == 0) {
           CDEBUG_LOG("query is empty, drop it");
           continue;
        }
        if (std::find(keylist.begin(), keylist.end(), history_query_list[i]) != keylist.end()) {
            CDEBUG_LOG("history_query index[%u] word[%s] has already in key_list", 
                i, history_query_list[i].c_str());
            continue;
        } else {
            CDEBUG_LOG("add history query:[%s] into xbox request", history_query_list[i].c_str());
            handler->add_key("%s", history_query_list[i].c_str());
            _key_size++;
            keylist.push_back(history_query_list[i]);
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size of FeedInterestFeature is [%u]", _key_size);
    return handler->key_count();
}
int FeedOnlineInterestFeatureSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("feed_online_interest_feature_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in FeedOnlineInterestFeatureSearchParllelRequest");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return -1;
    }
    std::vector<haokan_interest_t>& feed_online_interest_vec = upin_ctx->get_feed_online_interest_feature();
    haokan::interest::HaokanInterestIds feed_interest_result;
    for (int i = 0; i < _key_size; i++) {
        xbox::xbox_result_status_t status = haokan::interest::HaokanInterestIds::extract(
                result, i, &feed_interest_result);
        if (status == xbox::XBOX_RESULT_OK) {
            for (uint32_t j = 0; j < feed_interest_result.interest_ids_size(); ++j) {
                haokan_interest_t interest_item;
                interest_item.id = feed_interest_result.interest_ids(j).id();
                interest_item.weight = feed_interest_result.interest_ids(j).weight();
                feed_online_interest_vec.push_back(interest_item);
                CDEBUG_LOG("insert feed_query_to_interest_table interest_id:[%lu], weight[%u]", 
                    interest_item.id, interest_item.weight);
            }
        } else if (status == xbox::XBOX_RESULT_NOT_FOUND) { 
            CDEBUG_LOG("key not in feed_query_to_interest_table");
        }
        else {
            CDEBUG_LOG("feed_query_to_interest_table extract xbox result failed");
        }
    }
    return 0;
}

int ItemToItemAdVecSearchParllelRequest::set_data(im::remix::QueryContext* ctx, 
        XboxCenterProcessProcData* xboxcenter_pid) {
    if (ctx == NULL || xboxcenter_pid == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    _xboxcenter_pid = xboxcenter_pid;
    return 0;
}

int ItemToItemAdVecSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("item_search_query handler is null");
        return -1;
    }
    CHECK_WARNING_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);

    if (g_switches_on(item2item_push_cuid)) {
        CDEBUG_LOG("item2item_push_cuid is ON");
        if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != '\0') {
            if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
                CDEBUG_LOG("add cuid key error");
            } else {
                 _key_size++;
                 CDEBUG_LOG("add cuid[%s] to item2item", td.aspreq_data.mob_cuid);
            }
        }
    }

    return handler->key_count();
}

int ItemToItemAdVecSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in ItemToItemAdVecSearchParllelRequest");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        item_to_item::FeedUserqRes ad_vec;
        xbox::xbox_result_status_t status = item_to_item::FeedUserqRes::extract(
                result, i, &ad_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("item_to_item_advec query estract xbox result failed.");
            continue;
        }

        CDEBUG_LOG("xbox response[%s]", ad_vec.DebugString().c_str());

        feeduserq_if::FeedUserqRes res_t;
        res_t.set_vec_len(ad_vec.user_vector_size());
        for (uint32_t j = 0; j < (uint32_t) ad_vec.user_vector_size(); j++) {
            feeduserq_if::UserVector* user_vector = res_t.add_user_vector();
            user_vector->set_idx(ad_vec.user_vector(j).idx());
            user_vector->set_weight(ad_vec.user_vector(j).weight());
            CDEBUG_LOG("_user_related_adv_res vector[%d]: [%f]", ad_vec.user_vector(j).idx(), ad_vec.user_vector(j).weight());
        }

        td._user_related_adv_res_list.push_back(res_t);
        td._is_user_related_adv_res_valid = true;
    }

    return 0;
}

int AgileFeedbackControlParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int AgileFeedbackControlParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AgileFeedbackControlParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CWARNING_LOG("AgileFeedbackControlParallelRequest failed to add key [%s]", td.aspreq_data.mob_cuid);
            return -1;
        } 

        CDEBUG_LOG("AgileFeedbackControlParallelRequest successfully added key [%s]", td.aspreq_data.mob_cuid);
        _key_size++;

    } else {
        CDEBUG_LOG("AgileFeedbackControlParallelRequest doesn't use the empty cuid");
    }

    if (_key_size < 1) {
        return -1;
    }

    CDEBUG_LOG("the key size of AgileFeedbackControlParallelRequest is [%u]", _key_size);
    return handler->key_count();
}

int AgileFeedbackControlParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AgileFeedbackControlParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) < 0) {
        CWARNING_LOG("xbox get_result failed in AgileFeedbackControlParallelRequest");
        return -1;
    }

    agile_feedback::AgileFeedbackControl agile_feedback_control;
    xbox::xbox_result_status_t status = agile_feedback::AgileFeedbackControl::extract(raw_result, 0, &agile_feedback_control);

    if (status == xbox::XBOX_RESULT_OK) {
        for (int i = 0; i < agile_feedback_control.agile_feedback_control_items_size(); ++i) {
            const uint32_t& control_type = agile_feedback_control.agile_feedback_control_items(i).control_type();
            const uint64_t& control_id = agile_feedback_control.agile_feedback_control_items(i).control_id();
            const uint32_t& agile_feedback_bitmap = agile_feedback_control.agile_feedback_control_items(i).agile_feedback_bitmap();
            td.agile_control_typeid2bitmap[std::to_string(control_type) + '_' + std::to_string(control_id)] = agile_feedback_bitmap;
            CDEBUG_LOG("AgileFeedbackControlParallelRequest parsed control_type[%u] control_id[%lu] agile_feedback_bitmap[%u]",
                    control_type, control_id, agile_feedback_bitmap);
        }
    } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
        CDEBUG_LOG("the key was not in agile_feedback_control_table");
    } else {
        CWARNING_LOG("AgileFeedbackControlParallelRequest extracts xbox result failed");
    }
    return 0;
}


int UserEmbOfGraphParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CFATAL_LOG("ctx or user_embedding_pid is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UserEmbOfGraphParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("UserEmbOfGraphParllelRequest handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);

    CHECK_WARNING_RETURN(_q_ctx != NULL);

    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));

    CHECK_STAT_FATAL(upin_ctx != NULL, -1, "upin_cts is null");

    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string key_tag;
    const std::string& bes_user_graph_vec_xbox_tag = PD()->global_params_conf->bes_user_graph_vec_xbox_tag();
    if (bes_user_graph_vec_xbox_tag.length() > 0) {
        key_tag.append("___").append(bes_user_graph_vec_xbox_tag);
    }

    if (g_switches_on(enable_bes_add_devid_for_user_emb_of_graph)) {
        if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            if (aspreq_data.imei_md5[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.imei_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add imei_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key imei_md5 is : %s%s.", 
                        aspreq_data.imei_md5, key_tag.c_str());
                }
            }
            if (aspreq_data.imei[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.imei, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add imei key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key imei is : %s%s.", 
                        aspreq_data.imei, key_tag.c_str());
                }
            }

            if (aspreq_data.oaid_md5[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.oaid_md5, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add oaid_md5 key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key oaid_md5 is : %s%s.", 
                        aspreq_data.oaid_md5, key_tag.c_str());
                }
            }

            if (aspreq_data.oaid[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.oaid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add oaid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key oaid is : %s%s.", 
                        aspreq_data.oaid, key_tag.c_str());
                }
            }

            if (aspreq_data.mob_cuid[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (aspreq_data.idfa[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.idfa, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add idfa key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key idfa is : %s%s.", 
                        aspreq_data.idfa, key_tag.c_str());
                }
            }
            if (aspreq_data.mob_cuid[0] != '\0') {
                if (handler->add_key("%s%s", aspreq_data.mob_cuid, key_tag.c_str()) < 0) {
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest add mob_cuid key error");
                } else {
                    _key_size++;
                    CDEBUG_LOG("UserEmbOfGraphParllelRequest key mob_cuid is : %s%s.", 
                        aspreq_data.mob_cuid, key_tag.c_str());
                }
            }
        }
        if (_key_size < 1) {
            CDEBUG_LOG("xbox UserEmbOfGraphParllelRequest add key failed");
            return -1;
        } else {
            CDEBUG_LOG("xbox UserEmbOfGraphParllelRequest add key_size[%lu]", _key_size);
            return handler->key_count();
        }
    }
    
    uint32_t age_id;
    uint32_t gender_id;
    int pid;
    int cid;
    uint64_t trade_id;
    uint64_t income_id;
    uint64_t stage_id;
    uint64_t asset_id;
    uint64_t educational_level_id;
    uint64_t job_id;
    uint64_t consumption_id;
    uint64_t constellation_id;
    uint32_t os_id;
    uint32_t nettype;
    char* tu;

    std::map<std::string, int> feature_map_int;
    std::map<std::string, uint32_t> feature_map_uint32;
    std::map<std::string, uint64_t> feature_map_uint64;
    std::map<std::string, string> feature_map_string;

    if (td.new_age_id != 0) {
        age_id = td.new_age_id;
    } else {
        age_id = upin_ctx->get_wise_dt_attr_info().age_id; 
    }
    gender_id = upin_ctx->get_wise_dt_attr_info().gender_id;
    pid = aspreq_data.region_idx[0];
    cid = aspreq_data.region_idx[1];
    stage_id = upin_ctx->get_wise_dt_attr_info().stage_id;
    asset_id = upin_ctx->get_wise_dt_attr_info().asset_id;
    educational_level_id = upin_ctx->get_wise_dt_attr_info().educational_level_id;
    job_id = upin_ctx->get_wise_dt_attr_info().job_id;
    income_id = upin_ctx->get_wise_dt_attr_info().income_id;
    consumption_id = upin_ctx->get_wise_dt_attr_info().consumption_id;
    trade_id = upin_ctx->get_wise_dt_attr_info().trade_id;
    os_id = td.aspreq_data.os_id;
    nettype = td.aspreq_data.nettype;
    constellation_id = upin_ctx->get_wise_dt_attr_info().constellation_id;
    tu = td.aspreq_data.chargelog[0].tu;

    feature_map_uint32["age_id"] = age_id;
    feature_map_uint32["gender_id"] = gender_id;
    CDEBUG_LOG("gender_id, [%lu]", gender_id);
    feature_map_uint32["os_id"] = os_id;
    CDEBUG_LOG("os_id, [%lu]", os_id);
    feature_map_uint32["nettype"] = nettype;

    feature_map_int["pid"] = pid;
    feature_map_int["cid"] = cid;

    feature_map_uint64["stage_id"] = stage_id;
    feature_map_uint64["asset_id"] = asset_id;
    feature_map_uint64["educational_level_id"] = educational_level_id;
    feature_map_uint64["job_id"] = job_id;
    feature_map_uint64["income_id"] = income_id;
    feature_map_uint64["consumption_id"] = consumption_id;
    feature_map_uint64["constellation_id"] = constellation_id;
    feature_map_uint64["trade_id"] = trade_id;

    feature_map_string["tu"] = tu;

    bsl::string term_key;
    uint64_t key_sign = 0;
    int status = 0;

    const std::string& bes_user_graph_features = PD()->global_params_conf->bes_user_graph_features();
    int index = 0;
    for (base::StringSplitter s(bes_user_graph_features.c_str(), ','); s; ++s) {
        std::string feature(s.field(), s.length());
        if (feature_map_uint32.find(feature) != feature_map_uint32.end()) {
            if (index == 0) {
                term_key.appendf("%u", feature_map_uint32[feature]);
            } else {
                term_key.appendf("_%u", feature_map_uint32[feature]);
            }
        } else if (feature_map_uint64.find(feature) != feature_map_uint64.end()) {
            if (index == 0) {
                term_key.appendf("%u", feature_map_uint64[feature]);
            } else {
                term_key.appendf("_%u", feature_map_uint64[feature]);
            }
        } else if (feature_map_int.find(feature) != feature_map_int.end()) {
            if (index == 0) {
                term_key.appendf("%u", feature_map_int[feature]);
            } else {
                term_key.appendf("_%u", feature_map_int[feature]);
            }
        } else if (feature_map_string.find(feature) != feature_map_string.end()) {
            if (index == 0) {
                term_key.appendf("%s", feature_map_string[feature]);
            } else {
                term_key.appendf("_%s", feature_map_string[feature]);
            }
        } else {
            --index;
            CWARNING_LOG("get feature failed in UserEmbOfGraphParllelRequest");
        }
        ++index;
    }
    status = handler->add_key("%s", term_key.c_str());

    if (status < 0) {
        CDEBUG_LOG("xbox UserEmbOfGraphParllelRequest add key[%lu], term_key[%s] failed",
                key_sign, term_key.c_str());
    } else {
        CDEBUG_LOG("xbox UserEmbOfGraphParllelRequest add key[%lu], term_key[%s]",
                key_sign, term_key.c_str());
        ++_key_size;
    }

    CDEBUG_LOG("xbox UserEmbOfGraphParllelRequest add key_size[%lu]", _key_size);
    return handler->key_count();
}

int UserEmbOfGraphParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in UserEmbOfGraphParllelRequest");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    CDEBUG_LOG("parse, xbox UserEmbOfGraphParllelRequest add key_size[%lu]", _key_size);
    for (int i = 0; i < _key_size; i++) {
        bes_user::BesUserqRes xbox_user_vec;
        xbox::xbox_result_status_t status = bes_user::BesUserqRes::extract(
                result, i, &xbox_user_vec);

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("UserEmbOfGraphParllelRequest query extract xbox result failed.");
            continue;
        }

//        item_to_item::FeedUserqRes xbox_user_vec;
//        xbox::xbox_result_status_t status = item_to_item::FeedUserqRes::extract(
//                result, i, &xbox_user_vec);
//        CDEBUG_LOG("parse, xbox UserEmbOfGraphParllelRequest status [%lu]", int(status));
//
//        if (status != xbox::XBOX_RESULT_OK) {
//            CDEBUG_LOG("status UserEmbOfGraphParllelRequest query estract xbox result failed.");
//            continue;
//        }

        CDEBUG_LOG("parse, xbox user_vector length [%lu]", xbox_user_vec.user_vector_size());
        CDEBUG_LOG("xbox response[%s]", xbox_user_vec.DebugString().c_str());

        feeduserq_if::FeedUserqRes res_t;
        res_t.set_vec_len(xbox_user_vec.user_vector_size());
        for (uint32_t j = 0; j < (uint32_t) xbox_user_vec.user_vector_size(); j++) {
            feeduserq_if::UserVector* user_vector = res_t.add_user_vector();
            user_vector->set_idx(j);
            user_vector->set_weight(xbox_user_vec.user_vector(j));
            CDEBUG_LOG("user vector[%d]: [%f]", j, xbox_user_vec.user_vector(j));
            CDEBUG_LOG("user vector[%d]: [%f]", j, xbox_user_vec.user_vector(j));
        }

        td._bes_graph_user_vectors.emplace_back(res_t);
        td._is_bes_graph_user_res_valid = true;
        
    }

    return 0;
}


int BoostPvParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int BoostPvParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BoostPvParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CWARNING_LOG("BoostPvParallelRequest failed to add key [%s]", td.aspreq_data.mob_cuid);
            return -1;
        } 

        CDEBUG_LOG("BoostPvParallelRequest successfully added key [%s]", td.aspreq_data.mob_cuid);
        _key_size++;

    } else {
        CDEBUG_LOG("BoostPvParallelRequest doesn't use the empty cuid");
    }

    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int BoostPvParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BoostPvParallelRequest handler is null");
        return -1;
    }

    XboxCenterProcessQueryCtx* xc_ctx =
        dynamic_cast<XboxCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, XboxCenterProcessModule));
    CHECK_STAT_FATAL(xc_ctx != NULL, -1, "XboxCenterProcessQueryCtx is null");

    ThreadData& td = TD(_q_ctx);
    CHECK_STAT_FATAL(td.src_info, -1, "td.src_info is null");

    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) < 0) {
        CWARNING_LOG("xbox get_result failed in BoostPvParallelRequest");
        return -1;
    }

    boost_xbox::BoostPvItem boost_pv_item;
    xbox::xbox_result_status_t status = boost_xbox::BoostPvItem::extract(raw_result, 0, &boost_pv_item);

    if (status == xbox::XBOX_RESULT_OK) {
        // 每个cmatch可以选择任意cmatch的boost_pv_type作为该cmatch的结果，在boost_pv_xbox_valid_cmatch_list中配置想选取的cmatch以实现，用以支持小流量频道借用大流量频道的boost_pv_type计算结果。
        //
        // 从xbox读取多个cmatch2boost_pv_type pair对，再遍历流量级配置boost_pv_xbox_valid_cmatch_list，返回该list中第一个命中cmatch2boost_pv_type的cmatch所对应的boost_pv_type.
        // Eg: cmatch2boost_pv_type = {669: 1, 545: 2}, boost_pv_xbox_valid_cmatch_list = "719,545"。由于719无法命中cmatch2boost_pv_type，返回545对应的boost_pv_type[2]。
        std::unordered_map<uint32, uint32> cmatch2boost_pv_type;
        for (size_t i = 0; i < boost_pv_item.cmatch2boost_pv_types_size(); ++i) {
            cmatch2boost_pv_type[boost_pv_item.cmatch2boost_pv_types(i).cmatch()] = boost_pv_item.cmatch2boost_pv_types(i).boost_pv_type();
        }

        vector<uint32_t> valid_cmatches;
        parse_string_into_int_vector(td.src_info->src_params().boost_pv_xbox_valid_cmatch_list(), valid_cmatches);
        for (const auto& valid_cmatch: valid_cmatches) {
            if (cmatch2boost_pv_type.count(valid_cmatch)) {
                xc_ctx->boost_pv_type_from_xbox = feed::BoostPvType(cmatch2boost_pv_type[valid_cmatch]);
                CDEBUG_LOG("BoostPvParallelRequest parsed boost_pv_type[%u] at cmatch[%u]", 
                        cmatch2boost_pv_type[valid_cmatch], valid_cmatch);
                break;
            }
        }
    } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
        CDEBUG_LOG("the key was not in BoostPvParallelRequest");
    } else {
        CWARNING_LOG("BoostPvParallelRequest extracts xbox result failed");
    }
    return 0;
}

int AcgCreditScoreParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int AcgCreditScoreParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AcgCreditScoreParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CWARNING_LOG("AcgCreditScoreParallelRequest failed to add key [%s]", td.aspreq_data.mob_cuid);
            return -1;
        } 

        CDEBUG_LOG("AcgCreditScoreParallelRequest successfully added key [%s]", td.aspreq_data.mob_cuid);
        _key_size++;

    } else {
        CDEBUG_LOG("AcgCreditScoreParallelRequest doesn't use the empty cuid");
    }

    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int AcgCreditScoreParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AcgCreditScoreParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) < 0) {
        CWARNING_LOG("xbox get_result failed in AcgCreditScoreParallelRequest");
        return -1;
    }

    CreditAcgFeature score_item;
    xbox::xbox_result_status_t status = CreditAcgFeature::extract(raw_result, 0, &score_item);

    if (status == xbox::XBOX_RESULT_OK) {

        td.acg_person_credit = score_item.person_credit();
        td.acg_job_stable = score_item.job_stable();
        td.acg_high_consumer = score_item.high_consumer();
        td.acg_bx_score_13 = score_item.bx_score_13();
        td.acg_bx_score_10 = score_item.bx_score_10();
        td.acg_wx_model_694 = score_item.wx_model_694();
        td.acg_newuser = score_item.newuser();
        td.acg_za_fraud = score_item.za_fraud();
        td.acg_jiexin_score = score_item.jiexin_score();
        // set field from xbox 
        CDEBUG_LOG("AcgCreditScoreParallelRequest parsed "\
            "person_credit:%u job_stable:%u high_consumer:%u bx_score_13:%u bx_score_10:%u "\
            "wx_model_694:%u newuser:%u za_fraud:%u jiexin_score:%u",
            td.acg_person_credit, td.acg_job_stable, td.acg_high_consumer, td.acg_bx_score_13, td.acg_bx_score_10,
            td.acg_wx_model_694, td.acg_newuser, td.acg_za_fraud, td.acg_jiexin_score);
    } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
        CDEBUG_LOG("the key was not in AcgCreditScoreParallelRequest");
    } else {
        CWARNING_LOG("AcgCreditScoreParallelRequest extracts xbox result failed");
    }
    return 0;
}


int AssistqUnionModelParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;

    ThreadData& td = TD(_q_ctx);
    if (g_switches_on(enable_req_load_assitq_model_conf)) {
        CDEBUG_LOG("skip AssistqUnionModelParallelRequest, need_request[%zu], all_xbox_model[%zu]", 
            td.need_request_xbox_models.size(), td.xbox_model_configs.size()); 
    } else if (g_switches_on(fix_assitq_union_model_conf)) {
        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE && \
            assistq_type < PD()->global_params_conf->assistq_num(); ++assistq_type) {
            
            auto result_ptr = NewAssistQUnionModelDict::seek(assistq_type);
            if (result_ptr != NULL && result_ptr->models_size() > 0) {
                for (size_t i = 0; i < result_ptr->models_size(); ++i) {
                    auto model = result_ptr->models(i);
                    AssistQUnionModelInfo model_info = AssistQUnionModelInfo(assistq_type, model.model_id());
                    td.xbox_model_configs[model_info] = model.is_used();
                    if (model.is_used() == 1) {
                        td.need_request_xbox_models.emplace_back(model_info);
                    }
                    CDEBUG_LOG("AssistqUnionModelParallelRequest set_data assistq_type[%u] modelid[%d] is_used[%u]", 
                        assistq_type, model.model_id(), model.is_used());
                }
            }
        }
    } else {
        // for_each dict get all_modelids 
        for (auto &item : AssistQUnionModelDict::ins()) { 
            AssistQUnionModelInfo model_info = AssistQUnionModelInfo(item.assistq_type(), item.model_id());
            td.xbox_model_configs[model_info] = item.is_used();
            if (item.is_used() == 1) {
                td.need_request_xbox_models.emplace_back(model_info);
            }
            CDEBUG_LOG("AssistqUnionModelParallelRequest set_data assistq_type[%u] modelid[%d] is_used[%u]", 
                item.assistq_type(), item.model_id(), item.is_used());
        }
    }
    CDEBUG_LOG("AssistqUnionModelParallelRequest set_data need_request[%zu], all_xbox_model[%zu]", 
        td.need_request_xbox_models.size(), td.xbox_model_configs.size());

    return 0;
}


int AssistqUnionModelParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AssistqUnionModelParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    // add cuid_assistqtype_modelid
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        for (auto &model_info : td.need_request_xbox_models) {
            int status = handler->add_key("%s_%u_%d", td.aspreq_data.mob_cuid, 
                                          model_info.assistq_type, model_info.model_id);
            if (status < 0) {
                CWARNING_LOG("AssistqUnionModelParallelRequest failed to add cuid key [%s_%s]", 
                    td.aspreq_data.mob_cuid, model_info.info_to_string().c_str());
            } else {
                _cuid_keys.emplace_back(model_info);
                _key_size++;
                CDEBUG_LOG("AssistqUnionModelParallelRequest successfully add cuid key [%s_%s]", 
                    td.aspreq_data.mob_cuid, model_info.info_to_string().c_str());
            }
        }
    } else {
        CDEBUG_LOG("AssistqUnionModelParallelRequest doesn't use the empty cuid");
    }

    // add assistqtype_modelid
    for (auto &model_info : td.need_request_xbox_models) {
        int status = handler->add_key("%u_%d", model_info.assistq_type, model_info.model_id);
        if (status < 0) {
            CWARNING_LOG("AssistqUnionModelParallelRequest failed to add modelid key [%s]", 
                model_info.info_to_string().c_str());
        } else {
            _modelid_keys.emplace_back(model_info);
            _key_size++;
            CDEBUG_LOG("AssistqUnionModelParallelRequest successfully add modelid key [%s]", 
                model_info.info_to_string().c_str());
        }
    }

    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}


int AssistqUnionModelParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AssistqUnionModelParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) < 0) {
        CWARNING_LOG("xbox get_result failed in AssistqUnionModelParallelRequest");
        return -1;
    }

    int error_keycnt = 0;
    int key_idx = 0;
    AssistUnionModelQ model_qvalue;

    // parse cuid dim qvalue
    for (size_t idx = 0; idx < _cuid_keys.size(); idx++) {
        xbox::xbox_result_status_t status = AssistUnionModelQ::extract(raw_result, key_idx, &model_qvalue);
        if (status == xbox::XBOX_RESULT_OK) {
            float q_value = model_qvalue.q_value();
            td.xbox_qvalue_by_cuid[_cuid_keys[idx]] = q_value;
            CDEBUG_LOG("AssistqUnionModelParallelRequest parse %s:%.3f", 
                _cuid_keys[idx].info_to_string().c_str(), q_value);
        } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
            CDEBUG_LOG("the key was not in AssistqUnionModelParallelRequest");
        } else {
            error_keycnt += 1;
        }
        key_idx += 1;
    }

    // parse modelid dim qvalue
    for (size_t idx = 0; idx < _modelid_keys.size(); idx++) {
        xbox::xbox_result_status_t status = AssistUnionModelQ::extract(raw_result, key_idx, &model_qvalue);
        if (status == xbox::XBOX_RESULT_OK) {
            float q_value = model_qvalue.q_value();
            td.xbox_qvalue_by_modelid[_modelid_keys[idx]] = q_value;
            CDEBUG_LOG("AssistqUnionModelParallelRequest parse %s:%.3f", 
                _modelid_keys[idx].info_to_string().c_str(), q_value);
        } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
            CDEBUG_LOG("the key was not in AssistqUnionModelParallelRequest");
        } else {
            error_keycnt += 1;
        }
        key_idx += 1;
    }
    if (error_keycnt > 0) {
        CWARNING_LOG("AssistqUnionModelParallelRequest extracts xbox result failed error_keycnt[%d]", error_keycnt);
    }

    return 0;
}


int GameCrowdParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}


int GameCrowdParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("GameCrowdParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            CWARNING_LOG("GameCrowdParallelRequest failed to add key [%s]", td.aspreq_data.mob_cuid);
            return -1;
        }

        CDEBUG_LOG("GameCrowdParallelRequest successfully added key [%s]", td.aspreq_data.mob_cuid);
        _key_size++;

    } else {
        CDEBUG_LOG("GameCrowdParallelRequest doesn't use the empty cuid");
    }

    if (_key_size < 1) {
        return -1;
    }

    return handler->key_count();
}

int GameCrowdParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("GameCrowdParallelRequest handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);

    xbox::RawResultSet raw_result;
    if (handler->get_result(&raw_result) < 0) {
        CWARNING_LOG("xbox get_result failed in GameCrowdParallelRequest");
        return -1;
    }

    GameCrowdItem score_item;
    xbox::xbox_result_status_t status = GameCrowdItem::extract(raw_result, 0, &score_item);

    if (status == xbox::XBOX_RESULT_OK) {
        td.game_crowd_id = score_item.game_crowd_id();
        CDEBUG_LOG("GameCrowdParallelRequest parsed game_crowd_id:%u", td.game_crowd_id);
    } else if (status == xbox::XBOX_RESULT_NOT_FOUND) {
        CDEBUG_LOG("the key was not in GameCrowdParallelRequest");
    } else {
        CWARNING_LOG("GameCrowdParallelRequest extracts xbox result failed");
    }
    return 0;
}

int EplayIdeaid30daysParllelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int EplayIdeaid30daysParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("EplayIdeaid30daysParllelRequest handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::string cuid = aspreq_data.mob_cuid;
    uint32_t cmatch = aspreq_data.cmatch[0];

    if (!cuid.empty()) {
        if (handler->add_key("%s|%u", cuid.c_str(), cmatch) >= 0) {
            _key_size++;
            CDEBUG_LOG("add last30days_eplay xbox key. cuid [%s] cmatch [%u]", cuid.c_str(), cmatch);
        } else {
            CWARNING_LOG("Fail to add last30days_eplay xbox key. cuid [%s] cmatch [%u]", cuid.c_str(), cmatch);
        }
    } else {
        CDEBUG_LOG("Fail to add last30days_eplay xbox key, cuid is empty. cuid [%s]", cuid.c_str());
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}


int EplayIdeaid30daysParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("EplayIdeaid30daysParllelRequest parse_response handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t request_idx = 0;

    EplayIdeaid30days last30days_eplay_ideaid;
    const uint32_t max_last30days_eplay_num = PD()->global_params_conf->max_last30days_eplay_num();
    if (request_idx < _key_size) {
        xbox::xbox_result_status_t status = EplayIdeaid30days::extract(result, request_idx, &last30days_eplay_ideaid);
        if (status == xbox::XBOX_RESULT_OK) {
            uint32_t min_ideaid_num = std::min(max_last30days_eplay_num, (uint32_t)last30days_eplay_ideaid.ideaid_list_30days_size());
            for(int i = 0; i < min_ideaid_num; i++) {
                td.eplay_30days_ideaid.emplace_back(last30days_eplay_ideaid.ideaid_list_30days(i));
            }
            CDEBUG_LOG("last 30 days eplay xbox result, length [%lu], plan to set into td eplay_30days_ideaid length [%u], finally length [%lu]",
                    last30days_eplay_ideaid.ideaid_list_30days_size(), min_ideaid_num, td.eplay_30days_ideaid.size());
            CDEBUG_LOG("last 30 days eplay, max length in conf [%u], current 30days eplay length [%u], finally length [%lu]", 
                max_last30days_eplay_num, last30days_eplay_ideaid.ideaid_list_30days_size(), td.eplay_30days_ideaid.size());
        }
    }
    CDEBUG_LOG("add eplay_30days_ideaid_len__e30days_ideaid_num monitor: [%u]", td.eplay_30days_ideaid.size());
    ubmonitor::monitor_record_general_value(_q_ctx, td.eplay_30days_ideaid.size() * 1.0, "e30days_ideaid_num", "eplay_30days_ideaid_len");
    
    return 0;
}

} // namesapce xbox center

float decay(float value, uint32_t timestamp, float decay_coef) {
    uint32_t cur_timestamp = 0;
    if (g_switches_on(set_bda_nodiff_dtime)) {
        cur_timestamp = 1593575317; // 测试固定时间避免结果不一致
    } else {
        cur_timestamp = std::time(0);
    }

    uint32_t second_delta = cur_timestamp - timestamp;
    return value * std::exp(std::log(0.5) * second_delta / (decay_coef + 1e-6));
}


float get_median(std::vector<float>& a) {
    if (a.empty()) {
        return 0.0;
    }

    std::sort(a.begin(), a.end());
    return a[a.size() / 2];
}


int get_merged_intention(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    float K_UMS_ATTENTION_VIDEO_CATEGORY = 0.0; // 修正attention_video的权重，由于其数量级较大，暂设置其系数为0
    float K_AD = 20;
    float K_SHOW_MEDIAN = 3; // 加重对低点击低展现的惩罚
    // float K_INTENSE_QUERY = 0.7;

    // 把所有类别的相同实体放在一个key下，后面merge用
    std::map<std::string, std::vector<UserIntentionItem>> intention2records;

    // 所有ums的clicks和shows，用于计算其中位数
    std::vector<float> ums_clicks;
    std::vector<float> ums_shows;
    
    for (int ad_idx = 0; ad_idx < td.user_intention_ad_list.size(); ad_idx++) {
        UserIntentionItem from_intention = td.user_intention_ad_list[ad_idx];
        intention2records[from_intention.entity].push_back(from_intention);
    }

    for (int query_idx = 0; query_idx < td.user_intention_query_list.size(); query_idx++) {
        UserIntentionItem from_intention = td.user_intention_query_list[query_idx];
        intention2records[from_intention.entity].push_back(from_intention);
    }

    float click_median = get_median(ums_clicks);
    float show_median = get_median(ums_shows);

    CDEBUG_LOG("getting user intention merged list: click_median [%f] show_median [%f]", click_median, show_median);

    CDEBUG_LOG("start to merge user intention of all types, number of entities: [%u]", intention2records.size());
    for (std::map<std::string, std::vector<UserIntentionItem>>::iterator it = intention2records.begin(); it != intention2records.end(); ++it) {
        bool has_ums = false; 
        bool has_ad = false;
        bool has_query = false;

        float score = 0;
        float max_ums_weight = 0;
        float weight_sum = 0;
        uint32_t max_click_timestamp = 0;
        uint32_t max_show_timestamp = 0;

        std::vector<float> weights;
        std::vector<float> ctrs;

        std::string entity = it->first;
        std::vector<UserIntentionItem> intention_list = it->second;

        float click_sum = 0.0;
        float show_sum = 0.0;
        float conv_sum = 0.0;

        for (std::vector<UserIntentionItem>::iterator iit = intention_list.begin(); iit != intention_list.end(); ++iit) {

            user_intention_type type = iit->type;

            float cur_weight = 0.0;
            float cur_ctr = 0.0;

            click_sum += iit->click;
            show_sum += iit->show + (type == UIT_QUERY) * iit->click; // 算show_sum时，认为query的show=click，防止最终的click_sum高过show_sum
            conv_sum += iit->conv;

            max_click_timestamp = std::max(max_click_timestamp, iit->click_timestamp);
            max_show_timestamp = std::max(max_show_timestamp, iit->show_timestamp);

            // ========================= Getting weights and ctrs starts ========================= 
            if (type == UIT_UMS_SECONDARY_CATEGORY || type == UIT_UMS_VIDEO_SUB_CATEGORY || type == UIT_UMS_ATTENTION_VIDEO) {
                has_ums = true;

                if (type == UIT_UMS_SECONDARY_CATEGORY || type == UIT_UMS_VIDEO_SUB_CATEGORY) {
                    cur_weight = 1 + std::log1p(iit->click);
                    cur_ctr = std::log(1 + iit->click + click_median) / std::log(1 + 1e-6 + iit->show + K_SHOW_MEDIAN * show_median);
                }

                else if (type == UIT_UMS_ATTENTION_VIDEO) {
                    cur_weight = 1 + std::log1p(iit->click) + K_UMS_ATTENTION_VIDEO_CATEGORY * click_median;
                    cur_ctr = std::log(1 + iit->click + click_median) / std::log(1 + 1e-6 + iit->show + K_SHOW_MEDIAN * show_median);
                }

                max_ums_weight = std::max(max_ums_weight, cur_weight);

                weights.push_back(cur_weight);
                weight_sum += cur_weight;

                ctrs.push_back(cur_ctr);
            }

            else if (type == UIT_AD) {
                has_ad = true;

                cur_weight = K_AD * max_ums_weight;
                cur_ctr = std::log1p(iit->click) / std::log(1 + 1e-6 + iit->show);
                
                weights.push_back(cur_weight);
                weight_sum += cur_weight;

                ctrs.push_back(cur_ctr);
            }

            else if (type == UIT_QUERY) {
                has_query = true;
                cur_weight = std::log1p(iit->click);
                cur_ctr = 1;

                // 如果用户只搜过该实体且次数不多，则认为该搜索是信息获取而不是其意图
                if (!has_ums && !has_ad && iit->click < 5) {
                        cur_weight = 0.0;
                }

                /*
                else {
                    cur_ctr *= K_INTENSE_QUERY * std::log10(1 + iit->click);
                }*/

                weights.push_back(cur_weight);
                weight_sum += cur_weight;

                ctrs.push_back(cur_ctr);
            }

            // ------------------------- Getting weights and ctrs ends ------------------------- 
        }

        std::string debug_string;
        for (uint32_t idx = 0; idx < weights.size() && idx < ctrs.size() && idx < intention_list.size(); idx++) {
            score += weights[idx] / (weight_sum + 1e-6) * ctrs[idx];
            debug_string += std::to_string(intention_list[idx].type) + " " + std::to_string(intention_list[idx].click) + " " + std::to_string(intention_list[idx].show) + " " + std::to_string(weights[idx]) + " " + std::to_string(ctrs[idx]) + "  ##  ";
        }
        score *= std::log10(1 + has_ums + has_ad + has_query);
        
        UserIntentionItem user_intention_merged_item;
        user_intention_merged_item.entity = entity;
        user_intention_merged_item.type = UIT_MERGE;
        user_intention_merged_item.conv = conv_sum;
        user_intention_merged_item.click = click_sum;
        user_intention_merged_item.show = show_sum;
        user_intention_merged_item.click_timestamp = max_click_timestamp;
        user_intention_merged_item.show_timestamp = max_show_timestamp;
        user_intention_merged_item.score = score;

        td.user_intention_merged_list.push_back(user_intention_merged_item);
        CDEBUG_LOG("add user intention merged: entity [%s] type [%u] conv [%f] click [%f] show [%f] click_timestamp [%u] show_timestamp [%u] score [%f] debug_string [%s]", 
                user_intention_merged_item.entity.c_str(), user_intention_merged_item.type, 
                user_intention_merged_item.conv, user_intention_merged_item.click, user_intention_merged_item.show, 
                user_intention_merged_item.click_timestamp, user_intention_merged_item.show_timestamp, 
                user_intention_merged_item.score, debug_string.c_str());
    }

    std::sort(td.user_intention_merged_list.begin(), td.user_intention_merged_list.end());
    CDEBUG_LOG("getting the user intention merged list finished: [%u] items were added", td.user_intention_merged_list.size());

    return 0;
}

}
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
