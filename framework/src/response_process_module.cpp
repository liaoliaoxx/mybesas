/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reservindex **************************************************************************/



/**
 * @file src/response_process_module.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/04 21:30:57
 * @brief
 *
 **/

#include "el_string.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "feedas_user_xbox_center_module.h"
#include "feedas_adv_data.h"
#include "common_data_struct.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "asp_display.pb.h"
#include "feedas-proto/asp_cmd_def.h"
#include "utility.h"
#include "pb_to_json.h"
#include "feedas_dict.h"
#include "response_process_module.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "kaiwu_process_module.h"
#include "litekaiwu_process_module.h"
#include "ums_process_module.h"
#include "adrest_process_module.h"
#include "uas_process_module.h"
#include "feedproxy_process_module.h"
#include "strategy_process_module.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "pat_module.h"
#include "post_process_module.h"
#include "unionid_process_module.h"
#include "redis_cluster_process_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "tiptop_feed_adv.pb.h"
#include "feedas_debugpf_api.h"
#if GOOGLE_PROTOBUF_VERSION < 3018000
#include "b2log/b2log.h"
#endif
#include "tianlu_interface.pb.h"
#include "feedas_fengsui.h"
#include "user_embedding_process_module.h"
#include <boost/algorithm/string.hpp>
#include "usercenter_process_module.h"
#include "redis_process_module.h"
//#include "feedas_realtime_asplog.pb.h"
#include "session_user_id_to_ads_id_dict.pb.h"
#include "app_sid_for_ads_id_dict.pb.h"
#include "tianlu_show.pb.h"
#include "predictor_gst.h"
#include "enc_util/karea_util.h"
#include <cstdlib>
#include "baidu/rpc/channel.h"
#include <baidu/rpc/nshead_message.h>
#include <xbuiltin/DictV2.h>
#include "xboxcenter_process_module.h"
#include "intentservice_process_module.h"
#include "litesearch_redis_adv_info.pb.h"
#include "litesearch_nores_redis_adv_info.pb.h"
#include "litesearch_redis_process_module.h"
#include "cache_redis_client_manager.h"
#include "ad_unitid_to_article_info_dict.pb.h"
#include "intentservice_process_module.h"
#include "zc_bjh_article_timeliness_dict.pb.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "getui_applist_dict.pb.h"
#include "feedas_mri_trace.h"
#include "mri/trace.h"
#include "rtaserver_process_module.h"
#include "feed_rta_read_module.h"
#include "base/string_printf.h"
#include "bes_rtprofile_expand.pb.h"
#include "price.h"
#include "bes_req_dump.pb.h"
#include "bes_near_line_pblog.pb.h"
#include <math.h>
#include <baidu/rpc/policy/gzip_compress.h>
#include <limits>
#include "parallel_strategy_plugin_manager.h"
#include <base/base64.h>
#include "sonar.h"
#include "sonar_upload.pb.h"
#include "besas_upload.pb.h"
#include "b2log.h"
#include "b2log_task_dispatcher.h"
#include "nearline_process_module.h"
#include "nl_redis_writer.h"
#include "bes/nl/handler.h"
#include "bes/nl/manager.h"
#include "bes/nl/nearline_storage.pb.h"

DECLARE_bool(enable_dispatcher_pblog);

namespace bes::proxy {
class ProcessData;
b2log::Log* global_b2logger();
im::task_dispatcher::B2logTaskDispatcher* global_b2log_dispatcher();
}

namespace feed {
namespace feedas {
MODULE_REGISTER(ResponseProcessModule);
typedef adv_list_t::iterator iterator;

const uint32_t MAX_NOTICE_LOG_ADV_FIELD_MAP_SIZE = 20;
const uint32_t MAX_FEED_UMS_ITEM_NUM = 10;
const uint32_t MAX_FEED_UMS_TERM_LEN = 1024;
static const uint32_t REALTIME_APP_IAD_ID_POS_SHIFT = 6;
static const uint64_t REALTIME_APP_IAD_ID_POS_MASK = 0x3F;
static const uint32_t MAX_OCCASION_SIZE = 200;
static const uint32_t MAX_ASPLOG_USER_APP_NUM = 10; //upin applist 存入视图的app个数
static const uint32_t Q_FACTOR = 1000000;
static const uint64_t LONG_Q_FACTOR = 1000000000000;
static const int METAINFO_JSON_SIZE = 1024 * 8;
const static uint32_t BUSINESS_BIT = 0x40;
const uint32_t REDIS_KEY_TTL = 3600;
const uint32_t REDIS_ADV_TRUNCATE_NUM = 160;

const uint32_t MAX_READ_VID_LIST_NUM = 10;
const uint32_t SIMNS_FACTOR = 10;
const uint32_t MAX_APPLIST_LFREQ_NUM = 5;

static const uint32_t PHONE_MANUFACTURER_CMATCH = 713;
static const uint32_t SIMULATION_QUERY_MAX_SIZE = 40;
static const uint32_t MAX_IAD_EX_SIMU_SIZE = 2;

const uint32_t MAX_GETUI_APP_NUM = 8;
const uint32_t MAX_GETUI_APP_LEN = 50;
char GETUI_APPLIST_DICT[] = "getui_applist_dict";
char ACTIVE_UNIT_HANDLE_OBID_DICT[] = "active_unit_handle_obid_dict";
char CMATCH_BIDCHARGE_SAMPLE_RATIO_DICT[] = "cmatch_bidcharge_sample_ratio_dict";
extern char EPLAY_BLACKLIST_DICT[];
char ANTOU_DEEP_UNIT_DICT[] = "antou_deep_unit_dict";

char COMMENT_USER_WHITELIST_DICT[] = "comment_user_whitelist_dict";
char COMMENT_TRADE_BLACKLIST_DICT[] = "comment_trade_blacklist_dict";
char COMMENT_USER_BLACKLIST_DICT[] = "comment_user_blacklist_dict";
char DCAPRODUCTID_PRINTBLACKLIST_DICT[] = "dcaproductid_printblacklist_dict";

const uint32_t IDM_ID_TYPE_CAID = 5;
const uint32_t AGILE_FEEDBACK_BITMAP_MAX = 1; // 未来可能会变

auto feedas_pv_cnt = new FeedEmetric<bvar::Adder<uint64_t>>("besas_pv_cnt", {"torchi_idx", "cmatch", "appsid"});
auto feedas_epv_cnt = new FeedEmetric<bvar::Adder<uint64_t>>("besas_epv_cnt", {"torchi_idx", "cmatch", "appsid"});
auto feedas_res_cnt = new FeedEmetric<bvar::Adder<uint64_t>>("besas_res_cnt", {"torchi_idx", "cmatch", "appsid"});
auto feedproxy_res_cnt = new FeedEmetric<bvar::Adder<uint64_t>>("besproxy_res_cnt", {"torchi_idx", "cmatch", "appsid"});

bool interest_sort_by_id(const interest_t& interest1, const interest_t& interest2) {
    return interest1.id < interest2.id;
}

int gen_winq_bucket(int x){
    int res = 0;
    int tmp_res1 = int(WINQ_ADCPM_LOW_BOUND * WINQ_CPM_TAC / 1000.0 / WINQ_ADCPM_BIN_INTERVAL1) - 1;
    int tmp_res2 = int(WINQ_ADCPM_LOW_BOUND * WINQ_CPM_TAC / 1000.0 / WINQ_ADCPM_BIN_INTERVAL2) - 1;

    if (x < WINQ_ADCPM_LOW_BOUND){
        res =  int(x * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL1);
    } else if ( x < WINQ_ADCPM_MID_BOUND){
        res = tmp_res1 + int(x * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL2) - tmp_res2;
    } else if ( x < WINQ_ADCPM_HIGH_BOUND){
        res = tmp_res1 + int(WINQ_ADCPM_MID_BOUND * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL2) - tmp_res2;
    } else {
        res = WINQ_CPM_FEATURE_BUCKET_NUMS - 1;
    }
    return res;
}

void ResponseProcessModule::get_bidword_size_of_multiSources(
    im::remix::QueryContext* q_ctx,
    const conf::SrcConfig* src_config,
    uint32_t& cur_num_of_intent_query_bidword,
    uint32_t& cur_num_of_intent_title_bidword, 
    uint32_t& cur_num_of_bidword_from_goldengate) {

    ThreadData& td = TD(q_ctx);

    double conf_intent_query_bidword_ratio = src_config->intent_bidword_ratio();
    double conf_intent_bidword_ratio = src_config->intent_intentservice_bidword_ratio();
    conf_intent_query_bidword_ratio = conf_intent_query_bidword_ratio <= 1.0 ? conf_intent_query_bidword_ratio : 1.0;
    conf_intent_bidword_ratio = conf_intent_bidword_ratio <= 1.0 ? conf_intent_bidword_ratio : 1.0;

    uint32_t conf_max_num = src_config->max_num_of_bidword();
    uint32_t num_of_intent_query_bidword = td.user_query_bidword_list.size(); 
    uint32_t num_of_intent_title_bidword = td.user_title_bidword_list.size(); 
    uint32_t num_of_bidword_from_goldengate = td.query_list.size(); 

    cur_num_of_intent_query_bidword = num_of_intent_query_bidword;
    cur_num_of_intent_title_bidword = num_of_intent_title_bidword;
    cur_num_of_bidword_from_goldengate = num_of_bidword_from_goldengate;


    CDEBUG_LOG("responseprocess, intent_query_bidword_ratio [%f], intent_bidword_ratio [%f], max_num_of_bidword [%u]",
                                                    conf_intent_query_bidword_ratio, conf_intent_bidword_ratio, conf_max_num);

    CDEBUG_LOG("responseprocess, intent_query_bidword_num [%u], intent_title_bidword_num [%u], goldengate_bidword_num [%u], max_num_of_bidword [%u]",
                        cur_num_of_intent_query_bidword, cur_num_of_intent_title_bidword, cur_num_of_bidword_from_goldengate, conf_max_num);


    if (num_of_intent_query_bidword + num_of_intent_title_bidword + num_of_bidword_from_goldengate >= conf_max_num) {
        uint32_t truncated_num_of_intent_query_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio * conf_intent_query_bidword_ratio);
        cur_num_of_intent_query_bidword = 
            truncated_num_of_intent_query_bidword > num_of_intent_query_bidword ? num_of_intent_query_bidword : truncated_num_of_intent_query_bidword;

        uint32_t truncated_num_of_intent_title_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio - cur_num_of_intent_query_bidword);
        cur_num_of_intent_title_bidword = 
            truncated_num_of_intent_title_bidword > num_of_intent_title_bidword ? num_of_intent_title_bidword : truncated_num_of_intent_title_bidword;

        uint32_t truncated_num_of_bidword_from_goldengate = (uint32_t)(conf_max_num - cur_num_of_intent_query_bidword - cur_num_of_intent_title_bidword);
        cur_num_of_bidword_from_goldengate = 
            truncated_num_of_bidword_from_goldengate > num_of_bidword_from_goldengate ? num_of_bidword_from_goldengate : truncated_num_of_bidword_from_goldengate;
    }

}

int ResponseProcessModule::add_video_notice_log_response(
        im::remix::QueryContext* ctx) {

    ThreadData& td = TD(ctx);

    float pvr_vertical_video = 0;
    float pvr = 0;
    float final_num_vertical  = 0;
    float final_num = 0;
    float final_all = 0;

    adv_list_t& advlist = td.src_adv_res.src_info[0].src_advlist;
    for (iterator iter = advlist.begin(); iter != advlist.end(); iter++) {
        advt_data_t* adv = *iter;
        if (is_video_mtid(adv->mt_id)) {
            if (is_vertical_video_mt(adv->mt_id)) {
                pvr_vertical_video = 1;
                final_num_vertical += 1;
            }
            pvr = 1;
            final_num += 1;
        }
        final_all += 1;
    }
    
    ubmonitor::monitor_record_general_value(ctx, pvr, "pvr", "video_funnnel_info");
    ubmonitor::monitor_record_general_value(ctx, pvr_vertical_video, "pvr_vertical_video", "video_funnnel_info");
    ubmonitor::monitor_record_general_value(ctx, final_all, "final_all", "video_funnnel_info");
    ubmonitor::monitor_record_general_value(ctx, final_num, "final_num", "video_funnnel_info");
    ubmonitor::monitor_record_general_value(ctx, final_num_vertical, "final_num_vertical", "video_funnnel_info");
    
    CDEBUG_LOG("video_funnel_info notice final_log %f|%f|%f|%f|%f",
            pvr, pvr_vertical_video, final_all, final_num, final_num_vertical);

    return 0;
}

im::remix::remix_ret_t ResponseProcessModule::post_processing(im::remix::Environment* env,
        im::remix::QueryContext* ctx) {
    CHECK_WARNING_RETURN_REMIX(env && ctx);

    ThreadData& td = TD(ctx);
    im::mri::Timer mri_timer;
    mri_timer.begin();
    CDEBUG_LOG("run post_processing in response module");
    if (!FLAGS_new_nl_platform 
            && FLAGS_nl_post_processing 
            && g_switches_on(nl_post_processing)) { //聚合推荐,流量压缩一期
        uint64_t f = 1;
        uint64_t need_str_type = (f << bes::nearline::StraType::NEARLINE_FLOW_COMPRESSION)
            + (f << bes::nearline::StraType::STRA_SIMILAR_POPULATION);
        if (FLAGS_eyeserver_req && g_switches_on(eyeserver_req)) { //实验增加STRA_EYESERVER
            need_str_type += (f << bes::nearline::StraType::STRA_EYESERVER);
            CDEBUG_LOG("[nl_cache_post] add eyeserver sta_type:%u", bes::nearline::StraType::STRA_EYESERVER);
        }
        nl_write_advs_to_redis_post(ctx, need_str_type);
    }
    if (g_switches_on(add_rm_bad_key)){
       rm_redis_bad_key(ctx); 
    }
    if (g_switches_on(fix_qimao_cache)){
        cache_advs_to_redis(ctx);
    }
    if (g_switches_on(autobid_strategy)) {
        autobid_set_redis(ctx);
    }
    if (g_switches_on(enable_one_click_lift)) {
        one_click_lift_update_redis(ctx);
    }

    if (td.pcache_info.update_predictor_cache_redis) {
        CDEBUG_LOG("clear_predictor_cache_useless_message_field");
        clear_predictor_cache_useless_message_field(ctx);
    }

    BEGIN_FUNC_TIME_TRACKER(ctx, "response_record_all_monitor_item");
    record_all_monitor_item(ctx);
    END_FUNC_TIME_TRACKER(ctx, "response_record_all_monitor_item");

    if (g_switches_on(simulation_pblog)) {
        record_simulation_pblog(ctx);
    }

    if (g_switches_on(autobid_cache_bidcharge)) {
        autobid_set_bidcharge_redis(ctx);
    }

    if (g_switches_on(auto_diagnose_pblog)) {
        record_auto_diagnose_pblog(ctx);
    }

    if (g_switches_on(enable_bes_req_dump)) {
        record_bes_req_dump_pblog(ctx);
    }

    //attention:This switch is only tured on in bes_near_line_cal exps!
    if (g_switches_on(enable_bes_near_line_pblog)) {
        record_bes_near_line_pblog(ctx);
    }

    if (g_switches_on(enable_as_sort_advlist_pblog)) {
        record_as_sort_advlist_pblog(ctx);
    }

    if (g_switches_on(enable_ocpc_bid_and_coe_monitor)) {
        ocpc_bid_and_coe_monitor(ctx);
    }

    if (g_switches_on(add_rrate_monitor)) {
        response_rrate_monitor(ctx);
    }

    shows_indicators_monitor(ctx);
    
    if (g_switches_on(enable_ecom_monitor)) {
        record_ecom_monitor_log(ctx);
    }

    if (g_switches_on(fix_mri_v1)) {
        if (td.aspreq_data.mri_trace_tag >= 0 && (td.aspreq_data.mri_trace_tag & BUSINESS_BIT)) {
            if (FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
                //鹰眼平台的打点，在这里统一记录
                if (!g_switches_on(trace_mri_with_tag_id)) {
                    record_feedas_mri_funnel_log(ctx);
                } else {
                    record_feedas_mri_funnel_log_new(ctx);
                }
            }
        } 
    }
    if (TD(ctx).aspreq_data.need_funnel_info) {
        record_feedas_funnel_info(ctx);
        if (!g_switches_on(fix_mri_v1)) {
            if (FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
                //鹰眼平台的打点，在这里统一记录
                if (!g_switches_on(trace_mri_with_tag_id)) {
                    record_feedas_mri_funnel_log(ctx);
                } else {
                    record_feedas_mri_funnel_log_new(ctx);
                }
            }
        }
    }

    if (!g_switches_on(write_notice_log_move)) {
        write_notice_log(ctx);
        CDEBUG_LOG("record notice log succ");
    }
    collect_fengsui_info_after_process(env, ctx);

    int src_id = td.aspreq_data.src_id[0];

    if (FLAGS_enable_redis && g_switches_on(enable_redis)) {

        if (g_switches_on(cache_info_split) && td.filter_q_cache_need_update) {
            if (filter_q_cache_info_update(ctx) < 0) {
                CWARNING_LOG("filter_q_cache_info_update failed, src_id[%d]", src_id);
            } else {
                CDEBUG_LOG("filter_q_cache_info_update success, src_id[%d]", src_id);
            }
        }

        if (td.pcache_info.update_predictor_cache_redis) {
            CDEBUG_LOG("update predictor_cache, src_id[%d]", src_id);
            if (write_back_to_predictor_cache_redis(ctx) != 0) {
                CWARNING_LOG("write_back_to_predictor_cache_redis failed");
            }
        }

        if (!g_switches_on(close_meta_info_cache) && td.need_redis_update && PD()->is_redis_inited()) {
            if (cache_info_update(ctx) < 0) {
                CDEBUG_LOG("update redis cache info fail");
            } else {
                CDEBUG_LOG("update redis cache info success");
            }
        } else {
            CDEBUG_LOG("redis no need update or redis not inited");
        }
        if (!g_switches_on(close_meta_info_cache) && PD()->is_redis_inited()) {
            // 从资讯获取资讯信息更新到redis
            if (cache_info_update_metainfo(ctx) < 0) {
                CDEBUG_LOG("update metainfo redis cache info fail");
            } else {
                CDEBUG_LOG("update metainfo redis cache info success");
            }
        }

    }

    if (g_switches_on(buy_sell_interact_with_redis)) {
        td.iaa_buy_redis.join();
        td.iaa_freq_redis.join();
        td.iaa_install_redis.join();
        
        if (g_switches_on(antou_freq_control)) {
            td.antou_freq_redis.join();
        }

        if (g_switches_on(enable_bes_query_redis)) {
            if(td._ls_cache_info.realtime_query_stat_send && !td._ls_cache_info.realtime_query_stat_recv){
                td._ls_cache_info.realtime_query_stat_recv = true;
                {
                    ::im::gst::QueryEnvCaptureGuard query_env;
                    baidu::rpc::Join(td._ls_cache_info.realtime_query_controller.call_id());
                }
            }
        }
    }

    // 记录返回的广告中是否包含视频
    add_video_notice_log_response(ctx);

    if (FLAGS_enable_cputime_trace) {
        int64_t cputime_us = td.query_cputime.load(std::memory_order_relaxed);
        // im::mri::trace_latency_duration(FEEDAS_END_cpu,  cputime_us);
        im::mri::trace(FEEDAS_END_cpu, im::mri::USERMODE_CPUTIME_US, cputime_us);
        CDEBUG_LOG("trace_latency_duration FEEDAS_END_cpu[%ld]", cputime_us);
    }

    if (g_switches_on(write_notice_log_move)) {
        write_notice_log(ctx);
        CDEBUG_LOG("record notice log succ");
    }

    if (FLAGS_enable_besproxy_nanoservice && g_switches_on(enable_besproxy_nanoservice) && td.besproxy_completion) {
        CDEBUG_LOG("write proxy notice_log");
        td.besproxy_completion->run(td.besproxy_nanosvr_qctx.context());
    }

    if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace)) {
        if (td.sonar_mgr && td.sonar_mgr->enabled()) {
            collect_sonar_info(ctx);
            td.sonar_mgr->close_tracer();
        }
    }

    if (FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
        //end函数作为采集结束点，会使所有在此之后的鹰眼采集接口停止工作。
        //end需要确保和start成对调用，如果只start不end，会出fatal，并锁死后续采集。
        //允许不start直接end、多次调用end两种用法。end调用多次的情况下，只有第一次实际生效。
        if (g_switches_on(fix_mri)) {
            im::mri::trace_latency_duration(FEEDAS_END, ctx->_all_mods_query_time.usec_elapsed());
        } else {
            im::mri::trace(FEEDAS_END, im::mri::LATENCY_DURATION_US, ctx->_all_mods_query_time.usec_elapsed());
        } 
        mri_timer.end();
        im::mri::trace_latency(POST_PROCESS, im::mri::LATENCY_US, mri_timer);

        if (FLAGS_bda_test && FLAGS_open_gst_trace && FLAGS_copy_gst_data) {
            ;
        } else {
            td.mri_qcm.end();
        }
    }

    if (td.skip_lite_intent && !g_switches_on(besas_enable_main_sf)) {
        if (!td.lite_intent_service_client.get_self_context(ctx)->is_ignored()
                && td.lite_intent_service_client.get_self_context(ctx)->_status != im::remix::CONTEXT_UNAVAILABLE) {
            td.lite_intent_service_client.wait_response(ctx);
            CDEBUG_LOG("lite intent recv ignored, wait here");
        }
    }
  
    if (g_switches_on(enable_besctrq_cache_stat)) {
        if (td._ls_cache_info.besctrq_cache_stat_send 
                && !td._ls_cache_info.besctrq_cache_stat_recv) {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                baidu::rpc::Join(td._ls_cache_info.besctrq_cache_stat_controller.call_id());
            }
        }
    }

    if (FLAGS_enable_force_attribution && g_switches_on(enable_force_attribution)) {
        if (td._ls_cache_info.force_attribution_redis_send && !td._ls_cache_info.force_attribution_redis_recv) {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                baidu::rpc::Join(td._ls_cache_info.force_attribution_redis_controller.call_id());
            }
        }
    }
    
    return im::remix::REMIX_GO_ON;
}

extern bool cpm_compare(advt_data_t* const & left, advt_data_t* const & right);

int ResponseProcessModule::cache_adv_dedup_proc_v2(adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    advlist->sort(cpm_compare);
    std::set<uint64_t> unit_dedup_set;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (unit_dedup_set.find(adv->unit_id) != unit_dedup_set.end()) {
            CDEBUG_LOG("new cache adv filter adv[%lu] for unit_id[%lu] dedup",
                    adv->idea_id, adv->unit_id);
            iter = advlist->delete_adv(iter, UNIT_DEDUP_NUM);
            continue;
        }
        unit_dedup_set.insert(adv->unit_id);
        iter++;
        continue;
    }
    return 0;
}

int ResponseProcessModule::collect_sonar_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    collect_as_req_res(q_ctx);
    collect_proxy_req_res(q_ctx);
    if (g_switches_on(report_filter_info_to_sonar)) {
        collect_filter_info(q_ctx);
    }
    collect_notice_log(q_ctx);
    return 0;
}

int ResponseProcessModule::collect_filter_info(im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);

    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
           if ((*it) == NULL) {
               continue;
           }         
           sonar::interface::SonarAdvInfo* sonarAdvInfo = td.sonar_filter_info->add_filter_info_list();
           sonarAdvInfo->set_idea_id((*it)->idea_id);
           sonarAdvInfo->set_unit_id((*it)->unit_id);
           sonarAdvInfo->set_plan_id((*it)->plan_id);
           sonarAdvInfo->set_userid((*it)->user_id);
           sonarAdvInfo->set_status(0);
           sonarAdvInfo->set_filter_id(0);
           sonarAdvInfo->set_mining_type((*it)->mining_type);
           sonarAdvInfo->set_bid_type((*it)->bid_type);
           sonarAdvInfo->set_match_type((*it)->match_type);
           sonarAdvInfo->set_q_value((*it)->roiq);
           sonarAdvInfo->set_mt((*it)->mt_id);
           sonarAdvInfo->set_cmatch((*it)->cmatch);
           sonarAdvInfo->set_cpm((*it)->ad_cpm);
           sonarAdvInfo->set_bid((*it)->bid());
           sonarAdvInfo->set_ocpc_bid((*it)->ocpc_bid);
           sonarAdvInfo->set_ocpc_level((*it)->ocpc_level);
        }
    }

    CDEBUG_LOG("report filter adv info to sonar");

    std::string filter_info;
    std::string error_msg;
    ProtoMessageToJson(*(td.sonar_filter_info), &filter_info, &error_msg);
    sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_DETAIL, "filter_info", filter_info);

    return 0;
}

int ResponseProcessModule::collect_proxy_req_res(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    FeedProxyProcessQueryCtx* proxy_ctx = dynamic_cast<FeedProxyProcessQueryCtx*> 
        (GET_MODULE_CONTEXT(q_ctx, FeedProxyProcessModule));
    CHECK_WARNING_RETURN(proxy_ctx);
    if (proxy_ctx->_rpc_talk_ctx_vec.size() > 0 
              && proxy_ctx->_rpc_talk_ctx_vec[0].m_request != NULL && proxy_ctx->_rpc_talk_ctx_vec[0].m_response != NULL) {
        std::string besproxy_req;
        std::string error_msg;
        ProtoMessageToJson(*(proxy_ctx->_rpc_talk_ctx_vec[0].m_request), &besproxy_req, &error_msg);
        sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_REQ_RES, "besproxy_request", besproxy_req);
        std::string besproxy_res;
        ProtoMessageToJson(*(proxy_ctx->_rpc_talk_ctx_vec[0].m_response), &besproxy_res, &error_msg);
        sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_REQ_RES, "besproxy_response", besproxy_res);
    }
    return 0;
}

int ResponseProcessModule::collect_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_NOTICE_LOG, "notice_log", td.notice_log_buffer.c_str());
    return 0;
}

int ResponseProcessModule::collect_as_req_res(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    CHECK_WARNING_RETURN(asp_req_idl);
    std::string asp_req_str = idl_to_json(asp_req_idl);
    sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_REQ_RES, "besas_request", asp_req_str.empty() ?
                    "Parse request error" : asp_req_str);

    ::feedas::sonar::BesAsResponse besas_res;
    CHECK_WARNING_RETURN(td.asp_res_idl);
    // 返回只需要cmatch、ad_base_info和ad_ext_info
    for (size_t src_idx = 0; src_idx < td.asp_res_idl->src_list_size(); ++src_idx) {
        const feedas_feed::asp_src_res_t& src_res_idl = td.asp_res_idl->src_list(src_idx);
        ::feedas::sonar::BesAsResponse::SrcList* src_ele = besas_res.add_src_list();
        if (src_ele == NULL) {
            CWARNING_LOG("src_list is not available");
            return -1;
        }
        src_ele->set_cmatch(src_res_idl.cmatch());
        for (size_t ad_idx = 0; ad_idx < src_res_idl.ad_list_size(); ++ad_idx) {
            try {
                const feedas_feed::asp_ad_res_t& ad_res_idl = src_res_idl.ad_list(ad_idx);
                ::feedas::sonar::Ad* ad = src_ele->add_ad_list();
                if (ad_res_idl.has_feedas_adv_base_pb()) {
                    uint32_t base_size = 0;
                    const void* base_ptr = ad_res_idl.feedas_adv_base_pb(&base_size);
                    if (base_size == 0 || base_ptr == NULL) {
                        CWARNING_LOG("parse adv base pb error, skip");
                        continue;
                    }
                    std::string base_str;
                    base_str.append((const char*)base_ptr, base_size);
                    feed::tianlu::AdBaseInfo* ad_base_info = ad->mutable_ad_base_info();
                    if (ad_base_info == NULL) {
                        CWARNING_LOG("ad_base_info is not available");
                        return -1;
                    }
                    ad_base_info->ParseFromString(base_str);
                    // GBK编码的字段
                    ad_base_info->set_title(gbk_to_utf8(ad_base_info->title()));
                    ad_base_info->set_mt_newstyle(gbk_to_utf8(ad_base_info->mt_newstyle()));
                    ad_base_info->set_show_url(gbk_to_utf8(ad_base_info->show_url()));
                    ad_base_info->set_target_url(gbk_to_utf8(ad_base_info->target_url()));
                    ad_base_info->set_desc1(gbk_to_utf8(ad_base_info->desc1()));
                }

                if (ad_res_idl.has_feedas_adv_ext_pb()) {
                    uint32_t ext_size = 0;
                    const void* ext_ptr = ad_res_idl.feedas_adv_ext_pb(&ext_size);
                    if (ext_size == 0 || ext_ptr == NULL) {
                        CWARNING_LOG("parse adv ext pb error, skip");
                        continue;
                    }
                    std::string ext_str;
                    ext_str.append((const char*)ext_ptr, ext_size);
                    feed::tianlu::AdExtInfo* ad_ext_info = ad->mutable_ad_ext_info(); 
                    if (ad_ext_info == NULL) {
                        CWARNING_LOG("ad_ext_info is not available");
                        return -1;
                    }
                    ad_ext_info->ParseFromString(ext_str);
                    // GBK编码的字段
                    ad_ext_info->set_feed_rewrite_query(gbk_to_utf8(ad_ext_info->feed_rewrite_query()));
                    ad_ext_info->set_ad_brand(gbk_to_utf8(ad_ext_info->ad_brand()));
                    ad_ext_info->set_word(gbk_to_utf8(ad_ext_info->word()));
                    ad_ext_info->set_triggered_query(gbk_to_utf8(ad_ext_info->triggered_query()));
                    ad_ext_info->set_second_industry_category(gbk_to_utf8(ad_ext_info->second_industry_category()));
                }
            } AS_EXCEPT_CATCH(-1)
        }
    }
    std::string besas_res_str;
    std::string err;
    // 仅支持Unicode编码
    ProtoMessageToJson(besas_res, &besas_res_str, &err);
    sonar::annotate(td.sonar_mgr->tracer_id(), sonar::interface::LEVEL_REQ_RES, "besas_response", besas_res_str);
    return 0;
}

int ResponseProcessModule::autobid_set_redis(
        im::remix::QueryContext *q_ctx) {

    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);

    if (td._autobid_mset_map.size() <= 0) {
        CDEBUG_LOG("autobid_mset size is zero, return");
        return 0;
    }

    uint32_t max_autobid_units = PD()->global_params_conf->max_autobid_units();
    std::vector<bsl::string> redis_key_vec;
    std::vector<bsl::string> redis_value_vec;
    redis_key_vec.reserve(max_autobid_units);
    redis_value_vec.reserve(max_autobid_units);
    std::map<bsl::string, bsl::string>::iterator iter = td._autobid_mset_map.begin();
    for (; iter != td._autobid_mset_map.end(); iter++) {
        if (redis_key_vec.size() < max_autobid_units) {
            redis_key_vec.emplace_back(iter->first);
            redis_value_vec.emplace_back(iter->second);
            CDEBUG_LOG("autobid mset key[%s] value[%s]",
            (iter->first).c_str(), (iter->second).c_str());
        } else {
            CDEBUG_LOG("auibid keysize bigger than [%u]", max_autobid_units);
            break;
        }
    }

    CacheRedisClient* p_redis_client = CacheRedisClient::autobid_cache_instance();
    if (p_redis_client == NULL) {
        CWARNING_LOG("mset_fun get autobid_cache_instance faild");
        return 0;
    }

    td._autobid_cache_mset_time = PD()->global_params_conf->autobid_redis_cache_time();
    td._set_autobid_cache_status = p_redis_client->msetex(redis_key_vec, redis_value_vec,
        td._autobid_cache_mset_time);
    if (td._set_autobid_cache_status == false) {
        CWARNING_LOG("autobid setex failed");
        return 0;
    }

    return 0;
}

int ResponseProcessModule::autobid_set_bidcharge_redis(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t cmatchgroup = 0;
    double src_sample_ratio = PD()->global_params_conf->default_bidcharge_ample_ratio();
    const feed::feedas::new_dict::z::CmatchBidchargeSampleRatioDict::V* src_ptr = NULL;
    if ((src_ptr = CmatchBidchargeSampleRatioDict::seek(src_id)) != NULL) {
        cmatchgroup = src_ptr->src_group();
        src_sample_ratio = src_ptr->src_sample_ratio();
    }
    
    CDEBUG_LOG("need_autobid_bidcharge_cache src_id[%u] src_sample_ratio[%.2f]", src_id, src_sample_ratio);
    int rand_num = std::rand();
    if (rand_num % AUTOBID_CACHE_SAMPLE_MAX_NUM >= src_sample_ratio * AUTOBID_CACHE_SAMPLE_MAX_NUM) {
        return 0;
    }

    double EPS = 1e-6;
    double EPS2 = 1e-3;
    // redis key 时间group
    time_t now;
    struct tm _tm;
    time(&now);
    localtime_r(&now, &_tm);
    uint32_t default_hour_group = PD()->global_params_conf->default_hour_group();
    if (default_hour_group < EPS) {
        return 0;
    }
    uint32_t group_hour = static_cast<uint32_t>(_tm.tm_hour / default_hour_group);
    bsl::string day_str;
    day_str.appendf("%04d%02d%02d", 1900 + _tm.tm_year, 1 + _tm.tm_mon, _tm.tm_mday);
    // 0,17,15,35,95
    const std::string& bid_certain_filter = PD()->global_params_conf->bid_certain_filter();
    double price_bid_ratio = PD()->global_params_conf->price_bid_ratio();
    double obid_lower_ratio = PD()->global_params_conf->obid_lower_ratio();
    double obid_upper_ratio = PD()->global_params_conf->obid_upper_ratio();
    uint32_t sim_obid_count = PD()->global_params_conf->sim_obid_count();//缓存的obid个数
    uint32_t autobid_cache_unit_quota = PD()->global_params_conf->autobid_cache_unit_quota();//单pv最多缓存的单元数
    adv_list_t* advlist = &(TD(q_ctx).simulation_advlist);
    double score_max = EPS; //竞胜队列中最大score
    double score_second = EPS; //竞胜队列中第二大score
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("simulation_advlist filter_id[%u] adv[%llu] score[%.2f] pricesort_q[%u] bid[%u], bid_type[%u], ocpc_level[%u]", adv->filter_id, 
        adv->unit_id, adv->multarget_pricesort_score, adv->pricesort_q, adv->bid(), adv->bid_type, adv->ocpc_level);
        if (adv->filter_id == WIN_FILITER_ID && adv->multarget_pricesort_score > score_max) {
            score_second = score_max;
            score_max = adv->multarget_pricesort_score;
        }else if (adv->filter_id == WIN_FILITER_ID && adv->multarget_pricesort_score > score_second && 
                adv->multarget_pricesort_score < score_max) {
            score_second = adv->multarget_pricesort_score;
        }
    }

    CDEBUG_LOG("autobid_set_bidcharge_redis pv score_max[%.2f], score_second[%.2f]", score_max, score_second);
    if (score_max <= EPS2) {
        return 0;
    }

    uint32_t req_num = 0;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        req_num += aspreq_data.req_num[i];
    }

    std::vector<uint32_t> redis_value_vec;
    std::vector<bsl::string> redis_key_vec;
    redis_key_vec.reserve(autobid_cache_unit_quota * AUTOBID_BIDCHARGE_CACHE_KEY_TYPES);
    redis_value_vec.reserve(autobid_cache_unit_quota * AUTOBID_BIDCHARGE_CACHE_KEY_TYPES);
    const feed::feedas::new_dict::z::ActiveUnitHandleObidDict::V* result_ptr = NULL;
    uint32_t pv_count = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (is_filter_id_in_config(bid_certain_filter, adv->filter_id) && adv->bid_type == OCPC_BID_TYPE && 
            adv->ocpc_level == OCPC_SECOND_LEVEL && (result_ptr = ActiveUnitHandleObidDict::seek(adv->unit_id)) != NULL) {
            CDEBUG_LOG("calc_min_win_obid adv[%llu] bid[%u], pv_count[%u], req_num[%u], rank[%u]", 
                            adv->unit_id, adv->bid(), pv_count, req_num, adv->rank);
            if ((adv->pricesort_q == 0) || (adv->bid == 0) ){
                continue;
            }
            pv_count += 1;
            if (pv_count > autobid_cache_unit_quota) {
                break;
            }
            uint32_t handle_obid = result_ptr->handle_obid();
            if (result_ptr->obid_bins() > EPS) {
                sim_obid_count = result_ptr->obid_bins();
            }
            uint32_t win_obid = 0;
            uint32_t price = 0;
            if (fabs(adv->multarget_pricesort_score - score_max) < EPS && adv->filter_id == WIN_FILITER_ID) {
                if (score_second > EPS) {
                    uint32_t win_bid = static_cast<uint32_t>((score_second + adv->ue_loss) / adv->pricesort_q);
                    win_bid = max(static_cast<uint32_t>(adv->cpm_thr / adv->pricesort_q), win_bid);
                    win_bid = max(adv->minbid, win_bid);
                    win_bid = min(win_bid, adv->bid); //排名第一的竞胜广告，应该降低bid仍能获胜
                    win_obid = static_cast<uint32_t>(adv->ocpc_bid * win_bid / adv->bid);
                } else {
                    //score_second=0 只有一个广告竞胜，不需要重算win_obid
                    win_obid = adv->ocpc_bid;
                }
                price = adv->price; //千次曝光计费，单位分
                if (adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) { //ocpc
                    if (adv->ori_ubmq != 0) {
                        price = price * adv->ori_ubmq / 1000; //545用ubmq
                    } else {
                        price = price * adv->orig_ctrq / 1000; //非545用orig_ctrq orig_ctrq已经放大1e6了
                    }
                }
            } else if (adv->multarget_pricesort_score < score_max && adv->rank >= 0 && adv->rank <= req_num && 
                        adv->filter_id == WIN_FILITER_ID) {
                //已经竞胜，但没有排第一，不额外处理 545需要额外处理
                win_obid = adv->ocpc_bid;
                price = adv->price; //千次曝光计费，单位分
                if (adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    if (adv->ori_ubmq != 0) {
                        price = price * adv->ori_ubmq / 1000; //545用ubmq
                    } else {
                        price = price * adv->orig_ctrq / 1000; //非545用orig_ctrq
                    }
                }
            } else {
                uint32_t win_bid = static_cast<uint32_t>((score_max + adv->ue_loss) / adv->pricesort_q);
                win_bid = max(static_cast<uint32_t>(adv->cpm_thr / adv->pricesort_q), win_bid);
                win_bid = max(adv->minbid, win_bid);
                win_bid = max(win_bid, adv->bid); //应该提高bid，保证score不低于第一的广告
                win_obid = static_cast<uint32_t>(adv->ocpc_bid * win_bid / adv->bid);
                price = static_cast<uint32_t>(win_bid * price_bid_ratio); //点击的price，单位分
                if (adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    price = max(price, adv->price); //ocpc广告计算的点击price大于本身点击price
                }
                //点击计费，转化成千次曝光计费
                if (adv->ori_ubmq != 0) {
                    price = price * adv->ori_ubmq / 1000; //545用ubmq
                } else {
                    price = price * adv->orig_ctrq / 1000; //非545用orig_ctrq
                }
                if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
                    price = max(price, adv->price); //ocpm广告计算的千次曝光price大于本身cpm price
                }
                
            } 

            CDEBUG_LOG("calc_min_win_obid_later adv[%llu] win_obid[%u], handle_obid[%u], orig_obid[%u]", 
            adv->unit_id, win_obid, handle_obid, adv->ocpc_bid);
            uint32_t cache_obid_lower_thr = int(round(handle_obid * obid_lower_ratio));
            uint32_t cache_obid_upper_thr = int(round(handle_obid * obid_upper_ratio));
            if (win_obid < cache_obid_lower_thr) {
                win_obid = cache_obid_lower_thr;
            }
            if (win_obid > cache_obid_upper_thr || sim_obid_count < EPS) {
                continue;
            }
            uint32_t step = int(round((cache_obid_upper_thr - cache_obid_lower_thr) / sim_obid_count));
            if (step < EPS) {
                continue;
            }
            uint32_t obid_idx = int(round((win_obid - cache_obid_lower_thr) / step));
            uint32_t update_obid = cache_obid_lower_thr + step * obid_idx;
            uint32_t conv = adv->orig_roiq * adv->orig_ctrq;
            bsl::string charge_key;
            charge_key.appendf("%s_%llu_%s_%u_%u_%u", "charge", adv->unit_id, day_str.c_str(), group_hour, cmatchgroup, update_obid);
            if (redis_key_vec.size() < autobid_cache_unit_quota * AUTOBID_BIDCHARGE_CACHE_KEY_TYPES) {
                redis_key_vec.emplace_back(charge_key);
                redis_value_vec.emplace_back(price);              
            } else {
                CWARNING_LOG("autobid bidcharge cache keysize bigger than [%u]", autobid_cache_unit_quota);
                break;
            }

            bsl::string conv_key;
            conv_key.appendf("%s_%llu_%s_%u_%u_%u", "conv", adv->unit_id, day_str.c_str(), group_hour, cmatchgroup, update_obid);
            if (redis_key_vec.size() < autobid_cache_unit_quota * AUTOBID_BIDCHARGE_CACHE_KEY_TYPES) {
                redis_key_vec.emplace_back(conv_key);
                redis_value_vec.emplace_back(conv);              
            } else {
                CWARNING_LOG("autobid bidcharge cache keysize bigger than [%u]", autobid_cache_unit_quota);
                break;
            }

            CDEBUG_LOG("autobid_set_bidcharge_redis charge_key[%s], price[%u], conv_key[%s], conv[%u]", 
            charge_key.c_str(), price, conv_key.c_str(), conv);
        }
    }

    CDEBUG_LOG("update_bidcharge_redis_case_incrby keysize[%u], valuesize[%u]", redis_key_vec.size(), redis_value_vec.size());
    if (redis_key_vec.empty()) {
        return 0;
    }

    CacheRedisClient* p_redis_client = CacheRedisClient::autobid_cache_instance();
    if (p_redis_client == NULL) {
        CWARNING_LOG("mset_fun get autobid_cache_instance faild");
        return 0;
    }
    uint32_t key_ttl = PD()->global_params_conf->autobid_bidcharge_cache_keyttl(); //259200 3天
    bool ret = p_redis_client->incrby_expire_keys(redis_key_vec, redis_value_vec, key_ttl);
    if (ret == false) {
        CWARNING_LOG("autobid setex failed");
        return 0;
    }
    return 0;
}

int ResponseProcessModule::rm_redis_bad_key(
        im::remix::QueryContext *q_ctx){
    if (!q_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    ls_cache_info& cache_info = td._ls_cache_info;
    if (g_switches_on(disable_remove_empty_cache) && td.get_empty_cache) {
        CDEBUG_LOG("should not rm empty cache");
        return -1;
    }
    if (cache_info.cache_type == BES_CACHE_TYPE) {
        src_res_t& src_res = TD(q_ctx).src_adv_res;
        if (src_res.src_res_num > 0) {
            src_adv_t& src_info = src_res.src_info[0];
            adv_list_t& advlist = src_info.src_advlist;
            if (advlist.size() != 0) {
                return -1;
            }

            if (td.aspreq_data.device_id[0] == '\0' && !g_switches_on(pre_generate_redis_key)) {
                return -1;
            }

            if (g_switches_on(pre_generate_redis_key) &&
                td._ls_cache_info.redis_key.empty() && (!td.hit_tu_level || !g_switches_on(enable_bes_mget_redis_new))) {
                return -1;
            }
            if (g_switches_on(pre_generate_redis_key) && g_switches_on(enable_bes_mget_redis_new)
                && td.hit_tu_level && td._ls_cache_info.redis_keys.empty()) {
                return -1;
            }

            if (!g_switches_on(feed_cache_write_new_redis)) {
                CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                if (cache_redis_client_manager == NULL) {
                    CWARNING_LOG("cache_redis_client_manager is null");
                    return -1;
                }
                NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
                if (p_redis_client == NULL){
                    return -1;
                }
                bsl::string redis_key;
                if (g_switches_on(pre_generate_redis_key)) {
                    redis_key.append(td._ls_cache_info.redis_key);
                } else if (g_switches_on(cache_tu_assemble)) {
                    redis_key.appendf("%s_%s", td.aspreq_data.device_id, td._ls_cache_info.bes_mapping_tu.c_str());
                } else {
                    redis_key.appendf("%s_%s", td.aspreq_data.device_id, td.aspreq_data.chargelog[0].tu);
                }
                baidu::rpc::RedisResponse redis_response;
                if (!p_redis_client->rm_key(redis_key, redis_response)) {
                    CWARNING_LOG("fail to remove redis, key[%s]", redis_key.c_str());
                    return -1;
                }
            } else {
                bsl::string redis_key;
                if (g_switches_on(pre_generate_redis_key)) {
                    redis_key.append(td._ls_cache_info.redis_key);
                } else if (g_switches_on(cache_tu_assemble)) {
                    redis_key.appendf("%s_%s", td.aspreq_data.device_id, td._ls_cache_info.bes_mapping_tu.c_str());
                } else {
                    redis_key.appendf("%s_%s", td.aspreq_data.device_id, td.aspreq_data.chargelog[0].tu);
                }
                if (FLAGS_qa_redis_key_seperate && !redis_key.empty()) {
                    const std::string& qa_redis_key_suffix = PD()->global_params_conf->qa_redis_key_suffix();
                    redis_key.appendf("_%s", qa_redis_key_suffix.c_str());
                    CDEBUG_LOG("qa_redis_key_suffix change key [%s]", redis_key.c_str());
                }
                if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                    //手百cache流量切换redis推全后，只有bes流量走这个逻辑
                    {
                        CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                        if (cache_redis_client_manager == NULL) {
                            CWARNING_LOG("cache_redis_client_manager is null");
                            return -1;
                        }
                        NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
                        if (p_redis_client == NULL){
                            return -1;
                        }
                        if (td.hit_tu_level && g_switches_on(enable_bes_mget_redis_new)) {
                            std::vector<bsl::string>& redis_keys = td._ls_cache_info.redis_keys;
                            if (!p_redis_client->mrm_key(redis_keys)) {
                                CWARNING_LOG("fail to remove redis key");
                            }
                        } else {
                            if (!g_switches_on(bes_cache_write_new_redis)) {
                                baidu::rpc::RedisResponse redis_response;
                                if (!p_redis_client->rm_key(redis_key, redis_response)) {
                                    CWARNING_LOG("fail to remove redis, key[%s]", redis_key.c_str());
                                }
                            } else {
                                if (!p_redis_client->rm_key_v1(redis_key)) {
                                    CWARNING_LOG("fail to remove redis, key[%s]", redis_key.c_str());
                                }
                            }
                        }
                        if (g_switches_on(enable_besctrq_cache_stat)) {
                            baidu::rpc::RedisResponse redis_response;
                            if (!p_redis_client->rm_key(td._ls_cache_info.besctrq_cache_stat_key, redis_response)) {
                                CWARNING_LOG("besctrq_cache_stat fail to remove redis, key[%s]", td._ls_cache_info.besctrq_cache_stat_key.c_str());
                            }
                            CDEBUG_LOG("besctrq_cache_stat succeed to remove redis, key[%s]", td._ls_cache_info.besctrq_cache_stat_key.c_str());
                        }
                    }
                } else {
                    //手百cache流量切换redis推全后，只有bes流量走这个逻辑
                    {
                        CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                        if (cache_redis_client_manager == NULL) {
                            CWARNING_LOG("cache_redis_client_manager is null");
                            return -1;
                        }
                        NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
                        if (p_redis_client == NULL){
                            return -1;
                        }
                        if (!g_switches_on(bes_cache_write_new_redis)) {
                            baidu::rpc::RedisResponse redis_response;
                            if (!p_redis_client->rm_key(redis_key, redis_response)) {
                                CWARNING_LOG("fail to remove redis, key[%s]", redis_key.c_str());
                                if (!g_switches_on(fix_redis_bug)) {
                                    return -1;
                                }
                            }
                        } else {
                            if (!p_redis_client->rm_key_v1(redis_key)) {
                                CWARNING_LOG("fail to remove redis, key[%s]", redis_key.c_str());
                            }
                        }
                    }
                }
            }
            if (g_switches_on(fix_ums_redsi_ttl)) {
                bsl::string& notice_log = td.notice_log_buffer;
                notice_log.appendf(" rm_bad_key=1 ");
            }
        }
    
    } 
    return 0;
}

int ResponseProcessModule::one_click_lift_update_redis(
        im::remix::QueryContext *q_ctx) {

    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);

    if (td._one_click_lift_save_map.size() <= 0) {
        CDEBUG_LOG("_one_click_lift_save_map size is zero, return");
        return 0;
    }

    uint32_t max_plans_one_click_lift = PD()->global_params_conf->max_plans_one_click_lift();
    std::vector<bsl::string> redis_key_vec;
    std::vector<bsl::string> redis_value_vec;
    redis_key_vec.reserve(max_plans_one_click_lift);
    redis_value_vec.reserve(max_plans_one_click_lift);
    std::map<bsl::string, bsl::string>::iterator iter = td._one_click_lift_save_map.begin();
    for (; iter != td._one_click_lift_save_map.end(); iter++) {
        if (redis_key_vec.size() < max_plans_one_click_lift) {
            redis_key_vec.emplace_back(iter->first);
            redis_value_vec.emplace_back(iter->second);
            CDEBUG_LOG("one click lift mset key[%s] value[%s]",
            (iter->first).c_str(), (iter->second).c_str());
        } else {
            CDEBUG_LOG("one click lift keysize bigger than [%u]", max_plans_one_click_lift);
            break;
        }
    }
    CacheRedisClient* p_redis_client = CacheRedisClient::one_click_lift_instance();
    if (p_redis_client == NULL) {
        CWARNING_LOG("one_click_lift_update_redis fun get one_click_lift_instance faild");
        return 0;
    }

    uint32_t one_click_lift_redis_cache_time = PD()->global_params_conf->one_click_lift_redis_cache_time();
    bool status = p_redis_client->msetex(redis_key_vec, redis_value_vec,
        one_click_lift_redis_cache_time);
    if (!status) {
        CWARNING_LOG("one_click_lift_update_redis save to redis failed");
        return 0;
    }
    CDEBUG_LOG("one_click_lift_update_redis save to redis success");
    return 0;
}

int ResponseProcessModule::tiptop_info_to_pb_string(
        std::string& res_pb_str, im::remix::QueryContext *q_ctx){
    if (!q_ctx) {
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (!upin_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feed::tiptop::FeedCacheInfo feedCacheInfo;
    feed::tiptop::UpstreamInfo* upstreamInfo = feedCacheInfo.mutable_upstream_info();
    if (!upstreamInfo) {
        return -1;
    }
    //upstream info
    if (aspreq_data.search_id[0] != '\0') {
        upstreamInfo->set_sid(aspreq_data.search_id);
    }
    upstreamInfo->set_logid(aspreq_data.logid);
    if (aspreq_data.mob_cuid[0] != '\0') {
        upstreamInfo->set_cuid(aspreq_data.mob_cuid);
    }
    upstreamInfo->set_wosid(aspreq_data.os_id);
    upstreamInfo->set_wnettype(aspreq_data.nettype);
    if (aspreq_data.mob_ua[0] != '\0') {
        upstreamInfo->set_ua(aspreq_data.mob_ua);
    }
    upstreamInfo->set_screenwidth(aspreq_data.screen_width);
    upstreamInfo->set_screenheight(aspreq_data.screen_height);
    upstreamInfo->set_screen_direction(aspreq_data.screen_direction);
    if (aspreq_data.refresh_state[0] != '\0') {
        upstreamInfo->set_refresh_state(aspreq_data.refresh_state);
    }
    if (aspreq_data.session_refresh[0] != '\0') {
        upstreamInfo->set_session_refresh(aspreq_data.session_refresh);
    }
    if (aspreq_data.refresh_count[0] != '\0') {
        upstreamInfo->set_refresh_count(aspreq_data.refresh_count);
    }
    upstreamInfo->set_is_new_user(aspreq_data.is_new_user);
    if (!aspreq_data.is_power_charging.empty()) {
        upstreamInfo->set_is_power_charging(aspreq_data.is_power_charging.c_str());
    }
    if (!aspreq_data.is_link_earphone.empty()) {
        upstreamInfo->set_is_link_earphone(aspreq_data.is_link_earphone.c_str());
    }
    if (!aspreq_data.is_music_playing.empty()) {
        upstreamInfo->set_is_music_playing(aspreq_data.is_music_playing.c_str());
    }
    if (!aspreq_data.is_night_mode.empty()) {
        upstreamInfo->set_is_night_mode(aspreq_data.is_night_mode.c_str());
    }
    if (!aspreq_data.is_power_saving.empty()) {
        upstreamInfo->set_is_power_saving(aspreq_data.is_power_saving.c_str());
    }
    if (!aspreq_data.cur_power.empty()) {
        upstreamInfo->set_cur_power(aspreq_data.cur_power.c_str());
    }
    upstreamInfo->set_is_feed_async(aspreq_data.is_feed_async_ad);
    upstreamInfo->set_cmatch(aspreq_data.ctr_cmatch[0]);
    upstreamInfo->set_is_baidu_lite(aspreq_data.baidulite);
    upstreamInfo->set_feed_async_rank(aspreq_data.feed_async_rank);
    upstreamInfo->set_feed_async_positionstep(aspreq_data.feed_async_position_step);
    if (g_switches_on(enable_feed_async_layout_asp) &&
            aspreq_data.feed_async_pos_newid_map.size() > 0) {
        std::string res_feed_async_pos_mt = "";
        std::vector<int> pos_arr;
        pos_arr.reserve(aspreq_data.feed_async_pos_newid_map.size());
        for (std::map<int, std::string>::iterator iter = aspreq_data.feed_async_pos_newid_map.begin();
                iter != aspreq_data.feed_async_pos_newid_map.end(); iter++) {
            int pos = iter->first;
            if (pos >= 0) continue;
            pos_arr.emplace_back(pos);
        }
        std::sort(pos_arr.begin(), pos_arr.end(), std::greater<int>());
        for (std::vector<int>::iterator iter = pos_arr.begin();
                iter != pos_arr.end(); iter++) {
            res_feed_async_pos_mt = res_feed_async_pos_mt + aspreq_data.feed_async_pos_layout_map[*iter] + "|";
        }
        if (!res_feed_async_pos_mt.empty()) {
            upstreamInfo->set_feed_async_layout(res_feed_async_pos_mt.c_str());
        }
    }
    upstreamInfo->set_feed_prev_fc(aspreq_data.feed_prev_fc);
    upstreamInfo->set_usa_browsing_time_session(aspreq_data.usa_browsing_time_session);
    upstreamInfo->set_usa_browsing_time_last_pv(aspreq_data.usa_browsing_time_last_pv);
    if (!aspreq_data.tot_scroll_num.empty()) {
        upstreamInfo->set_tot_scroll_num(aspreq_data.tot_scroll_num.c_str());
    }
    if (aspreq_data.scroll_avg_v[0] != '\0') {
        upstreamInfo->set_scroll_avg_v(aspreq_data.scroll_avg_v);
    }
    if (aspreq_data.scroll_max_v[0] != '\0') {
        upstreamInfo->set_scroll_max_v(aspreq_data.scroll_max_v);
    }
    if (aspreq_data.scroll_min_v[0] != '\0') {
        upstreamInfo->set_scroll_min_v(aspreq_data.scroll_min_v);
    }
    if (aspreq_data.scroll_avg_gap[0] != '\0') {
        upstreamInfo->set_scroll_avg_gap(aspreq_data.scroll_avg_gap);
    }
    if (aspreq_data.scroll_min_gap[0] != '\0') {
        upstreamInfo->set_scroll_min_gap(aspreq_data.scroll_min_gap);
    }
    if (aspreq_data.scroll_down_num[0] != '\0') {
        upstreamInfo->set_scroll_down_num(aspreq_data.scroll_down_num);
    }
    if (aspreq_data.scroll_up_num[0] != '\0') {
        upstreamInfo->set_scroll_up_num(aspreq_data.scroll_up_num);
    }
    if (!aspreq_data.feed_upload_clk.empty()) {
        upstreamInfo->set_feed_upload_clk(aspreq_data.feed_upload_clk.c_str());
    }
    if (g_switches_on(nar_add_sort_and_price_info)) {
        upstreamInfo->set_req_num(aspreq_data.req_num[0]);
    }
    if (g_switches_on(enable_add_first_screen_info)) {
        bsl::string first_screen_info_string;
        first_screen_info_string.clear();

        // 将品牌机型set到 first_screen_info字段
        first_screen_info_string.appendf("%s", aspreq_data.mobile_model);
        CDEBUG_LOG("nar add bes_brand[%s]",  aspreq_data.mobile_model);

        // 将首屏广告露出高度set到 first_screen_info字段
        first_screen_info_string.appendf("#");
        first_screen_info_string.appendf("%s", aspreq_data.content_area_height);

        upstreamInfo->set_first_screen_info(first_screen_info_string.c_str());
        CDEBUG_LOG("nar add first_screen_height[%s]", aspreq_data.content_area_height);
    } else if (g_switches_on(enable_parse_content_area_height)) {
        upstreamInfo->set_first_screen_info(aspreq_data.content_area_height);
        CDEBUG_LOG("nar add first_screen_height[%s]", aspreq_data.content_area_height);
    }

    if (g_switches_on(add_as_request_time_to_nar)) {
        upstreamInfo->set_as_request_time(aspreq_data.request_time);
        CDEBUG_LOG("nar add as_request_time[%lu]", aspreq_data.request_time);
    }

    // uas info
    feed::tiptop::UasInfo* uasInfo = feedCacheInfo.mutable_uas_info();
    if (!uasInfo) {
        return -1;
    }
    if (td.new_age_id != 0) {
        uasInfo->set_age(td.new_age_id);
    } else {
        uasInfo->set_age(upin_ctx->get_wise_dt_attr_info().age_id); 
    }
    uasInfo->set_gender(upin_ctx->get_wise_dt_attr_info().gender_id);
    uasInfo->set_pid(aspreq_data.region_idx[0]);
    uasInfo->set_cid(aspreq_data.region_idx[1]);
    uasInfo->set_dt_stage(upin_ctx->get_wise_dt_attr_info().stage_id);
    uasInfo->set_dt_assert(upin_ctx->get_wise_dt_attr_info().asset_id);
    uasInfo->set_dt_educational_level(upin_ctx->get_wise_dt_attr_info().educational_level_id);
    uasInfo->set_dt_job(upin_ctx->get_wise_dt_attr_info().job_id);
    uasInfo->set_dt_income(upin_ctx->get_wise_dt_attr_info().income_id);
    uasInfo->set_dt_consumption(upin_ctx->get_wise_dt_attr_info().consumption_id);
    uasInfo->set_dt_trade(upin_ctx->get_wise_dt_attr_info().trade_id);

    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    for (uint32_t idx = 0; idx < wise_dt_attr_info.dt_applist.size(); idx++) {
        uasInfo->add_dt_applist(wise_dt_attr_info.dt_applist[idx].app_name);
    }

    feed::tiptop::UserInfo* userInfo = feedCacheInfo.mutable_user_info();
    if (!userInfo) {
        return -1;
    }
    userInfo->set_feed_active_level(td.feed_eshow_level);
    userInfo->set_feed_charge_level(td.feed_charge_level);
    if (g_switches_on(add_tiptop_posq_thr_redis_info)) {
        userInfo->set_arpu_level_posq_thr_coe(td.arpu_level_posq_thr_coe);
        userInfo->set_city_level_posq_thr_coe(td.city_level_posq_thr_coe);
    }
    if (g_switches_on(add_tiptop_posq_thr_redis_info_v2)) {
        std::map<uint32_t, double>::iterator iter_arpu = td.pos_arpu_level_posq_thr_coe_map.begin();
        for (; iter_arpu != td.pos_arpu_level_posq_thr_coe_map.end(); ++iter_arpu){
            bsl::string arpu_coe_ctr;
            arpu_coe_ctr.appendf("%u_%0.6lf", iter_arpu->first, iter_arpu->second);
            userInfo->add_pos_arpu_level_posq_thr_coe(arpu_coe_ctr.c_str());
            CDEBUG_LOG("redis add arpu_coe[%s]", arpu_coe_ctr.c_str());
        }

        std::map<uint32_t, double>::iterator iter_city = td.pos_city_level_posq_thr_coe_map.begin();
        for (; iter_city != td.pos_city_level_posq_thr_coe_map.end(); ++iter_city){
            bsl::string city_coe_ctr;
            city_coe_ctr.appendf("%u_%0.6lf", iter_city->first, iter_city->second);
            userInfo->add_pos_city_level_posq_thr_coe(city_coe_ctr.c_str());
            CDEBUG_LOG("redis add city_coe[%s]", city_coe_ctr.c_str());
        }
    }
    if (!aspreq_data.feed_upload_news_id.empty()) {
        userInfo->set_feed_upload_news_id(aspreq_data.feed_upload_news_id.c_str());
    }
    if (!aspreq_data.feed_upload_title.empty()) {
        userInfo->set_feed_upload_title(aspreq_data.feed_upload_title.c_str());
    }
    if (!aspreq_data.feed_upload_category.empty()) {
        userInfo->set_feed_upload_category(aspreq_data.feed_upload_category.c_str());
    }
    if (!aspreq_data.feed_upload_category_2.empty()) {
        userInfo->set_feed_upload_category_2(aspreq_data.feed_upload_category_2.c_str());
    }
    if (!aspreq_data.feed_upload_src.empty()) {
        userInfo->set_feed_upload_src(aspreq_data.feed_upload_src.c_str());
    }
    if (!aspreq_data.feed_upload_news_mt.empty()) {
        userInfo->set_feed_upload_news_mt(aspreq_data.feed_upload_news_mt.c_str());
    }
    if (!aspreq_data.feed_upload_news_mt.empty()) {
        userInfo->set_feed_upload_news_mt(aspreq_data.feed_upload_news_mt.c_str());
    }
    if (!aspreq_data.news_show_clk.empty()) {
        userInfo->set_news_show_clk(aspreq_data.news_show_clk.c_str());
    }
    if (!aspreq_data.news_type_show_clk.empty()) {
        userInfo->set_news_type_show_clk(aspreq_data.news_type_show_clk.c_str());
    }
    if (!aspreq_data.news_type_show_clk.empty()) {
        userInfo->set_news_type_show_clk(aspreq_data.news_type_show_clk.c_str());
    }
    if (!aspreq_data.news_cate_show_clk.empty()) {
        userInfo->set_news_cate_show_clk(aspreq_data.news_cate_show_clk.c_str());
    }
    if (!aspreq_data.news_subcate_show_clk.empty()) {
        userInfo->set_news_subcate_show_clk(aspreq_data.news_subcate_show_clk.c_str());
    }
    if (!aspreq_data.async_news_show_clk.empty()) {
        userInfo->set_async_news_show_clk(aspreq_data.async_news_show_clk.c_str());
    }
    if (!aspreq_data.async_news_type_show_clk.empty()) {
        userInfo->set_async_news_type_show_clk(aspreq_data.async_news_type_show_clk.c_str());
    }
    if (!aspreq_data.async_news_type_show_clk.empty()) {
        userInfo->set_async_news_type_show_clk(aspreq_data.async_news_type_show_clk.c_str());
    }
    if (!aspreq_data.async_news_cate_show_clk.empty()) {
        userInfo->set_async_news_cate_show_clk(aspreq_data.async_news_cate_show_clk.c_str());
    }
    if (!aspreq_data.async_news_subcate_show_clk.empty()) {
        userInfo->set_async_news_subcate_show_clk(aspreq_data.async_news_subcate_show_clk.c_str());
    }

    // adv info
    src_res_t& src_res = td.src_adv_res;
    if (src_res.src_res_num > 0) {
        src_adv_t& src_info = src_res.src_info[0];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) { continue; }
            advt_data_t* adv = *it;
            feed::tiptop::AdvInfo* adv_info = feedCacheInfo.add_adv_info();
            if (!adv_info) {
                continue;
            }
            adv_info->set_idea_id(adv->idea_id);
            adv_info->set_user_id(adv->user_id);
            if (!adv->subject.empty()){
                adv_info->set_subject(adv->subject.c_str());
            }
            if (!adv->brand.empty()) {
                adv_info->set_brand(adv->brand.c_str());
            }
            if (!adv->title.empty()) {
                adv_info->set_title(adv->title.c_str());
            }
            adv_info->set_mt_id(adv->mt_id);
            adv_info->set_ori_mt_id(adv->ori_mt_id);
            adv_info->set_bid(adv->bid());
            adv_info->set_qleft(adv->ctrq);

            if (g_switches_on(switch_tiptop_to_lastest_meg_trade)) {
                adv_info->set_trade(adv->trade2_meg);
            } else {
                adv_info->set_trade(adv->meg_trade2);
            }

            if (g_switches_on(rank_control_extra_info_to_tiptop)) {
                adv_info->set_entity_id_new(adv->entity_id_new);
                adv_info->set_ori_title_sign(adv->ori_title_sign);
                adv_info->set_video_sign(adv->video_sign);
                adv_info->set_target_url_sign(adv->ori_target_url_sign);
                for (uint32_t idx = 0; idx < adv->pic_csid64.size(); ++idx) {
                    adv_info->add_pic_csid64(adv->pic_csid64[idx]);
                    CDEBUG_LOG("nar idx[%u] csid64[%lu]", idx, adv->pic_csid64[idx]);
                }
                CDEBUG_LOG("nar entity_id[%lu] title_sign[%lu] video_sign[%lu] ori_target_url_sign[%lu] ", 
                        adv->entity_id_new, adv->ori_title_sign, adv->video_sign, adv->ori_target_url_sign);
            }

            if (g_switches_on(nar_add_asq_dnn_layer_data)) {
                for (size_t idx = 0; idx < adv->asq_dnn_layer_data.embedding_size(); ++idx) {
                    adv_info->add_asq_dnn_layer_data(adv->asq_dnn_layer_data.embedding(idx));
                    CDEBUG_LOG("asq_dnn_layer_data idx[%zu] val[%f]", 
                            idx, adv->asq_dnn_layer_data.embedding(idx));
                }
                CDEBUG_LOG("adv[%lu] asq_dnn_layer_data vec_size[%d]", 
                        adv->idea_id, adv->asq_dnn_layer_data.embedding_size());
            }
            
            adv_info->set_ad_type(adv->ad_type);
            adv_info->set_rank(adv->rank);
            adv_info->set_position(adv->position);
            adv_info->set_position_step(adv->position_step);
            if (!adv->feed_ad_entity_tag.empty()) {
                adv_info->set_entity(adv->feed_ad_entity_tag.c_str());
            }
            adv_info->set_adv_quality_level(adv->adv_quality_level);
            for (int i = 0; i < adv->idea_gr_position_whitelist.size(); ++i) {
                adv_info->add_idea_gr_position_whitelist(adv->idea_gr_position_whitelist[i]);
            }
            if (g_switches_on(add_tiptop_posq_thr_redis_info)
                    || g_switches_on(add_tiptop_posq_thr_redis_info_v2)) {
                adv_info->set_bid_type(adv->bid_type);
                adv_info->set_ocpm_level(adv->ocpm_level);
                adv_info->set_ocpc_level(adv->ocpc_level);
            }

            if (g_switches_on(enable_rcv_pass_through) && (aspreq_data.is_nar_switch == 1)) {
                auto& rcv_name_map = adv->rcv_name_to_pass_through;
                CDEBUG_LOG("adv[%lu] copy_assign_to_rcv_pb start, rcv_name_map: [%zu]", 
                            adv->idea_id, rcv_name_map.size());
                for (auto pass_iter = rcv_name_map.begin(); pass_iter != rcv_name_map.end(); ++pass_iter) {
                    feed::tiptop::RcvInfo* rcv_info = adv_info->add_rcv_info();
                    if (rcv_info != nullptr) {
                        rcv_info->set_rcv_name((pass_iter->first).c_str());
                        const rcv_pass_through_t& pass_through = pass_iter->second;

                        // 设置i域相关内容
                        pass_through.copy_assign_to_rcv_pb(rcv_info);
                        CDEBUG_LOG("adv[%lu] copy_assign_to_rcv_pb done [%s]", 
                            adv->idea_id, rcv_info->ShortDebugString().c_str());
                    }
                }
            }

            if (g_switches_on(nar_add_sort_and_price_info)) {
                adv_info->set_winfo_id(adv->winfo_id);
                adv_info->set_unit_id(adv->unit_id);
                adv_info->set_roiq(adv->roiq);
                adv_info->set_mincpm(adv->mincpm);
                adv_info->set_minbid(adv->minbid);
                adv_info->set_ori_bid(adv->ori_bid);
                adv_info->set_price(adv->price());
                adv_info->set_old_price(adv->price());
                adv_info->set_old_rank(adv->rank);
                adv_info->set_pricesort_q(adv->pricesort_q);
                adv_info->set_multarget_pricesort_score(adv->multarget_pricesort_score);
                adv_info->set_ue_loss(adv->ue_loss);
                adv_info->set_feed_ad_entity_sign(adv->feed_ad_entity_sign);
                adv_info->set_charge_method_tag(adv->charge_method_tag);
                adv_info->set_charge_method(adv->charge_method);
                adv_info->set_is_reshow_bid_adjust(adv->is_reshow_bid_adjust);
                adv_info->set_ocpc_click_mt_cut_price_bid(adv->ocpc_click_mt_cut_price_bid);
                adv_info->set_is_ori_price_negative(adv->is_ori_price_negative);
                adv_info->set_price_tax_val(adv->price_tax_val);
                adv_info->set_price_support_ratio(adv->price_support_ratio);
                adv_info->set_rrate(adv->rrate);
                adv_info->set_pricesort_dislikeq(adv->pricesort_dislikeq);
                adv_info->set_dislikeq(adv->dislikeq);
                adv_info->set_adv_quality_ubmq_ue_loss(0.0); // to be deleted
                adv_info->set_richq_ubmq_ue_loss(0.0); // to be deleted.
                adv_info->set_reapeated_eshow_ubmq_ue_loss(0.0); // to be deleted
                adv_info->set_boost_cpm_delta(adv->boost_cpm_delta);
                adv_info->set_boost_cpm_delta_by_mining_type(0.0); // to be deleted
                adv_info->set_add_delta_cpm_adv(adv->add_delta_cpm_adv);
                adv_info->set_new_boost_spend_budget(adv->new_boost_spend_budget);
                adv_info->set_boost_cpm_base(adv->boost_cpm_base);
                adv_info->set_is_boost(adv->is_boost);
                adv_info->set_feedpayq_bid_ratio(adv->feedpayq_bid_ratio);

                std::set<int>& rank_blklist_set = adv->idea_rank_blklist_set;
                std::set<int>::iterator rank_iter = rank_blklist_set.begin();
                for (; rank_iter != rank_blklist_set.end(); ++rank_iter) {
                    adv_info->add_idea_rank_blklist(*rank_iter);
                    CDEBUG_LOG("nar add_idea_rank_blklist rank[%d]", *rank_iter);
                }
                    
                feed::tiptop::boost_info_t* boost_info = adv_info->mutable_boost_info();
                if (!boost_info) {
                    continue;
                }
                boost_info->set_boost_id(adv->boost_info.boost_id);
                boost_info->set_boost_type(adv->boost_info.boost_type);
                boost_info->set_boost_target_budget(adv->boost_info.boost_target_budget);
                boost_info->set_boost_budget_cost(adv->boost_info.boost_budget_cost);
                boost_info->set_trade_boost_cpm_coef(adv->boost_info.trade_boost_cpm_coef);
                boost_info->set_cpm_boost(adv->boost_info.cpm_boost);
                boost_info->set_is_boost_budget(adv->boost_info.is_boost_budget);
                boost_info->set_is_boost_adv(adv->boost_info.is_boost_adv);
                boost_info->set_boost_unit_score(adv->boost_info.boost_unit_score);
                CDEBUG_LOG("nar record boost_id[%lu] adv_info.boost_id[%u]", 
                        adv->boost_info.boost_id, boost_info->boost_id());
            }

            if (g_switches_on(nar_add_adv_com_idea_id)) {
                adv_info->set_com_idea_id(adv->com_idea_id);
            }

            if (g_switches_on(bank_account_for_nar)){
                adv_info->set_price_adjust_mode((uint32_t)adv->price_adjust_mode_for_nar);
                adv_info->set_bank_account_delta_price(adv->bank_account_delta_price_for_nar);
                //bank account字段,默认as透传（兼容tiptop 未修改price成功的流量，修改成功流量会重新覆盖）. 用于pb日志记录tiptop计算的bank account修改前的price
                adv_info->set_price_before_bank_account(adv->price_before_bank_account_for_nar);

                CDEBUG_LOG("bank_account_for_nar after unit_id[%lu] set adv_info"
                        "set_price_adjust_mode[%u], set_bank_account_delta_price[%u] set_price_before_bank_account[%u]", 
                        adv->unit_id, adv_info->price_adjust_mode(),
                        adv_info->bank_account_delta_price(), adv_info->price_before_bank_account());
            }
        }
    }
    // write to redis
    if (!feedCacheInfo.SerializeToString(&res_pb_str)) {
        CWARNING_LOG("fail to serialize redis info[%s] to string",
                feedCacheInfo.ShortDebugString().c_str());
        return -1;
    }
    CDEBUG_LOG("res_pb_size:%u, serialize redis info[%s] to string",
            res_pb_str.size(), feedCacheInfo.ShortDebugString().c_str());
    return 0;
}

int ResponseProcessModule::get_empty_ttl_by_src(im::remix::QueryContext *q_ctx) {
    uint32_t key_ttl = PD()->redis_conf->bes_cache_empty_key_ttl();
    if (q_ctx == NULL) {
        return key_ttl;
    }
    uint32_t size = PD()->redis_conf->redis_src_infos_size();
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    for (size_t i = 0; i < size; ++i) {
        if (src_id == PD()->redis_conf->redis_src_infos(i).src_id()) {
            const char* tu = td.aspreq_data.chargelog[0].tu;
            const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
            auto& info = PD()->redis_conf->redis_src_infos(i);
            if (info.has_appsid_empty_ttl_black_list() && info.appsid_empty_ttl_black_list()[0] != '\0'
                    && is_string_in_config(info.appsid_empty_ttl_black_list(), app_sid)) {
                CDEBUG_LOG("hit appsid_empty_ttl_black_list, not set"); 
                break;
            }
            if (info.has_appsid_empty_ttl_white_list() && info.appsid_empty_ttl_white_list()[0] != '\0'
                    && !is_string_in_config(info.appsid_empty_ttl_white_list(), app_sid)) {
                CDEBUG_LOG("not hit appsid_empty_ttl_white_list, not set"); 
                break;
            }
            if (info.has_tu_empty_ttl_black_list() && info.tu_empty_ttl_black_list()[0] != '\0'
                    && is_string_in_config(info.tu_empty_ttl_black_list(), tu)) {
                CDEBUG_LOG("hit tu_empty_ttl_black_list, not set");
                break;
            }
            if (info.has_tu_empty_ttl_white_list() && info.tu_empty_ttl_white_list()[0] != '\0'
                    && !is_string_in_config(info.tu_empty_ttl_white_list(), tu)) {
                CDEBUG_LOG("not hit tu_empty_ttl_white_list, not set");
                break;
            }
            key_ttl = info.appsid_empty_key_ttl();
            CDEBUG_LOG("set empty cache key_ttl as %d", key_ttl);
            break;
        }
    }
    return key_ttl;
}

int ResponseProcessModule::get_redis_ttl_by_src(im::remix::QueryContext *q_ctx) {
    uint32_t key_ttl = PD()->redis_conf->bes_cache_key_ttl();
    if (q_ctx == NULL) {
        return key_ttl;
    }
    uint32_t size = PD()->redis_conf->redis_src_infos_size();
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    for (size_t i = 0; i < size; ++i) {
        if (src_id == PD()->redis_conf->redis_src_infos(i).src_id()) {
            if (!g_switches_on(enable_tu_appsid_ttl)) {
                key_ttl = PD()->redis_conf->redis_src_infos(i).key_ttl();
                break;
            }
            const char* tu = td.aspreq_data.chargelog[0].tu;
            const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
            auto& info = PD()->redis_conf->redis_src_infos(i);
            if (info.has_appsid_cache_ttl_black_list() && info.appsid_cache_ttl_black_list()[0] != '\0'
                    && is_string_in_config(info.appsid_cache_ttl_black_list(), app_sid)) {
                CDEBUG_LOG("hit appsid_cache_ttl_black_list, not set"); 
                break;
            }
            if (info.has_appsid_cache_ttl_white_list() && info.appsid_cache_ttl_white_list()[0] != '\0'
                    && !is_string_in_config(info.appsid_cache_ttl_white_list(), app_sid)) {
                CDEBUG_LOG("not hit appsid_cache_ttl_white_list, not set"); 
                break;
            }
            if (info.has_tu_cache_ttl_black_list() && info.tu_cache_ttl_black_list()[0] != '\0'
                    && is_string_in_config(info.tu_cache_ttl_black_list(), tu)) {
                CDEBUG_LOG("hit tu_cache_ttl_black_list, not set");
                break;
            }
            if (info.has_tu_cache_ttl_white_list() && info.tu_cache_ttl_white_list()[0] != '\0'
                    && !is_string_in_config(info.tu_cache_ttl_white_list(), tu)) {
                CDEBUG_LOG("not hit tu_cache_ttl_white_list, not set");
                break;
            }
            CDEBUG_LOG("set key_ttl as %d", key_ttl);
            key_ttl = info.key_ttl();
            break;
        }
    }
    return key_ttl;
}

char CACHE_COMPLEMENT_ADVS_DICT[] = "cache_complement_advs_dict";
int ResponseProcessModule::cache_complement_advs(
        im::remix::QueryContext *q_ctx){
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);
    ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);
    ls_cache_info& cache_info = td._ls_cache_info;
    std::unordered_set<uint64_t> unit_dedup_set;
    std::unordered_map<uint64_t, uint32_t> entity_count_map;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    adv_list_t& advlist = cache_info.cache_adv_list;
    uint32_t bes_cache_complement_total_limit = PD()->global_params_conf->bes_cache_complement_total_limit();
    uint32_t sum_complement_num = 0;
    for (iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        unit_dedup_set.insert(adv->unit_id);
        if (entity_count_map.count(adv->entity_id_new) == 0) {
            entity_count_map[adv->entity_id_new] = 0;
        }
        entity_count_map[adv->entity_id_new] += 1;
    }
    for (const uint64_t& entity_id : PD()->global_params_conf->bes_cache_complement_entity_ids()) {
        if (sum_complement_num >= bes_cache_complement_total_limit) {
            break;
        }
        const feed::feedas::new_dict::z::CacheComplementAdvsDict::V* complement_ptr;
        bool is_install = false;
        uint32_t entity_adv_count = 0;
        uint32_t complement_num = 0;
        if ((complement_ptr = CacheComplementAdvsDict::seek(tu, entity_id)) != NULL) {
            int app_bits_size = complement_ptr->app_bits_size();
            if (app_bits_size == 0) {
                is_install = true; 
            }
            for (int i = 0; i < app_bits_size; ++i) {
                uint32_t app_bit = complement_ptr->app_bits(i);
                uint32_t iad_ex_idx = app_bit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                if (iad_ex_idx < td.aspreq_data.iad_ex_list.size()) {
                    uint64_t iad_id = td.aspreq_data.iad_ex_list[iad_ex_idx];
                    uint32_t bit_idx = app_bit & REALTIME_APP_IAD_ID_POS_MASK;
                    uint64_t iad_id_match = iad_id & (((uint64_t) 1) << bit_idx);
                    if (iad_id_match > 0) {
                        is_install = true;
                        CDEBUG_LOG("entity[%llu] app[%lu] is installed", entity_id, app_bit);
                        break;
                    }
                } 
            }
            if (is_install == false) {
                continue;
            }
            uint32_t complement_limit = complement_ptr->complement_limit();
            
            if (entity_count_map.find(entity_id) != entity_count_map.end()) {
                entity_adv_count = entity_count_map[entity_id];
            }
            if (entity_adv_count >= complement_limit) {
                continue;
            } else {
                complement_num = complement_limit - entity_adv_count;
                CDEBUG_LOG("entity[%llu] need complement adv_num[%lu]", entity_id, complement_num);
            }
            int ads_info_size = complement_ptr->ads_info_size();
            for (int i = 0; i < ads_info_size && complement_num > 0 && sum_complement_num < bes_cache_complement_total_limit; ++i) {
                uint64_t cur_unit_id = complement_ptr->ads_info(i).unitid();
                if (unit_dedup_set.find(cur_unit_id) != unit_dedup_set.end()) {
                    continue;
                }
	            advt_data_t* adv = td.adv_pool.allocate();
                if (adv == NULL) {
                    CFATAL_LOG("adv pool allocate return null");
                    return -1;
                }
                adv->unit_id = cur_unit_id;
                adv->idea_id = complement_ptr->ads_info(i).ideaid();
                adv->match_type = complement_ptr->ads_info(i).matchtype();
                adv->winfo_id = complement_ptr->ads_info(i).winfoid();
                adv->orig_ctrq = complement_ptr->ads_info(i).orig_ctrq();
                adv->orig_roiq = complement_ptr->ads_info(i).orig_roiq();
                adv->mining_type = complement_ptr->ads_info(i).mining_type();
                adv->ad_type = complement_ptr->ads_info(i).ad_type();
                adv->deeproiq = complement_ptr->ads_info(i).deeproiq();
                adv->ori_deeproiq = complement_ptr->ads_info(i).ori_deeproiq();
                adv->eplayq = complement_ptr->ads_info(i).eplayq();
                adv->bsroiq = complement_ptr->ads_info(i).bs_roiq();
                adv->ctcvrq_value = complement_ptr->ads_info(i).ctcvrq_value();
                adv->plan_id = complement_ptr->ads_info(i).planid();
                adv->assistq_value[0].qvalue = complement_ptr->ads_info(i).besassistq();
                adv->assistq_value[0].model_id = complement_ptr->ads_info(i).besassistq_model_id();
                adv->assistq_value[0].valid = complement_ptr->ads_info(i).besassistq_valid();
                adv->is_rta = complement_ptr->ads_info(i).is_rta();
                adv->ctrq = complement_ptr->ads_info(i).ctrq();
                adv->bid = complement_ptr->ads_info(i).bid();
                adv->remain_deeproiq = complement_ptr->ads_info(i).remain_deeproiq();
                adv->product_set_id = complement_ptr->ads_info(i).product_set_id();

                for (int j = 0; j < complement_ptr->ads_info(i).product_list_size(); ++j) {
                    adv->product_list.emplace_back(complement_ptr->ads_info(i).product_list(j));
                }
                for (int j = 0; j < complement_ptr->ads_info(i).trigger_channel_list_size(); ++j) {
                    adv->pa_product_trigger_type_list.emplace_back(complement_ptr->ads_info(i).trigger_channel_list(j));
                }
                for (int j = 0; j < complement_ptr->ads_info(i).pdsq_list_size(); ++j) {
                    adv->pa_pdsq_list.emplace_back(complement_ptr->ads_info(i).pdsq_list(j));
                }
                for (int j = 0; j < complement_ptr->ads_info(i).page_id_list_size(); ++j) {
                    adv->store_page_list.emplace_back(complement_ptr->ads_info(i).page_id_list(j));
                }
                advlist.insert_adv(adv);
                unit_dedup_set.insert(cur_unit_id);
                complement_num--;
                sum_complement_num++;
                CDEBUG_LOG("entity[%llu] add adv[%llu] unit_id[%llu] ctrq[%lu] bid[%lu] ad_type[%lu]", 
                                entity_id, adv->idea_id, adv->unit_id, adv->ctrq, adv->bid(), adv->ad_type);
            }
        }
    }
    return 0;
}

char TU_KEY_TTL_LIST[] = "tu_key_ttl_list";
int ResponseProcessModule::cache_advs_to_redis(
        im::remix::QueryContext *q_ctx){

    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);
    ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);
    ls_cache_info& cache_info = td._ls_cache_info;
    std::vector<bsl::string> redis_keys;
    std::vector<std::string> serialize_datas;
    std::vector<double> ratios;
    uint32 key_ttl = 0;
    //TODO 确认下FIRST_PRIORITY是否使用
    if (g_switches_on(add_bes_cache)) {
        if (cache_info.cache_type != 0 || (cache_info.cache_priority != FIRST_PRIORITY && 
                    td._ls_cache_info.cache_priority != BES_CACHE_PRIORITY)){
            return -1;
        }
    } else {
        if (cache_info.cache_priority != FIRST_PRIORITY) {
            return -1;
        }
    }
    if (g_switches_on(session_cache_optimization)) {
       if (td.src_adv_res.src_info[0].src_advlist.size() == 0) {
            CDEBUG_LOG("advlist is null, skip session cache");
            return -1;
        }
    } 
    adv_list_t& advlist = cache_info.cache_adv_list;
    if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
        if (bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
            if (g_switches_on(cache_dedup_opt)) {
                cache_adv_dedup_proc_v2(&advlist);
            }
        }
    } else {
        if (g_switches_on(cache_dedup_opt)) {
            cache_adv_dedup_proc_v2(&advlist);  
        }
    }
    if (g_switches_on(bes_cache_complement_adv) 
        && PD()->global_params_conf->bes_cache_complement_entity_ids_size() > 0
        && PD()->global_params_conf->bes_cache_complement_total_limit() > 0) {
        cache_complement_advs(q_ctx);
    }

    if (td.hit_tu_level && g_switches_on(enable_bes_mget_redis_new)) {
        if (!set_redis_write_keys(td, ratios)) {
            CDEBUG_LOG("set_redis_write_keys fail");
            return -1;
        }
    }

    if (g_switches_on(enable_beslite_ttl)) {
        set_redis_key_ttl(q_ctx, key_ttl);
        if (g_switches_on(disable_zero_ttl) && !key_ttl) {
            CDEBUG_LOG("don't cache because ttl is 0");
            return 0;
        }
    }

    LiteSearchRedisCache liteSearchRedisCache;
    std::vector<LiteSearchRedisCache> liteSearchRedisCacheTu;
    auto& tu_list = td._ls_cache_info.tu_cpm_list;
    liteSearchRedisCacheTu.clear();
    liteSearchRedisCacheTu.resize(tu_list.size());
    uint32_t adv_cache_type = PD()->redis_conf->adv_cache_type(); 
    liteSearchRedisCache.set_cache_type(adv_cache_type);
    CDEBUG_LOG("liteSearchRedisCache set adv_cache_type[%u], advlist_size[%u]", 
            adv_cache_type, advlist.size());
    int count = 0;
    uint32_t cache_truncate_num = PD()->cache_type_strategy_conf->cache_truncate_num();
    int bs_matchtype_count = PD()->global_params_conf->bs_matchtype_count();

    bool is_bes_ceplayq_req = false;
    if (g_switches_on(bes_ceplayq_to_cache)
            && is_src_in_config(PD()->global_params_conf->eplay_convq_srcids(), TD(q_ctx).aspreq_data.src_id[0])) {
        is_bes_ceplayq_req = true;
        CDEBUG_LOG("srcid[%d] is_bes_ceplayq_req[%d]", TD(q_ctx).aspreq_data.src_id[0], is_bes_ceplayq_req);
    }

    bool found = false;
    for (iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }

        if (g_switches_on(fix_bes_as_check_matchtype_valid)) {
            if (adv->match_type > bs_matchtype_count) {
                if (bit_true(cache_info.cache_product, CACHE_PRODUCT_PA) ||
                    bit_true(cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                    if (!(adv->ad_type == STORE_PRODUCT_AD_TYPE || adv->ad_type == PA_CAMPAIGN_AD_TYPE 
                            || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE ||
                            adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE)) {
                        CWARNING_LOG("invalid matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                        continue;
                    }
                    CDEBUG_LOG("add effective pa adv, matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                } else {
                    CWARNING_LOG("invalid matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                    continue;
                }
            }
        }

        CacheAdvItem* cacheAdvItem = nullptr;
        if (td.hit_tu_level && g_switches_on(enable_bes_mget_redis_new)) {
            cacheAdvItem = liteSearchRedisCache.add_cache_adv_list();
        } else if (td.hit_tu_level && g_switches_on(enable_bes_mget_redis)) {
            bsl::string redis_key;
            std::string serialize_data;
            double cpm_level_ratio = PD()->global_params_conf->cpm_level_ratio();
            double cal_cpm = (double)adv->ctrq * adv->bid / Q_FACTOR * 1000 * cpm_level_ratio;
            for (size_t i = 0; i < tu_list.size(); ++i) {
                if (cal_cpm >= tu_list[i].second) {
                    cacheAdvItem = liteSearchRedisCacheTu[i].add_cache_adv_list();
                    found = true;
                    break;
                }
            }
        } else {
            cacheAdvItem = liteSearchRedisCache.add_cache_adv_list();
            found = true;
        }
        if (cacheAdvItem == NULL){
            continue;
        }

        if (!g_switches_on(fix_bes_as_check_matchtype_valid)) {
            if (g_switches_on(bes_as_check_matchtype_valid)) {
                if (adv->match_type > FLAGS_bs_matchtype_count) {
                    if (bit_true(cache_info.cache_product, CACHE_PRODUCT_PA) ||
                            bit_true(cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                        if (!(adv->ad_type == STORE_PRODUCT_AD_TYPE || adv->ad_type == PA_CAMPAIGN_AD_TYPE 
                                    || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE ||
                                    adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE)) {
                            CWARNING_LOG("invalid matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                            continue;
                        }
                        CDEBUG_LOG("add effective pa adv, matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                    } else {
                        CWARNING_LOG("invalid matchtype:%u winfo:%lu", adv->match_type, adv->winfo_id);
                        continue;
                    }
                }
            }
        }

        cacheAdvItem->set_ideaid(adv->idea_id);
        cacheAdvItem->set_matchtype(adv->match_type);
        if (g_switches_on(cache_adv_add_fields)) {
            cacheAdvItem->set_unitid(adv->unit_id);
            cacheAdvItem->set_planid(adv->plan_id);
            CDEBUG_LOG("cache adv[%lu] add unit_id[%lu] plan_id[%lu]",
                    adv->idea_id, adv->unit_id, adv->plan_id);
        }
        if ((FLAGS_enable_cache_pa && g_switches_on(enable_cache_pa)) || 
                (FLAGS_enable_cache_pa_common && g_switches_on(enable_cache_pa_common))) {
            if (is_pass_poster_csid_check(adv->ad_type)) {
                if (g_switches_on(dpa_cache_use_nad_matchtype)) {
                    cacheAdvItem->set_matchtype(adv->match_type);
                    CDEBUG_LOG("dpa cache adv, set matchtype:%lu pa_matchtype:%lu winfo:%lu adtype:%lu", 
                            adv->match_type, 
                            adv->pa_adv_trigger_type, 
                            adv->winfo_id,
                            adv->ad_type
                    );
                } else {
                    cacheAdvItem->set_matchtype(adv->pa_adv_trigger_type);
                }
            }
        }
    
        cacheAdvItem->set_winfoid(adv->winfo_id);
        cacheAdvItem->set_bucket(adv->plan_id % 4);
        cacheAdvItem->set_orig_ctrq(adv->orig_ctrq);
        cacheAdvItem->set_orig_roiq(adv->orig_roiq);
        if (g_switches_on(record_mining_type_list)) {
            for (int i = 0; i < adv->mining_type_trigger_list.size(); i++) {
                cacheAdvItem->add_mining_type_trigger_list(adv->mining_type_trigger_list[i]);
            }
            CDEBUG_LOG("cache adv[%lu] with %llu mining_types",
                    adv->idea_id, adv->mining_type_trigger_list.size());
        }
        if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
            if (bit_true(cache_info.cache_product, CACHE_PRODUCT_PA) ||
                    bit_true(cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                if (adv->ad_type == PA_PRODUCT_AD_TYPE) {
                    do {
                    cacheAdvItem->set_product_set_id(adv->product_set_id);
                    if (adv->pa_pdsq_list.size() != adv->product_list.size() ||
                            adv->product_list.size() != adv->pa_product_trigger_type_list.size()) {
                        CWARNING_LOG("pa product list size[%u], product trigger type list[%u], pdsq list[%u] not equal.",
                                adv->product_list.size(), adv->pa_product_trigger_type_list.size(),
                                adv->pa_pdsq_list.size());
                        break;
                    }
                    for (int i = 0; i < adv->product_list.size(); ++i) {
                        ProductInfo* product_item = cacheAdvItem->add_product_list();
                        if (product_item == NULL) {
                            continue;
                        }
                        product_item->set_product_id(adv->product_list[i]);
                        product_item->set_trigger_channel(adv->pa_product_trigger_type_list[i]);
                        product_item->set_pdsq(adv->pa_pdsq_list[i]);
                    }
                    } while (false);
                } else if (adv->ad_type == STORE_PRODUCT_AD_TYPE) {
                    do {
                    if (g_switches_on(cache_store_fix)) {
                        if (adv->product_list.size() != adv->store_page_list.size()) {
                            CWARNING_LOG("store list size[%u], store page list[%u] not equal.",
                                    adv->product_list.size(), adv->store_page_list.size());
                            break;
                        }
                        for (int i = 0; i < adv->product_list.size(); ++i) {
                            StoreInfo* store_item = cacheAdvItem->add_store_list();
                            if (store_item == NULL) {
                                continue;
                            }
                            store_item->set_store_id(adv->product_list[i]);
                            store_item->set_page_id(adv->store_page_list[i]);
                        }
                    } else {
                        if (adv->store_list.size() != adv->store_page_list.size()) {
                            CWARNING_LOG("store list size[%u], store page list[%u] not equal.",
                                    adv->store_list.size(), adv->store_page_list.size());
                            break;
                        }
                        for (int i = 0; i < adv->store_list.size(); ++i) {
                            StoreInfo* store_item = cacheAdvItem->add_store_list();
                            if (store_item == NULL) {
                                continue;
                            }
                            store_item->set_store_id(adv->store_list[i]);
                            store_item->set_page_id(adv->store_page_list[i]);
                        }
                    }
                    } while (false);
                }
            }
        }
        if (g_switches_on(enable_cache_with_bs_roiq)) {
            cacheAdvItem->set_bs_roiq(adv->bsroiq);
            cacheAdvItem->set_bs_cali_roiq(adv->ctcvrq_value);
            CDEBUG_LOG("bs roiq cache print: put cache adv[%lu], bs roiq[%u], bs cali roiq[%u]", 
                    adv->idea_id, cacheAdvItem->bs_roiq(), cacheAdvItem->bs_cali_roiq());
        }
        if (g_switches_on(enable_cache_with_bs_deeproiq)) {
            cacheAdvItem->set_bs_deeproiq(adv->bsdeeproiq_value);
            CDEBUG_LOG("bs deeproiq cache print: put cache adv[%lu], bs deeproiq[%u]", 
                    adv->idea_id, cacheAdvItem->bs_deeproiq());
        }

        if (g_switches_on(bes_assistq_into_cache) && adv->assistq_value[0].valid) {
            cacheAdvItem->set_besassistq(adv->assistq_value[0].qvalue);
            cacheAdvItem->set_besassistq_model_id(adv->assistq_value[0].model_id);
            CDEBUG_LOG("besassistq cache: put cache adv[%lu], besassistq[%lu], besassistq_model_id[%lu]",
                    adv->idea_id, cacheAdvItem->besassistq(), cacheAdvItem->besassistq_model_id());
        }

        if (is_bes_ceplayq_req) {
            cacheAdvItem->set_ceplayq(adv->ori_ceplayq);
            cacheAdvItem->set_eplay_convq(adv->ori_eplay_convq);
            CDEBUG_LOG("ceplayq cache: put cache adv[%lu], ceplayq[%lu], eplay_convq[%lu]",
                    adv->idea_id, cacheAdvItem->ceplayq(), cacheAdvItem->eplay_convq());
        }

        if (g_switches_on(bes_cache_write_deeproiq)) {
            if (g_switches_on(fix_bes_cache_ori_deeproiq)) {
                cacheAdvItem->set_deeproiq(adv->ori_deeproiq);
                CDEBUG_LOG("set cache adv[%lu] ori_deeproiq[%u]", adv->idea_id, cacheAdvItem->deeproiq());
            } else {
                cacheAdvItem->set_deeproiq(adv->deeproiq);
            }
        }
        if (g_switches_on(enable_bes_remaindeeproiq_framework)) {
            cacheAdvItem->set_remain_deeproiq(adv->remain_deeproiq);
            CDEBUG_LOG("set cache adv[%lu] remain_deeproiq[%u]", adv->idea_id, cacheAdvItem->remain_deeproiq());
        }
        if (g_switches_on(enable_bes_delaydeeproiq)) {
            cacheAdvItem->set_delay_deeproiq(adv->delay_deeproiq);
            CDEBUG_LOG("set cache adv[%lu] delay_deeproiq[%u]", adv->idea_id, cacheAdvItem->delay_deeproiq());
        }
        if (g_switches_on(enable_bes_winq_param2)) {
            cacheAdvItem->set_winq_param2(adv->winq_param2);
            CDEBUG_LOG("set cache adv[%lu] winq_param2[%u]", adv->idea_id, cacheAdvItem->winq_param2());
        }
        if (g_switches_on(enable_bes_winq_request)) {
            cacheAdvItem->set_winq(adv->winq);
            CDEBUG_LOG("set cache adv[%lu] winq[%u]", adv->idea_id, cacheAdvItem->winq());
        }
        if (g_switches_on(enable_bes_remarketq_framework)) {
            cacheAdvItem->set_remarketq(adv->remarketq);
            CDEBUG_LOG("set cache adv[%lu] remarketq[%u]", adv->idea_id, cacheAdvItem->remarketq());
        }
        if (g_switches_on(bes_cache_add_mining_type)) {
            cacheAdvItem->set_mining_type(adv->mining_type);
        }
        if (g_switches_on(rta_session_cache)) {
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                if (adv->ad_type == STORE_PRODUCT_AD_TYPE || adv->ad_type == PA_CAMPAIGN_AD_TYPE 
                        || adv->ad_type == PA_PRODUCT_AD_TYPE || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE 
                        || adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE) {
                    cacheAdvItem->set_ad_type(AD_TYPE_PA);
                } else {
                    if (adv->is_rta) {
                        cacheAdvItem->set_ad_type(AD_TYPE_RTA);
                    } else {
                        cacheAdvItem->set_ad_type(AD_TYPE_DEFAULT);
                    }
                }
            } else {
                if (adv->is_rta) {
                    cacheAdvItem->set_ad_type(AD_TYPE_RTA);
                } else {
                    cacheAdvItem->set_ad_type(AD_TYPE_DEFAULT);
                }
            }
            CDEBUG_LOG("response module, cache adv[%lu], cache_ad_type[%u], adv_type[%u]", 
                    adv->idea_id, cacheAdvItem->ad_type(), adv->ad_type);
        }

        if (td.hit_tu_level && g_switches_on(enable_bes_mget_redis_new)) {
            bsl::string redis_key;
            std::string serialize_data;
            double cpm_level_ratio = PD()->global_params_conf->cpm_level_ratio();
            bool use_tu_ratio = (ratios.size() == tu_list.size());
            for (size_t i = 0; i < tu_list.size(); ++i) {
                if (use_tu_ratio) {
                    cpm_level_ratio = ratios[i];
                }
                double cal_cpm = (double)adv->ctrq * adv->bid / Q_FACTOR * 1000 * cpm_level_ratio;
                if (cal_cpm >= tu_list[i].second || g_switches_on(disable_cpm_level)) {
                    CacheAdvItem* cacheAdvItemNew = liteSearchRedisCacheTu[i].add_cache_adv_list();
                    cacheAdvItemNew->CopyFrom(*cacheAdvItem);
                    found = true;
                }
            }
        }
        
        ++count;
    }

    if (!found) {
        CDEBUG_LOG("low cpm, skip write redis");
        if (advlist.size() != 0) {
            cur_ctx->_write_res_num.emplace_back(0);
        }
        if(!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0 || advlist.size() != 0) {
            return 0;
        } else if (g_switches_on(use_empty_cache_tu_blacklist)) {
            if (td.tu_in_empty_blacklist || EmptyCacheTuBlacklist::seek(td.aspreq_data.chargelog[0].tu) != NULL) {
                CDEBUG_LOG("tu[%s] in enpty_cache_tu_blacklist", td.aspreq_data.chargelog[0].tu);
                return 0;
            }
        }
    }

    uint64_t cur_time = base::gettimeofday_s();
    if (td.hit_tu_level) {
        uint32_t exp_id = PD()->global_params_conf->tu_mapping_dict_exp();
        bool has_device = (td.aspreq_data.device_id[0] != '\0'
                || (g_switches_on(supply_device_id) && td.device_id_cache[0] != '\0'));
        for (size_t i = 0; i < tu_list.size(); ++i) {
            bsl::string redis_key;
            std::string serialize_data;
            char tu[MAX_CHARGELOG_FIELD_LEN] = {0};
            snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s", tu_list[i].first.c_str());
            int src_id = td.aspreq_data.src_id[0];

            if (has_device) {
                if (td.aspreq_data.device_id[0] != '\0'
                        && (!g_switches_on(check_device_id) || !td.invalid_deviceid)) {
                    redis_key.appendf("%s_%s", td.aspreq_data.device_id, tu);
                    CDEBUG_LOG("redis key in write device_id[%s] tu[%s]", td.aspreq_data.device_id, tu);
                } else {
                    redis_key.appendf("%s_%s", td.device_id_cache, tu);
                    CDEBUG_LOG("redis key in write device_id[%s] tu[%s]", td.device_id_cache, tu);
                }
                if (exp_id != 0 && g_switches_on(enable_bes_mget_redis_new)) {
                    redis_key.appendf("_%u", exp_id);
                    CDEBUG_LOG("redis key with exp_id[%s]", redis_key.c_str());
                }

                liteSearchRedisCacheTu[i].set_cache_type(adv_cache_type);
                CDEBUG_LOG("liteSearchRedisCache[%d] set adv_cache_type[%u], advlist_size[%u]",
                        i, adv_cache_type, advlist.size());
                
                if (advlist.size() != 0) {
                    cur_ctx->_write_res_num.emplace_back(liteSearchRedisCacheTu[i].cache_adv_list_size());
                }
                if (liteSearchRedisCacheTu[i].cache_adv_list_size() == 0
                        && (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0)) {
                    continue;
                }
                if (g_switches_on(enable_beslite_ttl)) {
                    liteSearchRedisCacheTu[i].set_lifetime_end(cur_time + key_ttl);
                }
                if (!liteSearchRedisCacheTu[i].SerializeToString(&serialize_data)) {
                    CWARNING_LOG("fail to serialize redis info[%s] to string",
                            liteSearchRedisCacheTu[i].ShortDebugString().c_str());
                    continue;;
                }
            } else {
                CDEBUG_LOG("lack of device_id");
                continue;
            }
            redis_keys.emplace_back(redis_key);
            serialize_datas.emplace_back(serialize_data);
        }
    }
    
    std::string serialize_data;
    if (!td.hit_tu_level) {
        if (liteSearchRedisCache.cache_adv_list_size() == 0
                && (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0)) {
            return -1;
        }

        if (g_switches_on(enable_beslite_ttl)) {
            liteSearchRedisCache.set_lifetime_end(cur_time + key_ttl);
        }

        if (!liteSearchRedisCache.SerializeToString(&serialize_data)) {
            CWARNING_LOG("fail to serialize redis info[%s] to string",
                    liteSearchRedisCache.ShortDebugString().c_str());
            return -1;
        }
        CDEBUG_LOG("write cache info: %s", liteSearchRedisCache.ShortDebugString().c_str());
    }
    bsl::string redis_key;
    if (!g_switches_on(enable_beslite_ttl)) {
        set_redis_key_ttl(q_ctx, key_ttl);
    } else {
        auto beslite_cache_key_ttl = PD()->redis_conf->beslite_cache_key_ttl();
        key_ttl = beslite_cache_key_ttl != 0 ? beslite_cache_key_ttl : key_ttl;
    }

    if (g_switches_on(disable_zero_ttl) && !key_ttl) {
        CDEBUG_LOG("don't cache because ttl is 0");
        return 0;
    }

    if (cache_info.cache_priority == BES_CACHE_PRIORITY) {
        if (g_switches_on(pre_generate_redis_key) &&
            cache_info.redis_key.empty() && (!td.hit_tu_level || !g_switches_on(enable_bes_mget_redis_new))){
            CDEBUG_LOG("redis key is empty, skip redis write");
            return -1;
        } 
        if (g_switches_on(pre_generate_redis_key) && g_switches_on(enable_bes_mget_redis_new)
                && td.hit_tu_level && cache_info.redis_keys.empty()) {
            CDEBUG_LOG("redis keys are empty, skip redis write");
            return -1;
        }

        if (g_switches_on(pre_generate_redis_key)) {
            if (!td.hit_tu_level) {
                redis_key.append(cache_info.redis_key);
            }
        } else if (g_switches_on(cache_tu_assemble)) {
            redis_key.appendf("%s_%s", td.aspreq_data.device_id, cache_info.bes_mapping_tu.c_str());
        } else {
            redis_key.appendf("%s_%s", td.aspreq_data.device_id, td.aspreq_data.chargelog[0].tu);
        }
    } else {
        redis_key.appendf("%s_%s_%s", cache_info.prefix.c_str(), td.aspreq_data.device_id, 
            cache_info.tu_group.c_str());
    }

    //手百cache流量切换redis推全后，只有bes流量走这个逻辑
    {
        CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
        if (cache_redis_client_manager == NULL) {
            CWARNING_LOG("cache_redis_client_manager is null");
            return -1;
        }
        NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
        CDEBUG_LOG("write bes cache redis");
        if (p_redis_client == NULL){
            return -1;
        }
        if (FLAGS_qa_redis_key_seperate) {
            const std::string& qa_redis_key_suffix = PD()->global_params_conf->qa_redis_key_suffix();
            if (!redis_key.empty()) {
                redis_key.appendf("_%s", qa_redis_key_suffix.c_str());
            }
            CDEBUG_LOG("qa_redis_key_suffix change key [%s]", redis_key.c_str());
            for (auto& key : redis_keys) {
                if (!key.empty()) {
                    key.appendf("_%s", qa_redis_key_suffix.c_str());
                }
                CDEBUG_LOG("qa_redis_key_suffix change multi key [%s]", key.c_str());
            }
        }
        if (redis_keys.size() != 0) {
            if (!p_redis_client->msetex_v1(redis_keys, serialize_datas, key_ttl)) {
                CWARNING_LOG("fail to write redis keys");
                if (!g_switches_on(fix_redis_bug)) {
                    return -1;
                }
            }
        } else if (!g_switches_on(bes_cache_write_new_redis)) {
            if (!p_redis_client->setex(redis_key, serialize_data, key_ttl)) {
                CWARNING_LOG("fail to write redis, key[%s] value[%s]",
                        redis_key.c_str(), liteSearchRedisCache.ShortDebugString().c_str());
                if (!g_switches_on(fix_redis_bug)) {
                    return -1;
                }
            }
        } else {
            if (!p_redis_client->async_setex_v1(redis_key, serialize_data, key_ttl)) {
                CWARNING_LOG("fail to write redis, key[%s] value[%s]",
                        redis_key.c_str(), liteSearchRedisCache.ShortDebugString().c_str());
            }
        }
    }
    cache_info.write_redis_status = 1;
    cache_info.cache_count = liteSearchRedisCache.cache_adv_list_size();
    CDEBUG_LOG("redis_key=%s, write success write_count=%d", redis_key.c_str(), liteSearchRedisCache.cache_adv_list_size());

    return 0;
}
im::remix::remix_ret_t ResponseProcessModule::handle_data(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    b2log::ImResField im_res_print;

    MriLatencyTracer mri_tracer(&RESPONSE);
    // 设置not true view逻辑中的广告标识
    if (g_switches_on(is_not_trueview)) {
        set_adv_not_true_view_filter(q_ctx);
    }

    // 1. 设置请求级别asplog
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "response_set_query_asp_log");

    set_query_asp_log(q_ctx, im_res_print);
    END_FUNC_TIME_TRACKER(q_ctx, "response_set_query_asp_log");

    //记录所有模块总耗时，打印到asplog中
    if (set_asplog_mixer_total(q_ctx, im_res_print) < 0) {
        CWARNING_LOG("set_asplog_mixer_total failed!  ");
    }

    // 2. 打包请求级别asp_res
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_query_level");
    pack_asp_res_query_level(q_ctx, im_res_print);
    END_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_query_level");

    // 3. 打包广告级别结果和asplog
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_adv_level");
    pack_asp_res_adv_level(q_ctx);
    END_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_adv_level");
    // 4. 打包结果idl
    pack_realtime_asp_res_pb(q_ctx);

    // 5. 打包结果idl
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_idl");
    pack_asp_res_idl(q_ctx);
    END_FUNC_TIME_TRACKER(q_ctx, "response_pack_asp_res_idl");

    BEGIN_FUNC_TIME_TRACKER(q_ctx, "response_auto_predictor_fea");
    set_transfer_predictor_fea_asplog(q_ctx, im_res_print);
    END_FUNC_TIME_TRACKER(q_ctx, "response_auto_predictor_fea");

    if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace)) {
        if (TD(q_ctx).sonar_mgr) {
            TD(q_ctx).sonar_mgr->server_end(q_ctx);
        }
    }

    CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &TD(q_ctx), thread_data_ptr, xbox::xbox_query_context);
    // 6. 指标测试日志,qa维护,线上不会打开,可以留在这里占用检索时间
    write_index_log(q_ctx);
 
    // NOTICE移动到后处理中,这里结束耗时统计,
    // 比较准确的反应返回给上游时的时间
    q_ctx->_all_mods_query_time.end();

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ResponseProcessModule::ocpc_bid_and_coe_monitor(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, im::remix::REMIX_ERROR, "q_ctx is NULL!!!");
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) { continue; }

            int ecom_monitor_type = -1;
            if (g_switches_on(enable_ecom_monitor)) {
                ecom_monitor_type = ubmonitor::mapping_ecom_monitor_idx((*it)->trans_type);
            }
            // 只对ocpc二阶段统计
            if ((*it)->bid_type == OCPC_BID_TYPE &&
                (*it)->ocpc_level == OCPC_SECOND_LEVEL &&
                (*it)->ocpm_level == NO_OCPM_LEVEL) {
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->reach_adjust_coe, "reach_adjust_coe", "ocpc"); 
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_bid * 1.0, "ocpc_bid", "ocpc"); 
                if (g_switches_on(enable_ecom_monitor)) {
                    if (ecom_monitor_type >= 0) {
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->reach_adjust_coe, "ocpc_reach_adjust_coe", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]); 
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_bid * 1.0, "ocpc_ocpc_bid", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]); 
                        CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] reach_adjust_coe[%f] ocpc_bid[%f]",
                                    ecom_monitor_type, (*it)->unit_id, (*it)->reach_adjust_coe, (*it)->ocpc_bid * 1.0);
                    }
                }
                if (g_switches_on(enable_ocpc_feedback_price_ratio)) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_feedback_price_ratio,
                    "ocpc_feedback_price_ratio", "ocpc");
                    if (g_switches_on(enable_ecom_monitor)) {
                        if (ecom_monitor_type >= 0) {
                            ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_feedback_price_ratio,
                                "ocpc_feedback_price_ratio", ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                            CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] ocpc_feedback_price_ratio[%f]",
                                    ecom_monitor_type, (*it)->unit_id, (*it)->ocpc_feedback_price_ratio);
                        }
                    }
                }
                // 监控深度转化反馈系数
                if (g_switches_on(enable_ocpc_deep_ad_coef_monitor) && (*it)->is_ocpc_deep) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_deep_ad_coef, "ocpc_deep_ad_coef", "ocpc");
                    CDEBUG_LOG("ocpc_deep_ad_coef_monitor unitid[%u] ocpc_deep_ad_coef[%f]",
                                     (*it)->unit_id, (*it)->ocpc_deep_ad_coef);
                }
                //修复上面深度转化反馈系数监控
                if (g_switches_on(enable_ocpx_feedback_coe_monitor) && (*it)->reach_adjust_coe_tag != 0) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_deep_ad_coef, "ocpc_deep_feedback_coe", "ocpc");
                    CDEBUG_LOG("ocpc_deep_feedback_coe monitor unitid[%u] ocpc_deep_feedback_coe[%f]", 
                            (*it)->unit_id, (*it)->ocpc_deep_ad_coef);
                    if (g_switches_on(enable_ecom_monitor)) {
                        if (ecom_monitor_type >= 0) {
                            ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_deep_ad_coef, "ocpc_deep_feedback_coe", 
                                ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]); 
                            CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] ocpc_deep_feedback_coe[%f]",
                                ecom_monitor_type, (*it)->unit_id, (*it)->ocpc_deep_ad_coef);
                        }
                    }
                }
                // 监控ocpc浅层转化反馈系数
                if (g_switches_on(enable_ocpx_feedback_coe_monitor) && (*it)->reach_adjust_coe_tag != 1) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->shallow_reach_adjust_coe, "ocpc_shallow_feedback_coe", "ocpc");
                    CDEBUG_LOG("ocpc_shallow_feedback_coe monitor unitid[%u] ocpc_shallow_feedback_coe[%f]",
                                     (*it)->unit_id, (*it)->shallow_reach_adjust_coe);
                    if (g_switches_on(enable_ecom_monitor)) {
                        if (ecom_monitor_type >= 0) {
                            ubmonitor::monitor_record_general_value(q_ctx, (*it)->shallow_reach_adjust_coe, "ocpc_shallow_feedback_coe", 
                                ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                            CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] ocpc_shallow_feedback_coe[%f]",
                                ecom_monitor_type, (*it)->unit_id, (*it)->shallow_reach_adjust_coe);
                        }
                    }
                }
            }

            // 监控ocpm reach_adjust_coe和ocpc_bid
            if (g_switches_on(enable_ocpm_monitor) &&
                    (*it)->bid_type == OCPC_BID_TYPE &&
                    (*it)->ocpc_level == OCPC_SECOND_LEVEL &&
                    (*it)->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->reach_adjust_coe, "reach_adjust_coe", "ocpm");
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_bid * 1.0, "ocpc_bid", "ocpm");
                CDEBUG_LOG("ocpm ocpc_bid_and_coe_monitor unitid[%lu] reach_adjust_coe[%.2f] ocpc_bid[%u]",
                        (*it)->unit_id, (*it)->reach_adjust_coe, (*it)->ocpc_bid);
                if (g_switches_on(enable_ecom_monitor)) {
                    if (ecom_monitor_type >= 0) {
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->reach_adjust_coe, "ocpm_reach_adjust_coe", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]); 
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_bid * 1.0, "ocpm_ocpc_bid", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]); 
                        CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpm: unitid[%u] reach_adjust_coe[%f] ocpc_bid[%f]",
                                    ecom_monitor_type, (*it)->unit_id, (*it)->reach_adjust_coe, (*it)->ocpc_bid * 1.0);
                    }
                }
                
                // 监控ocpm深度转化反馈系数
                if (g_switches_on(enable_ocpx_feedback_coe_monitor) && (*it)->reach_adjust_coe_tag != 0) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_deep_ad_coef, "ocpm_deep_feedback_coe", "ocpm");
                    CDEBUG_LOG("ocpm_deep_feedback_coe monitor unitid[%u] ocpm_deep_ad_coef[%f]",
                                     (*it)->unit_id, (*it)->ocpc_deep_ad_coef);
                    if (g_switches_on(enable_ecom_monitor)) {
                        if (ecom_monitor_type >= 0) {
                            ubmonitor::monitor_record_general_value(q_ctx, (*it)->ocpc_deep_ad_coef, "ocpm_deep_feedback_coe",
                                ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                            CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpm: unitid[%u] ocpm_deep_feedback_coe[%f]",
                                    ecom_monitor_type, (*it)->unit_id, (*it)->ocpc_deep_ad_coef);
                        }
                    }
                }
                // 监控ocpm浅层转化反馈系数
                if (g_switches_on(enable_ocpx_feedback_coe_monitor) && (*it)->reach_adjust_coe_tag != 1) {
                    ubmonitor::monitor_record_general_value(q_ctx, (*it)->shallow_reach_adjust_coe, "ocpm_shallow_feedback_coe", "ocpm");
                    CDEBUG_LOG("ocpm_shallow_feedback_coe monitor unitid[%u] ocpc_shallow_feedback_coe[%f]",
                                     (*it)->unit_id, (*it)->shallow_reach_adjust_coe);
                    if (g_switches_on(enable_ecom_monitor)) {
                        if (ecom_monitor_type >= 0) {
                            ubmonitor::monitor_record_general_value(q_ctx, (*it)->shallow_reach_adjust_coe, "ocpm_shallow_feedback_coe", 
                                ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                            CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpm: unitid[%u] ocpm_shallow_feedback_coe[%f]",
                                    ecom_monitor_type, (*it)->unit_id, (*it)->shallow_reach_adjust_coe);
                        }
                    }
                }           
            }

            // 监控preconvq调价系数
            if (g_switches_on(enable_preconvq_bid_ratio_monitor) && (*it)->need_request_preconvq) {
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->preconvq_bid_ratio, "preconvq_bid_ratio", "ocpc");
                if (g_switches_on(enable_ecom_monitor)) {
                    if (ecom_monitor_type >= 0) {
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->preconvq_bid_ratio, "ocpc_preconvq_bid_ratio", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                        CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] preconvq_bid_ratio[%f]",
                            ecom_monitor_type, (*it)->unit_id, (*it)->preconvq_bid_ratio);
                    }
                }
            }

            // 监控feedpayq调价系数
            if (g_switches_on(enable_feedpayq) && (*it)->feedpayq_bid_ratio > 0.0) {
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->feedpayq_bid_ratio, "feedpayq_bid_ratio", "ocpc");
                if (g_switches_on(enable_ecom_monitor)) {
                    if (ecom_monitor_type >= 0) {
                        ubmonitor::monitor_record_general_value(q_ctx, (*it)->feedpayq_bid_ratio, "ocpc_feedpayq_bid_ratio", 
                            ECOM_MONITOR_TYPE_NAME[ecom_monitor_type]);
                        CDEBUG_LOG("enable_ecom_monitor ecom_monitor_type[%d] ocpc: unitid[%u] preconvq_bid_ratio[%f]",
                                ecom_monitor_type, (*it)->unit_id, (*it)->feedpayq_bid_ratio);
                    }
                }
            }

        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ResponseProcessModule::response_rrate_monitor(im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) { continue; }
            ubmonitor::monitor_record_general_value(q_ctx, (*it)->rrate, "response_avg_rrate", "rrate"); 
        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ResponseProcessModule::shows_indicators_monitor(im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    std::string monitor_name = "shows_indicators";
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        pa::dsp::utility::FeedCMatch cmatch = static_cast<pa::dsp::utility::FeedCMatch>(src_info.cmatch);
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) { continue; }
            ubmonitor::monitor_record_general_value(q_ctx, (*it)->ctrq, "shows_ad_ctrq", monitor_name.c_str());
            ubmonitor::monitor_record_general_value(q_ctx, (*it)->roiq, "shows_ad_roiq", monitor_name.c_str());
            if (g_switches_on(enable_monitor_ctrq)) {
                WINDOW_AVG_BVAR(show_adv_ctrq, cmatch) << (*it)->ctrq;
                if ((*it)->bid_type == OCPC_BID_TYPE) {
                    WINDOW_AVG_BVAR(show_adv_cvrq, cmatch) << (*it)->roiq;
                    if ((*it)->deeproiq != 0) {
                        WINDOW_AVG_BVAR(show_adv_deeproiq, cmatch) << (*it)->deeproiq;
                    }
                }
            }

            if (g_switches_on(enable_monitor_bsroiq_as_asroiq_ratio)) {
                if ((*it)->bid_type == OCPC_BID_TYPE) {
                    if ((*it)->trans_type == 3) {
                        CDEBUG_LOG("show_adv_t3_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_cvrq_3, cmatch) << (*it)->roiq;
                    } else if ((*it)->trans_type == 4) {
                        CDEBUG_LOG("show_adv_t4_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_cvrq_4, cmatch) << (*it)->roiq;
                    } else if ((*it)->trans_type == 71) {
                        CDEBUG_LOG("show_adv_t71_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_cvrq_71, cmatch) << (*it)->roiq;
                    } else {
                        CDEBUG_LOG("show_adv_to_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_cvrq_o, cmatch) << (*it)->roiq;
                    }

                    uint32_t bs_roiq = (uint32_t)(*it)->ctcvrq_value;
                    CDEBUG_LOG("show_adv_bsroiq_as_asroiq, bq: [%u], aq: [%u]", bs_roiq, (*it)->roiq);
                    if ((*it)->orig_roiq == bs_roiq && bs_roiq != 0) {
                        CDEBUG_LOG("show_adv_bsroiq_as_asroiq, true");
                        WINDOW_AVG_BVAR(show_adv_bsroiq_as_asroiq, cmatch) << 1;
                    } else {
                        CDEBUG_LOG("show_adv_bsroiq_as_asroiq, false");
                        WINDOW_AVG_BVAR(show_adv_bsroiq_as_asroiq, cmatch) << 0;
                    }
                }
            }

            if (g_switches_on(enable_monitor_bsdeeproiq_as_asdeeproiq_ratio)) {
                if ((*it)->bid_type == OCPC_BID_TYPE && (*it)->is_ocpc_deep) {
                    if ((*it)->deep_trans_type == 26) {
                        CDEBUG_LOG("show_adv_t26_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_deepcvrq_26, cmatch) << (*it)->deeproiq;
                    } else if ((*it)->deep_trans_type == 28) {
                        CDEBUG_LOG("show_adv_t28_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_deepcvrq_28, cmatch) << (*it)->deeproiq;
                    } else {
                        CDEBUG_LOG("show_adv_to_bvar, true");
                        WINDOW_AVG_BVAR(show_adv_deepcvrq_o, cmatch) << (*it)->deeproiq;
                    }
                    uint32_t bs_deeproiq = (uint32_t)(*it)->bsdeeproiq_value;
                    CDEBUG_LOG("show_adv_bsdeeproiq_as_asdeeproiq, bdeepq: [%u], adeepq: [%u]", bs_deeproiq, (*it)->deeproiq);
                    if ((*it)->ori_deeproiq == bs_deeproiq && bs_deeproiq != 0 && bs_deeproiq != 100000) {
                        CDEBUG_LOG("show_adv_bsdeeproiq_as_asdeeproiq, true");
                        WINDOW_AVG_BVAR(show_adv_bsdeeproiq_as_asdeeproiq, cmatch) << 1;
                    } else {
                        CDEBUG_LOG("show_adv_bsdeeproiq_as_asdeeproiq, false");
                        WINDOW_AVG_BVAR(show_adv_bsdeeproiq_as_asdeeproiq, cmatch) << 0;
                    }
                }
            }

            if (g_switches_on(enable_monitor_bes_winq)){
                CDEBUG_LOG("show_adv_winq [%u]", (*it)->max_winq);
                WINDOW_AVG_BVAR(show_adv_winq, cmatch) << (*it)->max_winq;
            }

            if (g_switches_on(enable_monitor_bes_mockq)){
                CDEBUG_LOG("show_adv_mock_cvrq [%u]", (*it)->mock_cvrq);
                WINDOW_AVG_BVAR(show_adv_mock_cvrq, cmatch) << (*it)->mock_cvrq;
            }
                       
        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ResponseProcessModule::pack_asp_res_query_level(
        im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    feedas_feed::asp_res_t* asp_res_idl = td.asp_res_idl;
    std::string serialize_buf;
    CHECK_STAT(asp_res_idl != NULL, im::remix::REMIX_ERROR,
            "asp_res_idl is NULL");
    asp_res_idl->set_version(ASP_BS_RES_VERSION3);
    im_res_print.SerializeToString(&serialize_buf);
    asp_res_idl->set_im_res_field_pb(
            serialize_buf.c_str(), serialize_buf.size());
    const u_int32 time_stamp = td.time_stamp % 100 + 30;
    asp_res_idl->set_time_sign(time_stamp);
    //复用chunhua_ad_num字段告知上游,feedas已经包装完成主计费串
    //TODO:后期删除该代码
    asp_res_idl->set_chunhua_ad_num(1);

    if (FLAGS_bda_test){
        asp_res_idl->set_time_sign(0);
    }

    //把tt,pengding打到asp_res_t字段中
    if (g_switches_on(print_pending_to_asp)){
        asp_res_idl->set_asyn_ads_yx_ad_num(q_ctx->get_pending_wait_time());
        asp_res_idl->set_asyn_ads_im_yx_position(q_ctx->_all_mods_query_time.usec_elapsed());
    }

    asp_res_idl->set_flag(3);
    asp_res_idl->set_pid(aspreq_data.region_idx[0]);
    asp_res_idl->set_cid(aspreq_data.region_idx[1]);
    if (g_switches_on(add_did)) {
        asp_res_idl->set_did(td.intent_did);
        CDEBUG_LOG("res intent_did:%d", td.intent_did);
    }
    asp_res_idl->set_rewrite_query(aspreq_data.original_query);
    asp_res_idl->set_rewrite_baiduid(aspreq_data.baidu_id);

    pack_general_res(q_ctx, asp_res_idl);

    asp_res_idl->set_router_tag(aspreq_data.router_tag);
    
    // PV级别
    asp_res_idl->set_bes_level(aspreq_data.bes_stra.bes_level);
    CDEBUG_LOG("asp_res_idl set bes_level[%u]", aspreq_data.bes_stra.bes_level);
    // 用户高低端人群信息
    asp_res_idl->set_advanced_user(td._ums_advanced_user);
    CDEBUG_LOG("asp_res_idl set advanced_user[%u]", asp_res_idl->advanced_user());
    
    if (g_switches_on(bes_feedas_log_update_cache)) {
        asp_res_idl->set_cache_type(td.adv_cache_type);
        CDEBUG_LOG("cache_asynch_session_label(als): set cache_type[%u]", asp_res_idl->cache_type());
    }
    if (g_switches_on(bes_feedas_log_update_als)) {
        if (FLAGS_bda_test) {
            asp_res_idl->set_feedas_total_time(40000);
        } else {
            asp_res_idl->set_feedas_total_time((uint64_t)q_ctx->_all_mods_query_time.usec_elapsed());
        }
        CDEBUG_LOG("bes_feedas_log_update(als): set feedas_total_time[%lu]", asp_res_idl->feedas_total_time());
        asp_res_idl->set_app_sid(td.aspreq_data.chargelog[0].app_sid);
        CDEBUG_LOG("bes_feedas_log_update(als): set app_sid[%s]", asp_res_idl->app_sid());
    }

    // 好看楼层控制参数传给afd
    // to_string 和 c_str()连用会有临时变量释放的风险，因此分开写
    std::string floor_ctrl_time_interval_str = std::to_string(td.floor_ctrl_time_interval);
    std::string floor_interval_lower_limit_str = std::to_string(td.floor_interval_lower_limit);
    std::string floor_interval_upper_limit_str = std::to_string(td.floor_interval_upper_limit);
    std::string floor_request_trigger_count_str = std::to_string(td.floor_request_trigger_count);
    std::string refresh_first_floor_str = std::to_string(td.refresh_first_floor);
    std::string boot_first_floor_str = std::to_string(td.boot_first_floor);

    feedas_feed::_pv_strategy_ctrl_t* pv_ctrl_params = asp_res_idl->mutable_pv_ctrl_params();
    pv_ctrl_params->set_time_interval(floor_ctrl_time_interval_str.c_str());
    pv_ctrl_params->set_floor_interval_lower_limit(floor_interval_lower_limit_str.c_str());
    pv_ctrl_params->set_floor_interval_upper_limit(floor_interval_upper_limit_str.c_str());
    pv_ctrl_params->set_floor_request_trigger_count(floor_request_trigger_count_str.c_str());
    pv_ctrl_params->set_refresh_first_floor(refresh_first_floor_str.c_str());
    pv_ctrl_params->set_boot_first_floor(boot_first_floor_str.c_str());
    CDEBUG_LOG("set _pv_strategy_ctrl_t: (%u, %u, %u, %u, %u, %u)",
        td.floor_ctrl_time_interval, td.floor_interval_lower_limit, td.floor_interval_upper_limit,
        td.floor_request_trigger_count, td.refresh_first_floor, td.boot_first_floor);

    if (g_switches_on(enable_nearline_module)) {
        feedas_feed::_bes_nearline_res_info* bes_nearline_res_info_ptr = asp_res_idl->mutable_bes_nearline_res_info();
        idl::vector<feedas_feed::_bes_nearline_stra_res_info>* bes_nearline_stra_res_infos_ptr = bes_nearline_res_info_ptr->mutable_stra_res_info();

        std::vector<bes::index::BsPvGeneralTransInfo*> bs_pv_general_trans_infos = ::bes::proxy::get_bs_pv_general_trans_info(td.besproxy_nanosvr_qctx.context());

        for (int part_idx = 0; part_idx < bs_pv_general_trans_infos.size(); ++part_idx) {
            bes::index::BsPvGeneralTransInfo* bs_pv_general_trans_info = bs_pv_general_trans_infos[part_idx];
            for (int stra_idx = 0; stra_idx < bs_pv_general_trans_info->new_nearline_stra_size(); ++stra_idx) {
                bes::index::NewNearlineStra* new_nearline_stra = bs_pv_general_trans_info->mutable_new_nearline_stra(stra_idx);
                feedas_feed::_bes_nearline_stra_res_info* res = bes_nearline_stra_res_infos_ptr->push_back();
                res->set_stra_type(new_nearline_stra->stra_type());
                res->set_hit_status(new_nearline_stra->hit_status());
                CDEBUG_LOG("fill part[%d] size[%d] BsPvGeneralTransInfo", part_idx, stra_idx);
            }
        }
    }

    if (g_switches_on(dynamic_quota)) {
        //回传至afdbes
        CDEBUG_LOG("send cur pv adv to afdbes");
        std::vector<bes::index::BsPvGeneralTransInfo*> bs_pv_general_trans_infos = ::bes::proxy::get_bs_pv_general_trans_info(td.besproxy_nanosvr_qctx.context());
        ::idl::vector<feedas_feed::_dynamic_adv_quota>* module_adv = asp_res_idl->mutable_cur_adv_num();
        for (int part_idx = 0; part_idx < bs_pv_general_trans_infos.size(); ++part_idx) {
            bes::index::BsPvGeneralTransInfo* bs_pv_general_trans_info = bs_pv_general_trans_infos[part_idx];
            if (bs_pv_general_trans_info == nullptr) {
                CFATAL_LOG("bs_pv_general_trans_infos error");
                return im::remix::REMIX_ERROR;
            }

            for (int module_idx = 0; module_idx < bs_pv_general_trans_info->index_adv_num_size(); ++module_idx) {
                const feed::DynamicAdvQuota& module_quota = bs_pv_general_trans_info->index_adv_num(module_idx);
                if (module_quota.has_module_enum() && module_quota.has_adv_quota()) {
                    feedas_feed::_dynamic_adv_quota* cur_module_adv = module_adv->push_back();
                    if (cur_module_adv == nullptr) {
                        CFATAL_LOG("idl push back error");
                        return im::remix::REMIX_ERROR;
                    }

                    cur_module_adv->set_module_enum(module_quota.module_enum());
                    cur_module_adv->set_adv_quota(module_quota.adv_quota());
                }
            }
        }
    }

    if (g_switches_on(enable_winq_to_adx)) {
        feedas_feed::_winq_params_info* winq_params_info_ptr = asp_res_idl->mutable_winq_params_info();
        winq_params_info_ptr->set_adx_winq_stra(td.adx_winq_stra);
        winq_params_info_ptr->set_winq_param1(td.winq_param1);
        winq_params_info_ptr->set_winq_param2(td.winq_param2);
        CDEBUG_LOG("set _winq_params_info: (%u, %u, %u)", td.adx_winq_stra, td.winq_param1, td.winq_param2);
    }

    if (g_switches_on(enable_winserver_info_to_adx)) {
        asp_res_idl->set_winserver_info(td.winserver_info.c_str());
        CDEBUG_LOG("asp_res_idl set winserver_info[%s]", td.winserver_info.c_str());
    }


    if (g_switches_on(enable_realtime_redis)) {
        if (td.realtime_mt_comp_bid > 0) {
            asp_res_idl->set_realtime_mt_comp_bid(td.realtime_mt_comp_bid);
            CDEBUG_LOG("set realtime_mt_comp_bid[%u]", td.realtime_mt_comp_bid);
        }
    }
    
    if (g_switches_on(enable_survival_winq_to_adx)){
        feedas_feed::_winq_survival_info* winq_survival_info_ptr = asp_res_idl->mutable_winq_survival_info();
        winq_survival_info_ptr->set_begin_index(0);
        for (int i = 0; i < td.survival_winq_list.size(); i++){
            winq_survival_info_ptr->mutable_survival_winq_list()->push_back(td.survival_winq_list[i]);
            CDEBUG_LOG("winq_list push back [%u]", td.survival_winq_list[i]);
        }
        if(g_switches_on(enable_survival_winq_to_adx_update)){
            uint32_t cmatch = aspreq_data.cmatch[0];
            std::string bucket_key = std::to_string(td.winq_request_model_tag) + "_" + std::to_string(cmatch);
            winq_survival_info_ptr->set_survival_bucket_key(bucket_key.c_str());
            CDEBUG_LOG("winq set survival_bucket_key [%s]", bucket_key.c_str());
        }
    }

    if (g_switches_on(enable_long_play_floor_control)) {
        const std::string& long_play_ctrl_placeids = PD()->global_params_conf->haokan_long_play_floor_ctrl_placeids();
        if (is_string_in_config(long_play_ctrl_placeids, aspreq_data.place_id)) {
            std::string long_play_insert_time = std::to_string(td.long_play_insert_time);
            std::string long_play_request_time = std::to_string(td.long_play_request_time);
            std::string long_play_refresh_first_floor = std::to_string(td.long_play_refresh_first_floor);
            pv_ctrl_params->set_long_play_insert_time(long_play_insert_time.c_str());
            pv_ctrl_params->set_long_play_request_time(long_play_request_time.c_str());
            pv_ctrl_params->set_long_play_refresh_first_floor(long_play_refresh_first_floor.c_str());
            CDEBUG_LOG("set long_play pv_ctrl_params: (%s, %s, %s)", pv_ctrl_params->long_play_insert_time(),
                pv_ctrl_params->long_play_request_time(), pv_ctrl_params->long_play_refresh_first_floor());
        }
    }

    if (g_switches_on(print_boost_info_to_als)) {
        asp_res_idl->set_boost_pv_type(td.boost_pv_type);
        CDEBUG_LOG("asp_res_idl set boost_pv_type[%u]", td.boost_pv_type);
    }

    if (g_switches_on(print_adv_return_num_into_als)) {
        const std::string& nar_switch_srcids = PD()->global_params_conf->nar_switch_srcids();
        src_res_t& src_res = td.src_adv_res;
        int32_t show_advlist_size = 0;

        for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            if (is_src_in_config(nar_switch_srcids, src_info.src_id)) {
                show_advlist_size = std::max((int32_t)show_advlist.size(), show_advlist_size);
            }
            CDEBUG_LOG("src_id[%d] show_advlist[%d] max_size[%d]", 
                    src_info.src_id, (int32_t)show_advlist.size(), show_advlist_size);
        }

        td.adv_real_return_num = std::min(td.adv_real_return_num, show_advlist_size);
        asp_res_idl->set_adv_real_return_num(td.adv_real_return_num);
        CDEBUG_LOG("asp_res_idl set adv_real_return_num[%d]", td.adv_real_return_num);
    }

    // 实验相关
    char id_list_buf[OVLEXP_ID_BUF_SIZE];
    id_list_buf[0] = '\0';

    if (td.ovlexp_info != NULL) {
        if (cat_all_expids(td.ovlexp_info, id_list_buf, sizeof(id_list_buf), '#') < 0) {
            CWARNING_LOG("get expid list failed!");
        }
        asp_res_idl->set_ovlexp_id(id_list_buf);
    }

    return im::remix::REMIX_GO_ON;
}

int ResponseProcessModule::pack_general_res(im::remix::QueryContext *q_ctx,
        feedas_feed::asp_res_t* asp_res_idl) {

    ThreadData& td = TD(q_ctx);
    bsl::string general_res;

    char encode_buf[FEEDAS_LINE_SIZE] = {0};
    if (!im_url_encode(encode_buf, sizeof(encode_buf), td.aspreq_data.original_query)) {
        CWARNING_LOG("query[%s] url encode failed.", td.aspreq_data.original_query);
    } else {
        general_res.appendf("<FeedasPvQuery>%s</FeedasPvQuery>", encode_buf);
    }

    asp_res_idl->set_general_res(general_res.c_str());

    CDEBUG_LOG("general_res:%s", general_res.c_str());
    return 0;
}

int ResponseProcessModule::set_asplog_mixer_total(im::remix::QueryContext * q_ctx,
        b2log::ImResField& im_res_print) {
    b2log::ImasTimeUsed * time_profiling = im_res_print.mutable_imas_time_used_profiling();

    //在这里提前关闭计时器，这样会使得notice日志中tt字段变小，
    //可以接受
    q_ctx->_all_mods_query_time.end();
    if (time_profiling) {
        //bes flow skip
        time_profiling->set_mixer_total(q_ctx->_all_mods_query_time.usec_elapsed());
        CDEBUG_LOG("mixer_total time:%u", time_profiling->mixer_total());

        if (FLAGS_bda_test){
            time_profiling->set_mixer_total(0);
        }

    } else {
        CWARNING_LOG("time_profiling is null");
        return -1;
    }
    return 0;
}

im::remix::remix_ret_t ResponseProcessModule::set_transfer_predictor_fea_asplog(
        im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print) {
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == nullptr) {
        CFATAL_LOG("intent_ctx is nullptr");
        return im::remix::REMIX_ERROR;
    }
    IntentCommonProfileRes& intent_fea_res = intent_ctx->get_intent_common_profile_res(); // intent response name -> value
    const auto& schema_map = ProcessData::instance()->get_schema_field_map(); // predictor schema name -> intent response name
    const auto* p_descriptor = im_res_print.GetDescriptor();
    const auto* p_reflection = im_res_print.GetReflection();
    if (p_descriptor == nullptr || p_reflection == nullptr) {
        CFATAL_LOG("p_descriptor == nullptr || p_reflection == nullptr");
        return im::remix::REMIX_ERROR;
    }
    for (auto iter = schema_map.begin(); iter != schema_map.end(); ++iter) {
        auto * p_field_descriptor = p_descriptor->FindFieldByName(iter->first);
        if (p_field_descriptor == nullptr) {
            CDEBUG_LOG("not config proto to insert asp log for field[%s]", iter->first.c_str());
            continue;
        } else {
            std::string value = intent_fea_res.get_field_value(iter->second);
            p_reflection->SetString(&im_res_print, p_field_descriptor, value);
            CDEBUG_LOG("auto-set field[%s], value[%s] asplog", iter->first.c_str(), value.c_str());
        }
    }
    return im::remix::REMIX_GO_ON;
}

char BES_ADV_MEDIAID_DICT[] = "bes_adv_mediaid_dict";
// 设置asplog请求级别
im::remix::remix_ret_t ResponseProcessModule::set_query_asp_log(
        im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    char encode_buf[NORMAL_BUFFER_LEN];
    static const uint32_t DFT_DEV_ENC_TYPE = 65535;

    im_res_print.set_fcstat(0);
    im_res_print.set_router_tag(aspreq_data.router_tag);
    im_res_print.set_ui_template(aspreq_data.template_name);
    im_res_print.set_rs_tag(aspreq_data.rstag);
    im_res_print.set_syn_buf(td.syn_buff);
    
    if (g_switches_on(enable_parse_extension_content_field)) {
        im_res_print.set_access_pattern(aspreq_data.access_pattern);
        im_res_print.set_lock_screen(aspreq_data.lock_screen);
        im_res_print.set_flow_from(aspreq_data.flow_from);
        CDEBUG_LOG("im_res_print:access_pattern[%d],lock_screen[%d],flow_from[%d]",
               aspreq_data.access_pattern, aspreq_data.lock_screen, aspreq_data.flow_from);
    }

    CDEBUG_LOG("before cuid_refresh start redis_cache");

    if (g_switches_on(wildcard_url_encode)) {
        for (int i = 0; i < aspreq_data.caid_company_group.size(); ++i) {
            const caid_company_group_t& caid_company_group = aspreq_data.caid_company_group[i];
            uint32_t vendor;
            uint64_t generate_timestamp;
            try {
                vendor = std::stoul(caid_company_group.vendor);
                generate_timestamp = std::stoull(caid_company_group.generateTime);
            } catch (...) {
                CWARNING_LOG("error caid in vendor[%s] and generate_timestamp[%s]",
                        caid_company_group.vendor.c_str(), caid_company_group.generateTime.c_str());
                continue;
            }

            for (int j = 0; j < caid_company_group.caid_version_group_vec.size(); ++j) {
                const caid_version_group_t& caid_version_group = caid_company_group.caid_version_group_vec[j];
                b2log::IdmIds* idmids = im_res_print.add_idm_ids();
                if (idmids == nullptr) {
                    CWARNING_LOG("add caid[%s] vendor[%u] generate_timestamp[%lu] version[%s] to AspLog is failed",
                        caid_version_group.caid.c_str(), vendor, generate_timestamp,
                        caid_version_group.version.c_str());
                    continue;
                }
                idmids->set_type(IDM_ID_TYPE_CAID);
                idmids->set_from(0);
                idmids->set_vendor(vendor);
                idmids->set_generate_timestamp(generate_timestamp);
                idmids->set_version(caid_version_group.version);
                idmids->set_id(caid_version_group.caid);

                CDEBUG_LOG("add caid[%s] vendor[%u] generate_timestamp[%lu] version[%s] to AspLog",
                        caid_version_group.caid.c_str(), vendor, generate_timestamp, caid_version_group.version.c_str());
            }
        }
    }

    //记录所有模块的cputm等性能指标数据，打印到 asplog 中去
    if(g_switches_on(trans_all_epvqmetric)) {
        int64_t predictor_sum = 0;
        if (g_switches_on(trans_remain_epvqmetric)) {
            int64_t besindex_cputm = ::bes::proxy::get_besindex_cputm(td.besproxy_nanosvr_qctx.context());
            int64_t adplusindex_cputm = ::bes::proxy::get_adplusindex_cputm(td.besproxy_nanosvr_qctx.context());
            int64_t besadv_cputm = ::bes::proxy::get_besadv_cputm(td.besproxy_nanosvr_qctx.context());
            int64_t tradeindex_cputm = ::bes::proxy::get_tradeindex_cputm(td.besproxy_nanosvr_qctx.context());
            CDEBUG_LOG("besindex_cputm is {} ", besindex_cputm);
            td.moduleid_to_metric_map[BESADV] = besadv_cputm;
            td.moduleid_to_metric_map[BESADPLUSINDEX] = adplusindex_cputm;
            td.moduleid_to_metric_map[BESINDEX] = besindex_cputm;
            td.moduleid_to_metric_map[TRADEINDEX] = tradeindex_cputm;
        }
        

        for (const int64_t& it : td.predictor_cputms) {
            predictor_sum += it;
        }
        if (predictor_sum != 0) {
            td.moduleid_to_metric_map[BESPREDICTORSUM] = predictor_sum;
        }

        if (td.query_cputime.load(std::memory_order_relaxed) != 0) {
            td.moduleid_to_metric_map[BESAS] = td.query_cputime.load(std::memory_order_relaxed);
        }

        std::string all_metric;
        for(auto& it : td.moduleid_to_metric_map) {
            all_metric += std::to_string(it.first) + ":" + std::to_string(it.second) + " ";
        }
        if (!all_metric.empty()) {
            all_metric.pop_back();
        }
        im_res_print.set_performance_metric(all_metric);
        CDEBUG_LOG("epvq require all metric record is [%s]", im_res_print.performance_metric().c_str());
    }

    if (g_switches_on(enable_bes_divide_ratio)) {
        im_res_print.set_divide_ratio(aspreq_data.divide_ratio);   
        CDEBUG_LOG("im_res_print:divide_ratio[%f]", aspreq_data.divide_ratio);
    }

    // bes media and scene group
    uint32_t bes_media_scene_asplog_limit = PD()->global_params_conf->bes_media_scene_asplog_limit();
    uint32_t bes_media_group_list_size = aspreq_data.bes_media_group_list.size();
    uint32_t bes_scene_group_list_size = aspreq_data.bes_scene_group_list.size();
    uint32_t bes_media_asplog_len = std::min(bes_media_group_list_size, bes_media_scene_asplog_limit);
    uint32_t bes_scene_asplog_len = std::min(bes_scene_group_list_size, bes_media_scene_asplog_limit);
    for (uint32_t i = 0; i < bes_media_asplog_len; ++i) {
        im_res_print.add_bes_media_group(aspreq_data.bes_media_group_list[i]);
        CDEBUG_LOG("im_res_print:bes_media_group[%u]", aspreq_data.bes_media_group_list[i]);
    }
    for (uint32_t i = 0; i < bes_scene_asplog_len; ++i) {
        im_res_print.add_bes_scene_group(aspreq_data.bes_scene_group_list[i]);
        CDEBUG_LOG("im_res_print:bes_scene_group[%u]", aspreq_data.bes_scene_group_list[i]);
    }

    if (g_switches_on(enable_kw_to_asp_log)) {
        for (std::unordered_set<std::string>::iterator it =
            aspreq_data.huawei_search_info_pkg_whitelist.begin();
            it != aspreq_data.huawei_search_info_pkg_whitelist.end(); it++) {
            im_res_print.add_huawei_kw((*it).c_str());
            CDEBUG_LOG("im_res_print:huawei_kw[%s]", (*it).c_str());
        }
    }

    if (g_switches_on(enable_pkg_whitelist_to_asp_log)) {
        for (std::unordered_set<std::string>::iterator it =
            aspreq_data.pkg_whitelist.begin();
            it != aspreq_data.pkg_whitelist.end(); it++) {
            im_res_print.add_pkg_whitelist((*it).c_str());
            CDEBUG_LOG("im_res_print:pkg_whitelist[%s]", (*it).c_str());
        }
    }
    
    if (g_switches_on(enable_media_apk_name_to_asp_log)) {
        im_res_print.set_media_apk_name(aspreq_data.dc_req_pkg);
        CDEBUG_LOG("im_res_print:media_apk_name[%s]", aspreq_data.dc_req_pkg);
    }

    
    im_res_print.set_crowd_tag(td.cvt_crowd());
    CDEBUG_LOG("im_res_print:crowd_tag[%u]", td.cvt_crowd());


    if (!g_switches_on(buy_sell_asp_log_v8) && g_switches_on(buy_sell_asp_log_v7)) {
        b2log::FeedProfile* asplog_info = im_res_print.mutable_feedprofile();
        std::string temp_adv_tags;
        for (auto tag: td.trade_tags) {
            base::string_appendf(&temp_adv_tags, "%u|", tag);
        }
        asplog_info->set_site_profile(temp_adv_tags.c_str());
        asplog_info->set_tag_profile(std::to_string(td.trigger_signal_mining_type).c_str());
        CDEBUG_LOG("im_res_print:media trade_tags");
    }
    
    if (g_switches_on(enable_bes_tu_type_asp_log)) {
        im_res_print.set_bes_tu_type(td.bes_adcpm_flow_type);
        CDEBUG_LOG("im_res_print:bes_tu_type[%u]", td.bes_adcpm_flow_type);
    }

    if (g_switches_on(eshow_freq_control_label)) {
        im_res_print.set_haokan_interaction(td.eshow_xbox_succ);
        CDEBUG_LOG("im_res_print:eshow_xbox_succ[%u]", td.eshow_xbox_succ);
    }

    if (g_switches_on(bes_pd_tu_adjust_mincpm_prority)) {
        im_res_print.set_haokan_protected_user_type(td._bes_pd_tu_mincpm_strategy);
        CDEBUG_LOG("im_res_print:bes_pd_tu_mincpm_strategy[%u]", td._bes_pd_tu_mincpm_strategy);
    }

    // getui applist flag
    uint32_t getui_applist_flag = td._getui_applist_flag;
    im_res_print.set_getui_applist_flag(getui_applist_flag);
    CDEBUG_LOG("im_res_print:getui_applist_flag[%u]", getui_applist_flag);
    
    im_res_print.set_first_click_time(td.aspreq_data.first_click_time);
    im_res_print.set_user_active_days(td.aspreq_data.feed_active_day);
    CDEBUG_LOG("add first_click_time[%u] user_active_days[%u]", 
               td.aspreq_data.first_click_time, td.aspreq_data.feed_active_day);

    // lookalike_crowds_ids
    if (g_switches_on(enable_lookalike_crowds_ids_asplog)) {
        // 按一定概率落日志
        bool need_log_lookalike_crowds_ids = false;
        uint32_t sample_ratio = PD()->global_params_conf->lookalike_crowds_ids_sample_ratio(); // 10
        std::srand(unsigned(std::time(0)));
        uint32_t lookalike_rand = std::rand() % (sample_ratio + 1);
        if (FLAGS_bda_test) {
            lookalike_rand = 0;
        }
        if (lookalike_rand == 0) {
            need_log_lookalike_crowds_ids = true;
            CDEBUG_LOG("im_res_print: need lookalike_crowds_ids log");
        } else {
            CDEBUG_LOG("im_res_print: no need lookalike_crowds_ids log");
        }
        if (need_log_lookalike_crowds_ids) {
            bsl::string lookalike_crowds_ids;
            lookalike_crowds_ids.clear();
            uint32_t lookalike_crowds_ids_len_limit = PD()->global_params_conf->lookalike_crowds_ids_len_limit();
            
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                    (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
                if (intent_ctx) {
                    uint32_t lookalike_crowds_ids_len = intent_ctx->_looklike_crowds.size();
                    for (int i = 0; i < lookalike_crowds_ids_len && i < lookalike_crowds_ids_len_limit; ++i) {
                        lookalike_crowds_ids.appendf("%u_", intent_ctx->_looklike_crowds[i].tag_id());
                    }
                }
            }
            im_res_print.set_bes_query_profile(lookalike_crowds_ids.c_str());
            CDEBUG_LOG("im_res_print:lookalike_crowds_ids[%s]", lookalike_crowds_ids.c_str());
        }
    }

    // iqiyi video data
    if (g_switches_on(is_set_iqiyi_data)) {
        im_res_print.set_iqiyi_album_id(aspreq_data.iqiyi_album_id);
        im_res_print.set_iqiyi_channel_id(aspreq_data.iqiyi_channel_id);
        im_res_print.set_iqiyi_video_len(aspreq_data.iqiyi_video_len);
        CDEBUG_LOG("im_res_print:iqiyi_album_id[%lu] iqiyi_channel_id[%lu] iqiyi_video_len[%lu]",
            aspreq_data.iqiyi_album_id, aspreq_data.iqiyi_channel_id, aspreq_data.iqiyi_video_len);
    }

    if (PD()->global_params_conf->has_bes_target_tag_asp_num_limit()) {
        uint32_t bes_target_tag_num_limit = PD()->global_params_conf->bes_target_tag_asp_num_limit();
        uint32_t bes_target_tag_vec_size = TD(q_ctx).bes_target_tag_vec.size();
        uint32_t bes_user_tags_len = std::min(bes_target_tag_vec_size, bes_target_tag_num_limit);
        bsl::string logstr;
        logstr.clear();
        for (uint32_t j = 0; j < bes_user_tags_len; ++j){
            logstr.appendf("%u_", TD(q_ctx).bes_target_tag_vec[j]);
        }
        CDEBUG_LOG("asp_res_idl set bes_target_tags: %s", logstr.c_str());
        im_res_print.set_bes_target_tags(logstr.c_str());
    }
    
    if (g_switches_on(bes_high_quality_match_type_black_list)) {
        if (TD(q_ctx).bes_high_quality_advs_info[BHQ_TU_HIT]) {
            im_res_print.set_cache_type(BES_HIGH_QUALITY);
            CDEBUG_LOG("asp_res_idl set cache_type[%u]", im_res_print.cache_type());
        }
    }
    
    if (g_switches_on(is_media_support_deeplink)) {
        im_res_print.set_app_interaction_type(td.aspreq_data.action_type);
        CDEBUG_LOG("set app interaction type[%u]", td.aspreq_data.action_type);
    }

    if (g_switches_on(bes_deviceid_pv_into_asp_log)) {
        im_res_print.set_bes_deviceid_pv(td.bes_deviceid_pv);
        CDEBUG_LOG("set bes_deviceid_pv[%d] to asp log", td.bes_deviceid_pv);
    }

    if(g_switches_on(bes_add_btut_to_asp_log)) {
        im_res_print.set_ios_boot_time(td.rta_ios_bt.c_str());
        im_res_print.set_ios_update_time(td.rta_ios_ut.c_str());
        CDEBUG_LOG("set ios bt[%s] ut[%s] to asp log", 
                td.rta_ios_bt.c_str(), td.rta_ios_ut.c_str());
    }
    
    if (g_switches_on(enable_besctrq_cache_stat)) {
        im_res_print.set_besctrq_cache_stat(td.besctrq_cache_stat);
        CDEBUG_LOG("set besctrq_cache_stat[%d] to asp log", td.besctrq_cache_stat);
    }

    {
        uint32_t device_id_encrypt_type = DFT_DEV_ENC_TYPE;
        if (td.aspreq_data.device_id_encrypt_type[0] != 0) {
            device_id_encrypt_type = std::atoi(td.aspreq_data.device_id_encrypt_type);
        }
        im_res_print.set_device_id_encrypt_type(device_id_encrypt_type);
        CDEBUG_LOG("add device_id_encrypt_type to asp log dev_enc_type[%u]", device_id_encrypt_type);
    }
       
    if (g_switches_on(add_litesearch_redis_module) && td._ls_cache_info.cache_type != 0){
        im_res_print.set_cache_type(td._ls_cache_info.cache_type);
        CDEBUG_LOG("asp_res_idl set cache_type[%u]", im_res_print.cache_type());
    }
    if (g_switches_on(add_iad_ex_asp)) {
        for (int i = 0; i < td.aspreq_data.iad_ex_list.size(); ++i) {
            im_res_print.add_iad_ex(td.aspreq_data.iad_ex_list[i]); 
            CDEBUG_LOG("add iad_ex to asp:%lu", td.aspreq_data.iad_ex_list[i]);
        }
    }

    if (g_switches_on(parse_iad_ex_effective) && !td.aspreq_data.iad_ex_effective.empty()) {
        im_res_print.set_bdapp_fau(td.aspreq_data.iad_ex_effective.c_str());
        CDEBUG_LOG("set iad_ex_effective[%s]", im_res_print.bdapp_fau().c_str());
    }

    if (td.simulation_pblog->has_cuid_whitelist_tag()) {
        im_res_print.set_hit_cuid_whitelist(1);
        CDEBUG_LOG("asp_res_idl set hit_cuid_whitelist[%u]", im_res_print.hit_cuid_whitelist());
    }

    if (g_switches_on(enable_force_attribution_log) && !td._ls_cache_info.force_attribution_value_string.empty()) {
        
        im_res_print.set_bdapp_fuwtype(td._ls_cache_info.force_attribution_value_string.c_str());
        CDEBUG_LOG("force attribution log brands [%s]", im_res_print.bdapp_fuwtype().c_str());
        
    }

    if (g_switches_on(add_bes_field)) {
        uint32_t app_trade1 = 0;
        uint32_t app_trade2 = 0;
        uint32_t site_trade = 0;
        if (((0 == convert_to_uint32(aspreq_data.app_trade1, &app_trade1)) 
                && (0 == convert_to_uint32(aspreq_data.app_trade2, &app_trade2))) 
                || (0 == convert_to_uint32(aspreq_data.site_trade, &site_trade))) {
            CDEBUG_LOG("convert bes trade success");
            im_res_print.set_app_trade1(app_trade1);
            im_res_print.set_app_trade2(app_trade2);
            im_res_print.set_site_trade(site_trade);
        }

        if (g_switches_on(media_cate_v2)) { // bes流量未设置，复用
            im_res_print.set_feed_primary_category(std::to_string(aspreq_data.media_cate1).c_str());
            im_res_print.set_feed_secondary_category(std::to_string(aspreq_data.media_cate2).c_str());
            CDEBUG_LOG("set feed_primary_category[%s] feed_secondary_category[%s]",
                im_res_print.feed_primary_category().c_str(), im_res_print.feed_secondary_category().c_str());
        }

        if (aspreq_data.src_num < 1) {
            CWARNING_LOG("bes src_num is invalid");
        } else {
            im_res_print.set_sdk_v(aspreq_data.chargelog[0].sdk_v);
            im_res_print.set_new_ttp(aspreq_data.chargelog[0].nttp);
            im_res_print.set_adclass(aspreq_data.chargelog[0].adclass);
        }

        im_res_print.set_brand(aspreq_data.dev_tp);

        bsl::string device_layout;
        device_layout.appendf("%s|%s", aspreq_data.adapt_pic_width, aspreq_data.adapt_pic_height);
        im_res_print.set_device_layout(device_layout.c_str());

        for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
            im_res_print.add_bes_mt_whitelist(aspreq_data.mt_whitelist[i]);
        }
    }

    if (g_switches_on(closeq_device_fea)) {
        uint64_t video_vid = 0;
        if (0 == convert_to_uint64(aspreq_data.video_vid, &video_vid)) {
            CDEBUG_LOG("convert video_vid[%d] success", video_vid);
            im_res_print.set_video_id(video_vid);
        }
    }
    uint64_t video_time_length = 0;
    if (0 == convert_to_uint64(aspreq_data.video_time_length, &video_time_length)) {
        CDEBUG_LOG("convert video_time_length[%d] success", video_time_length);
        im_res_print.set_video_time_length(video_time_length);
    }

    // less than 24 hours will be recorded, 60*60*24=86400
    int curr_src_id = aspreq_data.src_id[0];
    std::string last_refresh2now_srcids = PD()->global_params_conf->last_refresh2now_srcids();
    if (is_src_in_config(last_refresh2now_srcids, curr_src_id)) {
        if (td.last_refresh2now < 86400) {
            im_res_print.set_last_refresh2now(td.last_refresh2now);
            CDEBUG_LOG("set asplog last_refresh2now[%u]", td.last_refresh2now);
        }
    }

    // less than 24 hours will be recorded, 60*60*24=86400
    std::string session_start2now_srcids = PD()->global_params_conf->session_start2now_srcids();
    if (is_src_in_config(session_start2now_srcids, curr_src_id)) {
        if (td.session_start2now < 86400) {
            im_res_print.set_session_start2now(td.session_start2now);
            CDEBUG_LOG("set asplog session_start2now[%u]", td.session_start2now);
        }
    } 
    
    // set session_refresh into asplog
    const char* session_refresh_str = td.aspreq_data.session_refresh;
    if (NULL != session_refresh_str && '\0' != session_refresh_str[0]){
        uint32_t session_refresh_uint32 = 0;
        if (0 == convert_to_uint32(session_refresh_str, &session_refresh_uint32)){
            im_res_print.set_session_refresh(session_refresh_uint32);
            CDEBUG_LOG("set asplog session_refresh[%u]", session_refresh_uint32);
        }
    }

    im_res_print.set_is_immersive_play(td.is_immersive_play);
    CDEBUG_LOG("set asplog is_immersive_play[%d]",td.is_immersive_play);

    im_res_print.set_trade1_clk_seq(td.trade1_clk_seq);
    im_res_print.set_trade2_clk_seq(td.trade2_clk_seq);
    im_res_print.set_brand_clk_seq(td.mmidct_clkads.c_str());
    im_res_print.set_word_clk_seq(td.mmdict_eplayads.c_str());
    CDEBUG_LOG("set asplog trade1_clk_seq[%s], trade2_clk_seq[%s], brand_clk_seq[%s], word_clk_seq[%s]",
        im_res_print.trade1_clk_seq().c_str(), im_res_print.trade2_clk_seq().c_str(),
        im_res_print.brand_clk_seq().c_str(), im_res_print.word_clk_seq().c_str());

    if (g_switches_on(enable_videoq_mmdict)) {
        im_res_print.set_clk_mmdict(td.mmdict_clkfeas.c_str());
        im_res_print.set_eplay_mmdict(td.mmdict_eplayfeas.c_str());
        CDEBUG_LOG("set asplog clk_mmdict[%s] eplay_mmdict[%s]", im_res_print.clk_mmdict().c_str(), im_res_print.eplay_mmdict().c_str());
    }

    if (g_switches_on(enable_video_agg_session_feas)) {
        set_video_agg_session_asplog(q_ctx, im_res_print);
    }

    uint64_t author_id = aspreq_data.author_id;
    CDEBUG_LOG("set asplog author_id[%lu]", author_id);
    im_res_print.set_author_id(author_id);

    im_res_print.set_befor_minning_original_query(aspreq_data.befor_minning_original_query);

    
    im_res_print.set_device_id(aspreq_data.device_id);
    CDEBUG_LOG("add device_id to asp log");

    if (g_switches_on(bes_adapt_honor_oaid_to_asp_log)) {
        if(aspreq_data.oaid[0] != '\0') {
            im_res_print.set_oaid(aspreq_data.oaid);
            CDEBUG_LOG("im_ad_print oaid[%s]", aspreq_data.oaid);
        }
        if(aspreq_data.oaid_r[0] != '\0') {
            im_res_print.set_honor_oaid(aspreq_data.oaid_r);
            CDEBUG_LOG("im_ad_print honor_oaid[%s]", aspreq_data.oaid_r);
        }
    }

    if (g_switches_on(enable_quant_mmdict)) {
        im_res_print.set_rec24h_quant_cluster_list(td.rec24h_quant_cluster_list.c_str());
        im_res_print.set_rec24h_quant_category(td.rec24h_quant_category.c_str());
        im_res_print.set_rec24h_quant_cluster1(td.rec24h_quant_cluster1.c_str());
        im_res_print.set_rec24h_quant_cluster2(td.rec24h_quant_cluster2.c_str());
        im_res_print.set_rec24h_quant_cluster3(td.rec24h_quant_cluster3.c_str());
        im_res_print.set_rec24h_quant_cluster4(td.rec24h_quant_cluster4.c_str());

        CDEBUG_LOG("set asplog rec24h_quant_cluster_list[%s] rec24h_quant_category[%s] rec24h_quant_cluster1[%s]"
            "rec24h_quant_cluster2[%s] rec24h_quant_cluster3[%s] rec24h_quant_cluster4[%s] ", 
            im_res_print.rec24h_quant_cluster_list().c_str(), im_res_print.eplay_mmdict().c_str(),
            im_res_print.rec24h_quant_cluster1().c_str(), im_res_print.rec24h_quant_cluster2().c_str(),
            im_res_print.rec24h_quant_cluster3().c_str(),im_res_print.rec24h_quant_cluster4().c_str());

        im_res_print.set_eplay_30d_title_coa_mmdict(td.eplay_30d_title_coa_mmdict.c_str());
        im_res_print.set_eplay_30d_title_fine_mmdict(td.eplay_30d_title_fine_mmdict.c_str());
        im_res_print.set_eplay_30d_title_coa_wcnt_mmdict(td.eplay_30d_title_coa_wcnt_mmdict.c_str());
        im_res_print.set_eplay_30d_title_fine_wcnt_mmdict(td.eplay_30d_title_fine_wcnt_mmdict.c_str());

        CDEBUG_LOG("set asplog eplay_30d_title_coa_mmdict[%s] eplay_30d_title_fine_mmdict[%s]"
            "eplay_30d_title_coa_wcnt_mmdict[%s] eplay_30d_title_fine_wcnt_mmdict[%s]", 
            im_res_print.eplay_30d_title_coa_mmdict().c_str(), im_res_print.eplay_30d_title_fine_mmdict().c_str(),
            im_res_print.eplay_30d_title_coa_wcnt_mmdict().c_str(), 
            im_res_print.eplay_30d_title_fine_wcnt_mmdict().c_str());

        im_res_print.set_eplay_30d_url_coa_mmdict(td.eplay_30d_url_coa_mmdict.c_str());
        im_res_print.set_eplay_30d_url_fine_mmdict(td.eplay_30d_url_fine_mmdict.c_str());
        im_res_print.set_eplay_30d_url_coa_wcnt_mmdict(td.eplay_30d_url_coa_wcnt_mmdict.c_str());
        im_res_print.set_eplay_30d_url_fine_wcnt_mmdict(td.eplay_30d_url_fine_wcnt_mmdict.c_str());

        CDEBUG_LOG("set asplog eplay_30d_url_coa_mmdict[%s] eplay_30d_url_fine_mmdict[%s]"
            "eplay_30d_url_coa_wcnt_mmdict[%s] eplay_30d_url_fine_wcnt_mmdict[%s]", 
            im_res_print.eplay_30d_url_coa_mmdict().c_str(), im_res_print.eplay_30d_url_fine_mmdict().c_str(),
            im_res_print.eplay_30d_url_coa_wcnt_mmdict().c_str(), 
            im_res_print.eplay_30d_url_fine_wcnt_mmdict().c_str());
    }


    // esa info
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    if (asp_req_idl && asp_req_idl->has_from_router()) {
        const feedas_feed::_router_as_req_head_t& router_info = asp_req_idl->from_router();
        if (router_info.has_spamq()) {
            im_res_print.set_esa_spamq(router_info.spamq());
        }
        if (router_info.has_epvq()) {
            im_res_print.set_esa_epvq(router_info.epvq());
        }
        if (router_info.has_wepvq()) {
            im_res_print.set_esa_wepvq(router_info.wepvq());
        }
        if (router_info.has_wspamq()) {
            im_res_print.set_esa_wspamq(router_info.wspamq());
        }
        if (router_info.has_esa_info()) {
            uint32_t esa_info_size = 0;
            const void* esa_info = router_info.esa_info(&esa_info_size);
            im_res_print.set_esa_info(esa_info, esa_info_size);
        }
    }

    //4种过滤，cookie、ip、cookie&user, ip&userid
    im_res_print.set_filter_advnum_foranti("0#0#0#0");
    size_t total_bs_res_adv_num = td.bs_res_adv_num + td.pabs_res_adv_num;
    im_res_print.set_bs_res_num(total_bs_res_adv_num);
    
    im_res_print.set_freq_resident_pts(null_str(td.cuid_freq_resident));

    im_res_print.set_decrypted_cuid(ctrstat_encode(encode_buf, sizeof(encode_buf), aspreq_data.mob_ecrypted_cuid));

    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (upin_ctx) {
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

        // age
        if (td.new_age_id != 0) {
            im_res_print.mutable_erised_user_profile()->set_dt_age(td.new_age_id);
        } else {
            im_res_print.mutable_erised_user_profile()->set_dt_age(wise_dt_attr_info.age_id);
        }
        im_res_print.mutable_erised_user_profile()->set_dt_gender(wise_dt_attr_info.gender_id);
        im_res_print.mutable_erised_user_profile()->set_dt_query_profile(
            STR_DEFAULT(wise_dt_attr_info.query_profile, "-"));

        b2log::UasLog* uas_log = im_res_print.mutable_uas_log();
        if (uas_log) {
            uas_log->set_age_v2_confidence(wise_dt_attr_info.age_v2_confidence);
            uas_log->set_gender_confidence(wise_dt_attr_info.gender_confidence);
            uas_log->set_marriage_confidence(wise_dt_attr_info.marriage_confidence);
            uas_log->set_edu_confidence(wise_dt_attr_info.edu_confidence);
            uas_log->set_marriage(wise_dt_attr_info.marriage_id);
        }
    }

    set_user_other_attribute_to_asplog(q_ctx, im_res_print);

    if (g_switches_on(uas_info_update)) {
        if (td.new_age_v2_id != 0) {
            im_res_print.mutable_uas_log()->set_age_v2(td.new_age_v2_id);
        } else {
            im_res_print.mutable_uas_log()->set_age_v2(td.age_v2_id);
        }
    }

    set_video_profile_info_to_asplog(q_ctx, im_res_print);

    //打印阅后推异步pv广告上文自然资讯样式信息&id
    if (g_switches_on(enable_feed_async_layout_asp) &&
            aspreq_data.feed_async_pos_newid_map.size() > 0) {
        std::string res_feed_async_pos_news_id = "";
        std::string res_feed_async_pos_mt = "";
        std::vector<int> pos_arr;
        //map迭代器默认按key的升序遍历
        for (std::map<int, std::string>::iterator iter = aspreq_data.feed_async_pos_newid_map.begin();
                iter != aspreq_data.feed_async_pos_newid_map.end(); iter++) {
            int pos = iter->first;
            if (pos >= 0) continue; //只打印上文信息
            pos_arr.push_back(pos);
        }
        std::sort(pos_arr.begin(), pos_arr.end(), std::greater<int>()); //降序排pos: -1,-2,-3
        for (std::vector<int>::iterator iter = pos_arr.begin();
                iter != pos_arr.end(); iter++) {
            res_feed_async_pos_news_id = res_feed_async_pos_news_id + aspreq_data.feed_async_pos_newid_map[*iter] + "|";
            res_feed_async_pos_mt = res_feed_async_pos_mt + aspreq_data.feed_async_pos_layout_map[*iter] + "|";
        }
        im_res_print.set_feed_async_layout_mt(res_feed_async_pos_mt);
        im_res_print.set_feed_async_layout_news_id(res_feed_async_pos_news_id);
        CDEBUG_LOG("im_res_print: feed_async_layout_mt[%s], feed_async_layout_news_id[%s]",
                res_feed_async_pos_mt.c_str(), res_feed_async_pos_news_id.c_str());
    }

    set_xiutan_to_asplog(q_ctx, im_res_print);

    im_res_print.set_dt_interest_1(STR_DEFAULT(td.dt_interest_1.c_str(), "-"));
    im_res_print.set_dt_interest_2(STR_DEFAULT(td.dt_interest_2.c_str(), "-"));
    CDEBUG_LOG("add interest asplog success: dt_interest_1[%s], dt_interest_2[%s]", im_res_print.dt_interest_1().c_str(), im_res_print.dt_interest_2().c_str()); 

    try {
        b2log::KaiwuUserProfile *kaiwu_user_profile = im_res_print.mutable_kaiwu_user_profile();
        if (kaiwu_user_profile) {
            KaiwuProcessQueryCtx* kaiwu_ctx =
                dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
            IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
            if (kaiwu_ctx && intent_ctx) {
                const kaiwu_attr_t* kaiwu_attr;
                if (g_switches_on(add_new_intent) && td._is_req_intent) {
                    kaiwu_attr = &intent_ctx->_kaiwu_attr;
                } else {
                    kaiwu_attr = &kaiwu_ctx->get_kaiwu_attr_t();
                }
                for (size_t i = 0; i < kaiwu_attr->kaiwu_ei_query_list_info_list.size(); i++) {
                    if (kaiwu_attr->kaiwu_ei_query_list_info_list[i].query[0] != '\0') {
                        kaiwu_user_profile->add_query(kaiwu_attr->kaiwu_ei_query_list_info_list[i].query);
                     } else {
                        kaiwu_user_profile->add_query("-");
                     }
                    kaiwu_user_profile->add_weight(kaiwu_attr->kaiwu_ei_query_list_info_list[i].weight);
                    kaiwu_user_profile->add_behavior_source(kaiwu_attr->kaiwu_ei_query_list_info_list[i].behavior_source);
                    kaiwu_user_profile->add_timestamp(kaiwu_attr->kaiwu_ei_query_list_info_list[i].timestamp);

                    CDEBUG_LOG("the %luth ei_query_list to asp log."
                         "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                         (unsigned long)i,
                         kaiwu_attr->kaiwu_ei_query_list_info_list[i].query,
                         kaiwu_attr->kaiwu_ei_query_list_info_list[i].weight,
                         (unsigned long long)kaiwu_attr->kaiwu_ei_query_list_info_list[i].behavior_source,
                         kaiwu_attr->kaiwu_ei_query_list_info_list[i].timestamp);
                }
            }
        }
    } catch (...) {
        CWARNING_LOG("set kaiwu ei_query_list to asplog failed");
    }

    //im_res_print->set_dt_fc_interests_id
    //im_res_print->set_msa_ad_show_click
    //im_res_print->set_upin_gps
    //im_res_print->set_upin_lbs_ip_location
    //im_res_print->set_msa_ad_url
    //im_res_print->set_session_seq
    //im_res_print->set_mob_time
    //im_res_print->set_mob_term
    //im_res_print.set_mob_cookie_ip("");
    //im_res_print.set_mob_top_freq_query("");
    //im_res_print.set_mob_top_freq_ip("");
    //im_res_print.set_mob_top_freq_plsa("");
    //im_res_print->set_mob_click_title
    //im_res_print->mutable_gs_session

    // 实验相关
    if (td.ovlexp_info != NULL) {
        int expid_num = td.ovlexp_info->exp_ids_size();
        const char* expids[MAX_OVL_EXPID_NUM];
        for (int p = 0; p < expid_num && p < MAX_OVL_EXPID_NUM; ++p) {
            expids[p] = td.ovlexp_info->exp_ids(p);
        }
        qsort(expids, expid_num, sizeof(expids[0]), _strcmp);
        for (int i = 0; i < expid_num && i < MAX_OVL_EXPID_NUM; i++) {
            if (expids[i] == NULL) {
                CWARNING_LOG("exp_ids null_ptr error");
            } else {
                im_res_print.add_ovlexp_id_list(expids[i]);
            }
        }
    }

    // browser_id
    im_res_print.set_browser_type_id(aspreq_data.browser_id);

    // ori_query_sign
    uint64_t ori_query_sign = aspreq_data.original_query_sign[0];
    ori_query_sign = (ori_query_sign << 32) | aspreq_data.original_query_sign[1];
    im_res_print.set_ori_query_sign(ori_query_sign);

    // rec_query
    bsl::string rec_query_all;
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    {
        try {
            const conf::SrcConfig* src_config = NULL;
            yacl::YaclConfPtr<conf::QueryProcessConf>& query_process_conf
                = PD()->query_process_conf;
            for (int i = 0; i < td.aspreq_data.src_num && src_config == NULL; ++i) {
                for (int j = 0; j < query_process_conf->src_config_size(); ++j) {
                    if (query_process_conf->src_config(j).src_id() == td.aspreq_data.src_id[i]) {
                        src_config = &(query_process_conf->src_config(j));
                        break;
                    }
                }
            }

            if (NULL == src_config) {
                CWARNING_LOG("src config is null");
            } else {
                if (g_switches_on(add_intent_query_bidword) && g_switches_on(enable_intent_bidword_to_rec_query)) {
                    double conf_intent_bidword_ratio = src_config->intent_bidword_ratio();
                    conf_intent_bidword_ratio = conf_intent_bidword_ratio <= 1.0 ? conf_intent_bidword_ratio : 1.0;
                    uint32_t conf_max_num = src_config->max_num_of_bidword();
                    uint32_t num_of_intent_bidword = td.user_query_bidword_list.size(); 
                    uint32_t num_of_bidword_from_goldengate = td.query_list.size(); 
                    uint32_t cur_num_of_intent_bidword = num_of_intent_bidword;
                    uint32_t cur_num_of_bidword_from_goldengate = num_of_bidword_from_goldengate;
                    uint32_t cur_num_of_intent_title_bidword = 0;

                    CDEBUG_LOG("rec_query, intent_bidword_ratio [%f], max_num_of_bidword [%u]", conf_intent_bidword_ratio, conf_max_num);

                    if (num_of_intent_bidword + num_of_bidword_from_goldengate >= conf_max_num) {
                        uint32_t truncated_num_of_intent_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio);
                        cur_num_of_intent_bidword = truncated_num_of_intent_bidword > num_of_intent_bidword ? num_of_intent_bidword : truncated_num_of_intent_bidword;
                        uint32_t truncated_num_of_bidword_from_goldengate = (uint32_t)(conf_max_num - cur_num_of_intent_bidword);
                        cur_num_of_bidword_from_goldengate = 
                            truncated_num_of_bidword_from_goldengate > num_of_bidword_from_goldengate ? num_of_bidword_from_goldengate : truncated_num_of_bidword_from_goldengate;
                    }

                    CDEBUG_LOG("rec_query, cur_num_of_intent_bidword [%u], cur_num_of_bidword_from_goldengate [%u]", cur_num_of_intent_bidword, cur_num_of_bidword_from_goldengate);
                    CDEBUG_LOG("rec_query, cur_num_of_intent_bidword [%u], cur_num_of_bidword_from_goldengate [%u]", cur_num_of_intent_bidword, cur_num_of_bidword_from_goldengate);

                    
                    if (g_switches_on(bidword_cpm_merge)) {
                        int bidword_idx = 0;
                        for (vector<IntentInfoAs>::const_iterator it = td.cpm_query_list.begin();
                                it != td.cpm_query_list.end(); it++, bidword_idx++) {
                             if (!g_switches_on(forbidden_rec_query_valid_tag)) {
                                if (bidword_idx < conf_max_num) {
                                    rec_query_all.appendf("[%s|%u|1]", it->query.c_str(), it->branch);
                                } else {
                                    rec_query_all.appendf("[%s|%u|0]", it->query.c_str(), it->branch);
                                }
                            } else {
                                rec_query_all.appendf("[%s|%u]", it->query.c_str(), it->branch);
                            }
                        }
                    } else {

                        if (g_switches_on(add_intent_title_bidword)) {
                            cur_num_of_intent_title_bidword = td.user_title_bidword_list.size();
                            get_bidword_size_of_multiSources(q_ctx, src_config, cur_num_of_intent_bidword, cur_num_of_intent_title_bidword, cur_num_of_bidword_from_goldengate);
                        }

                        // intent bidword
                        int idx = 0;
                        for (vector<UserIntentRewriteItem>::const_iterator it = td.user_query_bidword_list.begin();
                                it != td.user_query_bidword_list.end(); it++, idx++) {
                            if (!g_switches_on(forbidden_rec_query_valid_tag)) {
                                if (idx < cur_num_of_intent_bidword) {
                                    rec_query_all.appendf("[%s|%u|1]", it->rewrite_intent.c_str(), it->branch);
                                } else {
                                    rec_query_all.appendf("[%s|%u|0]", it->rewrite_intent.c_str(), it->branch);
                                }
                            } else {
                                rec_query_all.appendf("[%s|%u]", it->rewrite_intent.c_str(), it->branch);
                            }
                        }

                        if (g_switches_on(add_intent_title_bidword) && g_switches_on(title_bidword_front_of_goldengate_bidword)) {
                            int idx = 0;
                            for (vector<UserIntentRewriteItem>::const_iterator it = td.user_title_bidword_list.begin();
                                    it != td.user_title_bidword_list.end(); it++, idx++) {
                                if (!g_switches_on(forbidden_rec_query_valid_tag)) {
                                    if (idx < cur_num_of_intent_title_bidword) {
                                        rec_query_all.appendf("[%s|%u|1]", it->rewrite_intent.c_str(), it->branch);
                                    } else {
                                        rec_query_all.appendf("[%s|%u|0]", it->rewrite_intent.c_str(), it->branch);
                                    }
                                } else {
                                    rec_query_all.appendf("[%s|%u]", it->rewrite_intent.c_str(), it->branch);
                                }
                            }

                        }
                        
                        // queryprofile bidword
                        idx = 0;
                        for (vector<IntentInfoAs>::const_iterator it = td.queryprofile_list.begin();
                                it != td.queryprofile_list.end(); it++, idx++) {
                            if (!g_switches_on(forbidden_rec_query_valid_tag)) {
                                if (idx < cur_num_of_bidword_from_goldengate) {
                                    rec_query_all.appendf("[%s|%u|1]", it->query.c_str(), it->branch);
                                } else {
                                    rec_query_all.appendf("[%s|%u|0]", it->query.c_str(), it->branch);
                                }
                            } else {
                                rec_query_all.appendf("[%s|%u]", it->query.c_str(), it->branch);
                            }
                        }

                        if (g_switches_on(add_intent_title_bidword) && !g_switches_on(title_bidword_front_of_goldengate_bidword)) {
                            int idx = 0;
                            for (vector<UserIntentRewriteItem>::const_iterator it = td.user_title_bidword_list.begin();
                                    it != td.user_title_bidword_list.end(); it++, idx++) {
                                if (!g_switches_on(forbidden_rec_query_valid_tag)) {
                                    if (idx < cur_num_of_intent_title_bidword) {
                                        rec_query_all.appendf("[%s|%u|1]", it->rewrite_intent.c_str(), it->branch);
                                    } else {
                                        rec_query_all.appendf("[%s|%u|0]", it->rewrite_intent.c_str(), it->branch);
                                    }
                                } else {
                                    rec_query_all.appendf("[%s|%u]", it->rewrite_intent.c_str(), it->branch);
                                }
                            }
                        }
                    }
                    CDEBUG_LOG("rec_query:%s", rec_query_all.c_str());
                }
            }
        } catch (...) {
            CWARNING_LOG("other except");
        }
    }
    im_res_print.set_rec_query(rec_query_all.c_str());
    im_res_print.set_is_feed_random_exploration(false);
    //设置模块网络交互耗时
    b2log::ImasTimeUsed* time_profiling = im_res_print.mutable_imas_time_used_profiling();
    if (time_profiling) {
        time_profiling->set_upin(GET_MODULE_CONTEXT(q_ctx,
                    UpinProcessModule)->_wait_response_time.usec_elapsed());
        CDEBUG_LOG("upin_time:%u", time_profiling->upin());

        if (FLAGS_bda_test){
            time_profiling->set_upin(0);
        }
    }

    set_default_feedprofile(im_res_print);
    if (aspreq_data.is_shoubai_mt_profile_req
            || aspreq_data.is_video_profile_req) {
        set_shoubai_mt_profile_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(bes_profile_feature) &&
        aspreq_data.is_bes_profile_req) {
        set_bes_profile_asplog(q_ctx, im_res_print);
    }

    const std::string& bes_clk_conv_profile_xbox_srcids = PD()->global_params_conf->bes_clk_conv_profile_xbox_srcids();
    if (g_switches_on(enable_bes_conv_clk_profile_day30_shitu) && is_src_in_config(bes_clk_conv_profile_xbox_srcids, aspreq_data.src_id[0])){
        set_bes_conv_clk_profile_asplog(q_ctx, im_res_print);
    }

    if (FLAGS_enable_long_term_fea && g_switches_on(enable_long_term_fea)) {
        set_long_term_fea(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_video_context_status)) {
        set_video_context_status_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_uid_emb_fix_asp_dump)) {
        set_uid_emb_asplog(q_ctx, im_res_print);
    }

    if (TD(q_ctx).aspreq_data.is_shoubai_external_session_req) {
        set_wise_external_session_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_attention_shitu)) {
        // bes_attention shitu
        if (FLAGS_predictor_schema_parallel && g_switches_on(predictor_schema_parallel)) {
            im_res_print.set_feed_attention_short_attentions(STR_DEFAULT(TD(q_ctx).bes_feed_attention_short_attentions.c_str(), "-"));
            im_res_print.set_feed_attention_video(STR_DEFAULT(TD(q_ctx).bes_feed_attention_video.c_str(), "-"));
            CDEBUG_LOG("im_res_print:feed_attention_short_attentions[%s] feed_attention_video[%s]",
            STR_DEFAULT(TD(q_ctx).bes_feed_attention_short_attentions.c_str(), "-"), STR_DEFAULT(TD(q_ctx).bes_feed_attention_video.c_str(), "-"));
        } else {
            im_res_print.set_feed_attention_short_attentions(TD(q_ctx).bes_feed_attention_short_attentions);
            im_res_print.set_feed_attention_video(TD(q_ctx).bes_feed_attention_video);
            CDEBUG_LOG("im_res_print:feed_attention_short_attentions[%s] feed_attention_video[%s]",
                       TD(q_ctx).bes_feed_attention_short_attentions.c_str(), TD(q_ctx).bes_feed_attention_video.c_str());
        }
    } else {
        set_feed_ums_asplog(q_ctx, im_res_print);
    }
    
    if (g_switches_on(enable_bes_roiq_short_click_cv_session)) {
        set_bes_session_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_bes_deep_cv_session_asplog)) {
        set_bes_deep_session_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_parse_bes_appstore_search_query) || g_switches_on(enable_parse_bes_appstore_search_query_lite_intent)) {
        set_bes_appstore_search_query_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_bes_eshow_click_session_asplog)) {
        set_bes_eshow_click_session_48hour_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_click_session_asplog)) {
        set_bes_click_session_48hour_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_term_log)) {
        set_bes_term_asplog(q_ctx, im_res_print); 
    }
    
    // huipai feed user tag
    if (g_switches_on(positionq_log_print)) {
        int feed_eshow_level = TD(q_ctx).feed_eshow_level;
        if (g_switches_on(asp_log_add_feed_gr_user_type)) {
            int feed_gr_user_type = std::max(TD(q_ctx).aspreq_data.feed_gr_user_type, 0);
            // 低2位存feed_eshow_level，高2位存feed_gr_user_type
            feed_eshow_level = TD(q_ctx).feed_eshow_level + feed_gr_user_type * 100;   
        }
        im_res_print.set_feed_active_level(feed_eshow_level);
        im_res_print.set_feed_charge_level(TD(q_ctx).feed_charge_level);
        CDEBUG_LOG("asp_log feed_active_level[%d] feed_charge_level[%d]",
                TD(q_ctx).feed_eshow_level, TD(q_ctx).feed_charge_level);
    }

    if (g_switches_on(gr_logid_asp_print)) {
        im_res_print.set_gr_logid(TD(q_ctx).aspreq_data.logid);
        CDEBUG_LOG("gr_logid[%lu]", TD(q_ctx).aspreq_data.logid);
    }

    if (TD(q_ctx).aspreq_data.is_tieba_profile_req) {
        set_odin_tieba_profile_asplog(q_ctx, im_res_print);
    }
    set_feed_xiangqing_info_asplog(q_ctx, im_res_print);

    if (g_switches_on(enable_zhidao_field_analysis)) {
        std::string zhidao_field_analysis_srcids = PD()->global_params_conf->zhidao_field_analysis_srcids();
        if (is_src_in_config(zhidao_field_analysis_srcids, aspreq_data.src_id[0])) {
            set_zhidao_info_asplog(q_ctx, im_res_print);
        }
    }

    if (g_switches_on(enable_dmp_raw_data_list_parse) && aspreq_data.is_pc_raw_data_item) {
            set_raw_data_info_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(send_ei_query_to_bs) && aspreq_data.is_bes_ei_query) {
        set_ei_query_info_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_translate_field_analysis)) {
        set_translate_info_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_aiqiyi_tag_parse)) {
        set_interest_tag_asplog(q_ctx, im_res_print);
    }

    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
                    CDEBUG_LOG("kaiwu_user_education is on");
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx && intent_ctx->_kaiwu_education != 0) {
            im_res_print.set_kaiwu_education_profile(intent_ctx->_kaiwu_education);
        }
    } else {
        if (kaiwu_ctx && kaiwu_ctx->_kaiwu_education != 0) {
            im_res_print.set_kaiwu_education_profile(kaiwu_ctx->_kaiwu_education);
        }
    }

    b2log::GlobalSessionDetail* wise_gs_session = im_res_print.mutable_gs_session()->mutable_wise_global_session();
    if (wise_gs_session != NULL) {
        wise_gs_session->set_gs_term_list("");
    }

    set_new_interests_to_asplog(q_ctx, im_res_print);

    if (g_switches_on(enable_print_new_interests_num)) {
        set_new_interests_num_to_asplog(q_ctx, im_res_print);
    } 

    im_res_print.set_refresh_state(aspreq_data.refresh_state);
    im_res_print.set_refresh_count(aspreq_data.refresh_count);
    im_res_print.set_req_ad_num(aspreq_data.req_num[0]);
    CDEBUG_LOG("set_asplog: refresh_state[%s] refresh_count[%s] req_ad_num[%u]",
            im_res_print.refresh_state().c_str(),
            im_res_print.refresh_count().c_str(),
            im_res_print.req_ad_num());

    im_res_print.set_ns_refer(STR_DEFAULT(TD(q_ctx).aspreq_data.ns_refer, "-"));
    CDEBUG_LOG("set_asplog: ns_refer[%s] ns_user_agent[%s]",
                        im_res_print.ns_refer().c_str(), STR_DEFAULT(TD(q_ctx).aspreq_data.mob_ua, "-"));
    b2log::GlobalSessionDetailExtend* gs_session_extend
        = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
    if (gs_session_extend == NULL) {
        CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
    } else {
        if (g_switches_on(fix_time_xinxin_nodiff)) {
             char temp_cur_time[NORMAL_BUFFER_LEN] = "2018-07-12 00:00:00";
             snprintf(TD(q_ctx).aspreq_data.new_cur_time, NORMAL_BUFFER_LEN, "%s", 
                     temp_cur_time);
        }
        gs_session_extend->set_new_cur_time(STR_DEFAULT(TD(q_ctx).aspreq_data.new_cur_time, 
                    "-"));
        CDEBUG_LOG("set_asplog: new_cur_time[%s]", gs_session_extend->new_cur_time().c_str());
    }

    if (g_switches_on(encourage_video)) {
        im_res_print.set_screen_direct(TD(q_ctx).aspreq_data.screen_direction);
        CDEBUG_LOG("set_asplog: encourage_video screen_direction[%d]", 
                TD(q_ctx).aspreq_data.screen_direction);
        b2log::FeedBesReqInfo* feed_bes_req_info = im_res_print.mutable_feed_bes_req_info();
        if (g_switches_on(fix_pointer_problem)) {
            if (feed_bes_req_info == NULL) {
                CFATAL_LOG("feed_bes_req_info is null");
                return im::remix::REMIX_ERROR;
            } 
        }
        if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            feed_bes_req_info->set_bes_dev_md5(STR_DEFAULT(TD(q_ctx).aspreq_data.ios_idfa_md5,
                        "-"));
            CDEBUG_LOG("set_asplog: encourage_video ios_idfa_md5: %s", 
                    TD(q_ctx).aspreq_data.ios_idfa_md5);
        } else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            feed_bes_req_info->set_bes_dev_md5(STR_DEFAULT(TD(q_ctx).aspreq_data.android_imei_md5, 
                        "-"));
            CDEBUG_LOG("set_asplog: encourage_video android_imei_md5: %s", 
                    TD(q_ctx).aspreq_data.android_imei_md5);
        }
    }

    // 激励视频透传百度阅读小说或文章相关属性,2018-12-18,add by hengleike
    if (g_switches_on(set_reward_video_baiduyuedu_fields_into_asplog)) {
      set_reward_video_baiduyuedu_fields_into_asplog(q_ctx, im_res_print);
    }

    bsl::string filter_info;
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (cur_ctx) {
        cur_ctx->get_csr_matrix(q_ctx, filter_info);
    }

    if (g_switches_on(enable_bes_scene)) {
        im_res_print.set_bes_scene(aspreq_data.bes_scene);
        CDEBUG_LOG("set asplog bes_scene is [%u]",aspreq_data.bes_scene);
    }


    set_default_feedsession(im_res_print);

    if (g_switches_on(asplog_record_latency)) {
        set_bes_time_info_asplog(q_ctx, im_res_print);
    }

    b2log::FeedEnvironmentStatus* feed_environment_status =
        im_res_print.mutable_feed_environment_status();

    if (g_switches_on(fix_pointer_problem)) {
        if (feed_environment_status == NULL) {
            CFATAL_LOG("asp_long_status is null");
            return im::remix::REMIX_ERROR;
        }
    }
    int32_t coordinate_type = static_cast<int32_t>(aspreq_data.coordinate_type);
    int64_t mec_x = 0;
    int64_t mec_y = 0;
    wsl::coor::dpoint_t lonlat(aspreq_data.shoubai_longitude,
            aspreq_data.shoubai_latitude);
    if (aspreq_data.coordinate_type == cm::Geo_Coordinate_Standard_WGS_84) {
        wsl::coor::dpoint_t mercator;
        if (wsl::coor::ll2mc(lonlat, &mercator) < 0) {
            CWARNING_LOG("lng,lat(%f,%f) fail to trans mercator", lonlat.x, lonlat.y);
        } else {
            mec_x = int64_t(mercator.x * 100);
            mec_y = int64_t(mercator.y * 100);
            coordinate_type = 3;
        }
    } else {
            mec_x = int64_t(lonlat.x * 100);
            mec_y = int64_t(lonlat.y * 100);
    }
    feed_environment_status->set_coordinate_type(coordinate_type);
    char unsigned_poi_name[32] = {0};
    feed_environment_status->set_unsigned_poi_name("-");
    if (kaiwu_ctx == NULL) {
        CWARNING_LOG("kaiwu_ctx is null");
    } else {
        const uap::utility::ei_transformer::mizong::UserLocations* user_locations;
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            user_locations = &intent_ctx->_kaiwu_attr.kaiwu_user_locations;
        } else {
            user_locations = &kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations;
        }
        if (user_locations->current_locations_size() > 0 &&
                user_locations->current_locations(0).has_unsigned_poi_name()) {
                int ret = snprintf(unsigned_poi_name, sizeof(unsigned_poi_name), "%s",
                              user_locations->current_locations(0).unsigned_poi_name().c_str());
                if (ret < 0) {
                    feed_environment_status->set_unsigned_poi_name("-");
                } else {
                    remove_end_half_chinese_char(unsigned_poi_name);
                    feed_environment_status->set_unsigned_poi_name(unsigned_poi_name);
                }
        }
    }
    CDEBUG_LOG("feed_environment_status shoubai_longitude[%lld] shoubai_latitude[%lld] "
        "coordinate_type[%d] unsigned_poi_name[%s]",
        mec_x,
        mec_y,
        feed_environment_status->coordinate_type(),
        feed_environment_status->unsigned_poi_name().c_str());

    if (g_switches_on(ronghe_multi_query) && aspreq_data.ronghe_multi_query_list.size() > 0 ) {
        bsl::string ronghe_query_all;
        for (size_t i = 0; i < aspreq_data.ronghe_multi_query_list.size(); i++) {
            CDEBUG_LOG("ronghe_single_query  is [%s] ", aspreq_data.ronghe_multi_query_list[i].c_str());
            if (i == 0) {
                ronghe_query_all.appendf("%s", aspreq_data.ronghe_multi_query_list[i].c_str());
            } else {
                ronghe_query_all.appendf("|%s", aspreq_data.ronghe_multi_query_list[i].c_str()); 
            }
        }
        CDEBUG_LOG("ronghe_multi_query in asp log is [%s] ", 
                ronghe_query_all.c_str());
        im_res_print.set_ronghe_multi_query(ronghe_query_all.c_str());    
    }

    if (g_switches_on(asp_bes_level)) {
        im_res_print.set_bes_level(td.aspreq_data.bes_stra.bes_level);
        CDEBUG_LOG("bes_level in asp log is [%u]",
                td.aspreq_data.bes_stra.bes_level);
    }

    bool user_media_id_flag = false;

    if (g_switches_on(enable_media_id_substituting)) {
        src_res_t& src_res = TD(q_ctx).src_adv_res;
        if (src_res.src_res_num > 0) {
            src_adv_t& src_info = src_res.src_info[0];
            adv_list_t& advlist = src_info.src_advlist;

            if (advlist.size() != 0) {
                advt_data_t* adv = *(advlist.begin());
                uint32_t user_id = adv->user_id;
                uint64_t cur_media_id = aspreq_data.media_id;
                char* tu = adv->chargelog.tu;
                uint32_t wosid = aspreq_data.os_id;
                std::string media_id_str;
                std::string prob_str;

                std::tuple<uint32_t, uint32_t, uint64_t, char*> keys[] = {
                    {wosid, user_id, cur_media_id, tu},
                    {wosid, user_id, cur_media_id, "*"},
                    {0, user_id, cur_media_id, tu},
                    {0, user_id, cur_media_id, "*"},
                    {0, user_id, 0, tu},
                };

                if (BesAdvMediaIDDict::seek_any(keys, [&](const auto* item) {
                        media_id_str = item->media_id_list().c_str();
                        prob_str = item->probability_list().c_str();
                        return true;
                    })
                ) {
                    struct timeval ts;
                    gettimeofday(&ts, NULL);
                    std::srand(ts.tv_usec);

                    std::vector<uint64_t> media_id_list;
                    std::vector<float> prob_list;
                    parse_string_into_uint64_vector(media_id_str, media_id_list);
                    parse_string_into_float_vector(prob_str, prob_list);
                    float rand_prob = FLAGS_bda_test ? 0.0f : (double)std::rand() / RAND_MAX;
                    float curm_prob = 0;
                    for (int i = 0; i < prob_list.size(); i++) { 
                        curm_prob += prob_list[i];
                        if ( curm_prob > rand_prob) {
                            im_res_print.set_media_id(media_id_list[i]);
                            CDEBUG_LOG("media_id: src_id[%d]"
                                        " userid[%u] cur_media_id[%lu] media_id[%lu]",
                                        src_id, user_id, cur_media_id, media_id_list[i]
                                        );
                            user_media_id_flag = true;
                            break;
                            
                        }
                    }

                }

            }
        }
    }
    
    if (g_switches_on(media_id_update_in_asp)) {
        src_res_t& src_res = TD(q_ctx).src_adv_res;
        if (src_res.src_res_num > 0) {
            src_adv_t& src_info = src_res.src_info[0];
            adv_list_t& advlist = src_info.src_advlist;

            if (advlist.size() != 0) {
                advt_data_t* adv = *(advlist.begin());
                if (adv->replaced_media_id != 0) {
                    im_res_print.set_media_id(adv->replaced_media_id);
                    user_media_id_flag = true;
                    CDEBUG_LOG("media_id_replace in asp: from "
                                        "cur_media_id[%lu] to media_id[%lu]",
                                         aspreq_data.media_id, adv->replaced_media_id);
                }
            }
        }
    }

    if (!user_media_id_flag) {
        im_res_print.set_media_id(aspreq_data.media_id);
        CDEBUG_LOG("set asplog media_id[%lu]",aspreq_data.media_id);
    }
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx == NULL) {
            CWARNING_LOG("intent_ctx is null");
        } else {
            bsl::string read_vid_list = "";
            for (size_t i = 0; i < intent_ctx->_hao_kan_list.size() && i < MAX_READ_VID_LIST_NUM; i++) {
                uint64_t vid_item = intent_ctx->_hao_kan_list[i].vid();
                if (i == 0) {
                    read_vid_list.appendf("%lu", vid_item);
                } else {
                    read_vid_list.appendf("|%lu", vid_item);
                }
            }
            if ("" == read_vid_list) {
                read_vid_list = "-";
            }
            CDEBUG_LOG("read_vid_list in asp log is [%s]", read_vid_list.c_str());
            im_res_print.set_read_vid_list(read_vid_list.c_str());
        }
    } else {
        if (kaiwu_ctx == NULL) {
            CWARNING_LOG("kaiwu_ctx is null");
        } else {
            bsl::string read_vid_list = "";
            for (size_t i = 0; i < kaiwu_ctx->_hao_kan_list.size() && i < MAX_READ_VID_LIST_NUM; i++) {
                uint64_t vid_item = kaiwu_ctx->_hao_kan_list[i].vid();
                if (i == 0) {
                    read_vid_list.appendf("%lu", vid_item);
                } else {
                    read_vid_list.appendf("|%lu", vid_item);
                }
            }
            if ("" == read_vid_list) {
                read_vid_list = "-";
            }
            CDEBUG_LOG("read_vid_list in asp log is [%s]", read_vid_list.c_str());
            im_res_print.set_read_vid_list(read_vid_list.c_str());
        }
    }

    if (g_switches_on(uc_agg_session_info)) {
        UserCenterProcessQueryCtx* usercenter_ctx =
            dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
        if (usercenter_ctx == NULL) {
            CWARNING_LOG("usercenter_ctx is null");
        } else {
        feed::usercenter::AggSessionInfo& agg_sess_info_pb = usercenter_ctx->get_agg_session_info_pb();
            std::string agg_session_info_str;
            agg_sess_info_pb.SerializeToString(&agg_session_info_str);
            char enc_buf[agg_session_info_str.size() * 4 / 3 + 2];
            uint32_t enc_buf_len = sizeof(enc_buf);
            if (0 < agg_session_info_str.size() &&
                    anti::enc::KAreaUtil::encode_base64((const char*)agg_session_info_str.c_str(),
                    agg_session_info_str.size(), enc_buf, &enc_buf_len)) {
                im_res_print.set_agg_session_info((const char*)enc_buf, enc_buf_len);
                CDEBUG_LOG("set agg_session_info %d %s", enc_buf_len, im_res_print.agg_session_info().c_str());
            }
        }
    }

    if (g_switches_on(enable_add_bes_realtime_total_info_expand_to_asp_log)) {
        feed::feedas::BesRtprofileExpand besrtprofileexpand_pb;
        feed::feedas::ExposedCmatchInfo* exposedcmatchinfo_pb;
        int size = td.aspreq_data.bes_realtime_expand_info_cmatch.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_cmatch[i];
            exposedcmatchinfo_pb = besrtprofileexpand_pb.add_exposed_cmatch_info();
            exposedcmatchinfo_pb->set_id(strtoul(item->id.c_str(), NULL, 10));
            exposedcmatchinfo_pb->set_show_num(item->show_num);
            exposedcmatchinfo_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedTuInfo* exposedtuinfo_pb;
        size = td.aspreq_data.bes_realtime_expand_info_tu.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_tu[i];
            exposedtuinfo_pb = besrtprofileexpand_pb.add_exposed_tu_info();
            exposedtuinfo_pb->set_id(item->id);
            exposedtuinfo_pb->set_show_num(item->show_num);
            exposedtuinfo_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedAppsidInfo* exposedappsid_pb;
        size = td.aspreq_data.bes_realtime_expand_info_appsid.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_appsid[i];
            exposedappsid_pb = besrtprofileexpand_pb.add_exposed_appsid_info();
            exposedappsid_pb->set_id(item->id);
            exposedappsid_pb->set_show_num(item->show_num);
            exposedappsid_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedUseridInfo* exposeduserid_pb;
        size = td.aspreq_data.bes_realtime_expand_info_userid.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_userid[i];
            exposeduserid_pb = besrtprofileexpand_pb.add_exposed_userid_info();
            exposeduserid_pb->set_id(strtoul(item->id.c_str(), NULL, 0));
            exposeduserid_pb->set_show_num(item->show_num);
            exposeduserid_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedIdeaidInfo* exposedideaid_pb;
        size = td.aspreq_data.bes_realtime_expand_info_ideaid.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_ideaid[i];
            exposedideaid_pb = besrtprofileexpand_pb.add_exposed_ideaid_info();
            exposedideaid_pb->set_id(strtoul(item->id.c_str(), NULL, 0));
            exposedideaid_pb->set_show_num(item->show_num);
            exposedideaid_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedTitleInfo* exposedtitle_pb;
        size = td.aspreq_data.bes_realtime_expand_info_title.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_title[i];
            exposedtitle_pb = besrtprofileexpand_pb.add_exposed_title_info();
            exposedtitle_pb->set_id(strtoul(item->id.c_str(), NULL, 0));
            exposedtitle_pb->set_show_num(item->show_num);
            exposedtitle_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedBrandInfo* exposedbrand_pb;
        size = td.aspreq_data.bes_realtime_expand_info_brand.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_brand[i];
            exposedbrand_pb = besrtprofileexpand_pb.add_exposed_brand_info();
            exposedbrand_pb->set_id(strtoul(item->id.c_str(), NULL, 0));
            exposedbrand_pb->set_show_num(item->show_num);
            exposedbrand_pb->set_click_num(item->click_num);
        }
        feed::feedas::ExposedMtInfo* exposedmt_pb;
        size = td.aspreq_data.bes_realtime_expand_info_mt.size();
        for (int i = 0; i < size; i++){
            const bes_rtprofile_item *item = td.aspreq_data.bes_realtime_expand_info_mt[i];
            exposedmt_pb = besrtprofileexpand_pb.add_exposed_mt_info();
            exposedmt_pb->set_id(strtoul(item->id.c_str(), NULL, 10));
            exposedmt_pb->set_show_num(item->show_num);
            exposedmt_pb->set_click_num(item->click_num);
        }

        std::string besrtprofileexpand_str;
        besrtprofileexpand_pb.SerializeToString(&besrtprofileexpand_str);
        char enc_buf[besrtprofileexpand_str.size() * 4 / 3 + 2];
        uint32_t enc_buf_len = sizeof(enc_buf);
        if (0 < besrtprofileexpand_str.size() &&
                anti::enc::KAreaUtil::encode_base64((const char*)besrtprofileexpand_str.c_str(),
                besrtprofileexpand_str.size(), enc_buf, &enc_buf_len)) {
            im_res_print.set_bes_realtime_profile_expand((const char*)enc_buf, enc_buf_len);
            CDEBUG_LOG("set_bes_realtime_expand_info is [%d] [%s]", enc_buf_len, enc_buf);
        }
    }

    if (g_switches_on(uc_get_bes_realtime_total_profile)) {
        UserCenterProcessQueryCtx* usercenter_ctx =
            dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
        if (usercenter_ctx == NULL) {
            CWARNING_LOG("usercenter_ctx is null");
        } else {
            feed::usercenter::BesTotalInfo& bes_realtime_total_info = usercenter_ctx->get_bes_realtime_total_info();
            bsl::string tmp_bes_realtime_total_info_str;
            if (bes_realtime_total_info.has_cmatch_total_info()) {
                tmp_bes_realtime_total_info_str.appendf("%s", bes_realtime_total_info.cmatch_total_info().c_str());
            }
            tmp_bes_realtime_total_info_str.appendf("%s", ",");
            if (bes_realtime_total_info.has_appsid_total_info()) {
                tmp_bes_realtime_total_info_str.appendf("%s", bes_realtime_total_info.appsid_total_info().c_str());
            }
            tmp_bes_realtime_total_info_str.appendf("%s", ",");
            if (bes_realtime_total_info.has_tu_total_info()) {
                tmp_bes_realtime_total_info_str.appendf("%s", bes_realtime_total_info.tu_total_info().c_str());
            }
            CDEBUG_LOG("set bes_realtime_total_profile %s", tmp_bes_realtime_total_info_str.c_str());
            im_res_print.set_bes_realtime_total_profile(tmp_bes_realtime_total_info_str.c_str());
        }
    }
    if (g_switches_on(fix_asp_log_on)){
        if (upin_ctx) {
            const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
            // bc_directional_info
            time_t t;
            struct tm _tm;
            struct tm * timeinfo;
            time(&t);
            timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
            uint32_t wday = timeinfo->tm_wday;
            uint32_t hour = timeinfo->tm_hour;
        
            if (g_switches_on(bc_directional_info_nodiff)){
                wday = 1;
                hour = 0;
            }
       
            uint32_t bc_dir_age_id = td.new_age_v2_id > 0 ? td.new_age_v2_id : td.age_v2_id;
            snprintf(td.bc_directional_info, MAX_BC_DIRECTIONAL_INFO_LEN, "%d|%d|%d,%d|%s|%d|%d|%s|%s|%d|%d",
                    bc_dir_age_id,
                    wise_dt_attr_info.gender_id,
                    aspreq_data.region_idx[0], aspreq_data.region_idx[1],
                    td.interest_ids,
                    aspreq_data.nettype,
                    aspreq_data.os_id, aspreq_data.tieba_info.forum_dir,
                    aspreq_data.tieba_info.forum_second_dir, wday, hour);
            im_res_print.set_bc_directional_info(td.bc_directional_info);
        
        }
    }
    if (aspreq_data.encoded_gps[0] != '\0') {
        im_res_print.set_gps_info(aspreq_data.encoded_gps);
        CDEBUG_LOG("im_res_print set gps_info[%s]", aspreq_data.encoded_gps);
    }

    if (g_switches_on(parse_sdk_fields_to_asplog)) {
        const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();
        im_res_print.set_rom_mode(mobile.pure_mode());
        im_res_print.set_carrier_id(mobile.carrier_id());
        im_res_print.set_screen_density(mobile.screen_element_density());

        // 内存大小上有下发的时候有一个坑，本来以为mobile.device_memory_size()是总大小，结果传的是剩余空间大小，
        // 本次升级新增了total_device_memory_mb传总大小
        im_res_print.set_device_memory_size(mobile.total_device_memory_mb());
        im_res_print.set_left_memory_size(mobile.device_memory_size()); 

        CDEBUG_LOG("im_res_print set_rom_mode[%u], set_carrier_id[%s], "
            "set_screen_density[%f], set_device_memory_size[%u], set_left_memory_size[%u]", 
            im_res_print.rom_mode(), im_res_print.carrier_id().c_str(), 
            im_res_print.screen_density(), im_res_print.device_memory_size(), 
            im_res_print.left_memory_size());

        b2log::ArticleInfo* article_info = im_res_print.mutable_article_info();
        if (article_info != NULL) {
            article_info->set_contents_level1(aspreq_data.bes_arti_ctnts_l1);
            article_info->set_contents_level2(aspreq_data.bes_arti_ctnts_l2);
            article_info->set_chapter_num(aspreq_data.bes_arti_chptr_num);
            article_info->set_series_status(aspreq_data.bes_arti_series_stat);

            CDEBUG_LOG("im_res_print set_article_info chapter_num[%u], series_status[%u], "
                    "contents_level1[%s] contents_level2[%s]", 
                    article_info->chapter_num(), article_info->series_status(),
                    article_info->contents_level1().c_str(), article_info->contents_level2().c_str());
        }
    }
    
    if (g_switches_on(enable_bes_device_id_info)) {
        b2log::BesDeviceIdInfo* bes_device_id_info_log = im_res_print.mutable_bes_device_id_info();
        if (bes_device_id_info_log != nullptr) {
            const feed::BesDeviceIdInfo& bes_device_id_info_src = aspreq_data.bes_device_id_info;
            if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id()
                    && bes_device_id_info_src.device_id().id().length() > 0) {
                bes_device_id_info_log->set_device_id_v2(bes_device_id_info_src.device_id().id());
                bes_device_id_info_log->set_device_id_v2_type(bes_device_id_info_src.device_id().type());
                bes_device_id_info_log->set_device_id_v2_crypto(bes_device_id_info_src.device_id().crypto());
                bes_device_id_info_log->set_device_id_v2_source(bes_device_id_info_src.device_id().source());
            }
            if (bes_device_id_info_src.has_oaid() && bes_device_id_info_src.oaid().has_id()
                    && bes_device_id_info_src.oaid().id().length() > 0) {
                bes_device_id_info_log->set_oaid_v2(bes_device_id_info_src.oaid().id());
                bes_device_id_info_log->set_oaid_v2_crypto(bes_device_id_info_src.oaid().crypto());
                bes_device_id_info_log->set_oaid_v2_source(bes_device_id_info_src.oaid().source());
            }
            if (bes_device_id_info_src.has_imei() && bes_device_id_info_src.imei().has_id()
                    && bes_device_id_info_src.imei().id().length() > 0) {
                bes_device_id_info_log->set_imei_v2(bes_device_id_info_src.imei().id());
                bes_device_id_info_log->set_imei_v2_crypto(bes_device_id_info_src.imei().crypto());
                bes_device_id_info_log->set_imei_v2_source(bes_device_id_info_src.imei().source());
            }
            if (bes_device_id_info_src.has_imei2() && bes_device_id_info_src.imei2().has_id()
                    && bes_device_id_info_src.imei2().id().length() > 0) {
                bes_device_id_info_log->set_imei2_v2(bes_device_id_info_src.imei2().id());
                bes_device_id_info_log->set_imei2_v2_crypto(bes_device_id_info_src.imei2().crypto());
                bes_device_id_info_log->set_imei2_v2_source(bes_device_id_info_src.imei2().source());
            }
            if (bes_device_id_info_src.has_idfa() && bes_device_id_info_src.idfa().has_id()
                    && bes_device_id_info_src.idfa().id().length() > 0) {
                bes_device_id_info_log->set_idfa_v2(bes_device_id_info_src.idfa().id());
                bes_device_id_info_log->set_idfa_v2_crypto(bes_device_id_info_src.idfa().crypto());
                bes_device_id_info_log->set_idfa_v2_source(bes_device_id_info_src.idfa().source());
            }
            if (bes_device_id_info_src.has_caid() && bes_device_id_info_src.caid().has_id()
                    && bes_device_id_info_src.caid().id().length() > 0) {
                bes_device_id_info_log->set_caid_v2(bes_device_id_info_src.caid().id());
                bes_device_id_info_log->set_caid_v2_crypto(bes_device_id_info_src.caid().crypto());
                bes_device_id_info_log->set_caid_v2_source(bes_device_id_info_src.caid().source());
            }
            if (bes_device_id_info_src.has_cuid() && bes_device_id_info_src.cuid().has_id()
                    && bes_device_id_info_src.cuid().id().length() > 0) {
                bes_device_id_info_log->set_cuid_v2(bes_device_id_info_src.cuid().id());
                bes_device_id_info_log->set_cuid_v2_crypto(bes_device_id_info_src.cuid().crypto());
                bes_device_id_info_log->set_cuid_v2_source(bes_device_id_info_src.cuid().source());
            }
            if (bes_device_id_info_src.has_baidu_id() && bes_device_id_info_src.baidu_id().has_id()
                    && bes_device_id_info_src.baidu_id().id().length() > 0) {
                bes_device_id_info_log->set_baidu_id_v2(bes_device_id_info_src.baidu_id().id());
                bes_device_id_info_log->set_baidu_id_v2_crypto(bes_device_id_info_src.baidu_id().crypto());
                bes_device_id_info_log->set_baidu_id_v2_source(bes_device_id_info_src.baidu_id().source());
            }
            CDEBUG_LOG("im_res_print bes_device_id_info_log:[%s]", bes_device_id_info_log->ShortDebugString().c_str());
        }
    }

    if (g_switches_on(enable_media_back_info)) {
        b2log::MediaBackInfo* media_back_info_log = im_res_print.mutable_media_back_info();
        if (media_back_info_log != nullptr) {
            media_back_info_log->set_qmtimeonce(aspreq_data.qmtimeonce);
            media_back_info_log->set_qmtimeday(aspreq_data.qmtimeday);
            media_back_info_log->set_astime(aspreq_data.astime);
            media_back_info_log->set_datime(aspreq_data.datime);
            CDEBUG_LOG("im_res_print media_back_info_log: qmtimeonce[%lu], qmtimeday[%lu], astime[%lu], datime[%lu]",
                             media_back_info_log->qmtimeonce(),
                             media_back_info_log->qmtimeday(),
                             media_back_info_log->astime(),
                             media_back_info_log->datime());
            if (g_switches_on(enable_parse_qm_back_info)) {
                media_back_info_log->set_qm_title(aspreq_data.comp_title.c_str());
                media_back_info_log->set_qm_price(aspreq_data.comp_price);
                CDEBUG_LOG("im_res_print media_back_info_log: qm_title[%s], qm_price[%u]",
                                 media_back_info_log->qm_title().c_str(),
                                 media_back_info_log->qm_price());
            }
        }
    }

    if (g_switches_on(enable_bes_dxd_query_etc_log)) {
        set_bes_cuidbook_asplog(q_ctx, im_res_print); 
        set_bes_history_query_asplog(q_ctx, im_res_print); 
        set_bes_dxd_catelist_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_user_action_as_v2_log)) {
        set_bes_user_action_exp_asplog(q_ctx, im_res_print); 
    }
   
    if (g_switches_on(enable_bes_long_gs)) {
        set_bes_long_gs_asplog(q_ctx, im_res_print);
    }
 
    if (g_switches_on(enable_bes_mobile_profile_log)){
        set_bes_mobile_profile_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_bes_phone_loc_log)){
        set_bes_phone_loc_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_bes_dev_entity_shop_log)) {
        set_dev_entity_profile_asplog(q_ctx, im_res_print);
        set_dev_entity_cate_profile_asplog(q_ctx, im_res_print);
        set_media_info_asplog(q_ctx, im_res_print);
        set_media_idtype_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_dev_entity_clk_conv_1m_profile_address_log)) {
        set_dev_entity_clk_conv_1m_cate_profile_asplog(q_ctx, im_res_print);
        set_dev_entity_clk_conv_1m_profile_asplog(q_ctx, im_res_print);
        set_bes_address_level_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_k_entity_profile_log)) {
        set_bes_k_entity_profile_asplog(q_ctx, im_res_print); 
    }

    if (g_switches_on(enable_bes_wz_media_userid_label_log)) {
        set_bes_wz_media_label_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_new_trade_profile_v1)) {
        set_bes_newtrade_profile_v1_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_user_action_as_v3_log)) {
        set_bes_user_action_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_bes_pay_action)) {
        set_bes_pay_action_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(enable_user_understand_signal_xbox)) {
        // 新设备信号
        if (td._device_first_pv_interval_days >= 0) {
            im_res_print.set_first_pv_interval(td._device_first_pv_interval_days);
            CDEBUG_LOG("set first_pv_interval[%d] to asplog.", im_res_print.first_pv_interval());
        }
        // 网赚统计数据
        std::string wangzhuan_statistics_str;
        char wangzhuan_statistics_item[NORMAL_BUFFER_LEN] = {0};
        if (td._wangzhuan_statistics_data.has_app_inst_num() && td._wangzhuan_statistics_data.app_inst_num() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "a%u", td._wangzhuan_statistics_data.app_inst_num());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_num_in7days() && td._wangzhuan_statistics_data.app_act_num_in7days() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "b%u", td._wangzhuan_statistics_data.app_act_num_in7days());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_num_in30days() && td._wangzhuan_statistics_data.app_act_num_in30days() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "c%u", td._wangzhuan_statistics_data.app_act_num_in30days());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_days_in7days() && td._wangzhuan_statistics_data.app_act_days_in7days() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "d%u", td._wangzhuan_statistics_data.app_act_days_in7days());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_days_in30days() && td._wangzhuan_statistics_data.app_act_days_in30days() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "e%u", td._wangzhuan_statistics_data.app_act_days_in30days());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_minutes_in7days_from_media_req() 
                && td._wangzhuan_statistics_data.app_act_minutes_in7days_from_media_req() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "f%u", 
                td._wangzhuan_statistics_data.app_act_minutes_in7days_from_media_req());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_minutes_in30days_from_media_req() 
                && td._wangzhuan_statistics_data.app_act_minutes_in30days_from_media_req() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "g%u", 
                td._wangzhuan_statistics_data.app_act_minutes_in30days_from_media_req());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_hours_in7days_from_media_req() 
                && td._wangzhuan_statistics_data.app_act_hours_in7days_from_media_req() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "h%u", 
                td._wangzhuan_statistics_data.app_act_hours_in7days_from_media_req());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_hours_in30days_from_media_req() 
                && td._wangzhuan_statistics_data.app_act_hours_in30days_from_media_req() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "i%u", 
                td._wangzhuan_statistics_data.app_act_hours_in30days_from_media_req());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_minutes_in7days_from_jingyu() 
                && td._wangzhuan_statistics_data.app_act_minutes_in7days_from_jingyu() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "j%u", 
                td._wangzhuan_statistics_data.app_act_minutes_in7days_from_jingyu());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_minutes_in30days_from_jingyu() 
                && td._wangzhuan_statistics_data.app_act_minutes_in30days_from_jingyu() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "k%u", 
                td._wangzhuan_statistics_data.app_act_minutes_in30days_from_jingyu());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_hours_in7days_from_jingyu() 
                && td._wangzhuan_statistics_data.app_act_hours_in7days_from_jingyu() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "l%u", 
                td._wangzhuan_statistics_data.app_act_hours_in7days_from_jingyu());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (td._wangzhuan_statistics_data.has_app_act_hours_in30days_from_jingyu() 
                && td._wangzhuan_statistics_data.app_act_hours_in30days_from_jingyu() > 0) {
            snprintf(wangzhuan_statistics_item, NORMAL_BUFFER_LEN, "m%u", 
                td._wangzhuan_statistics_data.app_act_hours_in30days_from_jingyu());
            wangzhuan_statistics_str.append(wangzhuan_statistics_item);
        }
        if (wangzhuan_statistics_str.length() > 0) {
            im_res_print.set_wangzhuan_statistics(wangzhuan_statistics_str);
            CDEBUG_LOG("set wangzhuan_statistics[%s] to asplog.", im_res_print.wangzhuan_statistics().c_str());
        }
        // 分层触发信号
        while (td._hierarchy_trigger_signals.size() > 0) {
            std::string* hierarchy_trigger_signals = im_res_print.mutable_hierarchy_trigger_signals();
            if (hierarchy_trigger_signals == nullptr) {
                break;
            }

            std::set<std::string> hierarchy_signal_type_set;
            const std::string& hierarchy_signal_type_list = PD()->global_params_conf->hierarchy_signal_type_list();
            hierarchy_signal_type_set.clear();
            parse_string_into_string_set(hierarchy_signal_type_list, hierarchy_signal_type_set);
            CDEBUG_LOG("global_params_conf->hierarchy_signal_type_list size [%u].", hierarchy_signal_type_set.size());

            for (size_t type_idx = 0; type_idx < td._hierarchy_trigger_signals.size(); ++type_idx) {
                const feed::HierarchyTriggerSignals& item = td._hierarchy_trigger_signals[type_idx];
                if (!item.has_signal_type() || item.signal_type().length() == 0) {
                    continue;
                }
                
                if (hierarchy_signal_type_set.find(item.signal_type()) == hierarchy_signal_type_set.end()){
                    CDEBUG_LOG("cur signal_type [%s] not hit hierarchy_signal_type_white_list", item.signal_type().c_str());
                    continue;
                }

                if (type_idx > 0) {
                    hierarchy_trigger_signals->append("|");
                }
                hierarchy_trigger_signals->append(item.signal_type()).append(":");
                for (size_t signal_idx = 0; signal_idx < item.signals_size(); ++signal_idx) {
                    if (signal_idx > 0) {
                        hierarchy_trigger_signals->append(",");
                    }
                    hierarchy_trigger_signals->append(item.signals(signal_idx));
                }
            }
            CDEBUG_LOG("set hierarchy_trigger_signals[%s] to asplog.", hierarchy_trigger_signals->c_str());
            break;
        }
    }

    bsl::string mobile_info;
    if (g_switches_on(enable_append_isp_id_to_asplog)  && 
                        (aspreq_data.adx_trans_req.mobile().isp_id() == 0) &&
                        (td.is_parse_operator_id && td.operator_id > 0)) {
        mobile_info.appendf("%s|%u|%u|%u", aspreq_data.android_version,
                nullptr != td.device_brand_format_dict_ptr ? td.device_brand_format_dict_ptr->device_brand_id() : 0,
                nullptr != td.device_brand_format_dict_ptr ? td.device_brand_format_dict_ptr->device_price_id() : 0,
                td.operator_id);
        CDEBUG_LOG("mobile_info[%s]", mobile_info.c_str());
    } else {
        mobile_info.appendf("%s|%u|%u|%u", aspreq_data.android_version,
                nullptr != td.device_brand_format_dict_ptr ? td.device_brand_format_dict_ptr->device_brand_id() : 0,
                nullptr != td.device_brand_format_dict_ptr ? td.device_brand_format_dict_ptr->device_price_id() : 0,
                aspreq_data.adx_trans_req.mobile().isp_id());
    }
    
    im_res_print.set_mobile_info(mobile_info.c_str());
    CDEBUG_LOG("im_res_print set mobile_info[%s]", mobile_info.c_str());
    intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule)); 
    if (intent_ctx) {
        CDEBUG_LOG("getui size %u,%u,%u,%u", intent_ctx->_getui_attribute.size(), intent_ctx->_getui_device.size(), intent_ctx->_getui_interest.size(), intent_ctx->_getui_applist.size());
        for (int i = 0; i < intent_ctx->_getui_attribute.size(); i++) {
            std::string key = string(intent_ctx->_getui_attribute[i].name);
            if (key == "consume_level") {
                im_res_print.set_gt_consume_level(intent_ctx->_getui_attribute[i].id);
                CDEBUG_LOG("im_res_print set gt_consume_level[%u]", intent_ctx->_getui_attribute[i].id);
            }
            if (key == "consume_behavior") {
                im_res_print.set_gt_consume_behavior(intent_ctx->_getui_attribute[i].id);
                CDEBUG_LOG("im_res_print set gt_consume_behavior[%u]", intent_ctx->_getui_attribute[i].id);
            }
            if (key == "life") {
                im_res_print.set_gt_life_stage(intent_ctx->_getui_attribute[i].id);
                CDEBUG_LOG("im_res_print set gt_life_stage[%u]", intent_ctx->_getui_attribute[i].id);
            }
        }
        for (int i = 0; i < intent_ctx->_getui_device.size(); i++) {
            std::string key = string(intent_ctx->_getui_device[i].name);
            if (key == "mobile_brand") {
                im_res_print.set_gt_mobile_brand(intent_ctx->_getui_device[i].id);
                CDEBUG_LOG("im_res_print set gt_mobile_brand[%u]", intent_ctx->_getui_device[i].id);
            }
            if (key == "mobile_language") {
                im_res_print.set_gt_mobile_language(intent_ctx->_getui_device[i].id);
                CDEBUG_LOG("im_res_print set gt_mobile_language[%u]", intent_ctx->_getui_device[i].id);
            }
        }
        bsl::string interest_info;
        for (int i = 0; i < intent_ctx->_getui_interest.size(); i++) {
            interest_info.appendf("%s:%u,", intent_ctx->_getui_interest[i].name, intent_ctx->_getui_interest[i].id);
        }
        im_res_print.set_gt_interest(interest_info.c_str());
        CDEBUG_LOG("im_res_print set gt_interest[%s]", interest_info.c_str());
        if (g_switches_on(getui_app_info_fix)) {
            bsl::string getui_applist_info;
            const feed::feedas::new_dict::z::GetuiApplistDict::V* getui_applist_dict_ptr = NULL;
            for (int i = 0; i < intent_ctx->_getui_applist_info.size(); i++) {
                uint64_t appid = intent_ctx->_getui_applist_info[i].app_id;
                if ((getui_applist_dict_ptr = GetuiApplistDict::seek(appid)) != NULL) {
                    uint64_t pos = getui_applist_dict_ptr->id();
                    appid = pos;
                }
                CDEBUG_LOG("getui_app_info-appid [%u]", appid);
                getui_applist_info.appendf("\"%lu;", appid);
                std::vector<uint32_t> act_days;
                std::vector<uint32_t> not_act_days;
                act_days.reserve(intent_ctx->_getui_applist_info[i]._getui_act_days.size());
                not_act_days.reserve(intent_ctx->_getui_applist_info[i]._getui_notact_days.size());
                for (int j = 0; j < intent_ctx->_getui_applist_info[i]._getui_act_days.size(); j++) {
                    act_days.emplace_back(intent_ctx->_getui_applist_info[i]._getui_act_days[j]);
                    CDEBUG_LOG("get act_days for applist_info");
                }
                for (int k = 0; k < intent_ctx->_getui_applist_info[i]._getui_notact_days.size(); k++) {
                    not_act_days.emplace_back(intent_ctx->_getui_applist_info[i]._getui_notact_days[k]);
                    CDEBUG_LOG("get notact_days for applist_info");
                }
                if (act_days.back() == 0 && not_act_days.back() == 0) {
                    getui_applist_info.appendf("0;0\",");
                } else {
                    for (int m = 0; m < act_days.size(); m++) {
                        getui_applist_info.appendf("%u,", act_days[m]);
                    }
                    if (getui_applist_info.length() >= 1) {
                        getui_applist_info = getui_applist_info.substr(0, getui_applist_info.length() - 1);
                    }
                    getui_applist_info.appendf(";");
                    for (int n = 0; n < not_act_days.size(); n++) {
                        getui_applist_info.appendf("%u,", not_act_days[n]);
                    }
                    if (getui_applist_info.length() >= 1) {
                        getui_applist_info = getui_applist_info.substr(0, getui_applist_info.length() - 1);
                    }
                    getui_applist_info.appendf("\",");
                }
            }
            if (getui_applist_info.length() >= 1) {
                getui_applist_info = getui_applist_info.substr(0, getui_applist_info.length() - 1);
            }
            im_res_print.set_gt_applist(getui_applist_info.c_str());
            CDEBUG_LOG("im_res_print getui_applist_info ok!");
            CDEBUG_LOG("im_res_print set gt_applist[%s]", getui_applist_info.c_str());
        } else {
            const feed::feedas::new_dict::z::GetuiApplistDict::V* getui_applist_dict_ptr = NULL;
            std::vector<uint32_t> appid_list;
            appid_list.reserve(intent_ctx->_getui_applist.size());
            for (int i = 0; i < intent_ctx->_getui_applist.size(); i++) {
                uint64_t appid = intent_ctx->_getui_applist[i];
                if ((getui_applist_dict_ptr = GetuiApplistDict::seek(appid)) != NULL) {
                    uint32_t pos = getui_applist_dict_ptr->id();
                    appid_list.emplace_back(pos);
                }
            }
            bsl::string applist_info;
            for (int i = 0; i < appid_list.size(); i++) {
                applist_info.appendf("%u,", appid_list[i]);
            }
            im_res_print.set_gt_applist(applist_info.c_str());
            CDEBUG_LOG("im_res_print set gt_applist[%s]", applist_info.c_str());
        }

        if (g_switches_on(add_freq_location)) {
            im_res_print.set_freqlocs_add_confidence(intent_ctx->freqlocs_add_confidence_str.c_str());
            CDEBUG_LOG("asp freqlocs_add_confidence[%s]", intent_ctx->freqlocs_add_confidence_str.c_str());
        }

        if (g_switches_on(enable_set_bes_gtactive_to_log)) {
            std::string active_info = "-";
            const feed::feedas::new_dict::z::GetuiApplistCategoryDict::V* getui_applist_category_dict_ptr = NULL;
            std::map<std::string, int> category_indx_map = {{"social", 0}, {"game", 1}, {"finance", 2}, {"education", 3}};
            const uint32_t Active_Windows = 5;
            std::vector<std::vector<uint32_t>> act_days(category_indx_map.size(), std::vector<uint32_t>(Active_Windows,0));
            for (const auto& gt : intent_ctx->_getui_applist_info) {
                if (gt._getui_act_days.back() == 0) {
                    CDEBUG_LOG("appid[%lu] active 0 days", gt.app_id);
                    continue;
                }
                if (active_info == "-") {
                    active_info = base::string_printf("%lu:", gt.app_id);
                } else {
                    base::string_appendf(&active_info, "\003%lu:", gt.app_id);
                }
                std::string active_pattern = "-";
                getui_applist_category_dict_ptr = GetuiApplistCategoryDict::seek(gt.app_id);
                int category_ind = -1; 
                if (getui_applist_category_dict_ptr != NULL) {
                    const char* category = getui_applist_category_dict_ptr->category().c_str();
                    std::map<std::string, int>::iterator iter = category_indx_map.find(category);
                    if (iter != category_indx_map.end()) {
                        category_ind = iter->second;
                    }
                    CDEBUG_LOG("getui category[%s] active appid[%lu]", category, gt.app_id);
                } 
                for (int i = 0; i < gt._getui_act_days.size(); i++) {
                    if (i == 0) {
                        active_pattern = base::string_printf("%u", gt._getui_act_days[i]);
                    } else {
                        base::string_appendf(&active_pattern, "-%u", gt._getui_act_days[i]);
                    }
                    if (category_ind != -1) { 
                        if ( i < Active_Windows) { 
                            act_days[category_ind][i] += gt._getui_act_days[i]; 
                        }
                    } 
                }
                active_info += active_pattern;
            }
            std::string active_pattern_category = "-";
            std::string active_pattern_all = "-";
            for (int k = 0; k < category_indx_map.size(); k++) {
                if (act_days[k].back() == 0 ) { 
                    CDEBUG_LOG("no getui category[%d] app or no active", k); 
                    active_pattern_category = "-"; 
                } else {
                    for (int j = 0; j < Active_Windows; j++) { 
                        if ( j == 0 ) { 
                            active_pattern_category = base::string_printf("%u", act_days[k][j]); 
                        } else { 
                            base::string_appendf(&active_pattern_category, "-%u", act_days[k][j]); 
                        } 
                    } 
                } 
                if ( k == 0) {
                    active_pattern_all = base::string_printf("%s", active_pattern_category.c_str());
                } else {
                    base::string_appendf(&active_pattern_all, "\003%s", active_pattern_category.c_str());
                }
            }

            b2log::GSFeedIDSG* asplog_info = im_res_print.mutable_gs_feed_idsg();
            if (asplog_info == NULL) {
                CWARNING_LOG("im_res_print.GsFeedIDSG is null");
                return im::remix::REMIX_ERROR;
            }
            asplog_info->set_idsg_active_applist(active_info.c_str());
            asplog_info->set_idsg_active_applist_category(active_pattern_all.c_str());
            CDEBUG_LOG("im_res_print set bes active_applist[%s]", active_info.c_str());
            CDEBUG_LOG("im_res_print set bes active_applist_category[%s]", active_pattern_all.c_str());
        }
    } 
    im_res_print.set_portrait_tag(td._invest_will);
    CDEBUG_LOG("im_res_print set portrait_tag[%llu]", td._invest_will);

    if (g_switches_on(enable_record_visit_mode)) {
        im_res_print.set_is_visit_mode(td.aspreq_data.is_close_personal_mode);
        CDEBUG_LOG("im_res_print set_is_visit_mode [%u]", td.aspreq_data.is_close_personal_mode);
    }

    if (g_switches_on(enable_parse_haokan_interaction)) {
        im_res_print.set_haokan_interaction(td.haokan_interaction);
        CDEBUG_LOG("im_res_print set haokan_interaction[%u]", td.haokan_interaction);
    }
    if (g_switches_on(enable_haokan_protected_user_type_log)) {
        im_res_print.set_haokan_protected_user_type(td.haokan_protected_user_type);
        CDEBUG_LOG("im_res_print set haokan_protected_user_type[%u]", td.haokan_protected_user_type);
    }

    if (g_switches_on(parse_app_ver)) {
        im_res_print.set_bdapp_video_wtype(aspreq_data.app_ver);
        CDEBUG_LOG("im_res_print set bdapp_video_wtype[%s]", im_res_print.bdapp_video_wtype().c_str());
    }

    if (g_switches_on(add_boost_pv_type_to_asp)) {
        im_res_print.set_boost_pv_type(td.boost_pv_type);
        CDEBUG_LOG("add boost_pv_type[%u]", td.boost_pv_type);
    }

    if (g_switches_on(print_acg_credit_score_to_asplog)) {
        set_acg_credit_score_to_asplog(q_ctx, im_res_print);
    }

    if (g_switches_on(print_acgv2_credit_score_to_asplog)) {
        set_acg_v2_credit_score_to_asplog(q_ctx, im_res_print);
    }
    
    if (g_switches_on(bes_set_asplog_mincpm)) {
        im_res_print.set_media_min_cpm(aspreq_data.media_min_cpm);
        CDEBUG_LOG("feedas: im_res_print set media_min_cpm[%lu]", aspreq_data.media_min_cpm); 
        im_res_print.set_strategy_min_cpm(aspreq_data.strategy_min_cpm);
        CDEBUG_LOG("feedas: im_res_print set strategy_min_cpm[%lu]", aspreq_data.strategy_min_cpm);
    }

    if (g_switches_on(enable_record_ue_filt_info)) {
        set_ue_filt_info(td, im_res_print);
    }

    if (g_switches_on(enable_video_content_tag_profile)) {
        im_res_print.set_clk_mmdict_subid_all(td.video_content_tag_profile.clk_mmdict_subid_all);
        im_res_print.set_clk_format(td.video_content_tag_profile.clk_format);
        im_res_print.set_clk_mmdict_rootid(td.video_content_tag_profile.clk_mmdict_rootid);
        im_res_print.set_clk_brightness(td.video_content_tag_profile.clk_brightness);
        im_res_print.set_clk_content_type(td.video_content_tag_profile.clk_content_type);
        im_res_print.set_clk_marketing_cls(td.video_content_tag_profile.clk_marketing_cls);
        im_res_print.set_clk_subtitle_position(td.video_content_tag_profile.clk_subtitle_position);
        im_res_print.set_eplay_price_advantage(td.video_content_tag_profile.eplay_price_advantage);
        im_res_print.set_eplay_format(td.video_content_tag_profile.eplay_format);
        im_res_print.set_eplay_marketing_cls(td.video_content_tag_profile.eplay_marketing_cls);
        CDEBUG_LOG("im_ad_print set video content tag profile clk_mmdict_subid_all[%s] clk_format[%s] clk_mmdict_rootid[%s] clk_brightness[%s] clk_content_type[%s] clk_marketing_cls[%s] clk_subtitle_position[%s] eplay_price_advantage[%s] eplay_format[%s] eplay_marketing_cls[%s]", 
            td.video_content_tag_profile.clk_mmdict_subid_all.c_str(), td.video_content_tag_profile.clk_format.c_str(),
            td.video_content_tag_profile.clk_mmdict_rootid.c_str(), td.video_content_tag_profile.clk_brightness.c_str(), 
            td.video_content_tag_profile.clk_content_type.c_str(), td.video_content_tag_profile.clk_marketing_cls.c_str(), 
            td.video_content_tag_profile.clk_subtitle_position.c_str(), td.video_content_tag_profile.eplay_price_advantage.c_str(),
            td.video_content_tag_profile.eplay_format.c_str(), td.video_content_tag_profile.eplay_marketing_cls.c_str());
    }

    if (g_switches_on(enable_video_entity_profile)) {
        im_res_print.set_subject_recent_show_click_event(td.video_entity_profile.not_click_subject_seq_week);
        im_res_print.set_subject_recent_click_event(td.video_entity_profile.click_subject_seq_week);
        im_res_print.set_subject_recent_click_conv_event(td.video_entity_profile.not_conv_subject_seq_week);
        im_res_print.set_subject_recent_conv_event(td.video_entity_profile.conv_subject_seq_week);
        im_res_print.set_entity_recent_show_click_event(td.video_entity_profile.not_click_entity_seq_week);
        im_res_print.set_entity_recent_click_event(td.video_entity_profile.click_entity_seq_week);
        im_res_print.set_entity_recent_click_conv_event(td.video_entity_profile.not_conv_entity_seq_week);
        im_res_print.set_entity_recent_conv_event(td.video_entity_profile.conv_entity_seq_week);
        im_res_print.set_brand_recent_show_click_event(td.video_entity_profile.not_click_brand_seq_week);
        im_res_print.set_brand_recent_click_event(td.video_entity_profile.click_brand_seq_week);
        im_res_print.set_brand_recent_click_conv_event(td.video_entity_profile.not_conv_brand_seq_week);
        im_res_print.set_brand_recent_conv_event(td.video_entity_profile.conv_brand_seq_week);
        CDEBUG_LOG("im_ad_print set video entity profile subject_recent_show_click_event[%s] subject_recent_click_event[%s] subject_recent_click_conv_event[%s] subject_recent_conv_event[%s] entity_recent_show_click_event[%s] entity_recent_click_event[%s] entity_recent_click_conv_event[%s] entity_recent_conv_event[%s] brand_recent_show_click_event[%s] brand_recent_click_event[%s] brand_recent_click_conv_event[%s] brand_recent_conv_event[%s]", 
            td.video_entity_profile.not_click_subject_seq_week.c_str(), td.video_entity_profile.click_subject_seq_week.c_str(), td.video_entity_profile.not_conv_subject_seq_week.c_str(), td.video_entity_profile.conv_subject_seq_week.c_str(), 
            td.video_entity_profile.not_click_entity_seq_week.c_str(), td.video_entity_profile.click_entity_seq_week.c_str(), td.video_entity_profile.not_conv_entity_seq_week.c_str(), td.video_entity_profile.conv_entity_seq_week.c_str(),
            td.video_entity_profile.not_click_brand_seq_week.c_str(), td.video_entity_profile.click_brand_seq_week.c_str(), td.video_entity_profile.not_conv_brand_seq_week.c_str(), td.video_entity_profile.conv_brand_seq_week.c_str());
    }

    if (g_switches_on(enable_video_mmdict_profile) && td.is_need_video_mmdict_profile) {
        im_res_print.set_title_mmdict_cluster_session(td.video_mmdict_profile.title_mmdict_cluster_session);
        im_res_print.set_title_mmdict_first_cluster_session(td.video_mmdict_profile.title_mmdict_first_cluster_session);
        im_res_print.set_title_mmdict_second_cluster_session(td.video_mmdict_profile.title_mmdict_second_cluster_session);
        im_res_print.set_title_mmdict_third_cluster_session(td.video_mmdict_profile.title_mmdict_third_cluster_session);
        im_res_print.set_title_mmdict_fourth_cluster_session(td.video_mmdict_profile.title_mmdict_fourth_cluster_session);
        im_res_print.set_url_mmdict_cluster_session(td.video_mmdict_profile.url_mmdict_cluster_session);
        im_res_print.set_url_mmdict_first_cluster_session(td.video_mmdict_profile.url_mmdict_first_cluster_session);
        im_res_print.set_url_mmdict_second_cluster_session(td.video_mmdict_profile.url_mmdict_second_cluster_session);
        im_res_print.set_url_mmdict_third_cluster_session(td.video_mmdict_profile.url_mmdict_third_cluster_session);
        im_res_print.set_url_mmdict_fourth_cluster_session(td.video_mmdict_profile.url_mmdict_fourth_cluster_session);
        im_res_print.set_title_url_mmdict_cluster_session(td.video_mmdict_profile.title_url_mmdict_cluster_session);
        im_res_print.set_title_mmdict_cluster_profile(td.video_mmdict_profile.title_mmdict_cluster_profile);
        im_res_print.set_url_mmdict_cluster_profile(td.video_mmdict_profile.url_mmdict_cluster_profile);
        CDEBUG_LOG("im_ad_print set mmdict [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s]", 
            td.video_mmdict_profile.title_mmdict_cluster_session.c_str(), td.video_mmdict_profile.title_mmdict_first_cluster_session.c_str(),
            td.video_mmdict_profile.title_mmdict_second_cluster_session.c_str(), td.video_mmdict_profile.title_mmdict_third_cluster_session.c_str(),
            td.video_mmdict_profile.title_mmdict_fourth_cluster_session.c_str(), td.video_mmdict_profile.url_mmdict_cluster_session.c_str(),
            td.video_mmdict_profile.url_mmdict_first_cluster_session.c_str(), td.video_mmdict_profile.url_mmdict_second_cluster_session.c_str(),
            td.video_mmdict_profile.url_mmdict_third_cluster_session.c_str(), td.video_mmdict_profile.url_mmdict_fourth_cluster_session.c_str(),
            td.video_mmdict_profile.title_url_mmdict_cluster_session.c_str(), td.video_mmdict_profile.title_mmdict_cluster_profile.c_str(),
            td.video_mmdict_profile.url_mmdict_cluster_profile.c_str());
    }

    if (g_switches_on(buy_sell_asp_log_v8)) {
        b2log::FeedProfile* asplog_info = im_res_print.mutable_feedprofile();
        std::string temp_adv_tags;
        for (auto tag: td.trade_tags) {
            base::string_appendf(&temp_adv_tags, "%u|", tag);
        }

        asplog_info->set_site_profile(temp_adv_tags.c_str()); // 媒体标签
        asplog_info->set_tag_profile(std::to_string(td.trigger_signal_mining_type).c_str()); // 人群标签
        asplog_info->set_category_profile(td.cvt_crowd.get_text().c_str()); // 买变标记
        asplog_info->set_rank_profile(td.iaa_buy_redis_read_info.c_str()); // 转化预估-读redis
        asplog_info->set_word_profile(td.iaa_buy_redis_write_info.c_str()); // 转化预估-写redis
        if (!FLAGS_bda_test) {
            asplog_info->set_mtid_profile(PD()->container_id().c_str()); // 容器id
        }

        if (g_switches_on(enable_realtime_redis)) {
            std::string strategy_str;
            base::string_appendf(&strategy_str, "%u|%u", td.realtime_mt_comp_bid, td.realtime_mt_comp_strategy_id);
            asplog_info->set_total_profile(strategy_str.c_str());

            std::string data_str[MT_COMP_INDEX_CNT - 1];
            for (uint32_t i = 0; i < MT_COMP_INDEX_CNT - 1; i++) {
                base::string_appendf(&data_str[i], "%u|%u|%u|%llu", 
                            td.realtime_mt_comp_meta[i].eshow,
                            td.realtime_mt_comp_meta[i].click,
                            td.realtime_mt_comp_meta[i].timestamp,
                            td.realtime_mt_comp_meta[i].bid);
                
                CDEBUG_LOG("load index[%u] data[%s]", i, data_str[i].c_str());
            }
            asplog_info->set_fid_profile(data_str[MT_COMP_LOCAL].c_str());
            asplog_info->set_cmatch_rank_profile(data_str[MT_COMP_REMOTE].c_str());
        }

        std::string temp_valid_mt_comp_list;
        if (g_switches_on(mt_comp_update)) {
            for (uint32_t mt_comp_level: td._valid_mt_comp_list) {
                base::string_appendf(&temp_valid_mt_comp_list, "%u,", mt_comp_level);
            }

            asplog_info->set_cmatch_profile(td._valid_mt_comp_list_str.c_str());
            asplog_info->set_ideaid_profile(temp_valid_mt_comp_list.c_str());
        }

        CDEBUG_LOG("im_res_print add [%s] [%s] [%s] [%s] [%s] [%s] [%s] [%s] [%u] [%u]",
                temp_adv_tags.c_str(),
                std::to_string(td.trigger_signal_mining_type).c_str(),
                td.cvt_crowd.get_text().c_str(),
                td.iaa_buy_redis_read_info.c_str(),
                td.iaa_buy_redis_write_info.c_str(),
                PD()->container_id().c_str(),
                temp_valid_mt_comp_list.c_str(),
                td._valid_mt_comp_list_str.c_str(),
                td.realtime_mt_comp_bid,
                td.realtime_mt_comp_strategy_id);
    }

    CDEBUG_LOG("im_res_print:%s",
            im_res_print.DebugString().c_str());
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t ResponseProcessModule::pack_asp_res_adv_level(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(q_ctx);

    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    CHECK_STAT(td.asp_req_idl != NULL, im::remix::REMIX_ERROR,
            "asp_req_idl is NULL!!!");
    int src_id = td.aspreq_data.src_id[0];
    const std::string& print_asq_ed_srcids = PD()->global_params_conf->print_asq_ed_srcids();
    if (is_src_in_config(print_asq_ed_srcids, src_id)) {
        td.is_eq_affected_flow = true;
        CDEBUG_LOG("src_id[%d] asq_ed_srcids[%s] true", src_id,
                    PD()->global_params_conf->print_asq_ed_srcids().c_str());
    }

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {

        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();

        feedas_feed::asp_src_res_t* src_res_idl = td.asp_res_idl->m_src_list()->push_back();
        CHECK_STAT(src_res_idl != NULL, im::remix::REMIX_ERROR,
                "no available asp_src_res_t");

        CHECK_FUNC(pack_asp_res_src(q_ctx, src_res_idl, src_info),
                im::remix::REMIX_ERROR, "failed to pack_asp_res_src");
        float ad_cpm_coefficient = DEFAULT_CPM_COEFFICIENT;
        const SrcInfoDesc* src_info_desc = PD()->get_src_info_conf(src_info.src_id);
        if (src_info_desc != NULL && src_info_desc->src_params().has_ad_cpm_coefficient()) {
            ad_cpm_coefficient = src_info_desc->src_params().ad_cpm_coefficient(); 
            CDEBUG_LOG("new srcid[%d], set ad_cpm_coefficient[%f]",
                src_info.src_id, ad_cpm_coefficient);
        }
        ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
        if (!cur_ctx) {
            CFATAL_LOG("cur_ctx is null");
            return im::remix::REMIX_ERROR;
        }
        cur_ctx->ad_cpm_coefficient = ad_cpm_coefficient;

        if (g_switches_on(enable_zc_adv_nid)) {
            cur_ctx->zc_adv_nid.clear();
            cur_ctx->zc_adv_article_sign.clear();
            adv_list_t::iterator zc_it = show_advlist.begin();
            for (; zc_it != show_advlist.end(); ++zc_it) {
                get_zc_adv_nid(q_ctx, *(*zc_it));
            }
            if (cur_ctx->zc_adv_nid.size() >= 2 && cur_ctx->zc_adv_article_sign.size() == cur_ctx->zc_adv_nid.size()) {
                if (cur_ctx->zc_adv_nid[0] == "-") { 
                    //若首位不可以出广告，即刷新状态不满足，
                    //则从第三位开始将草文前移，并将第二位草文放在末尾
                    bsl::string nid_temp = cur_ctx->zc_adv_nid[1];
                    bsl::string sign_temp = cur_ctx->zc_adv_article_sign[1];
                    cur_ctx->zc_adv_nid.erase(cur_ctx->zc_adv_nid.begin() + 1);
                    cur_ctx->zc_adv_nid.push_back(nid_temp);
                    cur_ctx->zc_adv_article_sign.erase(cur_ctx->zc_adv_article_sign.begin() + 1);
                    cur_ctx->zc_adv_article_sign.push_back(sign_temp);
                } else { 
                    //若首位可以出广告，即刷新状态满足，
                    //则从第二位开始将草文前移，并将首位草文放在末尾
                    bsl::string nid_temp = cur_ctx->zc_adv_nid[0];
                    bsl::string sign_temp = cur_ctx->zc_adv_article_sign[0];
                    cur_ctx->zc_adv_nid.erase(cur_ctx->zc_adv_nid.begin());
                    cur_ctx->zc_adv_nid.push_back(nid_temp);
                    cur_ctx->zc_adv_article_sign.erase(cur_ctx->zc_adv_article_sign.begin());
                    cur_ctx->zc_adv_article_sign.push_back(sign_temp);
                }
            }
        }

        for (uint32_t adv_index = 0; it != show_advlist.end(); ++it, ++adv_index) {
            feedas_feed::asp_ad_res_t* ad_res_idl = src_res_idl->m_ad_list()->push_back();
            CHECK_STAT(ad_res_idl != NULL, im::remix::REMIX_ERROR,
                    "no available asp_ad_res_t");
            pack_asp_res_adv(q_ctx, *(*it), *ad_res_idl, src_info.src_id, adv_index);
        }
    }

    return im::remix::REMIX_GO_ON;
}

int ResponseProcessModule::set_bes_time_info_asplog(im::remix::QueryContext* q_ctx,
        b2log::ImResField& im_res_print) {
    
    b2log::BesTimeInfo* time_info = im_res_print.mutable_bes_time_info();
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((time_info != NULL), -1, "time_info is null");

    bsl::string logstr;

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::RTASERVER_MODULE, &logstr);
    time_info->set_rta_server_service(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::INTENTSERVICE_MODULE, &logstr);
    time_info->set_intent_service(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::LITE_INTENTSERVICE_MODULE, &logstr);
    time_info->set_intent_service_lite_intent(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::FEEDPROXY_MODULE, &logstr);
    time_info->set_feedproxy_service(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::BESBS_MODULE, &logstr);
    time_info->set_besbs(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::ADPLUS_MODULE, &logstr);
    time_info->set_adplus(logstr.c_str());

    td.elastic_manager.get_asp_log(ELASTIC_CONTROL_MODULE::ADV_SERVER_MODULE, &logstr);
    time_info->set_adv_server(logstr.c_str());

    CDEBUG_LOG("set_bes_time_info_asplog");
    return 0;
}

    // 单条广告asp_res
int ResponseProcessModule::pack_asp_res_adv(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data,
        feedas_feed::asp_ad_res_t& ad_res_idl, int src_id, int adv_index) {

    // 1. ad_control
    feedas_feed::_asp_ad_res_control_t* ad_control = ad_res_idl.m_control();
    CHECK_FUNC(pack_ad_control(q_ctx, ad_control), -1,
            "failed to pack_ad_control");
  
    // 2. ad_show
    feedas_feed::_asp_ad_res_show_t* ad_show = ad_res_idl.m_ad_show();
    CHECK_FUNC(pack_ad_show(q_ctx, adv_data, ad_show), -1,
            "failed to pack_ad_show");
   
    // 3. ad_logprint
    feedas_feed::_asp_ad_res_log_print_t* ad_logprint = ad_res_idl.m_log_print();
    CHECK_FUNC(pack_ad_logprint(q_ctx, adv_data, ad_logprint), -1,
            "failed to pack_ad_logprint");

    pack_feedas_adv_base_pb(q_ctx, adv_data, ad_res_idl); //打包基础广告信息给天路
    pack_feedas_adv_ext_pb(q_ctx, adv_data, ad_res_idl, src_id, adv_index); //打包扩展广告信息给天路

    if (g_switches_on(bes_high_quality_match_type_black_list)) {
        if (TD(q_ctx).bes_high_quality_advs_info[BHQ_TU_HIT] && adv_data.mining_type == MINING_TYPE_SEEK_UPIN_ADS) {
            TD(q_ctx).bes_high_quality_advs_info[BHQ_FEEDAS_RESPONSE_NUM]++;
            CDEBUG_LOG("BHQ_RESPONSE adv ideaid[%lu], mining_type[%u]", adv_data.idea_id, adv_data.mining_type);
        }
    }

    return 0;
}

char Unit_End_Frame_Dict[] = "unit_end_frame_dict";
char PASS_MTHID_DICT[] = "pass_mthid_dict";
int ResponseProcessModule::pack_feedas_adv_base_pb(im::remix::QueryContext *q_ctx,
        const advt_data_t& adv_data, feedas_feed::asp_ad_res_t& ad_res_idl) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    // 将protobuf以string形式存储于idl的二进制字段中,传递给天路
    // 天路模块反序列化回protobuf，传递给afd
    
    feed::tianlu::AdBaseInfo ad_base_info_pb;
    ad_base_info_pb.set_rank(adv_data.rank);
    ad_base_info_pb.set_idea_id(adv_data.idea_id);
    ad_base_info_pb.set_winfo_id(adv_data.winfo_id);
    ad_base_info_pb.set_user_id(adv_data.user_id);
    ad_base_info_pb.set_plan_id(adv_data.plan_id);
    ad_base_info_pb.set_unit_id(adv_data.unit_id);

    // 策略使用的人群包列表
    if (g_switches_on(bes_get_crowdpackage_appinfo)) {
        ad_base_info_pb.set_crowd_package_ids(adv_data.crowd_package_ids_return);
        CDEBUG_LOG("feedas: return used crowd_package_ids[%s]", adv_data.crowd_package_ids_return.c_str());
    }

    // ad_cpm
    uint64_t ad_cpm = 0;
    if (g_switches_on(calc_ad_cpm)) {
        ad_cpm = adv_data.ad_cpm;
        CDEBUG_LOG("adv[%lu] ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else if (adv_data.bid_type == CPM_BID_TYPE
            || adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        ad_cpm = (uint64_t)(adv_data.price * (Q_FACTOR / 1000));
        CDEBUG_LOG("cpm_adv[%lu] calc ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else {
        ad_cpm = (uint64_t)(adv_data.price * adv_data.ctrq);
    }
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (cur_ctx && cur_ctx->ad_cpm_coefficient > FLT_EPSILON) {
        ad_cpm = (uint64_t)(ad_cpm * cur_ctx->ad_cpm_coefficient);
        CDEBUG_LOG("ad_cpm_coefficient[%f], ad_cpm[%lu]", cur_ctx->ad_cpm_coefficient, ad_cpm);
    }
    
    if (g_switches_on(enable_novel_bid_layer) && adv_data.ad_bid_layer > 0) {
        ad_cpm = adv_data.bid_layer_to_cpm;
    }

    // app换包/推荐流量引原生预算, 原生与凤巢广告统一在asp pk, 此处使用price替代cpm
    if (g_switches_on(enable_fc_app_seek)) {
        const SrcInfoDesc* src_info_desc = PD()->get_src_info_conf(td.aspreq_data.src_id[0]);
        if (src_info_desc == nullptr) {
            CWARNING_LOG("src_info_desc null");
        } else if (src_info_desc->src_params().enable_price_replace_adcpm()) {
            ad_cpm = adv_data.price;
            CDEBUG_LOG("replace adcpm with price[%lu].", ad_cpm);
        }
    }
        
    if (g_switches_on(expand_asn_fix_v2) && adv_data.is_filtered_forward) {
        // 本应被过滤的广告，未避免影响后续竞价时广告的序，设置一个极低adcpm
        ad_base_info_pb.set_ad_cpm(1);
        CDEBUG_LOG("set adcpm 1");
    } else {
        ad_base_info_pb.set_ad_cpm(ad_cpm);
    }
    ad_base_info_pb.set_ad_type(adv_data.ad_type);
    ad_base_info_pb.set_ad_flag((uint32_t)(adv_data.ad_flag));
    ad_base_info_pb.set_title(adv_data.title);
    ad_base_info_pb.set_desc1(adv_data.desc1);
    ad_base_info_pb.set_desc2(adv_data.desc2);
    ad_base_info_pb.set_rcv_url(adv_data.rcv_url);
    ad_base_info_pb.set_show_url(adv_data.show_url);
    ad_base_info_pb.set_mt_newstyle(adv_data.mt_newstyle);
    ad_base_info_pb.set_target_url(adv_data.target_url);

    ad_base_info_pb.set_position_step(adv_data.position_step);
    CDEBUG_LOG("set ad_base_info position_step:%u", ad_base_info_pb.position_step());

    /**  
     * 激励视频增加ad的下载数，评论数，星级评分
     * 2018-12-13,衡磊砢进行修改，将随机产生下载数、评论数和星级的代码移动到FeedProxyProcessModule中，
     * 为了在设置 ad_base_info_pb之前就拿到相关数据，在进入pack_feedas_adv_base_pb
     * 就能在之前函数pack_ad_logprint 把相关数据落入im_ad_print的视图日志之中
     */
    std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();
     
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    CDEBUG_LOG("response process module encourage_video_style_info g_switches_on");

    if (is_src_in_config(style_srcids, src_id)) {
        ad_base_info_pb.set_score(adv_data.reward_video_score);
        ad_base_info_pb.set_downloads(adv_data.reward_video_downloads);
        ad_base_info_pb.set_comments(adv_data.reward_video_comments);
     
        CDEBUG_LOG("response process module encourage_video_style_info: score[%f], downloads[%d], comments[%d]",
                adv_data.reward_video_score,
                adv_data.reward_video_downloads,
                adv_data.reward_video_comments);
    }    

    if (g_switches_on(addi_limit)) {
        ad_base_info_pb.set_target_type(adv_data.target_type);
    }
    
    // 激励视频互动尾帧（以unit为key，从词表中读取互动尾帧url）
    if (g_switches_on(encourage_video_end_frame)){
        std::string end_frame_srcids = PD()->global_params_conf->end_frame_srcids();
        if (is_src_in_config(end_frame_srcids, src_id)) {
            const feed::feedas::new_dict::z::UnitEndFrameDict::V* unit_end_frame_dict_res_ptr = NULL;
            if ((unit_end_frame_dict_res_ptr = UnitEndFrameDict::seek
                    (adv_data.plan_id, adv_data.unit_id)) != NULL){
                ad_base_info_pb.set_end_frame(unit_end_frame_dict_res_ptr->end_frame().c_str());
                CDEBUG_LOG("hit unit_end_frame_dict by unit_id, plan_id[%lu] unit_id[%lu], get end_frame_url[%s]",
                    adv_data.plan_id, adv_data.unit_id, unit_end_frame_dict_res_ptr->end_frame().c_str());
            }
            else if ((unit_end_frame_dict_res_ptr = UnitEndFrameDict::seek
                    (adv_data.plan_id, 0)) != NULL){
                ad_base_info_pb.set_end_frame(unit_end_frame_dict_res_ptr->end_frame().c_str());
                CDEBUG_LOG("hit unit_end_frame_dict by plan_id, plan_id[%lu] unit_id[%lu], get end_frame_url[%s]",
                    adv_data.plan_id, adv_data.unit_id, unit_end_frame_dict_res_ptr->end_frame().c_str());
            }
            else {
                CDEBUG_LOG("not hit unit_end_frame_dict, plan_id[%u] unit_id[%u]",
                    adv_data.plan_id, adv_data.unit_id);
            }
        }
    }

    // set ad baijiahao id
    if (adv_data.bjh_id > 0){
        ad_base_info_pb.set_mthid(adv_data.bjh_id);
        CDEBUG_LOG("set bjh_id[%lu] done, user_id[%u], unit_id[%u] idea_id[%lu]",
                ad_base_info_pb.mthid(), adv_data.user_id, adv_data.unit_id, adv_data.idea_id);
    } else {
        CDEBUG_LOG("no bjh_id from bs");
        if (g_switches_on(enable_pass_mthid)) {
            const feed::feedas::new_dict::z::PassMthidDict::V* mthid_res_ptr = NULL;
            if ((mthid_res_ptr = PassMthidDict::seek
                (adv_data.idea_id, IDEA_ID_TYPE)) != NULL) {
                ad_base_info_pb.set_mthid(mthid_res_ptr->mthid());
            } else if ((mthid_res_ptr = PassMthidDict::seek
                (adv_data.unit_id, UNIT_ID_TYPE)) != NULL) {
                ad_base_info_pb.set_mthid(mthid_res_ptr->mthid());
            } else if ((mthid_res_ptr = PassMthidDict::seek
                (adv_data.user_id, USER_ID_TYPE)) != NULL) {
                ad_base_info_pb.set_mthid(mthid_res_ptr->mthid());
            }
            CDEBUG_LOG("set mthid[%lu] done, user_id[%u], unit_id[%u] idea_id[%lu]",
                ad_base_info_pb.mthid(), adv_data.user_id, adv_data.unit_id, adv_data.idea_id);
        }
    }
    
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    if (UL_LOG_DEBUG <= _el_log_level) {
        CDEBUG_LOG("ad_base_info:%s", ad_base_info_pb.DebugString().c_str());
    }
    std::string binary_str("");
    try {
        ad_base_info_pb.SerializeToString(&binary_str);
        ad_res_idl.set_feedas_adv_base_pb(binary_str.c_str(), binary_str.size());
    } AS_EXCEPT_CATCH(-1)
    return 0;
}

// 随机返回1个文本 并进行通配符替换
void get_random_text(uint32_t index,
        const std::string &desc,
        const std::string &fallback,
        std::string& res) {
    const feed::feedas::new_dict::z::MarketComponentText::V* ptr = MarketComponentText::seek(index);
    if (!FLAGS_bda_test && ptr != nullptr && ptr->texts_size() > 0) {
        res = std::string(ptr->texts(rand() % ptr->texts_size()).c_str());
    } else {
        res = fallback;
    }
    if (desc.size() > 0) {
        replace_title_wildcard(res, desc, "{{AMOUNT}}");
    }
}

#define SET_TIANLU_KV(key, value) \
    do { \
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data(); \
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list(); \
        adv_general_trans_info->set_key(key); \
        adv_general_trans_info->set_value(value); \
        CDEBUG_LOG("adv[%u] set key[%s] value[%s]", adv_data.user_id, key, value); \
    } while(0)

#define SET_TIANLU_KV_LIST(key, ...) \
    do { \
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data(); \
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list(); \
        adv_general_trans_info->set_key(key); \
        uint32_t count = 0; \
        for (auto &value: std::initializer_list<const char*>({__VA_ARGS__})) { \
            count++; \
            feed::tianlu::Pair* pair_for_value_list = adv_general_trans_info->add_value_list(); \
            pair_for_value_list->set_key(std::to_string(count).c_str()); \
            pair_for_value_list->set_value(value); \
            CDEBUG_LOG("adv[%u] add key[%s] value[%s]", adv_data.user_id, key, value); \
        } \
    } while(0)


char SESSION_USER_ID_TO_ADS_ID_DICT[] = "session_user_id_to_ads_id_dict";
char APP_SID_FOR_ADS_ID_DICT[] = "app_sid_for_ads_id_dict";
char AD_UNITID_TO_ARTICLE_INFO_DICT[] = "ad_unitid_to_article_info_dict";
char BES_YAO_BLACKLIST_DICT[] = "bes_yao_blacklist_dict";
char BES_HD_CHAPING_USERID_DICT[] = "bes_hd_chaping_userid_dict";
char BES_YAO_LOTTIE_DICT[] = "bes_yao_lottie_dict";
char MARKET_COMPONENT_WHITELIST[] = "market_component_whitelist";
char MARKET_COMPONENT_TEXT[] = "market_component_text";
char DYNAMIC_COMPONENT_DICT_NEW[] = "dynamic_component_dict_new";
char BES_ADV_CHANNEL_DICT[] = "bes_adv_channel_dict";
char BES_USERID_YOUHUI_LOTTIE_DICT[] = "bes_userid_youhui_lottie_dict";
char BES_USERID_LOTTIE_PARAMS_DICT[] = "bes_userid_lottie_params_dict";
int ResponseProcessModule::pack_feedas_adv_ext_pb(im::remix::QueryContext *q_ctx,
        const advt_data_t& adv_data,
        feedas_feed::asp_ad_res_t& ad_res_idl,
        int src_id, int adv_index) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
    
    // 将protobuf以string形式存储于idl的二进制字段中,传递给天路
    // 天路模块反序列化回protobuf，传递给afd

    feed::tianlu::AdExtInfo ad_extra_info_pb;
    ad_extra_info_pb.set_word(adv_data.word.c_str());
    ad_extra_info_pb.set_word_id(adv_data.word_id);
    ad_extra_info_pb.set_match_type(adv_data.match_type);
    ad_extra_info_pb.set_atp_id(adv_data.atp_id);
    ad_extra_info_pb.set_fdmc_id(adv_data.fdmc_id.c_str());
    ad_extra_info_pb.set_pricesort_q(adv_data.pricesort_q);
    ad_extra_info_pb.set_price(adv_data.price());

    // 摇一摇功能黑名单
    if(g_switches_on(enable_yao_blacklist)) {
        if (BesYaoBlacklistDict::seek(adv_data.user_id)) {
            CDEBUG_LOG("yaoyiyao_black_list user[%lu]", adv_data.user_id);
            feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();

            adv_general_trans_info->set_key("switch_shake_view");
            adv_general_trans_info->set_value("0");
        }
    }

    // 摇一摇 lottie 功能升级，支持广告主个性化摇一摇，添加文本
    if(g_switches_on(enable_bes_yao_lottie)) {
        const feed::feedas::new_dict::z::BesYaoLottieDict::V* bes_yao_lottie_dict_ptr = NULL;
        if ((bes_yao_lottie_dict_ptr = BesYaoLottieDict::seek(adv_data.user_id)) != NULL) {
            // lottie 样式
            feed::tianlu::GeneralTransData* adv_general_trans_data_lottie = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info_lottie = adv_general_trans_data_lottie->add_trans_info_list();

            adv_general_trans_info_lottie->set_key("shake_lottie");
            adv_general_trans_info_lottie->set_value(bes_yao_lottie_dict_ptr->shake_lottie().c_str());

            // 添加文本
            feed::tianlu::GeneralTransData* adv_general_trans_data_text = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info_text = adv_general_trans_data_text->add_trans_info_list();

            adv_general_trans_info_text->set_key("shake_text");
            adv_general_trans_info_text->set_value(bes_yao_lottie_dict_ptr->shake_text().c_str());

            CDEBUG_LOG("yaoyiyao lottie user:%lu lottie:%s text:%s", adv_data.user_id, bes_yao_lottie_dict_ptr->shake_lottie().c_str(), bes_yao_lottie_dict_ptr->shake_text().c_str());
        }
    }

    //优惠券信息前置功能，填充优惠券文本、lottie图片url、按钮图片url、组件id？
    if (g_switches_on(enable_bes_youhui_lottie)) {
        CDEBUG_LOG("bes_youhui_lottie start");
        const feed::feedas::new_dict::z::BesUseridYouhuiLottieDict::V* bes_userid_youhui_lottie_dict_ptr = NULL;
        if ((bes_userid_youhui_lottie_dict_ptr = BesUseridYouhuiLottieDict::seek(adv_data.user_id)) != NULL) {
            //优惠券文案
            feed::tianlu::GeneralTransData* adv_general_trans_data_youhui_text = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info_youhui_text = adv_general_trans_data_youhui_text->add_trans_info_list();
            adv_general_trans_info_youhui_text->set_key("youhui_text");
            adv_general_trans_info_youhui_text->set_value(bes_userid_youhui_lottie_dict_ptr->youhui_text().c_str());

            //lottie图片url
            feed::tianlu::GeneralTransData* adv_general_trans_data_youhui_lottie = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info_youhui_lottie = adv_general_trans_data_youhui_lottie->add_trans_info_list();
            adv_general_trans_info_youhui_lottie->set_key("youhui_lottie_url");
            adv_general_trans_info_youhui_lottie->set_value(bes_userid_youhui_lottie_dict_ptr->youhui_lottie_url().c_str());

            //按钮图片url
            feed::tianlu::GeneralTransData* adv_general_trans_data_youhui_image = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info_youhui_image = adv_general_trans_data_youhui_image->add_trans_info_list();
            adv_general_trans_info_youhui_image->set_key("youhui_image_url");
            adv_general_trans_info_youhui_image->set_value(bes_userid_youhui_lottie_dict_ptr->youhui_image_url().c_str());
            
            CDEBUG_LOG("bes_youhui_lottie user:%lu txt:%s lottie_url:%s image_url:%s", adv_data.user_id, 
                    bes_userid_youhui_lottie_dict_ptr->youhui_text().c_str(),
                    bes_userid_youhui_lottie_dict_ptr->youhui_lottie_url().c_str(),
                    bes_userid_youhui_lottie_dict_ptr->youhui_image_url().c_str());
        }
    }

    if (g_switches_on(enable_bes_youhui_lottie_new)) {
        CDEBUG_LOG("enable_bes_youhui_lottie_new start");
        const feed::feedas::new_dict::z::BesUseridYouhuiLottieDict::V* bes_userid_youhui_lottie_dict_ptr = NULL;
        if ((bes_userid_youhui_lottie_dict_ptr = BesUseridYouhuiLottieDict::seek(adv_data.user_id)) != NULL) {
            //优惠券文案 + lottie图片url + 按钮图片url
            SET_TIANLU_KV_LIST("coupon_float_card_text", bes_userid_youhui_lottie_dict_ptr->youhui_text().c_str());
            SET_TIANLU_KV_LIST("coupon_float_card_avatar", bes_userid_youhui_lottie_dict_ptr->youhui_lottie_url().c_str());
            SET_TIANLU_KV_LIST("coupon_float_card_button", bes_userid_youhui_lottie_dict_ptr->youhui_image_url().c_str());

            CDEBUG_LOG("enable_bes_youhui_lottie_new user:%lu txt:%s lottie_url:%s image_url:%s", adv_data.user_id, 
                    bes_userid_youhui_lottie_dict_ptr->youhui_text().c_str(),
                    bes_userid_youhui_lottie_dict_ptr->youhui_lottie_url().c_str(),
                    bes_userid_youhui_lottie_dict_ptr->youhui_image_url().c_str());
        }
    }

    //userid-key-value配置通用功能，可通过词表配置组件参数及value_list字段，后续有新增参数可直接配置词表，无需单独开发
    if (g_switches_on(enable_bes_userid_lottie_params)) {
        CDEBUG_LOG("enable_bes_userid_lottie_params");
        const feed::feedas::new_dict::z::BesUseridLottieParamsDict::V* bes_userid_lottie_params_dict_ptr = NULL;
        if ((bes_userid_lottie_params_dict_ptr = BesUseridLottieParamsDict::seek(adv_data.user_id)) != NULL) {
            const char* params_key = bes_userid_lottie_params_dict_ptr->params_key().c_str();
            const char* params_value = bes_userid_lottie_params_dict_ptr->params_value().c_str();
            const char* params_value_list = bes_userid_lottie_params_dict_ptr->params_value_list().c_str();
            CDEBUG_LOG("found userid[%lu] params_key[%s] params_value[%s], params_value_list[%s]",
                    adv_data.user_id, params_key, params_value, params_value_list);
            //查到占位符时，不填参数
            if (strcmp(params_value, "@@") != 0) {
                SET_TIANLU_KV(params_key, params_value);
            }
            if (strcmp(params_value_list, "@@") != 0) {
                SET_TIANLU_KV_LIST(params_key, params_value_list);
            }
        }
    }

    if (g_switches_on(enable_market_component)) {
        static_assert(MARKET_COMPONENT_MAX > 1, "MarketComponentId should keep random style");
        uint32_t cmatch = aspreq_data.cmatch[0];
        uint32_t mode = 0; // 组件类型
        float value = 0.0f; // 组件金额字段
        std::string text_mode; // 定制文案数组

        std::tuple<uint32_t, uint32_t> keys[] = {
            {cmatch, adv_data.user_id},
            {0, adv_data.user_id},
        };

        if (MarketComponentWhitelist::seek_any(keys, [&mode, &value, &text_mode](const auto* item){
                mode = item->mode();
                value = item->value();
                text_mode = item->text_mode().c_str();
                return true;
            })) {
            CDEBUG_LOG("cmatch[%d] userid[%d] mode[%d] value[%.2f] text_mode[%s]", 
                    cmatch, adv_data.user_id, mode, value, text_mode.c_str());

            std::array<uint32_t, 3> text_index_base = {1,2,3}; // 默认文案 前卡/红包/优惠券
            std::vector<std::string> text_index_vec; // 定制文案 1|2|3
            string_split(text_index_vec, text_mode.c_str(), '|', true);
            for (uint32_t i = 0; i < text_index_base.size() && i < text_index_vec.size(); i++) {
                int atoi_res = atoi(text_index_vec[i].c_str());
                if (atoi_res > 0) {
                    text_index_base[i] = atoi_res;
                    CDEBUG_LOG("adv[%u] set text vec index[%u] as [%u]", 
                            adv_data.user_id, i, atoi_res);
                }
            }

            bool flag = true; // 是否有正确样式填充
            char amount[NORMAL_BUFFER_LEN]; // 存储展现的金额
            amount2str(amount, value); // 填充
            
            if (mode == MARKET_COMPONENT_RANDOM) {
                // 随机组件
                if(FLAGS_bda_test) {
                    mode = MARKET_COMPONENT_MAX - 1;
                } else {
                    mode = rand() % (MARKET_COMPONENT_MAX - 1 - MARKET_COMPONENT_RANDOM) 
                            + MARKET_COMPONENT_RANDOM + 1;
                }
                CDEBUG_LOG("after random adv[%u] mode[%u]", adv_data.user_id, mode);
            }
            
            std::string tmp_str;
            if (mode == MARKET_COMPONENT_RED_PACKET) {
                // 红包组件
                get_random_text(text_index_base[MARKET_COMPONENT_INDEX_RED_PACKET], amount, 
                            PD()->global_params_conf->default_text_red_packet().c_str(), tmp_str);
                SET_TIANLU_KV_LIST("replace_com_name", "interact_back_packet");
                SET_TIANLU_KV_LIST("rvideo_interact_back_num", amount);
                SET_TIANLU_KV_LIST("rvideo_interact_back_text", tmp_str.c_str());
            } else if (mode == MARKET_COMPONENT_COUPON) {
                // 优惠券组件
                get_random_text(text_index_base[MARKET_COMPONENT_INDEX_COUPON], amount, 
                            PD()->global_params_conf->default_text_coupon().c_str(), tmp_str);
                SET_TIANLU_KV_LIST("replace_com_name", "interact_back_coupon");
                SET_TIANLU_KV_LIST("rvideo_interact_back_num", amount);
                SET_TIANLU_KV_LIST("rvideo_interact_back_text", tmp_str.c_str());
            } else {
                // 超出枚举范围 方便以后拓展
                flag = false;
                CDEBUG_LOG("illegal input mode[%d]", mode);
            }

            if (flag) {
                get_random_text(text_index_base[MARKET_COMPONENT_INDEX_FRONT], amount, 
                            PD()->global_params_conf->default_text_fanka().c_str(), tmp_str);
                SET_TIANLU_KV_LIST("rvideo_interact_front_visibility", "1"); // 启用营销组件
                SET_TIANLU_KV_LIST("rvideo_interact_front_text", tmp_str.c_str()); // 翻卡字段
            } else {
                SET_TIANLU_KV_LIST("rvideo_interact_front_visibility", "0");
            }
            CDEBUG_LOG("adv[%u] set market componenet[%d]", adv_data.user_id, flag);
        } else {
            SET_TIANLU_KV_LIST("rvideo_interact_front_visibility", "0");
        }
    }
    
    if (g_switches_on(enable_dynamic_trans_data)) {
        uint32_t rand_num = FLAGS_bda_test ? 1000000007 : rand();
        uint32_t cmatch = aspreq_data.cmatch[0];
        uint32_t crowd_tag = td.cvt_crowd;
        const char* appsid = aspreq_data.chargelog[0].app_sid;

        {
            std::tuple<uint32_t, const char*, int32_t, uint32_t> keys[] = {
                {cmatch, appsid, crowd_tag, adv_data.trans_type},
                {cmatch, appsid, crowd_tag, 0},
                {cmatch, appsid, -1, adv_data.trans_type},
                {cmatch, appsid, -1, 0},
                {cmatch, "*", crowd_tag, adv_data.trans_type},
                {cmatch, "*", crowd_tag, adv_data.user_id},
                {cmatch, "*", crowd_tag, 0},
                {cmatch, "*", -1, adv_data.trans_type},
                {cmatch, "*", -1, adv_data.user_id},
                {cmatch, "*", -1, 0},
                {0, "*", -1, adv_data.trans_type},
                {0, "*", -1, adv_data.user_id},
            };

            DynamicComponentDictNew::seek_any(keys, [&ad_extra_info_pb, &rand_num, &adv_data](const auto* item) {
                CDEBUG_LOG("hit DynamicComponentDict, size[%u]", item->value_list_size());
                for (uint32_t i = 0; i < item->value_list_size(); i++) {
                    feed::feedas::new_dict::z::DynamicComponentPair pair = item->value_list(i);
                    const char* key = pair.key().c_str();
                    const char* value = pair.value().c_str();
                    int mode = pair.mode();
                    uint32_t offset = pair.offset();

                    if (mode <= 0) {
                        // 使用value
                        SET_TIANLU_KV(key, value);
                    } else {
                        const feed::feedas::new_dict::z::MarketComponentText::V* ptr = MarketComponentText::seek(mode);
                        if (ptr != nullptr && ptr->texts_size() > 0) {
                            const char* res = ptr->texts((rand_num + offset) % ptr->texts_size()).c_str();
                            SET_TIANLU_KV(key, res);
                        }
                    }
                }
                return true;
            });
        }
    }

    if (g_switches_on(bes_appid_to_action_type)) {
        uint64_t adappid_from_json_apkname = 0;
        uint64_t appid = 0;
        if (!adv_data.adappid_from_json_apkname.empty() && adv_data.adappid_from_json_apkname != "-"){
            adappid_from_json_apkname = strtoul(adv_data.adappid_from_json_apkname.c_str(), NULL, 0);
        }
        if (!adv_data.app_id_new.empty() && adv_data.app_id_new != "-"){
            appid = strtoul(adv_data.app_id_new.c_str(), NULL, 0);
        }
        std::set<uint64_t>& install_appid_set = aspreq_data.iad_applist_appid;
        std::string install_status = (install_appid_set.find(appid) != install_appid_set.end() || 
            install_appid_set.find(adappid_from_json_apkname) != install_appid_set.end()) ? "1" : "0";
        CDEBUG_LOG("besas: appid[%u] install_status[%s]", appid, install_status.c_str());
        SET_TIANLU_KV("install_status", install_status.c_str());
    }

    //互动填充插屏直出
    if(g_switches_on(enable_hd_support_chaping) && td.is_support_hd_chaping) {
        if (BesHdChapingUseridDict::seek(adv_data.user_id)) {
            CDEBUG_LOG("Bes_Hd_Chaping_Userid[%lu]", adv_data.user_id);
            feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
            adv_general_trans_info->set_key("t_act_url");
            adv_general_trans_info->set_value(adv_data.target_url);
        }
    }

    if (g_switches_on(bes_duxiaodian_close_invalid_clk)) {
        if (adv_data.eshop_type != "0") {
            std::string adv_eshop_type = adv_data.eshop_type;
            if (adv_data.eshop_type.find('-') != std::string::npos) {
                adv_eshop_type = adv_data.eshop_type.substr(0, adv_data.eshop_type.find('-'));
            }
            CDEBUG_LOG("adv eshop_type[%s] in srcid[%u] in close_invalid_clk",
                        adv_data.eshop_type.c_str(), adv_data.src_id);
            const char* eshoptype = adv_eshop_type.c_str();
            uint32_t bes_invalid_clk_status = 0;  //描述联盟激励视频上广告维度非实际点击组件打开状态，每个组件状态用一个二进制位表示

            if (is_src_in_config(PD()->global_params_conf->close_invalid_clk_srcids(), adv_data.src_id) 
                    && is_string_in_config(PD()->global_params_conf->bes_duxiaodian_eshoptype(), eshoptype)) {
                CDEBUG_LOG("adv eshop_type[%s] in srcid[%u] begin close invalid clk",
                        adv_data.eshop_type.c_str(), adv_data.src_id);

                // 关闭前卡摇一摇
                if (g_switches_on(bes_duxiaodian_close_shake_view)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_shake_view");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
                // 关闭尾帧摇一摇
                bes_invalid_clk_status = bes_invalid_clk_status << 1;
                if (g_switches_on(bes_duxiaodian_close_tail_shake_view)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_tail_shake_view");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
                // 关闭前卡大白手
                bes_invalid_clk_status = bes_invalid_clk_status << 1;
                if (g_switches_on(bes_duxiaodian_big_white_finger)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_big_white_finger");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
                // 关闭尾帧大白手
                bes_invalid_clk_status = bes_invalid_clk_status << 1;
                if (g_switches_on(bes_duxiaodian_tail_big_white_finger)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_tail_big_white_finger");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
                // 关闭前卡新云控全屏点击
                bes_invalid_clk_status = bes_invalid_clk_status << 1;
                if (g_switches_on(bes_duxiaodian_new_container_click)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_new_container_click");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
                // 关闭前卡老云控全屏点击
                bes_invalid_clk_status = bes_invalid_clk_status << 1;
                if (g_switches_on(bes_duxiaodian_old_container_click)) {
                    feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
                    feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                    adv_general_trans_info->set_key("switch_du_old_container_click");
                    adv_general_trans_info->set_value("0");
                    bes_invalid_clk_status += 1;
                }
            }
            CDEBUG_LOG("adv eshop_type[%s] in srcid[%u] bes_invalid_clk_status[%u]",
                        adv_data.eshop_type.c_str(), adv_data.src_id, bes_invalid_clk_status);
        }
    }
    
    if (g_switches_on(enable_mt_comp_level_into_afdbes)) {
        const std::string& mt_comp_level = std::to_string(adv_data.mt_comp_level);
        CDEBUG_LOG("adv[%llu] mt_comp_level[%s]", adv_data.idea_id, mt_comp_level.c_str());
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
        adv_general_trans_info->set_key("mt_comp_level");
        adv_general_trans_info->set_value(mt_comp_level.c_str());
    }

    if (g_switches_on(enable_trans_afd_acb)) {
        const std::string& afd_acb = std::to_string(adv_data.bid());
        CDEBUG_LOG("adv[%llu] afd_acb[%s]", adv_data.idea_id, afd_acb.c_str());
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
        adv_general_trans_info->set_key("afd_acb");
        adv_general_trans_info->set_value(afd_acb.c_str());
    }

    if (g_switches_on(enable_trans_adv_adcpm_ratio)) {
        const std::string& ad_cpm_ratio = std::to_string(adv_data.ad_cpm_ratio());
        CDEBUG_LOG("adv[%llu] ad_cpm_ratio[%s]", adv_data.idea_id, ad_cpm_ratio.c_str());
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
        adv_general_trans_info->set_key("ad_cpm_ratio");
        adv_general_trans_info->set_value(ad_cpm_ratio.c_str());
    }

    if (g_switches_on(bes_bidding_ee_v1)) {
        feed::tianlu::GeneralTransData* adv_general_trans_data_efl = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info_efl = adv_general_trans_data_efl->add_trans_info_list();
        const std::string ee_fc_label = std::to_string(adv_data.ee_fc_label);
        CDEBUG_LOG("adv[%llu] ee_fc_label[%s]", adv_data.idea_id, ee_fc_label.c_str());
        adv_general_trans_info_efl->set_key("ee_fc_label");
        adv_general_trans_info_efl->set_value(ee_fc_label.c_str());

        feed::tianlu::GeneralTransData* adv_general_trans_data_ofr = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info_ofr = adv_general_trans_data_ofr->add_trans_info_list();
        const std::string ori_fc_ratio = std::to_string(adv_data.ori_fc_ratio);
        CDEBUG_LOG("adv[%llu] ori_fc_ratio[%s]", adv_data.idea_id, ori_fc_ratio.c_str());
        adv_general_trans_info_ofr->set_key("ori_fc_ratio");
        adv_general_trans_info_ofr->set_value(ori_fc_ratio.c_str());

        feed::tianlu::GeneralTransData* adv_general_trans_data_efr = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info_efr = adv_general_trans_data_efr->add_trans_info_list();
        const std::string ee_fc_ratio = std::to_string(adv_data.ee_fc_ratio);
        CDEBUG_LOG("adv[%llu] ee_fc_ratio[%s]", adv_data.idea_id, ee_fc_ratio.c_str());
        adv_general_trans_info_efr->set_key("ee_fc_ratio");
        adv_general_trans_info_efr->set_value(ee_fc_ratio.c_str());

        feed::tianlu::GeneralTransData* adv_general_trans_data_efa = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info_efa = adv_general_trans_data_efa->add_trans_info_list();
        const std::string ee_fc_adcpm = std::to_string(adv_data.ee_fc_adcpm);
        CDEBUG_LOG("adv[%llu] ee_fc_adcpm[%s]", adv_data.idea_id, ee_fc_adcpm.c_str());
        adv_general_trans_info_efa->set_key("ee_fc_adcpm");
        adv_general_trans_info_efa->set_value(ee_fc_adcpm.c_str());
    }
    
    if (g_switches_on(effective_interaction_installed_remark)) {
        feed::tianlu::GeneralTransData* adv_general_trans_data_bir = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info_bir = adv_general_trans_data_bir->add_trans_info_list();
        const std::string bes_installed_remark = std::to_string(adv_data.installed_remark);
        CDEBUG_LOG("adv[%llu] bes_installed_remark[%s]", adv_data.idea_id, bes_installed_remark.c_str());
        adv_general_trans_info_bir->set_key("installed_remark");
        adv_general_trans_info_bir->set_value(bes_installed_remark.c_str());
    }

    if (g_switches_on(enable_apk_channel)) {
        char* tu = aspreq_data.chargelog[0].tu;
        char* app_sid = aspreq_data.chargelog[0].app_sid;
        uint32_t user_id = adv_data.user_id;
        uint64_t plan_id = adv_data.plan_id;
        uint64_t apk_channel_id = 0;
        uint32_t attribution = 0;

        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info;

        std::tuple<uint32_t, char*, char*, uint32_t, uint64_t> keys[] = {
            {src_id, app_sid, tu, user_id, plan_id},
            {src_id, app_sid, tu, user_id, 0},
            {src_id, app_sid, "*", user_id, plan_id},
            {src_id, app_sid, "*", user_id, 0},
        };

        if (BesAdvChannelDict::seek_any(keys, [&](const auto* item) {
                attribution = item->attribution();
                apk_channel_id = item->apk_channel_id();
                return true;
            })
        ) {
            CDEBUG_LOG("apk_channel: src_id[%d] app_sid[%s] tu[%s]"
                            " userid[%u] planid[%u] attribution[%u] channel_id[%llu]",
                            src_id, app_sid, tu, user_id, plan_id,
                            attribution, apk_channel_id);
        } else {
            if (g_switches_on(default_apk_channel)) {
                adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
                adv_general_trans_info->set_key("package_channel");
                adv_general_trans_info->set_value(std::to_string(OFFICIAL_PACKAGE).c_str());
                CDEBUG_LOG("apk_channel: plan_id[%lu] set default package_channel[%u]",
                                plan_id, OFFICIAL_PACKAGE);
            }
        }

        if (attribution == OFFICIAL_PACKAGE) {
            adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
            adv_general_trans_info->set_key("package_channel");
            adv_general_trans_info->set_value(std::to_string(attribution).c_str());
            CDEBUG_LOG("apk_channel: set package_channe[%u]", attribution);
        } else if (attribution == CHANNEL_PACKAGE) {
            adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
            adv_general_trans_info->set_key("package_channel");
            adv_general_trans_info->set_value(std::to_string(attribution).c_str());

            adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
            adv_general_trans_info->set_key("channel");
            adv_general_trans_info->set_value(std::to_string(apk_channel_id).c_str());
            CDEBUG_LOG("apk_channel: set package_channe[%u] channel[%llu]", attribution, apk_channel_id);
        } else {
            CDEBUG_LOG("apk_channel: no need to set package_channel and channel");
        }
    }

    if (g_switches_on(enable_return_apk_size)) {
        double EPS = 1e-6;
        if (g_switches_on(bes_pkg_size_fix) && fabs(adv_data.apk_size) < EPS) {
            CDEBUG_LOG("besas: return apk_size[%lf] equal 0", adv_data.apk_size);
        } else {
            feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
            feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
            adv_general_trans_info->set_key("package_size");
            adv_general_trans_info->set_value(std::to_string(adv_data.apk_size).c_str());
            CDEBUG_LOG("return_apk_size apk_size[%lf]", adv_data.apk_size);
        }
    }

    if (g_switches_on(enable_return_jimuyu_url)) {
        feed::tianlu::GeneralTransData* adv_general_trans_data = ad_extra_info_pb.mutable_general_trans_data();
        feed::tianlu::GeneralTransInfo* adv_general_trans_info = adv_general_trans_data->add_trans_info_list();
        adv_general_trans_info->set_key("jimuyu_url");
        adv_general_trans_info->set_value(adv_data.jimuyu_url.c_str());
        CDEBUG_LOG("return_jimuyu_url jimuyu_url[%s]", adv_data.jimuyu_url.c_str());
    }

    if (g_switches_on(enable_liveroom_add2afd)) {
        if (g_switches_on(enable_liveroom_fixadd2afd)) {
            if (adv_data.is_live_room_ad) {
                ad_extra_info_pb.set_room_id(adv_data.live_room.live_room_id);
                ad_extra_info_pb.set_hk_author_id(adv_data.live_room.live_room_anchor_id);
            }
        } else {
            ad_extra_info_pb.set_hk_author_id(adv_data.live_room.live_room_id);
            ad_extra_info_pb.set_room_id(adv_data.live_room.live_room_anchor_id);
        }

        CDEBUG_LOG("add liveroom_add2afd[%lu|%lu]. ", 
                adv_data.live_room.live_room_id,
                adv_data.live_room.live_room_anchor_id);
    }

    if (g_switches_on(add_id_source_type)) {
        ad_extra_info_pb.set_imei_src_type(aspreq_data.imei_src_type);
        ad_extra_info_pb.set_oaid_src_type(aspreq_data.oaid_src_type);
        ad_extra_info_pb.set_idfa_src_type(aspreq_data.idfa_src_type);
        ad_extra_info_pb.set_cuid_src_type(aspreq_data.cuid_src_type);
    }

    if (g_switches_on(enable_one_click_lift)) {
        bsl::string lift_budget;
        lift_budget.appendf("%u_%llu", adv_data.is_one_click_lift_consume, adv_data.lift_budget_id);
        ad_extra_info_pb.set_lift_budget(lift_budget.c_str());
    }

    if (g_switches_on(add_nar_feature_info)) {
        CDEBUG_LOG("add_nar_feature_info start"); // TODO(fachen): remove just for debug
        if (!td.has_add_nar_feature_info) {
            int src_id = td.aspreq_data.src_id[0];
            const std::string& hunpai_cache_srcids = PD()->redis_conf->hunpai_cache_srcids();
            if (is_src_in_config(hunpai_cache_srcids, src_id)) {
                tiptop_info_to_pb_string(*(ad_extra_info_pb.mutable_nar_feature_info()), q_ctx);
            }
            td.has_add_nar_feature_info = true;
        }
    
    }

#define ADD_TRACE_TRUNCATE(name, NAME) \
    do { \
        auto& str = td.name##_traces[adv_index]; \
        uint32_t quota = td.bes_static_params[PARAM_##NAME##_TRACE_TRUNCATE]; \
        if (str.size() > quota) { \
            ad_extra_info_pb.set_bes_##name##_trace(str.substr(str.size() - quota, quota).c_str()); \
        } else { \
            ad_extra_info_pb.set_bes_##name##_trace(str.c_str()); \
        } \
    } while(0)

    if (g_switches_on(mt_comp_v1_update_acb_thr_by_userid)) {
        if (g_switches_on(whole_log_v5_enable_simplify_text)) {
            if (adv_index < td.bid_traces.size() && adv_index < td.price_traces.size() 
                    && adv_index < td.adcpm_ratio_traces.size()) {

                ADD_TRACE_TRUNCATE(bid, BID);
                ADD_TRACE_TRUNCATE(price, PRICE);
                ADD_TRACE_TRUNCATE(adcpm_ratio, ADCPM_RATIO);
            } else {
                CWARNING_LOG("als adv cnt dismatch with asp %u", adv_index);
            }
        } else {
            ad_extra_info_pb.set_bes_bid_trace(adv_data.bid.get_text().c_str());
            ad_extra_info_pb.set_bes_price_trace(adv_data.price.get_text().c_str());
            ad_extra_info_pb.set_bes_adcpm_ratio_trace(adv_data.ad_cpm_ratio.get_text().c_str());
        }
        CDEBUG_LOG("bid_trace=%u price_trace=%u adcpm_ratio_trace=%u",
                ad_extra_info_pb.bes_bid_trace().size(),
                ad_extra_info_pb.bes_price_trace().size(),
                ad_extra_info_pb.bes_adcpm_ratio_trace().size());

        CDEBUG_LOG("bid_trace:%s price_trace:%s adcpm_ratio_trace:%s",
                ad_extra_info_pb.bes_bid_trace().c_str(),
                ad_extra_info_pb.bes_price_trace().c_str(),
                ad_extra_info_pb.bes_adcpm_ratio_trace().c_str());
    }
#undef ADD_TRACE_TRUNCATE

    if (g_switches_on(enable_freq_control_exposure_duration)) {
        std::set<uint64_t>& trueview_exposure_time_set = td._trueview_exposure_time_set;
        uint32_t not_trueview_duration = PD()->global_params_conf->not_trueview_ideaid_default_duration();
        uint32_t trueview_duration = PD()->global_params_conf->trueview_ideaid_default_duration();
        std::string trueview_novel_srcids = PD()->global_params_conf->trueview_novel_srcids();
        int src_id = td.aspreq_data.src_id[0];
        if (g_switches_on(trueview_novel_independent) && is_src_in_config(trueview_novel_srcids, src_id)){
            not_trueview_duration = PD()->global_params_conf->not_trueview_ideaid_default_duration_novel();
            trueview_duration = PD()->global_params_conf->trueview_ideaid_default_duration_novel();
            CDEBUG_LOG("novel trueview independent params");
        }
        if (trueview_exposure_time_set.find(adv_data.idea_id) ==  
                trueview_exposure_time_set.end()) {
            ad_extra_info_pb.set_exposure_duration(trueview_duration);
        } else {
            CDEBUG_LOG("adv[%lu] find in trueview_exposure_time_set, exposure_time[%u]",
                adv_data.idea_id, not_trueview_duration);
            ad_extra_info_pb.set_exposure_duration(not_trueview_duration);
        }
    }
    if (g_switches_on(is_parse_ads_id)) {
        CDEBUG_LOG("response process parse_ads_id");
        char app_sid[NORMAL_BUFFER_LEN] = {0};
        snprintf(app_sid, NORMAL_BUFFER_LEN, "%s", aspreq_data.chargelog[0].app_sid);
        CDEBUG_LOG("get app_sid[%s]", app_sid);
        if (AppSidForAdsIdDict::seek(app_sid) != NULL) {
            CDEBUG_LOG("valid app_sid found!");
            // start parse ads id
            uint32_t ads_id = 1000;
            const feed::feedas::new_dict::z::SessionUserIdToAdsIdDict::V* user_to_ads_ptr = NULL;
            if ((user_to_ads_ptr = SessionUserIdToAdsIdDict::seek(adv_data.user_id)) != NULL) {
                CDEBUG_LOG("userid[%u] found in dict, userid to adsid", adv_data.user_id);
                ads_id = user_to_ads_ptr->ads_id();
            }
            CDEBUG_LOG("user_id[%u] to ads_id[%u]", adv_data.user_id, ads_id);
            ad_extra_info_pb.set_ads_id(ads_id);
        }
    }

    if (g_switches_on(add_q_value_to_als)) {
        ad_extra_info_pb.set_ori_qleft(adv_data.orig_ctrq);
        ad_extra_info_pb.set_ori_qright(adv_data.ctrq);
    }

    // zhangxiaoyi01 高级表单solutionId打点als日志
    ad_extra_info_pb.set_form_front_sid(adv_data.front_general_sign);
    CDEBUG_LOG("ad_extra_info_pb set form front sid_sign[%s]", 
            adv_data.front_general_sign.c_str());

    ad_extra_info_pb.set_bs_ctrq(adv_data.bsq_value);

    if (g_switches_on(add_charge_name)) {
        ad_extra_info_pb.set_charge_name(aspreq_data.charge_name);
        CDEBUG_LOG("ad_extra_info_pb charge_name:%s", aspreq_data.charge_name);
    }
    if (g_switches_on(adv_ext_add_bid_roiq)) {
        ad_extra_info_pb.set_roiq(adv_data.roiq);
        CDEBUG_LOG("ad_extra_info_pb set roiq[%u], winfoid[%lu]",
            ad_extra_info_pb.roiq(), adv_data.winfo_id);
    }
    ad_extra_info_pb.set_mining_type(adv_data.mining_type);

    if (g_switches_on(enable_monitor_bes_winq)){
        ad_extra_info_pb.set_max_winq(adv_data.max_winq); 
    }

    if (g_switches_on(enable_transtoafd_ee_fc_adcpm)){
        const std::string ee_fc_adcpm_str = std::to_string(adv_data.ee_fc_adcpm);
        ad_extra_info_pb.set_ee_fc_adcpm(ee_fc_adcpm_str); 
        CDEBUG_LOG("ad_extra_info_pb set_ee_fc_adcpm[%s]", ad_extra_info_pb.ee_fc_adcpm().c_str());
    }

    if (g_switches_on(enable_winq_stra_profit)){
        ad_extra_info_pb.set_winq_stra_profit(adv_data.winq_stra_profit.c_str()); 
        CDEBUG_LOG("ad_extra_info_pb set winq_stra_profit[%s]",
            ad_extra_info_pb.winq_stra_profit().c_str());
    }

    if (g_switches_on(add_asroiq_type)){
        ad_extra_info_pb.set_asroiq_type(adv_data.asroiq_type);
        CDEBUG_LOG("ad_extra_info_pb set asroiq_type[%u] ", adv_data.asroiq_type);
    }

    if (g_switches_on(add_adovlexpid_to_als)) {
        for (int i = 0; i < adv_data.ad_ovlexp_id_list.size(); i++){
            ad_extra_info_pb.add_ad_ovlexp_id_list(adv_data.ad_ovlexp_id_list[i]);
        }
        CDEBUG_LOG("ad_extra_info_pb set ad_ovlexp_id_list size:%d", adv_data.ad_ovlexp_id_list.size());
    }

    if (g_switches_on(enable_feed_ad_entity_tag_als)) {
        bsl::string entity_list_info = "";
        for (int i = 0; i < adv_data.entity_item_list.size(); ++i) {
            entity_list_info.appendf("%s;", adv_data.entity_item_list[i].entity_tag.c_str());
            CDEBUG_LOG("als log add entity tag [%s]", entity_list_info.c_str());
        }
        entity_list_info = entity_list_info.substr(0, entity_list_info.length() - 1); // 去掉末尾的";"
        ad_extra_info_pb.set_feed_ad_entity_tag(entity_list_info.c_str());
        CDEBUG_LOG("als log entity_list_info[%s]", entity_list_info.c_str());
    }

    if (g_switches_on(bes_compet_boost)) {
        bsl::string compet_info_str;
        if (g_switches_on(parse_competition_info_supplement)) {
            compet_info_str.appendf("%u|%llu|%u|%u|%s|%s", td.aspreq_data.compet_dsp, td.aspreq_data.compet_ecpm,
                td.aspreq_data.compet_type, td.aspreq_data.compet_status, 
                td.aspreq_data.compet_brand.c_str(), td.aspreq_data.compet_title.c_str());
        } else {
            compet_info_str.appendf("%u|%llu|%u|%u", td.aspreq_data.compet_dsp, td.aspreq_data.compet_ecpm,
                    td.aspreq_data.compet_type, td.aspreq_data.compet_status);
        }
        ad_extra_info_pb.set_feed_ad_interest_tag(compet_info_str.c_str());
        CDEBUG_LOG("bes_compet_boost_als log interest_list_info[%s]", compet_info_str.c_str());
    } else if (g_switches_on(add_content_center_interest)) {
        bsl::string interest_list_info = "";
        for (int i = 0; i < adv_data.interest_item_list.size(); i++) {
            interest_list_info.appendf("%s;", adv_data.interest_item_list[i].interest_tag.c_str());
            CDEBUG_LOG("als log add interest tag[%s]", adv_data.interest_item_list[i].interest_tag.c_str());
        }
        if (interest_list_info.length() >= 1) {
            interest_list_info = interest_list_info.substr(0, interest_list_info.length() - 1);
        }
        ad_extra_info_pb.set_feed_ad_interest_tag(interest_list_info.c_str());
        CDEBUG_LOG("als log interest_list_info[%s]", interest_list_info.c_str());
    }
    
    bsl::string logstr;
    logstr.clear();
    logstr.appendf("%u", adv_data.charge_method);
    ad_extra_info_pb.set_charge_method(logstr.c_str());
    // 店铺广告为c2s异步监控单元时，不回传给ext
    if (!adv_data.is_c2s) {
        ad_extra_info_pb.set_feedback_url(adv_data.feedback_url.c_str());
        if (g_switches_on(bes_adapt_honor_oaid) && !adv_data.feedback_url_hw.empty()) {
            ad_extra_info_pb.set_feedback_url_hw(adv_data.feedback_url_hw.c_str());
            CDEBUG_LOG("ad_extra_info_pb set feedback_url_hw[%s]", adv_data.feedback_url_hw.c_str());
        }
    } else {
        CDEBUG_LOG("is c2s, do not set feedback_url to ext");
    }

    uint64_t title_sign_uint = adv_data.title_sign;
    if (adv_data.title_sign == 0) {
        const char* title = adv_data.title.c_str();
        uint32_t title_sign_tmp[2];
        creat_sign_fs64((char*)title, strlen(title), &title_sign_tmp[0], &title_sign_tmp[1]);
        title_sign_uint = ((uint64_t)title_sign_tmp[0] << 32) | title_sign_tmp[1];
        CDEBUG_LOG("create pamixer title sign[%lu]", title_sign_uint);
    }
    ad_extra_info_pb.set_title_sign(adv_data.title_sign);
    ad_extra_info_pb.set_brand_sign(adv_data.brand_sign);
    ad_extra_info_pb.set_refresh_state(aspreq_data.refresh_state);
    bsl::string title_sign_str_tmp;
    bsl::string brand_sign_str_tmp;
    title_sign_str_tmp.clear();
    brand_sign_str_tmp.clear();
    title_sign_str_tmp.appendf("%lu", title_sign_uint);
    brand_sign_str_tmp.appendf("%lu", adv_data.brand_sign);
    ad_extra_info_pb.set_title_sign_str(title_sign_str_tmp.c_str());
    ad_extra_info_pb.set_brand_sign_str(brand_sign_str_tmp.c_str());
    CDEBUG_LOG("ad_extra_info_pb set title_sign_str[%s]",
            ad_extra_info_pb.title_sign_str().c_str());
    CDEBUG_LOG("ad_extra_info_pb set brand_sign_str[%s]",
            ad_extra_info_pb.brand_sign_str().c_str());
   
    if (g_switches_on(enable_openscreen_mt_transform) && aspreq_data.is_openscreen_src) {
        std::string ukey = "";
        if (!is_mt_in_config(PD()->global_params_conf->all_video_mts(), adv_data.ori_mt_id)
                || adv_data.openscreen_mt_type == OPENSCREEN_PIC_TYPE) {
            std::vector<std::string> csidlist;
            csidlist.reserve(8);
            for (size_t idx = 0; idx < adv_data.pic_csid.size(); idx++) {
                std::vector<std::string> csidlist_vec;
                csidlist_vec.reserve(8);
                string_split(csidlist_vec, adv_data.pic_csid[idx].c_str(), ',');
                csidlist.push_back(boost::join(csidlist_vec, "#"));
            }
            ukey = boost::join(csidlist, "__");
        } else if (adv_data.openscreen_mt_type == OPENSCREEN_VIDEO_TYPE) {
            ukey = adv_data.videoid;
        }
        ad_extra_info_pb.set_ukey(ukey.c_str());
        CDEBUG_LOG("openscreen add ukey[%s]", ukey.c_str());
    }

    if (g_switches_on(video_sign_in_als)) {
        bsl::string video_sign_str_tmp;
        video_sign_str_tmp.clear();
        video_sign_str_tmp.appendf("%lu", adv_data.video_sign);
        ad_extra_info_pb.set_video_sign_str(video_sign_str_tmp.c_str());
        CDEBUG_LOG("ad_extra_info_pb set video_sign_str_tmp[%s]",
            ad_extra_info_pb.video_sign_str().c_str());
    }

    ad_extra_info_pb.set_ad_brand(adv_data.brand.c_str());
    ad_extra_info_pb.set_second_industry_category(adv_data.trade2_name.c_str());
    CDEBUG_LOG("ad_extra_info_pb set ad_brand[%s] second_industry_category[%s], winfoid[%lu]",
        ad_extra_info_pb.ad_brand().c_str(),
        ad_extra_info_pb.second_industry_category().c_str(), adv_data.winfo_id);

    //video_corner_ad_occasion
    if (FLAGS_enable_video_feature) {
        std::string video_feature_srcids = PD()->global_params_conf->video_feature_srcids();
        if (is_src_in_config(video_feature_srcids, src_id)) {
            UpinProcessQueryCtx* upin_ctx =
                dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
            ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
            if (upin_ctx != NULL && cur_ctx != NULL) {
                video_feature_t& video_feature= upin_ctx->get_video_feature();
                uint32_t occasion_num = video_feature.occasion_vector.size();
                char occasion_str[MAX_OCCASION_SIZE];
                if (cur_ctx->_cur_occasion < occasion_num) {
                    video_occasion_t& occasion = video_feature.occasion_vector[cur_ctx->_cur_occasion];
                    snprintf(occasion_str, sizeof(occasion_str),
                            "position_x=%u;position_y=%u;start_time=%u;duration=%u;vid=%s;time_length=%s",
                            occasion.position_x, occasion.position_y, occasion.start_time, occasion.duration,
                            aspreq_data.video_vid, aspreq_data.video_time_length);
                    cur_ctx->_cur_occasion += 1;
                }
                else {
                    snprintf(occasion_str, sizeof(occasion_str),
                            "position_x=%u;position_y=%u;start_time=%u;duration=%u;vid=%s;time_length=%s",
                            0, 0, 0, 0, aspreq_data.video_vid, aspreq_data.video_time_length);
                }
                ad_extra_info_pb.set_video_corner_ad_occasion(occasion_str);
            }
        }
    }

    // product_type
    ad_extra_info_pb.set_product_type(adv_data.product_type);
    CDEBUG_LOG("ad_extra_info_pb set product_type[%u], winfoid[%lu]",
        ad_extra_info_pb.product_type(), adv_data.winfo_id);

    //adp_reqt 请求时间
    ad_extra_info_pb.set_asp_reqt(aspreq_data.request_time);
    // feed ???????写query
    ad_extra_info_pb.set_feed_rewrite_query(aspreq_data.original_query);
    CDEBUG_LOG("asp_reqt:%lu, feed_rewrite_query:%s",
            ad_extra_info_pb.asp_reqt(), ad_extra_info_pb.feed_rewrite_query().c_str());

    //mts 该广告对应的新样式mt列表，","分隔
    if (!g_switches_on(adrest_log)) {
        char mt_buffer[20] = { 0 };
        snprintf(mt_buffer, sizeof(mt_buffer), "%u", adv_data.mt_id);
        ad_extra_info_pb.set_mts(mt_buffer);
        CDEBUG_LOG("ad_extra_info_pb set mts: %s, winfoid[%lu]",
                ad_extra_info_pb.mts().c_str(), adv_data.winfo_id);
    } else {
        bsl::string mts_info;
        mts_info.appendf("%u", adv_data.mt_id);
        std::vector<adrest_newstyle_info_t>::const_iterator it =
            adv_data.adrest_newstyle_list.begin();
        for (; it != adv_data.adrest_newstyle_list.end(); it++) {
            if (it->is_filtered == true) {
                continue;
            }
            mts_info.appendf(",%u", it->newstyle_id);
        }
        ad_extra_info_pb.set_mts(mts_info.c_str());
        CDEBUG_LOG("ad_extra_info_pb set mts: %s, winfoid[%lu]",
                ad_extra_info_pb.mts().c_str(), adv_data.winfo_id);
    }
    // position
    ad_extra_info_pb.set_position(adv_data.position);
    CDEBUG_LOG("ad_extra_info_pb set position[%u], winfoid[%lu]",
        ad_extra_info_pb.position(), adv_data.winfo_id);

    ad_extra_info_pb.set_dynamic_interval_floor(adv_data.dynamic_interval_floor);
    ad_extra_info_pb.set_dynamic_back_time_interval(adv_data.dynamic_interval_time);
    CDEBUG_LOG("ad_extra_info_pb set dynamic_interval_floor[%u], dynamic_interval_time[%u]",
            ad_extra_info_pb.dynamic_interval_floor(), ad_extra_info_pb.dynamic_back_time_interval());
    
    //bid_type,ocpc_level,trans_type,ori_bid,ocpc_bid
    ad_extra_info_pb.set_bid_type(adv_data.bid_type);
    CDEBUG_LOG("ad_extra_info_pb set bid_type[%u], winfoid[%lu]",
        ad_extra_info_pb.bid_type(), adv_data.winfo_id);
    ad_extra_info_pb.set_ocpc_level(adv_data.ocpc_level);
    CDEBUG_LOG("ad_extra_info_pb set ocpc_level[%u], winfoid[%lu]",
        ad_extra_info_pb.ocpc_level(), adv_data.winfo_id);
    ad_extra_info_pb.set_trans_type(adv_data.trans_type);
    CDEBUG_LOG("ad_extra_info_pb set trans_type[%u], winfoid[%lu]",
        ad_extra_info_pb.trans_type(), adv_data.winfo_id);
    ad_extra_info_pb.set_ori_bid(adv_data.ori_bid);
    CDEBUG_LOG("ad_extra_info_pb set ori_bid[%u], winfoid[%lu]",
        ad_extra_info_pb.ori_bid(), adv_data.winfo_id);
    if (g_switches_on(adv_ext_add_bid_roiq)) {
        ad_extra_info_pb.set_bid(adv_data.bid());
        CDEBUG_LOG("ad_extra_info_pb set bid[%u], winfoid[%lu]",
            ad_extra_info_pb.bid(), adv_data.winfo_id);
    }
    ad_extra_info_pb.set_ocpc_bid(adv_data.ocpc_bid);
    CDEBUG_LOG("ad_extra_info_pb set ocpc_bid[%u], winfoid[%lu]",
        ad_extra_info_pb.ocpc_bid(), adv_data.winfo_id);

    if (g_switches_on(als_add_new_field)) {
        ad_extra_info_pb.set_ocpc_trans_from(adv_data.trans_form);
        CDEBUG_LOG("ad_extra_info_pb set ocpc_trans_from[%u], winfoid[%lu]",
            ad_extra_info_pb.ocpc_trans_from(), adv_data.winfo_id);
        ad_extra_info_pb.set_is_ocpc_cancel_1stage(adv_data.is_ocpc_cancel_1stage);
        CDEBUG_LOG("ad_extra_info_pb set is_ocpc_cancel_1stage[%d], winfoid[%lu]",
            ad_extra_info_pb.is_ocpc_cancel_1stage(), adv_data.winfo_id);
    }

    if (g_switches_on(print_adv_quality_level)) {
        ad_extra_info_pb.set_adv_quality_level(adv_data.adv_quality_level);
        CDEBUG_LOG("ad_extra_info_pb set adv_quality_level[%u]",
            adv_data.adv_quality_level);
    }

    if (g_switches_on(cold_boot_tag_into_als_log)) {
        ad_extra_info_pb.set_cold_boot_tag(td._cold_boot_info.cold_boot_tag());
        CDEBUG_LOG("ideaid[%lu] ad_extra_info_pb set cold_boot_tag[%u]",
                   adv_data.idea_id, td._cold_boot_info.cold_boot_tag());
    }

    //用户刷次值打点
    if (g_switches_on(bes_deviceid_pv_into_als_log)) {
        ad_extra_info_pb.set_bes_deviceid_pv(td.bes_deviceid_pv);
        CDEBUG_LOG("adv[%lu] ad_extra_info_pb set bes_deviceid_pv[%d]",
                   adv_data.user_id, td.bes_deviceid_pv);
    }
    if (g_switches_on(boost_info_into_als_log)) {
        //boost_id
        ad_extra_info_pb.set_boost_id(adv_data.boost_info.boost_id);
        //boost_spend_budget
        ad_extra_info_pb.set_boost_spend_budget(adv_data.new_boost_spend_budget);

        CDEBUG_LOG("ideaid[%lu] ad_extra_info_pb set boost_id[%u], boost_spend_budget[%d]",
                   adv_data.idea_id, ad_extra_info_pb.boost_id(), ad_extra_info_pb.boost_spend_budget());
    }
    
    //als_log_cold
        // 拆出BES的流量进行单独打点，对应非BES流量，不管开关打开与否，仍然走这段逻辑
    if(!g_switches_on(add_bes_boost_log)) {
        ad_extra_info_pb.set_unitid_created_time(adv_data.unitid_created_time);
        ad_extra_info_pb.set_boost_type(adv_data.boost_info.boost_type);
        
        bsl::string boost_target_budget_str;
        boost_target_budget_str.appendf("%lu", adv_data.boost_info.boost_target_budget);
        ad_extra_info_pb.set_boost_target_budget(boost_target_budget_str.c_str());
    
        bsl::string boost_budget_cost_str;
        boost_budget_cost_str.appendf("%lu", adv_data.boost_info.boost_budget_cost);
        ad_extra_info_pb.set_boost_budget_cost(boost_budget_cost_str.c_str());

        ad_extra_info_pb.set_is_boost_budget(adv_data.boost_info.is_boost_budget);
        ad_extra_info_pb.set_boost_exit_status(adv_data.boost_exit_status);
        ad_extra_info_pb.set_is_boost_adv(adv_data.boost_info.is_boost_adv);
        
        bsl::string boost_target_effect_str;
        boost_target_effect_str.appendf("%ld", adv_data.boost_target_effect);
        ad_extra_info_pb.set_boost_target_effect(boost_target_effect_str.c_str());

        if (g_switches_on(enable_replace_old_adv_info_to_als)) {
            bsl::string boost_target_effect_str;
            boost_target_effect_str.appendf("%u|%u|%lu|%u", adv_data.can_replace_old, adv_data.replace_old_adv, 
                        adv_data.old_idea_id, adv_data.is_boost_successed);
            if (g_switches_on(add_deeproiq_into_als)) {
                boost_target_effect_str.appendf("|%u", adv_data.deeproiq);
            } 
            ad_extra_info_pb.set_boost_target_effect(boost_target_effect_str.c_str());
            CDEBUG_LOG("pack replace old adv info can_replace_old[%u] replace_old_adv[%u] old_idea_id[%lu] is_boost_successed[%u]", 
                        adv_data.can_replace_old, adv_data.replace_old_adv, adv_data.old_idea_id, adv_data.is_boost_successed);
        }

        bsl::string boost_cpm_delta_str;
        boost_cpm_delta_str.appendf("%.4f", adv_data.boost_cpm_delta); 
        ad_extra_info_pb.set_boost_cpm_delta(boost_cpm_delta_str.c_str());
        
        bsl::string boost_id_new_str;
        boost_id_new_str.appendf("%lu", adv_data.boost_info.boost_id);
        ad_extra_info_pb.set_boost_id_new(boost_id_new_str.c_str());
    }

    // add_bes_boost_log, 复用手百日志字段
    if (g_switches_on(add_bes_boost_log)) {
        // bes_flow_adcpm_type
        if (g_switches_on(add_bes_flow_adcpm_type_als_log)) {
            ad_extra_info_pb.set_boost_id(td._bes_flow_adcpm_type);
            CDEBUG_LOG("ad_extra_info_pb set bes_flow_adcpm_type[%u], adv[%lu]", 
                    td._bes_flow_adcpm_type, adv_data.idea_id);
        }

        if (g_switches_on(bes_media_accelerate_coldboost_bucket)) {
            if (g_switches_on(bes_accelerate_type_als_fix)) {
                ad_extra_info_pb.set_boost_id((uint32_t)NORMAL_BUFFER_LEN_QUERY * adv_data.accelerate_type);
                CDEBUG_LOG("besas: ad_extra_info_pb fix boost_id[%u] accelerate_type",
                    (uint32_t)NORMAL_BUFFER_LEN_QUERY * adv_data.accelerate_type);
            } else {
                char accelerate_type[MAX_CHARGELOG_FIELD_LEN];
                snprintf(accelerate_type, MAX_CHARGELOG_FIELD_LEN, "adx_%u", adv_data.accelerate_type);
                ad_extra_info_pb.set_boost_id(accelerate_type);
                CDEBUG_LOG("besas: ad_extra_info_pb set boost_id[%s] accelerate_type", accelerate_type);
            }
        }

        // bes_unify_rank
        if (g_switches_on(multarget_score_to_als_log)) {
            bsl::string boost_id_str;
            if (g_switches_on(bes_accelerate_type_als_fix)) {
                boost_id_str.appendf("%u|%.1f|%.2f|%.1f|adx_%u", adv_data.bes_unify_rank.unify_rank_type, adv_data.multarget_score,
                    adv_data.bes_unify_rank.bes_scene_ratio, adv_data.multarget_pricesort_score,
                    adv_data.accelerate_type);
            } else {
                boost_id_str.appendf("%u|%.1f|%.2f|%.1f", adv_data.bes_unify_rank.unify_rank_type, adv_data.multarget_score,
                    adv_data.bes_unify_rank.bes_scene_ratio, adv_data.multarget_pricesort_score);
            }
            if (g_switches_on(eshow_freq_control_label)) {
                boost_id_str.appendf("|%u|%u", adv_data.mt_comp_level, adv_data.is_eshow_freq_control);
            }
            ad_extra_info_pb.set_boost_target_effect(boost_id_str.c_str());  
            CDEBUG_LOG("ad_extra_info_pb set unify_rank_type[%u] multarget_score[%.2f] bes_scene_ratio[%.2f] "
                    "multarget_pricesort_score[%.2f] boost_id_str[%s] adv[%lu] accelerate_type[%u]", 
                    adv_data.bes_unify_rank.unify_rank_type, adv_data.multarget_score, 
                    adv_data.bes_unify_rank.bes_scene_ratio, adv_data.multarget_pricesort_score,
                    boost_id_str.c_str(), adv_data.idea_id, adv_data.accelerate_type);
        }

        // bes_boost_id
        bsl::string boost_id_new_str;
        boost_id_new_str.appendf("%lu", adv_data.bes_boost_info.bes_boost_id);
        ad_extra_info_pb.set_boost_id_new(boost_id_new_str.c_str());

        // 注意：bes_support_type(包含bes_boost_info.bes_boost_type) 复用整体boost_type
        if (g_switches_on(bes_support_v2)) {
            ad_extra_info_pb.set_boost_type(adv_data.bes_support_type_new);
            CDEBUG_LOG("bes_support_v2-add als, als_log->adv[%lu], boost_id[%lu] boost_type[%u]",
                    adv_data.idea_id, adv_data.bes_boost_info.bes_boost_id, adv_data.bes_support_type_new);
        } else {
            ad_extra_info_pb.set_boost_type(adv_data.bes_support_type);
        }

        // bes_boost_target_budget
        bsl::string boost_target_budget_str;
        boost_target_budget_str.appendf("%lu", adv_data.bes_boost_info.bes_boost_target_budget);
        ad_extra_info_pb.set_boost_target_budget(boost_target_budget_str.c_str());

        // bes_boost_spend_budget
        bsl::string boost_budget_cost_str;
        boost_budget_cost_str.appendf("%lu", adv_data.bes_boost_info.bes_boost_spend_budget);
        ad_extra_info_pb.set_boost_budget_cost(boost_budget_cost_str.c_str());

        // 注意：会将bes_cpm_delta不只是针对bes_boost
        bsl::string boost_cpm_delta_str;
        boost_cpm_delta_str.appendf("%lu", adv_data.bes_cpm_delta);
        ad_extra_info_pb.set_boost_cpm_delta(boost_cpm_delta_str.c_str());

        // bes_boost_cpm_spend
        ad_extra_info_pb.set_boost_spend_budget(adv_data.bes_boost_info.bes_boost_cpm_spend);

        // bes_boost_exit_status
        ad_extra_info_pb.set_boost_exit_status(adv_data.bes_boost_info.bes_boost_exit_status);

        // is_bes_boost_adv
        ad_extra_info_pb.set_is_boost_adv(adv_data.bes_boost_info.is_bes_boost_adv);

        CDEBUG_LOG("als_log->adv[%lu], boost_id[%lu] boost_type[%u] "
                "boost_target_budget[%lu] boost_budget_cost[%lu] "
                "boost_cpm_delta[%.1f] bes_boost_cpm_spend[%d] "
                "boost_exit_status[%u] is_boost_adv[%u]",
                adv_data.idea_id, adv_data.bes_boost_info.bes_boost_id, adv_data.bes_support_type,
                adv_data.bes_boost_info.bes_boost_target_budget, adv_data.bes_boost_info.bes_boost_spend_budget,
                (double)adv_data.bes_cpm_delta, adv_data.bes_boost_info.bes_boost_cpm_spend,
                adv_data.bes_boost_info.bes_boost_exit_status, adv_data.bes_boost_info.is_bes_boost_adv);
    }
    
    //冷启动广告打上boostid
    if (g_switches_on(bes_support_quit_total)) {
        bsl::string boost_id_new_str;
        boost_id_new_str.appendf("%lu", adv_data.bes_coldboot_id);
        ad_extra_info_pb.set_boost_id_new(boost_id_new_str.c_str());
        CDEBUG_LOG("als_log->adv[%lu], bes_support_type_new[%u] bes_coldboot_id[%lu]",
                adv_data.idea_id, adv_data.bes_support_type_new, adv_data.bes_coldboot_id);
        if (g_switches_on(bes_support_quit_total_fix)) {
            ad_extra_info_pb.set_boost_spend_budget(adv_data.bes_cold_boot_cpm_decay);
            CDEBUG_LOG("als_log->adv[%lu], bes_boost_spend_budget[%lu]",
                    adv_data.idea_id, adv_data.bes_cold_boot_cpm_decay);
        }
    }

    if (g_switches_on(bes_support_add_log)) {
        ad_extra_info_pb.set_bes_support_type(adv_data.bes_support_type_new);
        ad_extra_info_pb.set_bes_support_cpm_decay(adv_data.bes_support_cpm_decay);
        ad_extra_info_pb.set_adv_price_ratio(adv_data.adv_price_ratio);
        ad_extra_info_pb.set_ad_cpm_ratio(adv_data.ad_cpm_ratio());
        ad_extra_info_pb.set_adv_target_tag(adv_data.bes_target_tag);

        CDEBUG_LOG("als_log->adv[%lu], bes_support_type[%u] bes_support_cpm_decay[%llu] "
                "adv_price_ratio[%.1f] adv_data.ad_cpm_ratio[%.1f] adv_target_tag[%u]",
                adv_data.idea_id, adv_data.bes_support_type_new, adv_data.bes_support_cpm_decay,
                adv_data.adv_price_ratio, adv_data.ad_cpm_ratio(), adv_data.bes_target_tag);
    }

    if (g_switches_on(bes_effective_interaction_add_log)) {
        ad_extra_info_pb.set_bes_effective_interaction(adv_data.bes_effective_interaction);
        CDEBUG_LOG("als_log->adv[%lu], bes_effective_interaction[%u]", 
                adv_data.idea_id, adv_data.bes_effective_interaction);
    }
    
    if (g_switches_on(bes_effective_inter_time_append)) {
        ad_extra_info_pb.set_bes_effective_interaction_time(
                adv_data.bes_effective_interaction_time);
        CDEBUG_LOG("als_log->adv[%lu], bes_effective_interaction_time[%u]",
                adv_data.idea_id, adv_data.bes_effective_interaction_time);
    }
    
    if (g_switches_on(enable_effectvie_interaction_time_series)) {
        ad_extra_info_pb.set_bes_effective_interaction_time_series(
                adv_data.effective_interaction_time_series);
        CDEBUG_LOG("als_log->adv[%lu], bes_effective_interaction_time_series[%s]",
                adv_data.idea_id, adv_data.effective_interaction_time_series.c_str());
    }
    if (g_switches_on(enable_effectvie_tag_to_asp)) {
        ad_extra_info_pb.set_effective_cvrq(adv_data.mock_cvrq);
        ad_extra_info_pb.set_effective_q_tag(adv_data.bes_effective_q_tag);
        std::string effective_q_whitelist = std::to_string(adv_data.enable_effective_interaction_mock_cvrq) + "_" + std::to_string(adv_data.enable_effective_interaction_ctrq);
        ad_extra_info_pb.set_effective_whitelist_q(effective_q_whitelist);
        CDEBUG_LOG("als_log->adv[%lu], effective_cvrq[%lu], effective_q_tag[%u], effective_q_whitelist[%s]",
                adv_data.unit_id, adv_data.mock_cvrq, adv_data.bes_effective_q_tag, effective_q_whitelist.c_str());
    }

    if (g_switches_on(buy_sell_asp_log_v1)) {
        ad_extra_info_pb.set_crowd_tag(td.cvt_crowd());
        CDEBUG_LOG("als_log->adv[%lu], crowd_tag[%u]", 
                adv_data.idea_id, td.cvt_crowd());
    }

    // adv floor4 white adv flag
    if (g_switches_on(add_als_log_is_white_ad_floor4_v2)) {
        ad_extra_info_pb.set_inter_tag(adv_data.is_white_ad_floor4);
    }

    if (g_switches_on(ocpc_lab_status_into_log)) {
        ad_extra_info_pb.set_ocpc_lab_status(adv_data.ocpc_lab_status);
        CDEBUG_LOG("ad_extra_info_pb set ocpc_lab_status[%u], winfoid[%lu]",
            ad_extra_info_pb.ocpc_lab_status(), adv_data.winfo_id);
    }

    ad_extra_info_pb.set_charge_mode(adv_data.charge_mode);
    CDEBUG_LOG("ad_extra_info_pb set charge_mode[%u], adv[%lu]",
            adv_data.charge_mode, adv_data.idea_id);

    if (g_switches_on(add_ubmq_to_als)) {
        ad_extra_info_pb.set_ubmq(adv_data.ori_ubmq);
        CDEBUG_LOG("ad_extra_info_pb set ori_ubmq[%u], ubmq[%u], adv[%lu]",
                adv_data.ori_ubmq, adv_data.ubmq, adv_data.idea_id);
        ad_extra_info_pb.set_feed_ubmq_right(adv_data.ubmq);
        CDEBUG_LOG("ad_extra_info_pb set ubmq_right[%u], adv[%lu]",
                adv_data.ubmq, adv_data.idea_id);
    }

    if (g_switches_on(add_eplay_check_time)) {
        ad_extra_info_pb.set_eplay_check_time(adv_data.eplay_check_time);
        CDEBUG_LOG("ad_extra_info_pb set eplay_check_time[%.2f], adv[%lu]", adv_data.eplay_check_time, adv_data.idea_id);
    }
    
    if (g_switches_on(set_eplay_callback_time_interval) &&
            aspreq_data.is_eplay_callback_dedup_src &&
            adv_data.eplay_callback_time_interval > MIN_EPLAY_CALLBACK_TIME_INTERVAL) {
        ad_extra_info_pb.set_eplay_callback_time_interval(adv_data.eplay_callback_time_interval);
        CDEBUG_LOG("ad_extra_info_pb set eplay_callback_time_interval[%lu], adv[%lu]", adv_data.eplay_callback_time_interval, adv_data.idea_id);
    }

    if (g_switches_on(iad_ex_to_als_log)) {
        for (int i = 0; i < td.aspreq_data.iad_ex_list.size(); ++i) {
            ad_extra_info_pb.add_iad_ex(td.aspreq_data.iad_ex_list[i]);
            CDEBUG_LOG("ad_extra_info_pb set iad_ex[%llu], adv[%lu]", td.aspreq_data.iad_ex_list[i], adv_data.idea_id);
        }
        
        if (!g_switches_on(ocpc_feedback_ovl_to_als_log)) {
            uint32_t getui_applist_flag = td._getui_applist_flag;
            ad_extra_info_pb.set_getui_applist_flag(getui_applist_flag);
            CDEBUG_LOG("ad_extra_info_pb set getui_applist_flag[%u], adv[%lu]", getui_applist_flag, adv_data.idea_id);
        }
    }

    if (!g_switches_on(media_groupid_als_log) && g_switches_on(iad_ex_to_als_log_new)) {
        bsl::string iad_ex_string;

        for (int i = 0; i < td.aspreq_data.iad_ex_list.size(); ++i) {
            if (i == 0) {
                iad_ex_string.appendf("%llu", td.aspreq_data.iad_ex_list[i]);
            } else {
                iad_ex_string.appendf("|%llu", td.aspreq_data.iad_ex_list[i]);
            }
        }

        ad_extra_info_pb.set_iad_ex_string(iad_ex_string.c_str());
        CDEBUG_LOG("ad_extra_info_pb set iad_ex_string[%s], adv[%lu]", iad_ex_string.c_str(), adv_data.idea_id);
    }

    if (g_switches_on(media_groupid_als_log)) {
        bsl::string iad_ex_string;
        iad_ex_string.appendf("#%s", td.media_groupid.c_str());
        ad_extra_info_pb.set_iad_ex_string(iad_ex_string.c_str());
        CDEBUG_LOG("[media_groupid_als_log] ad_extra_info_pb set iad_ex_string[%s]", iad_ex_string.c_str());
    }

    if (g_switches_on(enable_effective_interaction)) {
        bool enable_effective_interaction = false;
        bool is_hit_eplay_blacklist = false;
        std::string enable_effective_interaction_transforms = PD()->global_params_conf->enable_effective_interaction_transforms();
        std::string enable_effective_interaction_srcids = PD()->global_params_conf->enable_effective_interaction_srcids();
        if (EplayBlacklistDict::seek(USER_DIM, adv_data.user_id) != NULL ||
            EplayBlacklistDict::seek(UNIT_DIM, adv_data.unit_id) != NULL) {
            is_hit_eplay_blacklist = true;
        }
        if (adv_data.bid_type == OCPC_BID_TYPE && !is_hit_eplay_blacklist &&
                is_src_in_config(enable_effective_interaction_srcids, src_id) &&
                is_src_in_config(enable_effective_interaction_transforms, adv_data.trans_form)) {
            enable_effective_interaction = true;
        }
        ad_extra_info_pb.set_enable_effective_interaction(enable_effective_interaction);
        CDEBUG_LOG("ad_extra_info_pb set enable_effective_interaction[%d], adv[%lu]",
                enable_effective_interaction, adv_data.idea_id);
    }

    ad_extra_info_pb.set_pay_type(adv_data.pay_type);
    CDEBUG_LOG("ad_extra_info_pb set pay_type[%u], adv[%lu]",
            adv_data.pay_type, adv_data.idea_id);
    
    if (g_switches_on(enable_click_price_in_als)) {
        uint32_t clk_price;
        if (adv_data.click_price != 0) {
            clk_price = adv_data.click_price;
        } else if (adv_data.price_before_bank_accont > 0) {
            clk_price = adv_data.price_before_bank_accont;
        } else {
            clk_price = adv_data.price;
        }
        ad_extra_info_pb.set_cali_price_q(clk_price);
        CDEBUG_LOG("click_price_in_als ad_extra_info_pb set click_price[%u], adv[%lu]",
                clk_price, adv_data.unit_id);
    } else if (g_switches_on(enable_cali_price_q_field)) {
        ad_extra_info_pb.set_cali_price_q(adv_data.cali_price_q);
        CDEBUG_LOG("ad_extra_info_pb set cali_price_q[%u], adv[%lu]",
                adv_data.cali_price_q, adv_data.idea_id);
    }
    
    if (g_switches_on(parse_floating_tags)) {
        bsl::string floating_str_tmp;
        floating_str_tmp.clear();
        floating_str_tmp.appendf("%lu", adv_data.floating_icon);
        ad_extra_info_pb.set_floating_icon(floating_str_tmp.c_str());
        CDEBUG_LOG("ad_extra_info_pb set floating_icon[%s], idea_id[%lu]",
                ad_extra_info_pb.floating_icon().c_str(), adv_data.idea_id); 

        floating_str_tmp.clear();
        floating_str_tmp.appendf("%lu", adv_data.floating_title);
        ad_extra_info_pb.set_floating_title(floating_str_tmp.c_str());
        CDEBUG_LOG("ad_extra_info_pb set floating_title[%s], idea_id[%lu]",
                ad_extra_info_pb.floating_title().c_str(), adv_data.idea_id);

        floating_str_tmp.clear();
        floating_str_tmp.appendf("%lu", adv_data.floating_subtitle);
        ad_extra_info_pb.set_floating_subtitle(floating_str_tmp.c_str());
        CDEBUG_LOG("ad_extra_info_pb set floating_subtitle[%s], idea_id[%lu]",
                ad_extra_info_pb.floating_subtitle().c_str(), adv_data.idea_id);
        
        floating_str_tmp.clear();
        floating_str_tmp.appendf("%lu", adv_data.floating_button);
        ad_extra_info_pb.set_floating_button(floating_str_tmp.c_str());
        CDEBUG_LOG("ad_extra_info_pb set floating_button[%s], idea_id[%lu]",
                ad_extra_info_pb.floating_button().c_str(), adv_data.idea_id);

        CDEBUG_LOG("ad_extra_info_pb set idea_id[%lu], floating_icon_sign[%s], floating_title_sign[%s], floating_subtitle_sign[%s], floating_button_sign[%s]", 
        adv_data.idea_id, ad_extra_info_pb.floating_icon().c_str(), ad_extra_info_pb.floating_title().c_str(), ad_extra_info_pb.floating_subtitle().c_str(), ad_extra_info_pb.floating_button().c_str());

    }    

    if (g_switches_on(use_pricing_type_field)) {
        ad_extra_info_pb.set_pricing_type(adv_data.ocpm_level);
        CDEBUG_LOG("ad_extra_info_pb set pricing_type[%u], adv[%lu]",
                adv_data.ocpm_level, adv_data.idea_id);
    }

    if (g_switches_on(novel_force_video)) {
        ad_extra_info_pb.set_is_force_video(adv_data.is_force_video);
        CDEBUG_LOG("ad_extra_info_pb set is_force_video[%u], adv[%lu]",
                adv_data.is_force_video, adv_data.idea_id); 
    }
    
    if (g_switches_on(novel_dynamic_interval)) {
        ad_extra_info_pb.set_novel_adv_page_interval(adv_data.novel_adv_page_interval);
        CDEBUG_LOG("ad_extra_info_pb set novel_adv_page_interval[%d], adv[%lu]",
                adv_data.novel_adv_page_interval, adv_data.idea_id); 
        ad_extra_info_pb.set_banner_adv_time_interval(adv_data.novel_adv_time_interval);
        CDEBUG_LOG("ad_extra_info_pb set novel_adv_time_interval[%d], adv[%lu]",
                adv_data.novel_adv_time_interval, adv_data.idea_id); 
    }

    if (g_switches_on(enable_risk_trade)) {
        ad_extra_info_pb.set_risk_control_trade_id(adv_data.risk_control_trade_id);
        CDEBUG_LOG("ad_extra_info_pb set adv[%lu] and risk_control_trade_id[%u]",
                adv_data.idea_id, adv_data.risk_control_trade_id);
    }

    // 百家号文内广告在文章内部展示的位置
    ad_extra_info_pb.set_article_ad_position(0);
    CDEBUG_LOG("baijiahao adv[%lu] add position[0]", adv_data.idea_id);

    if (g_switches_on(exposure_url_enable) && !adv_data.exposure_url.empty()) {
        ad_extra_info_pb.set_s_url(adv_data.exposure_url.c_str());
        CDEBUG_LOG("ad_extra_info_pb s_url[%s]",
                ad_extra_info_pb.s_url().c_str());
    }

    if (g_switches_on(bes_adapt_honor_oaid) && !adv_data.feedback_url_hw.empty()) {
        ad_extra_info_pb.set_s_url_hw(adv_data.feedback_url_hw.c_str());
        CDEBUG_LOG("ad_extra_info_pb set s_url_hw[%s]",
                adv_data.feedback_url_hw.c_str());
    }
 
    //is_ocpc_cancel_1stage_new
    uint32_t is_ocpc_cancel_1stage_value = 0;
    if (adv_data.is_ocpc_cancel_1stage){
        is_ocpc_cancel_1stage_value = 1;
    }
    ad_extra_info_pb.set_is_ocpc_cancel_1stage_new(is_ocpc_cancel_1stage_value);
    CDEBUG_LOG("ad_extra_info_pb set is_ocpc_cancel_1stage_new[%u], winfoid[%lu]",
            is_ocpc_cancel_1stage_value, adv_data.winfo_id);
    
    //ftype
    ad_extra_info_pb.set_ftype(adv_data.ad_lib_src);
    CDEBUG_LOG("ad_extra_info_pb set ftype[%u], winfoid[%lu]",
            adv_data.ad_lib_src, adv_data.winfo_id);
    
    //ori_mt_id, ztc_cpa_info
    ad_extra_info_pb.set_ori_mt_id(adv_data.ori_mt_id);
    CDEBUG_LOG("ad_extra_info_pb set ori_mt_id[%u], winfoid[%lu]",
            adv_data.ori_mt_id, adv_data.winfo_id);
    ad_extra_info_pb.set_ztc_cpa_info(adv_data.mt_reserved);
    CDEBUG_LOG("ad_extra_info_pb set ztc_cpa_info[%s], winfoid[%lu]",
            adv_data.mt_reserved, adv_data.winfo_id);

    ad_extra_info_pb.set_subject(adv_data.subject.c_str());
    ad_extra_info_pb.set_triggered_query(adv_data.intent_package_info.query.c_str());
    bsl::string product_list_tmp;
    product_list_tmp.clear();
    for (uint32_t i = 0; i < adv_data.product_list.size(); i++) {
        if (i == 0) {
            product_list_tmp.appendf("%lu", adv_data.product_list[i]);
        } else {
            product_list_tmp.appendf(",%lu", adv_data.product_list[i]);
        }
    }
    ad_extra_info_pb.set_pa_product_list(product_list_tmp.c_str());
    CDEBUG_LOG("ad_extra_info_pb  pa_feed_adv_info.product_list[%s]",
            ad_extra_info_pb.pa_product_list().c_str());
    ad_extra_info_pb.set_msa_pegasus_ctrq(adv_data.product_type);
    
    if (g_switches_on(enable_ad_extra_info_add_dca_product_ids)
            && DcaProductIdPrintBlacklistDict::seek(adv_data.unit_id) == NULL){
        bsl::string dca_product_list_tmp;
        std::vector<string> product_ids;
        string_split(product_ids, adv_data.dxd_ori_product_id.c_str(), ',');
        uint32_t max_num_of_dca_productids = PD()->global_params_conf->max_num_of_dca_productids();
        // std::size_t product_ids_size = product_ids.size();
        uint32_t dca_product_ids_limit = std::min(max_num_of_dca_productids, static_cast<uint32_t>(product_ids.size()));

        for (uint32_t i = 0; i < dca_product_ids_limit; i++) {
            if (i == 0) {
                dca_product_list_tmp.appendf("%s", product_ids[i].c_str());
            } else {
                dca_product_list_tmp.appendf("_%s", product_ids[i].c_str());
            }
        }
        CDEBUG_LOG("ad_extra_info_pb pa_feed_adv_info.dca_product_list[%s]",
            dca_product_list_tmp.c_str());
        ad_extra_info_pb.set_dca_product_ids(dca_product_list_tmp.c_str());

    }

    //feedcsid_fields
    bsl::string feedcsid_list_tmp;
    feedcsid_list_tmp.clear();
    for (uint32_t i = 0; i < adv_data.pic_csid64.size(); i++) {
        if (i==0) {
            feedcsid_list_tmp.appendf("%lu", adv_data.pic_csid64[i]);
        } else {
            feedcsid_list_tmp.appendf(",%lu", adv_data.pic_csid64[i]);
        }
        CDEBUG_LOG("ad_extra_info_pb add feed csid[%lu]", adv_data.pic_csid64[i]);
    }
    ad_extra_info_pb.set_feed_csid_list(feedcsid_list_tmp.c_str());
    CDEBUG_LOG("ad_extra_info_pb set feed csid list[%s]",
            ad_extra_info_pb.feed_csid_list().c_str());

    ad_extra_info_pb.set_videoid(adv_data.videoid.c_str());
    CDEBUG_LOG("ad_extra_info_pb set videoid[%s]",
            ad_extra_info_pb.videoid().c_str());
    
    ad_extra_info_pb.set_device_id(aspreq_data.device_id);
    CDEBUG_LOG("ad_extra_info_pb set device_id[%s]",
            ad_extra_info_pb.device_id().c_str());
    
    ad_extra_info_pb.set_scene(aspreq_data.scene);
    CDEBUG_LOG("ad_extra_info_pb set scene[%lu]",
            ad_extra_info_pb.scene());
    ad_extra_info_pb.set_has_league(adv_data.has_league);
    CDEBUG_LOG("ad_extra_info_pb set has_league[%u]", ad_extra_info_pb.has_league());
    ad_extra_info_pb.set_app_info(adv_data.app_pkg.c_str());
    ad_extra_info_pb.set_android_id(aspreq_data.android_id);
    CDEBUG_LOG("ad_extra_info_pb set app_info[%s] android_id[%s]",
            ad_extra_info_pb.app_info().c_str(), ad_extra_info_pb.android_id().c_str());
    
    //gd返回物料
    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        ad_extra_info_pb.set_gd_ext_info(adv_data.gd_ext_info.c_str());
        ad_extra_info_pb.set_gd_expend(adv_data.gd_expend.c_str());
        CDEBUG_LOG("adv[%lu] set gd_ext_info [%s] gd_expend[%s]", adv_data.idea_id, adv_data.gd_ext_info.c_str(), adv_data.gd_expend.c_str());

        ad_extra_info_pb.set_gd_speed(adv_data.gd_speed);
        CDEBUG_LOG("adv[%lu] set gd_speed [%u]", adv_data.idea_id, adv_data.gd_speed);
    }

    if (g_switches_on(add_ext_trade2)) {
        ad_extra_info_pb.set_trade2(adv_data.trade2);
        CDEBUG_LOG("adv[%lu] set ext trade2 [%u]", adv_data.idea_id, adv_data.trade2);
    }

    ad_extra_info_pb.set_bes_level(td.bes_level);
    CDEBUG_LOG("ad_extra_info_pb set bes_level[%u]", td.bes_level);

    ad_extra_info_pb.set_is_deeplink(adv_data.is_deeplink);
    ad_extra_info_pb.set_only_deeplink(adv_data.only_deeplink);
    CDEBUG_LOG("ad_extra_info_pb set is_deeplink[%u]", adv_data.is_deeplink);
    CDEBUG_LOG("ad_extra_info_pb set only_deeplink[%u]", adv_data.only_deeplink);
    
    if (g_switches_on(prog_super_framework)) {
        ad_extra_info_pb.set_com_idea_id(adv_data.com_idea_id);
        CDEBUG_LOG("ad_extra_info_pb set com_idea_id[%lu]", adv_data.com_idea_id);
    }
    if (g_switches_on(program_idea) && g_switches_on(program_idea_add_field) && FLAGS_program_idea 
            && (adv_data.is_program_idea 
                    || (g_switches_on(prog_super_framework) && adv_data.is_prog_adv))) {
        try{
            bsl::string prog_pic_id_str;
            prog_pic_id_str.clear();
            for (uint32_t i = 0; i < adv_data.program_pic_id.size(); ++i) {
                if (i == 0) {
                    prog_pic_id_str.appendf("%lu", adv_data.program_pic_id[i]);
                } else {
                    prog_pic_id_str.appendf(",%lu", adv_data.program_pic_id[i]);
                }
                CDEBUG_LOG("add program pic id[%lu]", adv_data.program_pic_id[i]);
            }
            uint32_t pic_set_32 = boost::lexical_cast<uint32_t>(adv_data.is_picture_set);
            uint32_t is_prog_32 = boost::lexical_cast<uint32_t>(adv_data.is_program_idea);
            if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
                is_prog_32 = 1;
            }
            ad_extra_info_pb.set_prog_title_id(adv_data.program_title_id);
            ad_extra_info_pb.set_prog_pic_id(prog_pic_id_str.c_str());
            ad_extra_info_pb.set_is_pic_set(pic_set_32);
            ad_extra_info_pb.set_is_prog(is_prog_32);
            CDEBUG_LOG("ad_extra_info_pb set prog_title_id[%lu]", adv_data.program_title_id);
            CDEBUG_LOG("ad_extra_info_pb set prog_pic_id[%s]", prog_pic_id_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set is_pic_set[%u]", pic_set_32);
            CDEBUG_LOG("ad_extra_info_pb set is_prog[%u]", is_prog_32);
            if (g_switches_on(add_video_sign_to_als)) {
                bsl::string video_sign_str_tmp;
                video_sign_str_tmp.clear();
                video_sign_str_tmp.appendf("%lu", adv_data.program_video_sign);
                ad_extra_info_pb.set_prog_video_sign(video_sign_str_tmp.c_str());
                uint32_t prog_strategy = adv_data.program_strategy;
                //for prog_super_framework, if is_prog_adv, archi_tag is already in program_strategy
                if (g_switches_on(program_architecture_master_base)
                 && g_switches_on(arch_master_reset_prog_strategy_print_log)
                 && !(g_switches_on(prog_super_framework) && adv_data.is_prog_adv)) {
                    // 二进制1~10为用于存储原program_strategy值，11~20位存储建筑大师策略archi_tag值
                    prog_strategy += adv_data.archi_tag << 10;
                    CDEBUG_LOG("als adv[%lu] archi_tag[%u] prog_strategy ori_val[%u], reset_val[%u]",
                            adv_data.idea_id, adv_data.archi_tag, adv_data.program_strategy, prog_strategy);
                }
                ad_extra_info_pb.set_prog_strategy(prog_strategy);
                ad_extra_info_pb.set_prog_video_id(adv_data.program_video_id);
            }
            
            if (g_switches_on(add_prog_comb_id)) {
                bsl::string comb_id_str_tmp;
                comb_id_str_tmp.clear();
                comb_id_str_tmp.appendf("%lu", adv_data.prog_comb_id);
                ad_extra_info_pb.set_prog_comb_id(comb_id_str_tmp.c_str());
            }

        } catch(...) {
            CWARNING_LOG("add prog field to ad_extra_info_pb failed!");    
        }
    }

    if (adv_data.is_program_idea && g_switches_on(prog_stage_add_to_tianlu)
            || (g_switches_on(prog_super_framework) && adv_data.is_prog_adv)) {
        ad_extra_info_pb.set_prog_stage(adv_data.prog_stage_comb);
        CDEBUG_LOG("ad_extra_info_pb set prog_stage[%u]", adv_data.prog_stage_comb);
    }

    if (g_switches_on(add_style_json)) {
        ad_extra_info_pb.set_transfer_style(adv_data.transfer_style);
    }

    ad_extra_info_pb.set_subject_sign(adv_data.subject.c_str());
    CDEBUG_LOG("ad_extra_info_pb set subject_sign[%s]",
            ad_extra_info_pb.subject_sign().c_str());

    ad_extra_info_pb.set_ad_pic_width(adv_data.ad_pic_width);
    ad_extra_info_pb.set_ad_pic_height(adv_data.ad_pic_height);
    CDEBUG_LOG("ad_extra_info_pb set ad_pic_width[%u] ad_pic_height[%u]", 
            adv_data.ad_pic_width, adv_data.ad_pic_height);
    
    if (g_switches_on(sb_client_freq_control_subject)) {
        ad_extra_info_pb.set_freq_control_field(adv_data.subject.c_str());
        CDEBUG_LOG("ad_extra_info_pb set freq_control_field subject[%s]", 
                adv_data.subject.c_str());
    }
    
    if (g_switches_on(sb_client_freq_control_brand)) {
        ad_extra_info_pb.set_freq_control_field(adv_data.brand.c_str());
        CDEBUG_LOG("ad_extra_info_pb set freq_control_field brand[%s]", 
                adv_data.brand.c_str());
    }

    if (g_switches_on(sb_client_freq_control_userid)) {
        try {
            std::string user_id_str = boost::lexical_cast<std::string>(adv_data.user_id);
            ad_extra_info_pb.set_freq_control_field(user_id_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set freq_control_field user_id_str[%s]", 
                    user_id_str.c_str());
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media package freq_control_field error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("return media package to tianlu freq_control_field error.");
        }
    }

    if (g_switches_on(sb_client_freq_control_planid)) {
        try {
            std::string plan_id_str = boost::lexical_cast<std::string>(adv_data.plan_id);
            ad_extra_info_pb.set_freq_control_field(plan_id_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set freq_control_field plan_id_str[%s]", 
                    plan_id_str.c_str());
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media package freq_control_field error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("return media package to tianlu freq_control_field error.");
        }
    }
    
    if (g_switches_on(sb_client_freq_control_title_sign)) {
        try {
            std::string title_sign_str = boost::lexical_cast<std::string>(adv_data.title_sign);
            ad_extra_info_pb.set_freq_control_field(title_sign_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set freq_control_field title_sign_str[%s]", 
                    title_sign_str.c_str());
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media package freq_control_field error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("return media package to tianlu freq_control_field error.");
        }
    }

    if (g_switches_on(sb_client_freq_control_ideaid)) {
        try {
            std::string idea_id_str = boost::lexical_cast<std::string>(adv_data.idea_id);
            ad_extra_info_pb.set_freq_control_field(idea_id_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set freq_control_field idea_id_str[%s]", 
                    idea_id_str.c_str());
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media package freq_control_field error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("return media package to tianlu freq_control_field error.");
        }
    }
    

    if (g_switches_on(media_package_to_tianlu)) {
        try {
            std::string tagid = boost::lexical_cast<std::string>(adv_data.media_package_tag);
            std::string tagversion = boost::lexical_cast<std::string>(adv_data.media_package_tag_version);
            ad_extra_info_pb.set_media_package_tag(tagid.c_str());
            ad_extra_info_pb.set_media_package_tag_version(tagversion.c_str());
            CDEBUG_LOG("media package to tianlu tagid [%s] version[%s]", tagid.c_str(), tagversion.c_str());
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media package error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("return media package to tianlu error.");
        }
    }

    if (g_switches_on(ocpc_deep_trans_info_to_tianlu)) {
        if (adv_data.is_ocpc_deep_mt) {
            ad_extra_info_pb.set_is_ocpc_deep(1);
        } else {
            ad_extra_info_pb.set_is_ocpc_deep(0);
        }
        ad_extra_info_pb.set_deep_trans_type(adv_data.deep_trans_type);
        ad_extra_info_pb.set_deep_ocpc_bid(adv_data.deep_ocpc_bid);
        CDEBUG_LOG("ad_extra_info_pb set is_ocpc_deep[%u] deep_trans_type[%u] deep_ocpc_bid[%u]",
                ad_extra_info_pb.is_ocpc_deep(), ad_extra_info_pb.deep_trans_type(), ad_extra_info_pb.deep_ocpc_bid());
    }
    if (g_switches_on(parse_deep_ocpc_status)) {
        ad_extra_info_pb.set_deep_ocpc_status(adv_data.deep_ocpc_status);
        CDEBUG_LOG("ad_extra_info_pb set deep_ocpc_status[%u]", ad_extra_info_pb.deep_ocpc_status());
    }
    if (g_switches_on(parse_roi_info)) {
        ad_extra_info_pb.set_roi_ratio(adv_data.roi_ratio);
        ad_extra_info_pb.set_use_roi(adv_data.use_roi);
        ad_extra_info_pb.set_roi_ocpc_bid(adv_data.roi_ocpc_bid);
        CDEBUG_LOG("ad_extra_info_pb set roi_ratio[%u] use_roi[%u] roi_ocpc_bid[%u]",
                ad_extra_info_pb.roi_ratio(), ad_extra_info_pb.use_roi(), ad_extra_info_pb.roi_ocpc_bid());
    }
    if (g_switches_on(ocpc_deep_from)) {
        ad_extra_info_pb.set_ocpc_deep_from(adv_data.ocpc_deep_from);
        CDEBUG_LOG("ad_extra_info_pb set ocpc_deep_from[%u]", ad_extra_info_pb.ocpc_deep_from());
    }

    if (g_switches_on(fix_parse_deep_ad_feedback_info)) {
        ad_extra_info_pb.set_reach_adjust_coe_tag(adv_data.reach_adjust_coe_tag);
        ad_extra_info_pb.set_ocpc_deep_feedback_coef(adv_data.ocpc_deep_ad_coef);
        ad_extra_info_pb.set_ocpc_shallow_feedback_coef(adv_data.shallow_reach_adjust_coe);
        ad_extra_info_pb.set_reach_adjust_coe(adv_data.reach_adjust_coe);
        CDEBUG_LOG("fix ad_extra_info_pb set reach_adjust_coe_tag[%u] ocpc_deep_feedback_coef[%0.3f]"
                " ocpc_shallow_feedback_coef[%0.3f] reach_adjust_coe[%0.3f]", adv_data.reach_adjust_coe_tag, 
                adv_data.ocpc_deep_ad_coef, adv_data.shallow_reach_adjust_coe, adv_data.reach_adjust_coe);
    }

    if (g_switches_on(bsdeeproiq_value_to_tianlu)) {
        ad_extra_info_pb.set_bsdeeproiq_value(adv_data.bsdeeproiq_value);
        CDEBUG_LOG("ad_extra_info_pb set bsdeeproiq_value[%u]", ad_extra_info_pb.bsdeeproiq_value());
    }

    if (g_switches_on(deep_bid_info_to_tainlu)) {
        ad_extra_info_pb.set_ocpc_deep_bid_weight(adv_data.ocpc_deep_bid_weight);
        ad_extra_info_pb.set_shallow_bid(adv_data.shallow_bid);
        ad_extra_info_pb.set_deep_bid(adv_data.deep_bid);
        CDEBUG_LOG("ad_extra_info_pb set ocpc_deep_bid_weight[%f], shallow_bid[%u], deep_bid[%u]", 
                ad_extra_info_pb.ocpc_deep_bid_weight(), ad_extra_info_pb.shallow_bid(), ad_extra_info_pb.deep_bid());
    }

    
    if (g_switches_on(enable_set_ori_ad_cpm)) {
        ad_extra_info_pb.set_ori_ad_cpm(adv_data.bes_ori_ad_cpm);
    
    } else {
        ad_extra_info_pb.set_ori_ad_cpm(adv_data.ori_ad_cpm);
    }

    if (g_switches_on(media_id_to_tianlu)) {
        try {

            if (g_switches_on(media_id_update_in_als) && adv_data.replaced_media_id != 0) {
                std::string mediaid = boost::lexical_cast<std::string>(adv_data.replaced_media_id);
                ad_extra_info_pb.set_media_id(mediaid.c_str());
                CDEBUG_LOG("replaceed_media_id to tianlu is [%s]", mediaid.c_str());
            } else {
                std::string mediaid =boost::lexical_cast<std::string>(aspreq_data.media_id);
                ad_extra_info_pb.set_media_id(mediaid.c_str());
                CDEBUG_LOG("media_id to tianlu is [%s]", mediaid.c_str());
            }
        } catch (bsl::Exception& cre) {
            CWARNING_LOG("return tianlu media_id error:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("transport media_id to tianlu error");
        }
    }

    if (g_switches_on(add_video_duration_switch)) {
        ad_extra_info_pb.set_video_duration(adv_data.video_duration);
        CDEBUG_LOG("ad_extra_info_pb set video_duration[%d]", adv_data.video_duration);
    }

    if (g_switches_on(preconvq_to_tianlu)) {
        ad_extra_info_pb.set_preconvq(adv_data.preconvq);
        ad_extra_info_pb.set_preconvq_bid_ratio(adv_data.preconvq_bid_ratio);
        CDEBUG_LOG("ad_extra_info_pb set preconvq[%u] preconvq_bid_ratio[%f]",
                   ad_extra_info_pb.preconvq(), ad_extra_info_pb.preconvq_bid_ratio());
    }

    ad_extra_info_pb.set_is_rta(adv_data.is_rta);
    CDEBUG_LOG("add is_rta[%u] to tianlu", adv_data.is_rta);
    
    ad_extra_info_pb.set_is_bes_coldboot(adv_data.is_bes_cold_boot);
    CDEBUG_LOG("add is_bes_coldboot[%d] to tianlu", adv_data.is_bes_cold_boot);

    if (g_switches_on(bes_feedas_log_update_cache)) {
        ad_extra_info_pb.set_is_cache(adv_data.is_cache);
        CDEBUG_LOG("bes_feedas_log_update(als): set is_cache[%d]", adv_data.is_cache);
    }
    if (g_switches_on(als_add_rta_exp_value)) {
        if (adv_data.rta_expid != 0) {
            ad_extra_info_pb.set_rta_exp_id(adv_data.rta_expid);
            CDEBUG_LOG("adv user[%lu] set alslog rta_exp_id[%lu]",
                                    adv_data.user_id, adv_data.rta_expid);
        }
        if (adv_data.rta_custom_exp_id != 0) {
            ad_extra_info_pb.set_rta_custom_exp_id(adv_data.rta_custom_exp_id);
            CDEBUG_LOG("adv user[%lu] set alslog rta_custom_exp_id[%lu]",
                                    adv_data.user_id, adv_data.rta_custom_exp_id);
        }
        ad_extra_info_pb.set_rta_bid_rise(adv_data.rta_bid_rise);
        CDEBUG_LOG("adv user[%lu] set alslog rta_bid_rise[%f]",
                                adv_data.user_id, adv_data.rta_bid_rise);
    }
    if (g_switches_on(bes_feedas_log_update_rta)) {
        ad_extra_info_pb.set_is_rta_use_cache(adv_data.is_rta_use_cache);
        CDEBUG_LOG("bes_feedas_log_update(als): set is_rta_use_cache[%d]", adv_data.is_rta_use_cache);
        ad_extra_info_pb.set_bes_cold_boot_cpm_decay(adv_data.bes_cold_boot_cpm_decay);
        CDEBUG_LOG("bes_feedas_log_update(als): set bes_cold_boot_cpm_decay[%lu]",
            adv_data.bes_cold_boot_cpm_decay);
        ad_extra_info_pb.set_is_bes_cold_boot_rank_first(adv_data.is_bes_cold_boot_rank_first);
        CDEBUG_LOG("bes_feedas_log_update(als): set is_bes_cold_boot_rank_first[%d]",
            adv_data.is_bes_cold_boot_rank_first);
    } 

    if (g_switches_on(enable_bes_adcpm_divid_v4)){
        ad_extra_info_pb.set_sjh_appid(td.bes_adcpm_flow_type);
        CDEBUG_LOG("ad_extra_info_pb set sjh_appid[%u]", td.bes_adcpm_flow_type);
    }
    else {
        ad_extra_info_pb.set_sjh_appid(adv_data.sjh_appid);
        CDEBUG_LOG("ad_extra_info_pb set sjh_appid[%d]", adv_data.sjh_appid);
    }

    // 设置not true view逻辑中的广告标识
    // 1 uc fail, 2true view
    if (!td.is_usercenter_succ) {
        ad_extra_info_pb.set_ad_dup_reason(1);
    } else if (adv_data.is_not_true_view_filter) {
        ad_extra_info_pb.set_ad_dup_reason(2);
    }
    CDEBUG_LOG("ad_extra_info_pb set ad_dup_reason[%u]", ad_extra_info_pb.ad_dup_reason());

    // 设置us中推荐理由sign
    // mengyuwei: 字段复用
    if (g_switches_on(rec_reason_us_freq_data)) {
        if (g_switches_on(bes_bidding_ee_v1)) {
            bsl::string rec_reason_sign_str;
            rec_reason_sign_str.appendf("%u", adv_data.ee_fc_label);
            rec_reason_sign_str.appendf("_%.6f", adv_data.ee_ratio);
            rec_reason_sign_str.appendf("_%.6f", adv_data.ori_fc_ratio);
            rec_reason_sign_str.appendf("_%.6f", adv_data.ee_fc_ratio);
            rec_reason_sign_str.appendf("_%u", adv_data.ee_fc_adcpm);
            if (g_switches_on(enable_unified_division)) {
                rec_reason_sign_str.appendf("_%.4f", adv_data.explore_ratio);
                rec_reason_sign_str.appendf("_%.4f", adv_data.mt_comp_ad_cpm_ratio);
                CDEBUG_LOG("ad_extra_info_pb set adv[%llu] explore_ratio[%.4f] "
                    "mt_comp_ad_cpm_ratio[%.4f]", adv_data.idea_id, adv_data.explore_ratio,
                    adv_data.mt_comp_ad_cpm_ratio);
            }
            if (g_switches_on(enable_ctr_ratio_explore)) {
                rec_reason_sign_str.appendf("_%.2f", td.pv_ee_ratio);
                rec_reason_sign_str.appendf("_%.2f", adv_data.ctr_ee_ratio);
                CDEBUG_LOG("ad_extra_info_pb set adv[%llu] pv_ee_ratio[%.4f] "
                    "ctr_ee_ratio[%.4f]", adv_data.idea_id, td.pv_ee_ratio,
                    adv_data.ctr_ee_ratio);
            }

            ad_extra_info_pb.set_rec_reason_sign(rec_reason_sign_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set adv[%llu] rec_reason_sign[%s]", 
                    adv_data.idea_id, rec_reason_sign_str.c_str());
        } else {
            bsl::string rec_reason_sign_str;
            rec_reason_sign_str.appendf("%lu", adv_data.rec_reason_sign);
            ad_extra_info_pb.set_rec_reason_sign(rec_reason_sign_str.c_str());
            CDEBUG_LOG("ad_extra_info_pb set rec_reason_sign[%lu]", adv_data.rec_reason_sign);
        }
    }
    
    if (adv_data.is_deeplink == 1) {
        ad_extra_info_pb.set_app_name_for_iqiyi(adv_data.package_name_for_iqiyi);
        CDEBUG_LOG("bes add appname_for_iqy user_id[%u] package_name[%s]",
            adv_data.user_id, adv_data.package_name_for_iqiyi.c_str());
    } 

    if (!g_switches_on(enable_adcpm_divid_info_als) && g_switches_on(enable_hot_tag_us_freq_data)) {
        bsl::string hot_tag_sign_str;
        hot_tag_sign_str.appendf("%lu", adv_data.hot_tag_sign);
        ad_extra_info_pb.set_hot_tag_sign(hot_tag_sign_str.c_str());
        CDEBUG_LOG("ad_extra_info_pb set hot_tag_sign[%lu]", adv_data.hot_tag_sign);
    }

    if (g_switches_on(enable_adcpm_divid_info_als)) {
        bsl::string hot_tag_sign_str;
        hot_tag_sign_str.appendf("DqnBegin_%s_DqnEnd", adv_data.adcpm_divid_info.c_str());
        ad_extra_info_pb.set_hot_tag_sign(hot_tag_sign_str.c_str());
        CDEBUG_LOG("print_adcpm_divid_info: [%s]", hot_tag_sign_str.c_str());
    }

    //zhongcao, add article nid and sign
    //enable_zc_adv_nid
    if (g_switches_on(enable_zc_adv_nid)) {
        CDEBUG_LOG("DYNC_enable_zc_adv_nid is valid!");
        //1.从请求中拿到srcid
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        //2.从配置中拿到允许的srcid列表
        std::string zhongcao_srcids = PD()->global_params_conf->zhongcao_srcids();
        //3.srcids进入允许列表并且refresh_state存在的时候
        if (is_src_in_config(zhongcao_srcids, src_id) && aspreq_data.refresh_state[0] != '-') {
            ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
            int nid_rank = adv_data.rank - 1;
            if (cur_ctx->zc_adv_nid.size() > nid_rank && cur_ctx->zc_adv_article_sign.size() == cur_ctx->zc_adv_nid.size()) {
                bsl::string article_nid_temp = cur_ctx->zc_adv_nid[nid_rank];
                bsl::string article_sign_temp = cur_ctx->zc_adv_article_sign[nid_rank];
                if (article_nid_temp != "" && article_nid_temp != "-") {
                    ad_extra_info_pb.set_article_nid(article_nid_temp.c_str());
                    ad_extra_info_pb.set_article_sign(article_sign_temp.c_str());
                    uint64_t unit_id = adv_data.unit_id;
                    CDEBUG_LOG("unitid[%lu], article_nid[%s], article_sign[%s]", unit_id, article_nid_temp.c_str(), article_sign_temp.c_str());
                }
            } 
        }
    }
    
    // zhongcao_article_tag
    if (g_switches_on(zhongcao_article_tag)) {
        CDEBUG_LOG("DYNC_zhongcao_article_tag is valid!");
        //1.从请求中拿到srcid
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        //2.从配置中拿到允许的srcid列表
        std::string zhongcao_srcids = PD()->global_params_conf->zhongcao_srcids();
        //3.srcids进入允许列表并且refresh_state存在的时候
        if (is_src_in_config(zhongcao_srcids, src_id) && aspreq_data.refresh_state[0] != '-') {
            CDEBUG_LOG("zhongcao valid src config and zhongcao refresh_stateis not empty!");
            std::string refresh_state_temp = td.aspreq_data.refresh_state;
            std::string refresh_state_white_list = PD()->global_params_conf->zc_refresh_state_white_list();
            std::string refresh_state_black_list = PD()->global_params_conf->zc_refresh_state_black_list();
            uint32_t adv_position_step_temp = PD()->global_params_conf->zhongcao_adv_position_step();
            //判断是否展现种草文
            bool zc_match_flag = false; //广告是否展现种草文的标志值
            if (adv_data.rank != 1) { //不是第一位的广告，可以展现种草文
                zc_match_flag = true; 
            } else { //对于第一位广告的情况 
                if (is_refresh_state_in_config(refresh_state_white_list, refresh_state_temp)) {
                    zc_match_flag = true; //只有"上滑刷新"状态可以出第一位广告的种草文
                } else {
                    zc_match_flag = false;
                }
            }
            if (zc_match_flag) {
                CDEBUG_LOG("zhongcao valid refresh_state!");
                ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
                cur_ctx->zhongcao_ad_cnt++;
                uint64_t unit_id = adv_data.unit_id;
                const feed::feedas::new_dict::z::AdUnitidToArticleInfoDict::V* ad_unitid_to_article_info_ptr = NULL;
                //判断unit_id在词表中是否存在
                if ((ad_unitid_to_article_info_ptr = AdUnitidToArticleInfoDict::seek(unit_id)) != NULL) {
                    CDEBUG_LOG("zhongcao valid unit_id found");
                    cur_ctx->zhongcao_unitid_in_cnt++;
                    if (ad_unitid_to_article_info_ptr->article_nid_size() == ad_unitid_to_article_info_ptr->article_sign_size()) {
                        CDEBUG_LOG("zhongcao valid unit_id found and valid dict data!");
                        //同一个请求中广告匹配的种草文去重
                        for (uint32_t article_nid_i = 0; \
                            article_nid_i < (uint32_t)ad_unitid_to_article_info_ptr->article_nid_size(); article_nid_i++) {
                            bsl::string article_nid = ad_unitid_to_article_info_ptr->article_nid(article_nid_i).c_str();
                            bsl::string article_sign = ad_unitid_to_article_info_ptr->article_sign(article_nid_i).c_str();
                            if (cur_ctx->selected_nid.find(article_nid) == cur_ctx->selected_nid.end() && is_nid_time_valid(article_nid)) {
                                CDEBUG_LOG("zhongcao valid article_nid found!");
                                cur_ctx->zhongcao_nid_valid_cnt++;
                                ad_extra_info_pb.set_article_nid(article_nid.c_str());
                                ad_extra_info_pb.set_article_sign(article_sign.c_str());
                                cur_ctx->selected_nid.insert(article_nid);
                                CDEBUG_LOG("set ad_extra_info article_nid[%s], set ad_extra_info article_sign[%s]", \
                                        ad_extra_info_pb.article_nid().c_str(), \
                                        ad_extra_info_pb.article_sign().c_str());
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    ad_extra_info_pb.set_trade1_meg(adv_data.trade1_meg);
    ad_extra_info_pb.set_trade1_meg_name(adv_data.trade1_meg_name);
    CDEBUG_LOG("tianlu add trade1_meg[%u], trade1_meg_name[%s]",
               ad_extra_info_pb.trade1_meg(), ad_extra_info_pb.trade1_meg_name().c_str());

    ad_extra_info_pb.set_dislike_qianka_trade1_meg(adv_data.trade1_meg);
    ad_extra_info_pb.set_dislike_qianka_trade1_meg_name(adv_data.trade1_meg_name);
    CDEBUG_LOG("tianlu add dislike_qianka_trade1_meg[%u], dislike_qianka_trade1_meg_name[%s]",
               ad_extra_info_pb.dislike_qianka_trade1_meg(), ad_extra_info_pb.dislike_qianka_trade1_meg_name().c_str());
    bsl::string entity_list_info;
    const std::string& tianlu_dislike_info_black_trade = PD()->global_params_conf->tianlu_dislike_info_black_trade();
    bool need_send_entity_info = !is_meg_in_config(tianlu_dislike_info_black_trade, adv_data.trade1_meg);
    if (need_send_entity_info) {
        for (int i = 0; i < adv_data.entity_item_list.size(); i++) {
            entity_list_info.appendf("%s,", adv_data.entity_item_list[i].entity_tag.c_str());
            CDEBUG_LOG("tianlu add entity tag [%s]", entity_list_info.c_str());
        }

        entity_list_info = entity_list_info.substr(0, entity_list_info.length() - 1); // 去掉末尾的","
    }
    ad_extra_info_pb.set_dislike_qianka_feed_ad_entity_tag(entity_list_info.c_str());
    CDEBUG_LOG("tianlu set dislike_qianka_feed_ad_entity_tag[%s]", entity_list_info.c_str());
    
    if (g_switches_on(add_customer_id_and_doc_id)) {
        CDEBUG_LOG("execute add customer_id process");
        ad_extra_info_pb.set_customer_id(std::to_string(adv_data.entity_id_new));
        CDEBUG_LOG("tianlu add customer_id[%s]", ad_extra_info_pb.customer_id().c_str());

        CDEBUG_LOG("execute add doc_id process");
        ad_extra_info_pb.set_doc_id(adv_data.doc_id);
        CDEBUG_LOG("tianlu add doc_id[%s]", ad_extra_info_pb.doc_id().c_str());
    }

    if (CommentTradeBlacklistDict::seek(adv_data.trade2_meg) == NULL) {
        if (CommentUserBlacklistDict::seek(adv_data.user_id) == NULL) {
            ad_extra_info_pb.set_is_show_comment(1);// set 1 to show
            CDEBUG_LOG("trade2_meg[%u] does not hit blacklist, user_id[%u] does not hit blacklist, set is_show_comment=1",
                    adv_data.trade2_meg, adv_data.user_id);
        } else {
            ad_extra_info_pb.set_is_show_comment(0);// set 0 to forbid show
            CDEBUG_LOG("trade2_meg[%u] does not hit blacklist, user_id[%u] hits blacklist, set is_show_comment=0",
                    adv_data.trade2_meg, adv_data.user_id);
        }
    } else {
        ad_extra_info_pb.set_is_show_comment(0);// set 0 to forbid show
        CDEBUG_LOG("trade2_meg[%u] hits blacklist, set is_show_comment=0", adv_data.trade2_meg);
    }

    if(g_switches_on(add_ocpc_feedback_ovl)) {
        if (g_switches_on(feedback_distinguish_low_epvq) && 
                g_switches_on(predictor_degraded_by_epvq) && td.elastic_manager.flow_degraded_desc() == NULL) {
            CDEBUG_LOG("predictor_degraded_by_epvq high epvq flow do not need ocpc_feedback_ovl");
        } else {
            CDEBUG_LOG("execute add bes_ocpc_feedback_ovl process");
            ad_extra_info_pb.set_bes_ocpc_feedback_ovl(
                    PD()->global_params_conf->bes_ocpc_feedback_ovl());
            CDEBUG_LOG("userid[%d] in bes_ocpc_feedback_ovl[%u]", adv_data.user_id,
                    PD()->global_params_conf->bes_ocpc_feedback_ovl());

            if (g_switches_on(ocpc_feedback_ovl_to_als_log)) {
                const uint32_t& bes_ocpc_feedback_ovl = PD()->global_params_conf->bes_ocpc_feedback_ovl();
                ad_extra_info_pb.set_getui_applist_flag(bes_ocpc_feedback_ovl);
                CDEBUG_LOG("ad_extra_info_pb set bes_ocpc_feedback_ovl[%u], adv[%lu]", bes_ocpc_feedback_ovl, adv_data.idea_id);
            }
        }
    }

    if(g_switches_on(add_adx_feedback_als)) {
        CDEBUG_LOG("execute add bes_adx_feedback_ovl process");
        ad_extra_info_pb.set_price_before_ecom_direct(
                PD()->global_params_conf->bes_adx_feedback_ovl());
        CDEBUG_LOG("ad_extra_info_pb set bes_adx_feedback_ovl[%u], adv[%lu]", 
                PD()->global_params_conf->bes_adx_feedback_ovl(), adv_data.idea_id);
    }

    if(g_switches_on(add_adx_ctrqcali_ovl)) {
        CDEBUG_LOG("execute add bes_adx_ctrqcali_ovl process");
        ad_extra_info_pb.set_has_league(
                PD()->global_params_conf->bes_adx_ctrqcali_ovl());
        CDEBUG_LOG("ad_extra_info_pb set bes_adx_ctrqcali_ovl[%u], adv[%lu]", 
                PD()->global_params_conf->bes_adx_ctrqcali_ovl(), adv_data.idea_id);
    }
    
    
    if (g_switches_on(bes_add_remain_deeproiq_log)) {
        ad_extra_info_pb.set_bes_remain_deeproiq(adv_data.remain_deeproiq);
        CDEBUG_LOG("ad_extra_info_pb set bes_remain_deeproiq[%u], adv[%lu]",
                adv_data.remain_deeproiq, adv_data.idea_id);
    }
    
    if (g_switches_on(bes_tianlu_add_projecti_id)) {
        ad_extra_info_pb.set_project_id(adv_data.project_id);
        CDEBUG_LOG("ad_extra_info_pb set project_id[%lu], adv[%lu]",
                adv_data.project_id, adv_data.idea_id);
    }

    if (g_switches_on(enable_asn_expand)) {
        ad_extra_info_pb.set_bes_asn_augment_tag(adv_data.is_filtered_forward);
        CDEBUG_LOG("ad_extra_info_pb set bes_asn_augment_tag[%lu], adv[%lu]",
                adv_data.is_filtered_forward, adv_data.idea_id);
    }
    
    if (g_switches_on(bes_openflag_info_print)) {
        ad_extra_info_pb.set_open_flag(adv_data.open_flag);
        CDEBUG_LOG("ad_extra_info_pb set open_flag[%lu], adv[%lu]",
                adv_data.open_flag, adv_data.idea_id);
    }

    if (g_switches_on(eshop_tongtou_log_print)) {
        ad_extra_info_pb.set_etrade(adv_data.etrade);
        CDEBUG_LOG("ad_extra_info_pb set etrade[%u], adv[%lu].", adv_data.etrade, adv_data.unit_id);
    }
   
    if (g_switches_on(enable_style_optimization_log)){
        ad_extra_info_pb.mutable_template_optimize_result()->CopyFrom(adv_data.style_optimization_res);
        CDEBUG_LOG("ad_extra_info_pb set template_optimize_result[%s], adv[%lu]",
                adv_data.style_optimization_res.template_id().c_str(), adv_data.idea_id);
    }
   
    if (g_switches_on(is_add_bes_novel_price_tag)) {
        ad_extra_info_pb.set_bes_novel_price_tag(adv_data.ad_bid_layer);
        CDEBUG_LOG("ad_extra_info_pb set bes_novel_price_tag[%lu]", adv_data.ad_bid_layer);
    }

    if (g_switches_on(agile_feedback_control)) {
        if (check_agile_feed_back_flag(q_ctx, adv_data)) {
            ad_extra_info_pb.set_agile_feedback_bitmap(cur_ctx->_agile_feedback_bitmap);
            CDEBUG_LOG("ad_extra_info_pb set agile_feedback_bitmap[%u] for idea_id[%lu]",
                    cur_ctx->_agile_feedback_bitmap, adv_data.idea_id);
        }
    }

    if (g_switches_on(print_boost_info_to_als)) {
        ad_extra_info_pb.set_boost_unit_score(adv_data.boost_info.boost_unit_score);
        CDEBUG_LOG("ad_extra_info_pb set boost_unit_score[%f] for idea_id[%lu]",
            adv_data.boost_info.boost_unit_score, adv_data.idea_id);
    }

    if(g_switches_on(print_attribution_info_to_als)){
        ad_extra_info_pb.set_attribute_list(adv_data.attribute_list);
        ad_extra_info_pb.set_attribution_eshow_score(adv_data.attribution_eshow_score);
        CDEBUG_LOG("ad_extra_info_pb set attribute_list[%u] attribution_eshow_score[%u] for adv[%lu]", 
                adv_data.attribute_list, adv_data.attribution_eshow_score, adv_data.idea_id);
    }

    if (g_switches_on(add_autobid_info_to_als)) {
        ad_extra_info_pb.set_is_auto_bid(adv_data.is_auto_bid);
        ad_extra_info_pb.set_is_auto_bid_manual(adv_data.is_auto_bid_manual);
        CDEBUG_LOG("add_autobid_info_to_als adv[%llu] is_auto_bid[%d] is_auto_bid_manual[%d]", 
                adv_data.unit_id, adv_data.is_auto_bid, adv_data.is_auto_bid_manual);
    }

    if (g_switches_on(add_autobid_obid_to_logfix)) {
        bsl::string autobid_obid_str;
        if (adv_data.is_auto_bid) {
            autobid_obid_str.appendf("%lu_%lu",
            adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
        } else {
            autobid_obid_str = "0_0";
        }
        ad_extra_info_pb.set_compensate_obid(autobid_obid_str.c_str());
        CDEBUG_LOG("add_autobid_obid_to_log adv[%llu] orig_autobid_upper_bound[%lu] orig_autobid_deep[%lu] autobid_obid_str[%s]", 
                adv_data.unit_id, adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound,
                autobid_obid_str.c_str());
    } else if (g_switches_on(add_autobid_obid_to_log)) {
        bsl::string autobid_obid_str;
        autobid_obid_str = "0_0";
        if (adv_data.is_auto_bid) {
            autobid_obid_str.appendf("%lu_%lu",
            adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
        } 
        ad_extra_info_pb.set_compensate_obid(autobid_obid_str.c_str());
        CDEBUG_LOG("add_autobid_obid_to_log adv[%llu] orig_autobid_upper_bound[%lu] orig_autobid_deep[%lu]", 
                adv_data.unit_id, adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
    }

    if (g_switches_on(add_query_trigger_to_als)) {
        ad_extra_info_pb.set_query_trigger(adv_data.intent_info.query_trigger);
        CDEBUG_LOG("add_query_trigger_to_als adv[%llu] query_trigger[%s]", 
                adv_data.unit_id, adv_data.intent_info.query_trigger.c_str());
    }

    if (g_switches_on(add_static_attention_word_to_als)) {
        ad_extra_info_pb.set_static_attention_word(adv_data.static_attention_word);
        CDEBUG_LOG("add_static_attention_word_to_als adv[%llu] static_attention_word[%s]", 
                adv_data.unit_id, adv_data.static_attention_word.c_str());
    }

    if (g_switches_on(add_task_duration_to_als) && adv_data.task_duration != 0) {
        ad_extra_info_pb.set_task_duration(adv_data.task_duration);
        CDEBUG_LOG("get_excite_video_task_time adv[%u] the task_time is [%u]",
                adv_data.unit_id, adv_data.task_duration);
    }

    if (g_switches_on(bes_mvp_add_als_log)) {
        ad_extra_info_pb.set_tu_bank(adv_data.tu_bank);
        CDEBUG_LOG("als_log add tu_bank: adv[%llu] tu_bank[%lld]",
                adv_data.idea_id, adv_data.tu_bank);
    }

    if (g_switches_on(enable_clickid_rewrite)) {
        ad_extra_info_pb.set_bd_vid_for_clickid(adv_data.bd_vid_for_clickid);
        CDEBUG_LOG("als clickid rewrite adv[%llu] id[%s]",
                adv_data.idea_id, adv_data.bd_vid_for_clickid.c_str());
    }

     // 出价层级标识字段
     if(g_switches_on(enable_bid_source_into_log)) {
         ad_extra_info_pb.set_bid_source(adv_data.bid_source);
         CDEBUG_LOG("ad_extra_info_pb set bid_source[%u] for adv[%lu]", adv_data.bid_source, adv_data.unit_id);
     }

    if (g_switches_on(enable_inherit_info_to_afd) || g_switches_on(enable_one_click_inherit) 
        || g_switches_on(enable_one_click_inherit_only_q)) {
        ad_extra_info_pb.set_inherit_status(adv_data.inherit_status);
        ad_extra_info_pb.set_inheritor_state(adv_data.inheritor_state);
        CDEBUG_LOG("one_click_inherit ad_extra_info_pb set inherit_status:%u inheritor_state:%u for adv:%lu.",
                adv_data.inherit_status, adv_data.inheritor_state, adv_data.idea_id);
    }
    
    if (g_switches_on(bes_add_feedback_agg_log)) {
        ad_extra_info_pb.set_feedback_agg_tag(adv_data.feedback_agg_tag);
        ad_extra_info_pb.set_feedback_agg_id(adv_data.feedback_agg_id);
        CDEBUG_LOG("userid[%u] set feedback_agg_tag[%u] feedback_agg_id[%lu]",
                adv_data.user_id, adv_data.feedback_agg_tag, adv_data.feedback_agg_id);
    }

    if (g_switches_on(bes_add_deeproiq_and_remarketq_log)) {
        ad_extra_info_pb.set_bes_odeeproiq(adv_data.ori_deeproiq);
        CDEBUG_LOG("ad_extra_info_pb set bes_odeeproiq[%u], adv[%lu]",
                adv_data.ori_deeproiq, adv_data.idea_id);
        ad_extra_info_pb.set_bes_deeproiq(adv_data.deeproiq);
        CDEBUG_LOG("ad_extra_info_pb set bes_deeproiq[%u], adv[%lu]",
                adv_data.deeproiq, adv_data.idea_id);
        ad_extra_info_pb.set_bes_remarketq(adv_data.remarketq);
        CDEBUG_LOG("ad_extra_info_pb set bes_remarketq[%u], adv[%lu]",
                adv_data.remarketq, adv_data.idea_id);
    }
    
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    // 注意:所有的set操作都必须放在SerializeToString之前进行,在此之后的set操作都是无效的
    if (UL_LOG_DEBUG <= _el_log_level) {
        CDEBUG_LOG("ad_extra_info:%s", ad_extra_info_pb.DebugString().c_str());
    }
    std::string binary_str("");
    try {
        ad_extra_info_pb.SerializeToString(&binary_str);
        ad_res_idl.set_feedas_adv_ext_pb(binary_str.c_str(), binary_str.size());
    } AS_EXCEPT_CATCH(-1)

    return 0;
}

#undef SET_TIANLU_KV
#undef SET_TIANLU_KV_LIST

// 打包src级别asp_res
int ResponseProcessModule::pack_asp_res_src(
        im::remix::QueryContext *q_ctx, feedas_feed::asp_src_res_t* src_res_idl,
        src_adv_t& src_info)  {


    src_res_idl->set_src_id(src_info.src_id);
    src_res_idl->set_cmatch(src_info.cmatch);

    b2log::ImSrcResField im_src_res_print;
    im_src_res_print.set_cmatch(src_info.cmatch);
    std::string binary_str("");
    im_src_res_print.SerializeToString(&binary_str);
    src_res_idl->set_im_src_res_field_pb(
            binary_str.c_str(), binary_str.size());


    return 0;
}
int ResponseProcessModule::pack_ad_control(im::remix::QueryContext *q_ctx,
        feedas_feed::_asp_ad_res_control_t* ad_control) {
    CHECK_STAT((ad_control != NULL), -1,
            "failed to pack_ad_control");
    ad_control->set_ad_type(TYPE_AD_TEXT_BLOCK);
    ad_control->set_row_ranks(1);
    ad_control->set_col_ranks(1);
    ad_control->set_need_set_filesize(0);
    ad_control->set_rank(0);
    return 0;
}

int ResponseProcessModule::pack_ad_show(im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data, feedas_feed::_asp_ad_res_show_t* ad_show) {
    CHECK_STAT((ad_show != NULL), -1,
            "failed to pack_ad_show");
    // 没有飘红
    ad_show->set_title(adv_data.title.c_str());
    ad_show->set_desc1(adv_data.desc1.c_str());
    ad_show->set_desc2(adv_data.desc2.c_str());
    ad_show->set_url(adv_data.rcv_url.c_str());
    ad_show->set_show_url(null_str(adv_data.show_url));
    ad_show->set_sub_product_type(IM_FENGCHAO);
    ad_show->set_ex_url(adv_data.k_field.c_str());
    ad_show->set_land_url(adv_data.target_url);
    ad_show->set_newstyle(null_str(adv_data.mt_newstyle));
    return 0;
}

int ResponseProcessModule::pack_ad_logprint(im::remix::QueryContext *q_ctx,
            advt_data_t& adv_data, feedas_feed::_asp_ad_res_log_print_t* ad_logprint) {
    CHECK_STAT((ad_logprint != NULL), -1,
            "failed to pack_ad_logprint");
 
    ad_logprint->set_ad_id64(adv_data.winfo_id);
    ad_logprint->set_ad_id((uint32_t)(adv_data.winfo_id));
    ad_logprint->set_ad_owner(adv_data.user_id);
    ad_logprint->set_ad_price(adv_data.price());
    ad_logprint->set_match_word(adv_data.word.c_str());
    ad_logprint->set_userid(adv_data.user_id);
    ad_logprint->set_ideaid(adv_data.idea_id);

    // ad_cpm
    uint64_t ad_cpm = 0;
    if (g_switches_on(calc_ad_cpm)) {
        ad_cpm = adv_data.ad_cpm;
        CDEBUG_LOG("adv[%lu] ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else if (adv_data.bid_type == CPM_BID_TYPE
            || adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        ad_cpm = (uint64_t)(adv_data.price * (Q_FACTOR / 1000));
        CDEBUG_LOG("cpm_adv[%lu] calc ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else {
        ad_cpm = (uint64_t)(adv_data.price * adv_data.ctrq);
    }
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (cur_ctx && cur_ctx->ad_cpm_coefficient > 0) {
        ad_cpm = (uint64_t)(ad_cpm * cur_ctx->ad_cpm_coefficient);
        CDEBUG_LOG("ad_cpm_coefficient[%f], ad_cpm[%lu]", cur_ctx->ad_cpm_coefficient, ad_cpm);
    }
    CDEBUG_LOG("ad_logprint ideaid[%lu] ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    ad_logprint->set_ad_cpm(ad_cpm);

    b2log::ImAdResField im_ad_print;
    pack_ad_res_field(q_ctx, adv_data, im_ad_print);

    std::string binary_str("");
    im_ad_print.SerializeToString(&binary_str);
    CDEBUG_LOG("im_ad_print:%s",
            im_ad_print.DebugString().c_str());

    ad_logprint->set_im_ad_res_field_pb(binary_str.c_str(), binary_str.size());

    return 0;
}

extern void del_json_key(bsl::var::IVar& json_dict, char *key);
int ResponseProcessModule::pack_ad_res_field(im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data, b2log::ImAdResField& im_ad_print) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    bsl::string logstr;
    im_ad_print.set_adtype(adv_data.ad_type);
    im_ad_print.set_ideaid(adv_data.idea_id);
    im_ad_print.set_unitid(adv_data.unit_id);
    im_ad_print.set_planid(adv_data.plan_id);
    im_ad_print.set_userid(adv_data.user_id);
    im_ad_print.set_wordid(adv_data.word_id);
    im_ad_print.set_bid(adv_data.bid());

    im_ad_print.set_ocpc_lab_status(adv_data.ocpc_lab_status);
    im_ad_print.set_ocpc_plus_strategy_type(adv_data.ocpc_plus_strategy_type);
    im_ad_print.set_mining_type(adv_data.mining_type);
    CDEBUG_LOG("adv ocpc_lab_status[%u] set asplog im_ad_print ocpc_lab_status[%u]",
                adv_data.ocpc_lab_status, im_ad_print.ocpc_lab_status());
    CDEBUG_LOG("adv ocpc_plus_strategy_type[%u] set asplog im_ad_print ocpc_plus_strategy_type[%u]",
                adv_data.ocpc_plus_strategy_type, im_ad_print.ocpc_plus_strategy_type());
    CDEBUG_LOG("adv mining_type[%u] set asplog im_ad_print mining_type[%u]",
                adv_data.mining_type, im_ad_print.mining_type());
    if (adv_data.is_rta) {
        im_ad_print.set_rta_user_score(adv_data.rta_user_score);
        CDEBUG_LOG("adv idea_id[%lu] set rta_user_score[%u]",
                   adv_data.idea_id, adv_data.rta_user_score);
    }
    
    if (g_switches_on(use_qcache)) {
         im_ad_print.set_cache_adv_type(adv_data.cache_adv_type);
         CDEBUG_LOG("adv idea_id[%lu] set cache_adv_type[%u]",
                   adv_data.idea_id, adv_data.cache_adv_type);
    }

    if (g_switches_on(enable_add_ad_app_id_to_asp_log)){
        uint64_t adappid_from_json_apkname = 0;
        if (!adv_data.adappid_from_json_apkname.empty() && adv_data.adappid_from_json_apkname != "-"){
            adappid_from_json_apkname = strtoul(adv_data.adappid_from_json_apkname.c_str(), NULL, 0);
        }
        im_ad_print.set_ad_app_id(adappid_from_json_apkname);
        CDEBUG_LOG("set_ad_app_id is [%s]",adv_data.adappid_from_json_apkname.c_str());
    }

    if(g_switches_on(enable_style_optimization_log)){
        std::string style_optimization_res_str;
        adv_data.style_optimization_res.SerializeToString(&style_optimization_res_str);
        if(style_optimization_res_str.size() > 0){
            std::string style_optimization_res_base64_str;
            base::Base64Encode(style_optimization_res_str, &style_optimization_res_base64_str);
            im_ad_print.set_style_optimization_res(style_optimization_res_base64_str);
            CDEBUG_LOG("adv idea_id[%lu] set_style_optimization_res is [%s]", adv_data.idea_id, style_optimization_res_base64_str.c_str());
        }
    }

    if (g_switches_on(add_eshop_type) && (g_switches_on(nad_enable_eshoptype) || adv_data.ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE ||
                adv_data.ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE)) {
        im_ad_print.set_eshop_type(adv_data.eshop_type);
        CDEBUG_LOG("adv idea_id[%lu] set eshop_type[%s]",
                   adv_data.idea_id, adv_data.eshop_type.c_str());
    }

    if (g_switches_on(eshop_tongtou_log_print)) {
        im_ad_print.set_etrade(adv_data.etrade);
        CDEBUG_LOG("adv unitid[%lu] set etrade[%u].", adv_data.unit_id, adv_data.etrade);
    }

    if (g_switches_on(enable_fc_app_seek)) {
        im_ad_print.set_fc_app_req_type(adv_data.app_req_type);
        im_ad_print.set_fc_app_req_key(adv_data.app_req_key);
        CDEBUG_LOG("adv idea_id[%lu] set app_req_type[%lu] app_req_key[%s].", 
            adv_data.idea_id, adv_data.app_req_type, adv_data.app_req_key.c_str());
    }

    if (g_switches_on(adv_attention_xbox_request)) {
        im_ad_print.set_adv_attention(adv_data.adv_attention);
        CDEBUG_LOG("adv adv_attention[%s] set asplog im_ad_print adv_attention[%s]",
                   adv_data.adv_attention.c_str(), im_ad_print.adv_attention().c_str());
    }

    if (g_switches_on(enable_gif_ziduan_parse)) {
        set_gif_flag_asplog(q_ctx, adv_data, im_ad_print);
    }

    if (g_switches_on(enable_nov_chapter_title)) {
        set_nov_chapter_info_asplog(q_ctx, adv_data, im_ad_print);
    }

    if (g_switches_on(print_novel_webp_flag) && adv_data.is_novel_webp_ad) {
        im_ad_print.set_is_novel_webp_ad(adv_data.is_novel_webp_ad);
        CDEBUG_LOG("ad[%lu] set asplog im_ad_print.is_novel_webp_ad succeed.", adv_data.idea_id);
    }

    if (g_switches_on(ocpc_common_tag_into_asplog)) {
        im_ad_print.set_ocpc_common_tag(adv_data.ocpc_common_tag);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print ocpc_common_tag[%u]",
                   adv_data.idea_id, im_ad_print.ocpc_common_tag());
    }

    if (g_switches_on(rta_status_into_asplog)) {
        im_ad_print.set_rta_status(adv_data.rta_status);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print rta_status[%u]",
                   adv_data.idea_id, im_ad_print.rta_status());
    }

    if (g_switches_on(ufc_tag_into_asplog)) {
        im_ad_print.set_ufc_plan_type(adv_data.plan_type);
        im_ad_print.set_ufc_objective(adv_data.objective);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print ufc_plan_type[%u], ufc_objective[%u]",
                    adv_data.idea_id, im_ad_print.ufc_plan_type(), im_ad_print.ufc_objective());
    }

    // 客户体验新广告标识
    if (g_switches_on(set_new_adv_flag_into_asplog)) {
        int32_t new_adv_flag = adv_data.new_adv_flag ? 1 : 0;
        im_ad_print.set_new_adv_flag(new_adv_flag);
        CDEBUG_LOG("adv idea_id[%lu] set new_adv_flag[%u] asplog im_ad_print new_adv_flag[%u]",
                         adv_data.idea_id, adv_data.new_adv_flag, new_adv_flag);
    }

    if (g_switches_on(enable_unified_feedroiq_liveroom)) {
        b2log::LiveInfo* live_info = im_ad_print.mutable_live_info();
        auto& live_room = adv_data.live_room;
        live_info->set_live_room_id(live_room.live_room_id);
        live_info->add_live_room_anchor_id(live_room.live_room_anchor_id);
        live_info->set_live_room_start_time(live_room.live_room_start_time);
        
        if (g_switches_on(enable_liveroom_dump_field)) {
            live_info->set_live_room_title(live_room.encode_str);
            CDEBUG_LOG("liveroom. update encode str[%s]. ", live_room.encode_str.data());
        } else {
            live_info->set_live_room_title(live_room.live_room_title);
        }

        live_info->set_live_room_watch_num(live_room.live_room_watch_num);
        live_info->set_live_room_living_time(live_room.live_room_living_time);
        live_info->set_live_room_max_watch_num(live_room.live_room_max_watch_num);
        live_info->set_live_room_cmt_num(live_room.live_room_cmt_num);
        live_info->set_live_room_like_num(live_room.live_room_like_num);
        live_info->set_live_room_tbean_num(live_room.live_room_tbean_num);
        live_info->set_live_room_order_num(live_room.live_room_order_num);
        live_info->set_live_room_pay_num(live_room.live_room_pay_num);
        live_info->set_live_room_order_gmv(live_room.live_room_order_gmv);
        live_info->set_live_room_pay_gmv(live_room.live_room_pay_gmv);
        live_info->set_live_room_share_num(live_room.live_room_share_num);
        live_info->set_live_room_collect_num(live_room.live_room_collect_num);
        live_info->set_live_room_show(live_room.live_room_show);
        live_info->set_live_room_click(live_room.live_room_click);
        CDEBUG_LOG("liveroom. set asp. ");
    }
    if (g_switches_on(smart_program_page_content_fea_asplog)) {
        b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
        sp_page_content_info->set_sp_content_page_id(td.aspreq_data.sp_page_id);
        sp_page_content_info->set_sp_content_app_id(td.aspreq_data.sp_app_id);
        CDEBUG_LOG("set asplog im_ad_print page_id[%lu], app_id[%lu]",
                sp_page_content_info->sp_content_page_id(),
                sp_page_content_info->sp_content_app_id());
        sp_page_content_info->set_sp_content_title(td.aspreq_data.sp_title);
        sp_page_content_info->set_sp_content_tags(td.aspreq_data.sp_tags);
        CDEBUG_LOG("set asplog im_ad_print sp_title[%s], sp_tags[%s]",
                sp_page_content_info->sp_content_title().c_str(),
                sp_page_content_info->sp_content_tags().c_str());
        sp_page_content_info->set_sp_content_url(td.aspreq_data.sp_url);
        CDEBUG_LOG("set asplog im_ad_print sp_url[%s]",
                sp_page_content_info->sp_content_url().c_str());
        sp_page_content_info->set_sp_content_category(td.aspreq_data.sp_category);
        sp_page_content_info->set_sp_content_sub_category(td.aspreq_data.sp_sub_category);
        CDEBUG_LOG("set asplog im_ad_print category[%s], sub_category[%s]",
                sp_page_content_info->sp_content_category().c_str(),
                sp_page_content_info->sp_content_sub_category().c_str());
        sp_page_content_info->set_sp_content_category_id(td.aspreq_data.sp_category_id);
        sp_page_content_info->set_sp_content_sub_category_id(td.aspreq_data.sp_sub_category_id);
        CDEBUG_LOG("set asplog im_ad_print category_id[%u], sub_category_id[%u]",
                sp_page_content_info->sp_content_category_id(),
                sp_page_content_info->sp_content_sub_category_id());
        if (g_switches_on(smart_program_page_content_second_phase)) {
            sp_page_content_info->set_sp_content_web_url(td.aspreq_data.sp_web_url);
            sp_page_content_info->set_sp_content_wd_title(td.aspreq_data.sp_wd_title);
            CDEBUG_LOG("set asplog im_ad_print web_url[%s], wd_title[%s]",
                    sp_page_content_info->sp_content_web_url().c_str(),
                    sp_page_content_info->sp_content_wd_title().c_str());
            if (g_switches_on(smart_program_page_content_fix)) { 
                sp_page_content_info->set_sp_content_description(td.aspreq_data.sp_description);
                sp_page_content_info->set_sp_content_keywords(td.aspreq_data.sp_keywords);
                CDEBUG_LOG("set asplog im_ad_print description[%s], keywords[%s]",
                        sp_page_content_info->sp_content_description().c_str(),
                        sp_page_content_info->sp_content_keywords().c_str());
            } else {
                sp_page_content_info->set_sp_content_description(td.aspreq_data.sp_category);
                sp_page_content_info->set_sp_content_keywords(td.aspreq_data.sp_category);
                CDEBUG_LOG("set asplog im_ad_print description[%s], keywords[%s]",
                        sp_page_content_info->sp_content_description().c_str(),
                        sp_page_content_info->sp_content_keywords().c_str());
            }
        }
    }
    im_ad_print.set_mini_program_scene(td.aspreq_data.scene);
    CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print mini_program_scene[%lu]",
            adv_data.idea_id,im_ad_print.mini_program_scene());

    if (g_switches_on(xiaoyouxi_mininame) && !g_switches_on(whole_log_v2)) {
        im_ad_print.set_mini_app_hostname(td.aspreq_data.mini_name);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print mini_app_hostname[%s]",
                adv_data.idea_id,im_ad_print.mini_app_hostname().c_str());
    }

    if (g_switches_on(xiaoyouxi_mini_app_hostid)) {
        im_ad_print.set_mini_app_hostid(td.aspreq_data.mini_app_hostid);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print mini_app_hostid[%lu]",
                adv_data.idea_id,im_ad_print.mini_app_hostid());
    }
    if (g_switches_on(enable_parse_tiebainfo)) {
        std::string text = "";
        for (size_t i = 0; i < td.aspreq_data.tieba_context_tid.size(); i++) {
            try{
                if (0 == i) {
                    text = boost::lexical_cast<std::string>(td.aspreq_data.tieba_context_tid[i]);
                } else {
                    text += '#';
                    text += boost::lexical_cast<std::string>(td.aspreq_data.tieba_context_tid[i]);
                }
            } catch (const boost::bad_lexical_cast &e) {
                CFATAL_LOG("exception:%s", e.what());
                continue;
            }
        }
        CDEBUG_LOG("asp log tieba_context_tid [%s]", text.c_str());
        im_ad_print.set_tieba_context_tid(STR_DEFAULT(text.c_str(), "-"));
    }
    if (g_switches_on(add_bes_ad_cpm_log)) {
        im_ad_print.set_novel_chapter_price((uint32_t)adv_data.bes_ori_ad_cpm);
        CDEBUG_LOG("adv idea_id[%lu] set asplog bes_ori_ad_cpm[%u]",
                adv_data.idea_id, adv_data.bes_ori_ad_cpm);
    } else {
        im_ad_print.set_novel_chapter_price((uint32_t)td.aspreq_data.chapter_price);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print chapter_price[%u]",
                adv_data.idea_id,im_ad_print.novel_chapter_price());
    }

    if (g_switches_on(ad_user_model_attention_into_asplog)) {
        im_ad_print.set_ad_user_model_attention(adv_data.ad_user_model_attention);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print ad_user_model_attention[%s]",
                   adv_data.idea_id, im_ad_print.ad_user_model_attention().c_str());
    }
    if (g_switches_on(enable_coef_winq_asp)) {
        im_ad_print.set_static_attention_word(adv_data.coef_winq.c_str());
        CDEBUG_LOG("[enable_coef_winq_asp] adv idea_id[%lu] set asplog im_ad_print static_attention_word[%s]",
                         adv_data.idea_id, im_ad_print.static_attention_word().c_str());
    } else if (g_switches_on(static_attention_word_into_asplog)) {
        im_ad_print.set_static_attention_word(adv_data.static_attention_word);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print static_attention_word[%s]",
                         adv_data.idea_id, im_ad_print.static_attention_word().c_str());
    }

    if (g_switches_on(ocpc_game_mode_info_into_asplog)) {
        char value_buf[NORMAL_BUFFER_LEN] = {'\0'};
        snprintf(value_buf, NORMAL_BUFFER_LEN, "%u#%0.3f", adv_data.favor_tag,
                adv_data.favor_bidratio);
        im_ad_print.set_guide_flow_data_general(value_buf);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print ocpc_game_mode_tag_info[%s]",
                adv_data.idea_id, im_ad_print.guide_flow_data_general().c_str());
    }

    im_ad_print.set_interest_id(adv_data.interest_id);
    CDEBUG_LOG("adv user[%u] set asplog im_ad_print interest_id[%lu]",
            adv_data.user_id, im_ad_print.interest_id());


    if (g_switches_on(buy_sell_asp_log_v1)) {
        im_ad_print.set_buy_sell_bid(adv_data.buy_sell_bid_delta);
        im_ad_print.set_buy_sell_adcpm(adv_data.buy_sell_adcpm_delta);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print "
                    "buy_sell_bid_delta[%u], buy_sell_adcpm_delta",
                adv_data.idea_id, adv_data.buy_sell_bid_delta, adv_data.buy_sell_adcpm_delta);
        
        if (!g_switches_on(general_wechat_miniapp)) {
            im_ad_print.set_media_support_ability(adv_data.buy_sell_save_price);
            CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print bid_delta[%u]",
                    adv_data.idea_id, adv_data.buy_sell_save_price);
        }
    }
    if (g_switches_on(enable_winq_info_asp_v2)) {
        b2log::LiveInfo* live_info = im_ad_print.mutable_live_info();
        live_info->set_live_room_title(adv_data.winq_info.c_str());
        CDEBUG_LOG("set live_room_title[%s]", live_info->live_room_title().c_str());
    }
    
    if (g_switches_on(general_wechat_miniapp)) {
        im_ad_print.set_media_support_ability(td.aspreq_data.media_support_ability);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print media_support_ability[%u]",
                adv_data.idea_id, td.aspreq_data.media_support_ability);
    }

    if (g_switches_on(buy_sell_asp_log_v2)) {
        bsl::string log_str;

        if (g_switches_on(buy_sell_fix_temp_v5)) {
            log_str.appendf("%d_%d_%d_%d_%d_%d", 
                    td.iaa_buy_value,
                    td.iaa_freq_value,
                    adv_data.antou_freq_value,
                    0,
                    adv_data.budget_tag, adv_data.user_tag);
        } else {
            log_str.appendf("%d_%d_%d_%d", 
                    td.iaa_buy_redis.redis_response_value,
                    td.iaa_freq_redis.redis_response_value,
                    adv_data.antou_freq_value,
                    0);
        }

        if (g_switches_on(buy_sell_asp_log_v6)) {
            log_str.appendf("_%d", adv_data.skip_media_package);
        }
        im_ad_print.set_aam_info(log_str.c_str());
        CDEBUG_LOG("set_aam_info [%s]", log_str.c_str());
    }

    if (g_switches_on(buy_sell_asp_log_v3)) {
        if (g_switches_on(buy_sell_asp_log_v5)) {
            im_ad_print.set_picsign_richq(static_cast<uint32_t>(adv_data.iaa_bid_ratio * 100));
        } else {
            im_ad_print.set_ideaid_richq(static_cast<uint32_t>(adv_data.iaa_bid_ratio * 100));
        }
        im_ad_print.set_tradeid_richq(adv_data.iaa_bid_delta);
        im_ad_print.set_brand_richq(static_cast<uint32_t>(adv_data.iap_bid_ratio * 100));
        CDEBUG_LOG("set iaa and iap");
    }

    if (g_switches_on(buy_sell_asp_log_v5)) {
        for (auto iter = adv_data.multi_id_consume_list.begin(); 
                iter != adv_data.multi_id_consume_list.end(); iter++) {
            if (iter->budget_id == BES_BUDGET_ID) {
                im_ad_print.set_subject_richq(iter->plan_consume);
                im_ad_print.set_userid_richq(static_cast<uint32_t>(iter->charge_ratio * 100));
                CDEBUG_LOG("bes consume[%u], charge_ratio[%.2f]", 
                        iter->plan_consume, iter->charge_ratio);
                break;
            }
        }
        im_ad_print.set_feed_adv_position(adv_data.plan_total_consume);
        CDEBUG_LOG("feed consume[%u]", adv_data.plan_total_consume);
    }

    if (g_switches_on(buy_sell_asp_log_v9)) {
        im_ad_print.set_slideq(adv_data.recall_for_mincpm);
        CDEBUG_LOG("recall_for_mincpm[%u]", adv_data.recall_for_mincpm);
    }

    if (g_switches_on(expand_asn_log)) {
        im_ad_print.set_trans_val_type(adv_data.filter_id);
        CDEBUG_LOG("filter_id[%u]", adv_data.filter_id);
    }
    
    if (g_switches_on(bes_budget_info_log)) {
        logstr.clear();
        /*投放类型,账户预算,账户消费,计划预算,计划消费,是否来自词典*/
        //TODO:关注用户没有设置计划预算时的情况,计划预算为MAX UINT64
        logstr.appendf("%u,%lu,%u,%lu,%u,0,%u,%u,%lu,%u,%.2f,0.00,0.00,%s",
                adv_data.delivery_status,
                adv_data.user_feed_budget, adv_data.user_total_consume,
                adv_data.plan_feed_budget, adv_data.plan_total_consume,
                adv_data.is_accelerate_successful,
                adv_data.cyc_today, adv_data.history_consume,
                adv_data.history_t, adv_data.const_prob_relax_coef,
                adv_data.bc_result_info.c_str());
        
        im_ad_print.set_feed_budget_info(logstr.c_str());
        CDEBUG_LOG("feed_budget_info:%s", im_ad_print.feed_budget_info().c_str());
    }

    if (g_switches_on(support_wechat_miniapp)) {
        // 记录下返回的是否是微信前卡广告
        if (is_wechat_miniapp(&adv_data)) {
            aspreq_data.media_support_ability |= WECHAT_ESHOW;
        }
        im_ad_print.set_media_support_ability(aspreq_data.media_support_ability);
        CDEBUG_LOG("adv idea_id[%lu] set asplog im_ad_print media_support_ability[%u]",
                adv_data.idea_id, aspreq_data.media_support_ability);
    }

    if (g_switches_on(buy_sell_asp_log_v4)) {
        if (g_switches_on(whole_log_v5_enable_simplify_text)) {
            td.bid_traces.emplace_back(adv_data.bid.get_text());
            im_ad_print.set_high_level_clkq(td.bid_traces.back().c_str());
            CDEBUG_LOG("bid log [%s]", td.bid_traces.back().c_str());
        } else {
            im_ad_print.set_high_level_clkq(adv_data.bid.get_text().c_str());
            CDEBUG_LOG("bid log [%s]", adv_data.bid.get_text().c_str());
        }
    }

    if (g_switches_on(whole_log_v2)) {
        if (g_switches_on(whole_log_v5_enable_simplify_text)) {
            td.price_traces.emplace_back(adv_data.price.get_text());
            im_ad_print.set_mini_app_hostname(td.price_traces.back().c_str());
            CDEBUG_LOG("price log [%s]", td.price_traces.back().c_str());

            td.adcpm_ratio_traces.emplace_back(adv_data.ad_cpm_ratio.get_text());
            im_ad_print.set_feed_ad_entity_tag(td.adcpm_ratio_traces.back().c_str());
            CDEBUG_LOG("adcpm_ratio log [%s]", td.adcpm_ratio_traces.back().c_str());
        } else {
            im_ad_print.set_mini_app_hostname(adv_data.price.get_text().c_str());
            CDEBUG_LOG("price log [%s]", adv_data.price.get_text().c_str());
            im_ad_print.set_feed_ad_entity_tag(adv_data.ad_cpm_ratio.get_text().c_str());
            CDEBUG_LOG("adcpm_ratio log [%s]", adv_data.ad_cpm_ratio.get_text().c_str());
        }
    }

    if (g_switches_on(asplog_crowds_source)) {
        im_ad_print.set_crowds_source(adv_data.crowds_source);
        CDEBUG_LOG("adv crowds_source[%u] set asplog im_ad_print crowds_source[%u]",
                adv_data.crowds_source, im_ad_print.crowds_source());
    }

    if (g_switches_on(enable_multi_miningtypes_asplog) || g_switches_on(record_mining_type_list)) {
        //repeated uint32_t 字段, 用 remarketing_usertag_list 代替
        for (uint32_t i = 0; i < adv_data.mining_type_trigger_list.size(); i++) {
            im_ad_print.add_remarketing_usertag_list(adv_data.mining_type_trigger_list[i]);
            CDEBUG_LOG("im_ad_print idea_id[%lu] set remarketing_usertag_list[%u]",
                   adv_data.idea_id, adv_data.mining_type_trigger_list[i]);
        }
    }

    std::string source_interest_info;
    // weight
    uint32_t interest_weight = adv_data.bs_weight;
    std::stringstream stream_weight;
    stream_weight << interest_weight;
    // source
    uint32_t interest_source = adv_data.source;
    std::stringstream stream_source;
    stream_source << interest_source;
    // fourth_class_interest_id
    uint64_t fourth_class_interest_id = adv_data.fourth_class_interest_id;
    std::stringstream stream_fourth_class_interest_id;
    stream_fourth_class_interest_id << fourth_class_interest_id;
    // interest_q
    uint32_t interest_q = 0;
    std::stringstream stream_interest_q;
    stream_interest_q << interest_q;
    // merge format: weight%source%fourth_class_interest_id%interest_q
    string str_tmp = "%";
    source_interest_info = stream_weight.str() + str_tmp + stream_source.str()
        + str_tmp + stream_fourth_class_interest_id.str() + str_tmp + stream_interest_q.str();

    if (g_switches_on(intent_trigger_info_print)) {
        std::string bs_intent_trigger_info;
        std::stringstream stream_intent;
        // rank
        uint32_t rank = adv_data.intent_info.rank;
        stream_intent << rank;
        stream_intent << "%";
        // branch
        uint32_t branch = adv_data.intent_info.branch;
        stream_intent << branch;
        stream_intent << "%";
        // query_sign
        uint64_t query_sign = adv_data.intent_info.query_sign;
        stream_intent << query_sign;
        stream_intent << "%";
        // time_type
        uint64_t time_type = adv_data.intent_info.time_type;
        stream_intent << time_type;
        stream_intent << "%";
        // intent_level
        uint64_t intent_level = adv_data.intent_info.intent_level;
        stream_intent << intent_level;
        stream_intent << "%";
        // score
        float score = adv_data.intent_info.score;
        stream_intent << score;
        stream_intent << "%";
        // intent_q
        float intent_q = adv_data.intent_info.intent_q;
        stream_intent << intent_q;
        stream_intent << "%";
        // rsq
        float rsq = adv_data.intent_info.rsq;
        stream_intent << rsq;
        stream_intent << "%";
        // pvr
        float pvr = adv_data.intent_info.pvr;
        stream_intent << pvr;
        stream_intent << "%";
        // query
        std::string query = adv_data.intent_info.query;
        // merge
        bs_intent_trigger_info = stream_intent.str() + query;
        if (adv_data.match_type == MATCH_TYPE_QUERY
                || adv_data.match_type == MATCH_TYPE_PACKAGE
                || adv_data.match_type == MATCH_TYPE_SEARCH_QUERY_WIDE
                || adv_data.match_type == MATCH_TYPE_INTENT_KEYWORDS) {
            im_ad_print.set_feed_interest_info(bs_intent_trigger_info);
        } else {
            im_ad_print.set_feed_interest_info(source_interest_info);
        }
    } else {
        im_ad_print.set_feed_interest_info(source_interest_info);
    }
    CDEBUG_LOG("adv user[%u] set asplog im_ad_print feed_interest_info[%s]",
            adv_data.user_id, im_ad_print.feed_interest_info().c_str());

    im_ad_print.set_query_trigger(adv_data.intent_info.query_trigger);
    CDEBUG_LOG("adv idea_id[%lu] word[%s] set query_trigger[%s]",
            adv_data.idea_id, adv_data.word.c_str(), im_ad_print.query_trigger().c_str());
    
    if (FLAGS_program_idea && g_switches_on(program_idea)) {
        int32_t program_adv_flag = adv_data.is_program_idea ? 1: 0;
        int32_t picture_set_flag = adv_data.is_picture_set ? 1 : 0;
        if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
            program_adv_flag = 1;
        }
        im_ad_print.set_program_adv_flag(program_adv_flag);
        im_ad_print.set_title_id(adv_data.program_title_id);
        im_ad_print.set_picture_set_flag(picture_set_flag);
        for (uint32_t i = 0; i < adv_data.program_pic_id.size(); ++i) {
            im_ad_print.add_pic_ids(adv_data.program_pic_id[i]);
        }
        CDEBUG_LOG("set program_adv_flag[%d]", program_adv_flag);

        if (g_switches_on(program_idea_video)) {
            uint32_t prog_strategy = adv_data.program_strategy;
            if (g_switches_on(program_architecture_master_base)
             && g_switches_on(arch_master_reset_prog_strategy_print_log)
             && !(g_switches_on(prog_super_framework) && adv_data.is_prog_adv)) {
            // 二进制1~10为用于存储原program_strategy值，11~20位存储建筑大师策略archi_tag值
                prog_strategy += adv_data.archi_tag << 10;
                CDEBUG_LOG("asp adv[%lu] archi_tag[%u] prog_strategy ori_val[%u], reset_val[%u]",
                        adv_data.idea_id, adv_data.archi_tag, adv_data.program_strategy, prog_strategy);
            }
            im_ad_print.set_program_strategy(prog_strategy);
            CDEBUG_LOG("set program video_sign[%lu] strategy[%u]",
                    adv_data.program_video_sign, prog_strategy);
        }

        im_ad_print.set_program_video_id(adv_data.program_video_id);
        CDEBUG_LOG("set program video_id[%lu]", adv_data.program_video_id);

        if (g_switches_on(prog_stage_add_to_asp)) {
            im_ad_print.set_prog_stage(adv_data.prog_stage_comb);
            CDEBUG_LOG("set program stage[%u]", adv_data.prog_stage_comb);
        }

        if (g_switches_on(program_architecture_master_base)) {
            im_ad_print.set_prog_archi_tag(adv_data.archi_tag);
            CDEBUG_LOG("set program archi tag[%d]", adv_data.archi_tag);
        }
    }

    if (g_switches_on(prog_super_framework)) {
        im_ad_print.set_com_idea_id(adv_data.com_idea_id);
        CDEBUG_LOG("im_ad_print add com_idea_id[%lu]", adv_data.com_idea_id);
    }

    im_ad_print.set_prog_comb_id(adv_data.prog_comb_id);
    CDEBUG_LOG("im_ad_print add prog_comb_id[%lu]", adv_data.prog_comb_id);

    im_ad_print.set_atp_id(adv_data.atp_id);
    CDEBUG_LOG("adv user[%u] set asplog im_ad_print atp_id[%lu]",
            adv_data.user_id, im_ad_print.atp_id());

    // position
    if (!g_switches_on(buy_sell_asp_log_v5)) {
        im_ad_print.set_feed_adv_position(adv_data.position);
        CDEBUG_LOG("adv user[%u] set asplog im_ad_print position[%lu]",
                adv_data.user_id, im_ad_print.feed_adv_position());
    }

    // position_change_reason
    im_ad_print.set_feed_adv_position_change_reason(adv_data.position_change_reason);
    CDEBUG_LOG("adv user[%u] set asplog im_ad_print position_change_reason[%lu]",
            adv_data.user_id, im_ad_print.feed_adv_position_change_reason());

    // positionq
    if (g_switches_on(enable_asn_expand)) {
        im_ad_print.set_positionq(adv_data.is_filtered_forward);
        CDEBUG_LOG("asp_log adv[%lu] is_filtered_forward[%u]", 
                    adv_data.idea_id, adv_data.is_filtered_forward);
    } else {
        if (g_switches_on(positionq_log_print)) {
            im_ad_print.set_positionq(adv_data.positionq);
            CDEBUG_LOG("asp_log adv[%lu] positionq[%u]", 
                    adv_data.idea_id, adv_data.positionq);
        }
    }



    if (g_switches_on(add_tb_category)) {
        im_ad_print.set_roi_cvr(adv_data.tb_category);
        CDEBUG_LOG("adv user[%u] set asplog im_ad_print tb_category[%s]",
                adv_data.user_id, im_ad_print.roi_cvr().c_str());
    }

    if (g_switches_on(add_basic_bid)) {
        im_ad_print.set_auto_bid(adv_data.basic_bid);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print basic_bid[%u]",
                adv_data.idea_id, im_ad_print.auto_bid());
    }

    if (g_switches_on(add_kaiwu_location)) {
        im_ad_print.set_vertical_skuid(adv_data.kw_pid);
        im_ad_print.set_vertical_spuid(adv_data.kw_cid);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print kw_pid[%lu] kw_cid[%lu]",
            adv_data.idea_id, im_ad_print.vertical_skuid(), im_ad_print.vertical_spuid());
    }

    {
        im_ad_print.set_bid_type(adv_data.bid_type);
        CDEBUG_LOG("adv user[%u] unitid[%lu] set asplog im_ad_print bid_type[%u]",
                adv_data.user_id, adv_data.unit_id, im_ad_print.bid_type());
        im_ad_print.set_ocpc_bid(adv_data.ocpc_bid);
        CDEBUG_LOG("adv user[%u] unitid[%lu] set asplog im_ad_print ocpc_bid[%u]",
                adv_data.user_id, adv_data.unit_id, im_ad_print.ocpc_bid());
        im_ad_print.set_ocpc_level(adv_data.ocpc_level);
        CDEBUG_LOG("adv user[%u] unitid[%lu] set asplog im_ad_print ocpc_level[%u]",
                adv_data.user_id, adv_data.unit_id, im_ad_print.ocpc_level());
        im_ad_print.set_trans_type(adv_data.trans_type);
        CDEBUG_LOG("adv user[%u] unitid[%lu] set asplog im_ad_print trans_type[%u]",
                adv_data.user_id, adv_data.unit_id, im_ad_print.trans_type());
    }

    if (g_switches_on(preconvq_print_log)) {
        im_ad_print.set_feed_flow_strategy(adv_data.preconvq);
        im_ad_print.set_feed_flow_ratio(static_cast<uint32_t>(adv_data.preconvq_bid_ratio * 1000));
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print preconvq[%u] preconvq_bid_ratio[%u]",
                   adv_data.idea_id, im_ad_print.feed_flow_strategy(), im_ad_print.feed_flow_ratio());
    }

    if (g_switches_on(enable_feedpayq)) {
        im_ad_print.set_query_user_ad_flag(adv_data.feedpayq);
        im_ad_print.set_query_user_ad_qb_score(static_cast<uint32_t>(adv_data.feedpayq_bid_ratio * 1000));
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print feedpayq[%u] feedpayq_bid_ratio[%u]",
                   adv_data.idea_id, im_ad_print.query_user_ad_flag(), im_ad_print.query_user_ad_qb_score());
    }

    if (g_switches_on(enable_feedpayroiq)) {
        im_ad_print.set_ctrxq(adv_data.feedpayroiq);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print feedpayroiq[%u]",
                adv_data.idea_id, im_ad_print.ctrxq());
    }

    if (g_switches_on(mapped_deep_trans_type_print_log)) {
        im_ad_print.set_authorized_bid(adv_data.mapped_deep_trans_type);
        CDEBUG_LOG("adv [%lu] set asplog authorized_bid mapped_deep_trans_type[%u]",
                   adv_data.idea_id, im_ad_print.authorized_bid());
    }

    if (g_switches_on(deep_trade_id_print_log)) {
        im_ad_print.set_is_brand_targeting_adv(adv_data.deep_trade_id);
        CDEBUG_LOG("adv [%lu] set asplog is_brand_targeting_adv deep_trade_id[%u]",
                   adv_data.idea_id, im_ad_print.is_brand_targeting_adv());
    }

    if (g_switches_on(app_pkg_print_log)) {
        im_ad_print.set_adv_nst_info(adv_data.app_pkg.c_str());
        CDEBUG_LOG("adv [%lu] set asplog adv_nst_info app_pkg[%s]",
                   adv_data.idea_id, im_ad_print.adv_nst_info().c_str());
    }

    im_ad_print.set_slp_cpa_price(adv_data.ocpc_ori_price);
    CDEBUG_LOG("adv [%lu] set asplog im_ad_print ocpc_ori_price[%u]",
                adv_data.idea_id, im_ad_print.slp_cpa_price());

    if (g_switches_on(ocpc_click_bid)) {
        // 使用该字段来标记竞败扶持最终是否生效
        if (g_switches_on(bes_compet_boost_biaoji)) {
            im_ad_print.set_ztc_comp_flag(adv_data.compet_effect);
            CDEBUG_LOG("adv[%lu] set asplog im_ad_print compet_effect[%u]",
                    adv_data.idea_id, adv_data.compet_effect);
        } else {
            im_ad_print.set_ztc_comp_flag(adv_data.is_ocpc_click_bid);
            CDEBUG_LOG("adv [%lu] set asplog im_ad_print convq_bid_ratio[%f] is_ocpc_click_bid[%u]",
                    adv_data.idea_id, adv_data.convq_bid_ratio, im_ad_print.ztc_comp_flag());
        }
    }
    
    im_ad_print.set_is_url_targeting_adv(adv_data.is_isite_flag);
    CDEBUG_LOG("adv [%lu] set is_isite_flag[%u]", adv_data.idea_id, im_ad_print.is_url_targeting_adv());
    if (g_switches_on(ocpc_reshow)) {
        uint32_t cuid_need_reshow = TD(q_ctx)._need_reshow ? 1 : 0;
        uint32_t adv_need_reshow = adv_data.need_reshow ? 1 : 0;
        uint32_t adv_reshow_bid_adjust = adv_data.is_reshow_bid_adjust ? 1 : 0;
        im_ad_print.set_is_url_targeting_adv(cuid_need_reshow * 100 
                                             + adv_need_reshow * 10 
                                             + adv_reshow_bid_adjust);
        CDEBUG_LOG("adv [%lu] set ocpc_reshow_info[%u]", adv_data.idea_id, im_ad_print.is_url_targeting_adv());
    }


    if (g_switches_on(ocpc_click)) {
        im_ad_print.set_remarketing_tag(adv_data.ocpc_click_mode);
        CDEBUG_LOG("adv [%lu] set ocpc_click_mode[%u]", adv_data.idea_id, im_ad_print.remarketing_tag());
    }

    if (g_switches_on(bes_media_info)) {
        im_ad_print.set_media_category(adv_data.media_category);
        //小流量使用，不推全
        if (g_switches_on(bes_third_adx_update_fix_log)) {
            bsl::string bes_third_adx_str = "";
            bes_third_adx_str.clear();
            bes_third_adx_str.appendf("third|%.5f|%.5f",
                                      adv_data.adv_price_bid_ratio,
                                      adv_data.adv_price_bid_ratio_adjust);
            im_ad_print.set_media_name(bes_third_adx_str.c_str());
        } else {
            im_ad_print.set_media_name(adv_data.media_name);
        }
        CDEBUG_LOG("adv [%lu] set asplog media_cate[%u] media_name[%s]", 
                adv_data.idea_id, 
                im_ad_print.media_category(),
                im_ad_print.media_name().c_str());
    }

    bsl::string msa_app_cpa = "";
    im_ad_print.set_non_personalized_l_ori_qvalue(adv_data.bsroiq);
    msa_app_cpa.clear();
    msa_app_cpa.appendf("%u%%%u", adv_data.coec_trans_sum, adv_data.coec_click_sum);
    CDEBUG_LOG("adv [%lu] set asplog im_ad_print bsroiq[%u] coec[%s]",
                adv_data.idea_id, im_ad_print.non_personalized_l_ori_qvalue(),
                msa_app_cpa.c_str());

    im_ad_print.set_closedloop_cpa_cvrq(adv_data.gbdt_roiq);
    msa_app_cpa.appendf("%%%u%%%u", adv_data.coec_trans, adv_data.coec_click);
    if (g_switches_on(bsdeeproiq_value_log_print)) {
        im_ad_print.set_feed_title_opt_type(adv_data.bsdeeproiq_value);
        CDEBUG_LOG("adv[%u] set im_ad_print bsdeeproiq_value[%u]", adv_data.idea_id, im_ad_print.feed_title_opt_type());
    } else {
        im_ad_print.set_feed_title_opt_type(adv_data.ori_gbdt_roiq);
    }
    CDEBUG_LOG("adv [%lu] set asplog im_ad_print gbdt_roiq[%u] "
                "ori_gbdt_roiq[%d] coec[%s]",
                adv_data.idea_id,
                im_ad_print.closedloop_cpa_cvrq(),
                im_ad_print.feed_title_opt_type(),
                msa_app_cpa.c_str());

    if (g_switches_on(increase_game_permeability)) {
        msa_app_cpa.clear();
        if (g_switches_on(distinct_attention_and_search_word)) {
            msa_app_cpa.appendf("%f%%%u%%%u", 1.0, 
                TD(q_ctx).search_game_time, TD(q_ctx).attention_word_num);
        } else {
            msa_app_cpa.appendf("%f%%%u", 1.0, TD(q_ctx).search_game_time);
        }
        im_ad_print.set_msa_app_cpa(msa_app_cpa.c_str());
        CDEBUG_LOG("print adv[%lu], search_game_time[%u], attention_word_num[%u]", 
            adv_data.idea_id, TD(q_ctx).search_game_time, TD(q_ctx).attention_word_num);
    }

    if (g_switches_on(ocpc_deep_print_log)) {
        im_ad_print.set_ztc_plus_flag(adv_data.is_ocpc_deep);
        if (g_switches_on(ocpc_deep_from)) {
            im_ad_print.set_ztc_plus_flag(adv_data.ocpc_deep_from);
        }
        im_ad_print.set_closedloop_cpa_type(adv_data.deep_trans_type);
        im_ad_print.set_slp_cpa_ad(adv_data.ocpc_target_deep_cvr);
        im_ad_print.set_slp_cpa_cvr(adv_data.deeproiq);

        CDEBUG_LOG("adv [%lu] set asplog im_ad_print is_ocpc_deep[%u] deep_trans_type[%u] "
                   "ocpc_target_deep_cvr[%u] deeproiq[%u] ocpc_deep_bid_ratio[%f] ",
                   adv_data.idea_id, im_ad_print.ztc_plus_flag(),
                   im_ad_print.closedloop_cpa_type(), im_ad_print.slp_cpa_ad(),
                   im_ad_print.slp_cpa_cvr(), adv_data.ocpc_deep_bid_ratio);
    }
    if (g_switches_on(ori_deeproiq_print_log)) {
        im_ad_print.set_im_channel(adv_data.ori_deeproiq);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print ori_deeproiq[%u]",
                   adv_data.idea_id, im_ad_print.im_channel());
    }

    if (g_switches_on(enable_bes_deeproiq_logit_delta)) {
        im_ad_print.set_ideaid_richq(adv_data.logit_delta_deeproiq);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print logit_delta_deeproiq[%u]",
                   adv_data.idea_id, im_ad_print.ideaid_richq());
    }

    // rewrite trans_type and deep_trans_type for feedpayroiq ads
    if (g_switches_on(enable_feedpayroiq) && g_switches_on(feedpayroiq_rewrite_trans_type)) {
        if (adv_data.feedpayroiq_rewrite_trans_type) {
            im_ad_print.set_trans_type(4);  // trans_type = 4
            im_ad_print.set_closedloop_cpa_type(26);  // deep_trans_type = 26
            CDEBUG_LOG("adv [%lu] set asplog im_ad_print trans_type[%u] deep_trans_type[%u]",
                             adv_data.idea_id, im_ad_print.trans_type(), im_ad_print.closedloop_cpa_type());
        }
        im_ad_print.set_ctrxq_state(adv_data.feedpayroiq_rewrite_trans_type);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print feedpayroiq_rewrite_trans_type[%u]",
                   adv_data.idea_id, im_ad_print.ctrxq_state());
    }

    // rewrite deep_trans_type for antou deep unit
    if (g_switches_on(antou_deep_unit_to_log) && im_ad_print.closedloop_cpa_type() == 0) {
        const feed::feedas::new_dict::z::AntouDeepUnitDict::V* antou_deep_unit_dict_ptr = NULL;
        if ((antou_deep_unit_dict_ptr = AntouDeepUnitDict::seek(adv_data.unit_id)) != NULL) {
            im_ad_print.set_closedloop_cpa_type(antou_deep_unit_dict_ptr->deep_trans_type());
            im_ad_print.set_ctrxq_state(2);
            CDEBUG_LOG("adv [%lu] set asplog closedloop_cpa_type[%u] ctrxq_state[%u]",
                adv_data.idea_id, im_ad_print.closedloop_cpa_type(), im_ad_print.ctrxq_state());
        }
    }

    if (g_switches_on(enable_game_crowd)) {
        im_ad_print.set_ac_url_sign(td.game_crowd_id);
        CDEBUG_LOG("adv [%lu] set asplog ac_url_sign game_crowd_id[%lu]",
                   adv_data.idea_id, im_ad_print.ac_url_sign());
    }

    if (g_switches_on(enable_print_cold_boot_tag_log)) {
        im_ad_print.set_desc_flush_len(td._cold_boot_info.cold_boot_tag());
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print cold_boot_tag[%u]",
                    adv_data.idea_id, im_ad_print.desc_flush_len());
    } else if (g_switches_on(reachq_print_log)) {
        im_ad_print.set_desc_flush_len(adv_data.reachq);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print reachq[%u]",
                    adv_data.idea_id, im_ad_print.desc_flush_len());
    }
     if (g_switches_on(enable_pricedist_sdk_profile)) {
         im_ad_print.set_insert_keyword_text(adv_data.pricedist_profile.c_str());
         CDEBUG_LOG("adv[%lu] set asplog im_ad_print pricedist_profile[%s]",
             adv_data.idea_id, im_ad_print.insert_keyword_text().c_str());
     }

    if (g_switches_on(enable_miniprog_game_mode)) {
        im_ad_print.set_structed_new_style(adv_data.miniprog_game_mode);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print miniprog_game_mode[%u]",
            adv_data.idea_id, adv_data.miniprog_game_mode);
    }

    if (g_switches_on(deep_bid_weight_print_log)) {
        im_ad_print.set_no_expand_height(adv_data.ocpc_deep_bid_weight);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print ocpc_deep_bid_weight[%f]",
            adv_data.idea_id, im_ad_print.no_expand_height());
    }
    if (g_switches_on(ocpc_deep_trans_info)) {
        im_ad_print.set_slp_cpa_bid(adv_data.deep_ocpc_bid);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print deep_ocpc_bid[%u]",
                   adv_data.idea_id, im_ad_print.slp_cpa_bid());
    }
    if (g_switches_on(parse_deep_ocpc_status)) {
        im_ad_print.set_slp_cpa_cmatch(adv_data.deep_ocpc_status);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print deep_ocpc_status[%u]",
                adv_data.idea_id, im_ad_print.slp_cpa_cmatch());
    }
    if (g_switches_on(parse_roi_info)) {
        im_ad_print.set_bw_idf_ratio(adv_data.roi_ratio);
        im_ad_print.set_pla_rank(adv_data.use_roi);
        im_ad_print.set_nks_lpa_bidrate(adv_data.roi_ocpc_bid);
        CDEBUG_LOG("set asplog roi_ratio[%u] use_roi[%u] roi_ocpc_bid[%u]",
            im_ad_print.bw_idf_ratio(), im_ad_print.pla_rank(), im_ad_print.nks_lpa_bidrate());
    }
    if (g_switches_on(ocpc_deep_log_print)) {
        im_ad_print.set_is_hc_alter_bid(adv_data.is_ocpc_deep_mt);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print is_ocpc_deep_mt[%u]",
                   adv_data.idea_id, im_ad_print.is_hc_alter_bid());
    }
    if (g_switches_on(ocpc_deep_log_print_more)) {
        im_ad_print.set_pat_flag(adv_data.is_deep_bid);
        im_ad_print.set_closedloop_cpa_bid(adv_data.loser_bid);
        CDEBUG_LOG("adv[%lu] set asplog im_ad_print is_deep_bid[%u], loser_bid[%lu]",
                    adv_data.idea_id, im_ad_print.pat_flag(), im_ad_print.closedloop_cpa_bid());
    }

    if (g_switches_on(ctcvrq_value_from_bs)) {
        im_ad_print.set_adplus_fea_type(adv_data.is_ocpc_cpm_by_ctcvrq_value);
        im_ad_print.set_hc_value(adv_data.ctcvrq_value);
        CDEBUG_LOG("unitid[%lu] ctcvrq_ocpc_bid_ratio[%f] is_ocpc_cpm_by_ctcvrq_value[%u] "
                    "ctcvrq_value[%u]",
                    adv_data.unit_id,
                    adv_data.ctcvrq_ocpc_bid_ratio,
                    im_ad_print.adplus_fea_type(),
                    im_ad_print.hc_value());
    }

    im_ad_print.set_insight_flag(adv_data.ocpc_explore_mode);

    im_ad_print.set_click_q(adv_data.orig_clkq);

    //暂时在ue_white_tag字段中打印next_bid
    im_ad_print.set_ue_white_tag(adv_data.next_bid);

    im_ad_print.set_ori_qright(adv_data.ctrq);
    im_ad_print.set_utq(adv_data.ctrq);

    logstr.clear();
    logstr.appendf("%0.1f", adv_data.q_t_value);
    im_ad_print.set_right_q_t(logstr.c_str());

    im_ad_print.set_cmatch(adv_data.cmatch);
    im_ad_print.set_ori_wmatch(DEFAULT_ORI_WMATCH);

    im_ad_print.set_ori_bid(adv_data.ori_bid);

    im_ad_print.set_original_bid(adv_data.bid());

    if (g_switches_on(enable_custom_exp_id) && adv_data.rta_custom_exp_id != 0) {
        im_ad_print.set_rta_custom_exp_id(adv_data.rta_custom_exp_id);
        CDEBUG_LOG("adv user[%u] set asplog rta_custom_exp_id[%lu]",
                adv_data.user_id, adv_data.rta_custom_exp_id);
    }

    if (g_switches_on(enable_asp_rta_exp_value)) {
        if (adv_data.rta_expid != 0) {
            im_ad_print.set_rta_exp_id(adv_data.rta_expid);
            CDEBUG_LOG("adv user[%lu] set asplog rta_exp_id[%lu]",
                                    adv_data.user_id, adv_data.rta_expid);
        }
        im_ad_print.set_rta_bid_rise(adv_data.rta_bid_rise);
        CDEBUG_LOG("adv user[%lu] set asplog rta_bid_rise[%f]",
                                adv_data.user_id, adv_data.rta_bid_rise);
    }

    // mixer_ad_flag: bc=64, fc=128, fc_proxy=1024
    uint32_t mixer_ad_flag = 0;
    if (adv_data.ad_flag == 1) {
        mixer_ad_flag = 64;
    } else if (adv_data.ad_flag == 2) {
        mixer_ad_flag = 128;
    } else if (adv_data.ad_flag == 3) {
        mixer_ad_flag = 1024;
        CDEBUG_LOG("adv user[%u] set mixer_ad_flag[%u]",
                adv_data.user_id, mixer_ad_flag);
    }

    im_ad_print.set_ad_flag(mixer_ad_flag);

    // newstyle
    b2log::NewStyle* log_new_style = im_ad_print.add_new_styles();
    if (log_new_style) {
        log_new_style->set_mt(adv_data.mt_id);
        if(g_switches_on(print_mt_newstyle)) {
            log_new_style->set_json(adv_data.mt_newstyle);
            CDEBUG_LOG("adv[%lu] mt_id[%d] print mt_newstyle[%s]",
                    adv_data.idea_id, adv_data.mt_id, adv_data.mt_newstyle);
        } else {
            log_new_style->set_json(adv_data.mt_json);
            CDEBUG_LOG("adv[%lu] mt_id[%d] print mt_json[%s]",
                    adv_data.idea_id, adv_data.mt_id, adv_data.mt_json);
        }
    }

    im_ad_print.set_title(adv_data.title.c_str());
    im_ad_print.set_desc1(adv_data.desc1.c_str());
    im_ad_print.set_desc2(adv_data.desc2.c_str());
    im_ad_print.set_subject(adv_data.subject.c_str());
    im_ad_print.set_brand(adv_data.brand.c_str());
    CDEBUG_LOG("adv user user_id[%u] set asplog im_ad_print subject[%s] brand[%s]",
            adv_data.user_id, adv_data.subject.c_str(), adv_data.brand.c_str());
    im_ad_print.set_age_interval(adv_data.age_interval.c_str());
    CDEBUG_LOG("adv ideaid[%lu] set asplog im_ad_print age_interval[%s]",
            adv_data.idea_id, adv_data.age_interval.c_str());

    im_ad_print.set_richq_count(0); // to be deleted.
    im_ad_print.set_richq_tail_count(0); // to be deleted.
    im_ad_print.set_richq_size(0); // to be deleted.

    im_ad_print.set_is_new_user(td.aspreq_data.is_new_user);
   
    im_ad_print.set_motion_scene(td.aspreq_data.motion_scene);
    im_ad_print.set_motion_ts(td.aspreq_data.motion_ts);
    im_ad_print.set_motion_model_ver(td.aspreq_data.motion_model_ver);

    im_ad_print.set_dislikeq(adv_data.dislikeq);
    CDEBUG_LOG("res dislikeq[%u]", adv_data.dislikeq);
    im_ad_print.set_ssg_trade(adv_data.meg_trade2);
    CDEBUG_LOG("res meg trade2[%u]", adv_data.meg_trade2);
    if (g_switches_on(log_adv_quality)) {
        im_ad_print.set_adv_quality_level(adv_data.adv_quality_level);
    }

    /*样式转置产品标识进视图日志*/
    im_ad_print.set_mt_product_type((uint32_t)adv_data.mt_product_type);

    if (g_switches_on(asplog_add_tu_appsid)) {
        im_ad_print.set_tu(adv_data.chargelog.tu);
        im_ad_print.set_app_sid(adv_data.chargelog.app_sid);
        CDEBUG_LOG("adv[%lu] set tu[%s] app_sid[%s]",
                adv_data.idea_id, adv_data.chargelog.tu, adv_data.chargelog.app_sid);
    }

    int src_id = td.aspreq_data.src_id[0];
    std::string encourage_srcids = 
        PD()->global_params_conf->encourage_video_inside_srcids();
    if (is_src_in_config(encourage_srcids, src_id)) {
        im_ad_print.set_tu(STR_DEFAULT(td.aspreq_data.tu, "-"));
        CDEBUG_LOG("set_log tu: %s", td.aspreq_data.tu);
    }

    if (is_src_in_config(encourage_srcids, src_id)) {
        im_ad_print.set_app_sid(STR_DEFAULT(TD(q_ctx).aspreq_data.app_sid, "-"));
        CDEBUG_LOG("set_log encourage_video app_sid: %s", 
            TD(q_ctx).aspreq_data.app_sid);
    }

    if (g_switches_on(enable_user_source_to_asplog)) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        std::string kan_srcids = PD()->global_params_conf->kan_user_source_inside_srcids();
        if (is_src_in_config(kan_srcids, src_id)) {
            im_ad_print.set_app_sid(STR_DEFAULT(TD(q_ctx).user_source, "-"));
            CDEBUG_LOG("set_log kan_user_source to app_sid: %s",
                    im_ad_print.app_sid().c_str());
        }
    }

    // 激励视频添加文件大小和时长进入视图日志，2018-12-26,add by hengleike
    if (g_switches_on(set_reward_video_filesize_duration_into_asplog)) {
        // 第一部分；获取变量与业务逻辑放行
        // 1.从请求中拿到srcid
        int src_id = TD(q_ctx).aspreq_data.src_id[0];

        // 2.从配置中拿到允许的srcid列表
        std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();

        // 3. srcids在进入允许列表的时候
        if (is_src_in_config(style_srcids, src_id)) {
            
            // 4.设置激励视频的文件大小
            uint32_t reward_video_file_size = adv_data.video_file_size;
            im_ad_print.mutable_reward_video()->set_reward_video_file_size(reward_video_file_size);
            CDEBUG_LOG("set_reward_video_file_size:[%u]",reward_video_file_size );

            // 5.设置激励视频的视频时长
            uint32_t reward_video_duration = adv_data.video_duration;
            im_ad_print.mutable_reward_video()->set_reward_video_duration(reward_video_duration);
            CDEBUG_LOG("set_reward_video_duration:[%u]", reward_video_duration);
        }
    }
    
    // 激励视频添加相关字段进入视图日志,2018-12-13,[hengleike]
    if (g_switches_on(set_reward_video_fields_into_asplog)) {

        // 第一部分；获取变量与业务逻辑放行
        // 1.从请求中拿到srcid
        int src_id = TD(q_ctx).aspreq_data.src_id[0];

        // 2.从配置中拿到允许的srcid列表
        std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();

        // 3. srcids在进入允许列表的时候
        if (is_src_in_config(style_srcids, src_id)) {

            // 第二部分：把取出来的字段打印到视图日志中

            // 1.设置尾帧图片的URL,用JSON格式中的poster字段进行赋值,因存储问题暂时不加入到视图
            im_ad_print.mutable_reward_video()->set_reward_video_poster_url("-");
            CDEBUG_LOG("set_reward_video_poster_url:[%s]", "-");

            // 2.设置尾帧图片的CSID,暂时没找到尾帧图片的CSID,先设置一个默认值
            im_ad_print.mutable_reward_video()->set_reward_video_poster_csid("-");
            CDEBUG_LOG("set_reward_video_poster_csid:[%s]", "-");

            // 3.设置尾帧图片的layout字段,layout是字符串，宽和高是整形，所以需要做拼接
            std::stringstream stream_video_poster_width;
            stream_video_poster_width << adv_data.video_poster_width;

            std::stringstream stream_video_poster_height;
            stream_video_poster_height << adv_data.video_poster_height;

            std::string video_poster_layout;
            video_poster_layout = stream_video_poster_width.str() + "|" + stream_video_poster_height.str();
            im_ad_print.mutable_reward_video()->set_reward_video_poster_layout(video_poster_layout.c_str());
            CDEBUG_LOG("set_reward_video_poster_layout:[%s]", video_poster_layout.c_str());

            // 4.设置激励视频的layout字段,layout是字符串，宽和高是整形，所以需要做拼接
            std::stringstream stream_video_width;
            stream_video_width << adv_data.video_width;

            std::stringstream stream_video_height;
            stream_video_height << adv_data.video_height;

            std::string video_layout = stream_video_width.str() + "|" + stream_video_height.str();
            im_ad_print.mutable_reward_video()->set_reward_video_layout(video_layout.c_str());
            CDEBUG_LOG("set_reward_video_layout:[%s]", video_layout.c_str());

            // 5.设置激励视频的评论数
            uint32_t reward_video_comments = adv_data.reward_video_comments;
            im_ad_print.mutable_reward_video()->set_reward_video_comments(reward_video_comments);
            CDEBUG_LOG("set_reward_video_comments:[%d]", reward_video_comments);

            // 6.设置激励视频的下载数
            uint32_t reward_video_downloads = adv_data.reward_video_downloads;
            im_ad_print.mutable_reward_video()->set_reward_video_downloads(reward_video_downloads);
            CDEBUG_LOG("set_reward_video_downloads:[%d]", reward_video_downloads);

            // 7.设置激励视频的评分
            float reward_video_score = adv_data.reward_video_score;
            im_ad_print.mutable_reward_video()->set_reward_video_score(reward_video_score);
            CDEBUG_LOG("set_reward_video_score:[%f]", reward_video_score);


            // 第三部分：打印日志与收尾工作      
            // 1.打印日志
            CDEBUG_LOG("im_ad_print set_reward_video_fields_into_asplog"
                       " video_poster_url[%s] video_poster_csid[%s] video_poster_layout[%s]"
                       " video_layout[%u] video_comments[%u] video_downloads[%d] video_score[%f]",
                    "-",
                    "-",
                    video_poster_layout.c_str(),
                    video_layout.c_str(),
                    adv_data.reward_video_comments,
                    adv_data.reward_video_downloads,
                    adv_data.reward_video_score);
         } else {
            // 2.不在允许列表的时候打印日志,大部分不在列表中都是正常情况
            CDEBUG_LOG("set_reward_video_fields_into_asplog not allowed srcid: %d", src_id);
        }

    } // if g_switches_on(set_reward_video_fields_into_asplog) end 
 

    if (g_switches_on(magic_is_open)) {
        im_ad_print.set_pic_transform_flag(adv_data.pic3_transform_allowed);
        CDEBUG_LOG("adv[%lu] set_pic_transform_flag[%u]",
                adv_data.idea_id, adv_data.pic3_transform_allowed);
    }

    if (g_switches_on(auto_add_newstyle_log)) {
        im_ad_print.set_sub_mt(adv_data.auto_add_newstyle);
        CDEBUG_LOG("adv[%lu] auto_add_newstyle status[%u]",
                adv_data.idea_id, adv_data.auto_add_newstyle);
    }

    if (!g_switches_on(add_adv_quality_log)) {
        std::ostringstream os;
        os << adv_data.pic3_best_order;
        im_ad_print.set_dynamic_expand_title_para(os.str());
        CDEBUG_LOG("adv[%lu] pic3_best_order status[%#x]",
                adv_data.idea_id, adv_data.pic3_best_order);
    }

    if (g_switches_on(upin_freq_control_random_by_day)
            || g_switches_on(showninfo_freq_control_random_by_day)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%lu#%u#%u#%u", adv_data.pic3_best_order, adv_data.bs_dislikeq, TD(q_ctx).upin_random_time_range, TD(q_ctx).showninfo_random_time_range);
        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
        CDEBUG_LOG("adv[%lu] pic3_best_order status[%s]",
                adv_data.idea_id, dynamic_expand_title_para_str.c_str());


    } else if (g_switches_on(add_bsdislikeq_to_log) && !g_switches_on(print_richq_shitu_info)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%lu#%u", adv_data.pic3_best_order, adv_data.bs_dislikeq);
        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
        CDEBUG_LOG("adv[%lu] pic3_best_order status[%s]",
                adv_data.idea_id, dynamic_expand_title_para_str.c_str());
    } else if(g_switches_on(print_richq_shitu_info)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%lu", adv_data.pic3_best_order);

        for (uint32_t i = 0; i < td.union_set_ave_cpm.size(); ++i) {
            dynamic_expand_title_para_str.appendf("#%lu", td.union_set_ave_cpm[i]);
            CDEBUG_LOG("union_set_ave_cpm[%lu]", td.union_set_ave_cpm[i]);
        }

        for (uint32_t i = 0; i < td.union_set_cpm_var.size(); ++i) {
            dynamic_expand_title_para_str.appendf("#%lu", td.union_set_cpm_var[i]);
            CDEBUG_LOG("union_set_cpm_var[%lu]", td.union_set_cpm_var[i]);
        }

        for (uint32_t i = 0; i < td.union_set_size.size(); ++i) {
            dynamic_expand_title_para_str.appendf("#%u", td.union_set_size[i]);
            CDEBUG_LOG("union_set_size[%u]", td.union_set_size[i]);
        }

        for (uint32_t i = 0; i < td.union_set_trade1.size(); ++i) {
            dynamic_expand_title_para_str.appendf("#%u", td.union_set_trade1[i]);
            CDEBUG_LOG("union_set_trade1[%u]", td.union_set_trade1[i]);
        }

        for (uint32_t i = 0; i < td.random_action_idx.size(); ++i) {
            dynamic_expand_title_para_str.appendf("#%u", td.random_action_idx[i]);
            CDEBUG_LOG("random_action_idx[%u]", td.random_action_idx[i]);
        }

        dynamic_expand_title_para_str.appendf("#%lu", td.advlist_ave_cpm);
        dynamic_expand_title_para_str.appendf("#%lu", td.advlist_cpm_var);
        dynamic_expand_title_para_str.appendf("#%u", td.advlist_size);

        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
        CDEBUG_LOG("advlist_ave_cpm[%lu] advlist_cpm_var[%lu] advlist_size[%u]",
                        td.advlist_ave_cpm, td.advlist_cpm_var, td.advlist_size);

    }

    if (g_switches_on(record_replace_old_adv)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%u", adv_data.replace_old_adv);
        dynamic_expand_title_para_str.appendf("#%u", adv_data.can_replace_old);
        dynamic_expand_title_para_str.appendf("#%lu", adv_data.old_idea_id);
        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
        CDEBUG_LOG("adv[%lu] replace_old_adv before [%s]", adv_data.idea_id, im_ad_print.dynamic_expand_title_para().c_str());
    }
   
    if (g_switches_on(enable_roiq_fea_id_mapping_tag_log)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%s", im_ad_print.dynamic_expand_title_para().c_str());
        dynamic_expand_title_para_str.appendf("#%u", adv_data.roiq_idmapping_tag);
        CDEBUG_LOG("adv[%lu] pic3_best_order before [%s]", adv_data.idea_id, im_ad_print.dynamic_expand_title_para().c_str());
        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
        CDEBUG_LOG("adv[%lu] pic3_best_order after [%s] [%u]",
            adv_data.idea_id, im_ad_print.dynamic_expand_title_para().c_str(),
            adv_data.roiq_idmapping_tag);
    }
    if (g_switches_on(record_boost_delta_cpm)) {
        bsl::string dynamic_expand_title_para_str;
        dynamic_expand_title_para_str.appendf("%f", adv_data.boost_cpm_delta_start);
        im_ad_print.set_dynamic_expand_title_para(dynamic_expand_title_para_str.c_str());
    } 


    im_ad_print.set_show_url(adv_data.show_url);
    im_ad_print.set_bmm_type(adv_data.bmm_type);
    // 样式 TODO
    im_ad_print.add_mt_id(adv_data.mt_id);
    if (g_switches_on(adrest_log)) {
        std::vector<adrest_newstyle_info_t>::iterator it =
            adv_data.adrest_newstyle_list.begin();
        for (; it != adv_data.adrest_newstyle_list.end(); it++) {
            if (it->is_filtered == true) {
                continue;
            }
            im_ad_print.add_mt_id(it->newstyle_id);
        }
    }
    im_ad_print.add_mc_id(0);
    im_ad_print.add_ki_num(0);
    im_ad_print.add_structed_flag(0);
    //没有飘红
    im_ad_print.set_omit_query("");

    // FEED相关

    // feed_ad_flag : bc=2, fc=1, fc_proxy=3
    uint32_t feed_ad_flag = 0;
    if (adv_data.ad_flag == 1) {
        feed_ad_flag = 2;
    } else if (adv_data.ad_flag == 2) {
        feed_ad_flag = 1;
    } else if (adv_data.ad_flag == 3) {
        feed_ad_flag = 3;
        CDEBUG_LOG("adv user[%u] set feed_ad_flag[%u]",
                adv_data.user_id, feed_ad_flag);
    }

    im_ad_print.mutable_feed_adv_info()->set_ad_flag(feed_ad_flag);
    im_ad_print.mutable_feed_adv_info()->set_match_type(adv_data.match_type);
    im_ad_print.mutable_feed_adv_info()->set_word_type(adv_data.word_type);
    im_ad_print.mutable_feed_adv_info()->set_word(adv_data.word);

    CDEBUG_LOG("im_ad_print:ad_flag:%u,match_type:%u,word_type:%u,word:%s,feed_ad_flag:%u",
            adv_data.ad_flag,
            adv_data.match_type,
            adv_data.word_type,
            adv_data.word.c_str(),
            feed_ad_flag);
     // 模型训练用的asq_title字段，保证在离线一致，需要将在线给模型的title落日志
    if (g_switches_on(enable_aigc_product_title) && !(adv_data.aigc_prod_title.empty())) {
        im_ad_print.set_asq_title(adv_data.aigc_prod_title.c_str());
    } else if (g_switches_on(enable_aigc_title) && g_switches_on(aigc_title_replace_for_model) 
            && !(adv_data.aigc_title.empty())) {
        im_ad_print.set_asq_title(adv_data.aigc_title.c_str());
    } else {
        im_ad_print.set_asq_title(adv_data.ori_title.c_str());
    }

    if (g_switches_on(smart_title) &&
            g_switches_on(ideaid_title_to_asq_title) && 
            !adv_data.ideaid_title.empty()) {
        CDEBUG_LOG("before ideaid_title_to_asq_title:asq_title [%s]", im_ad_print.asq_title().c_str());
        im_ad_print.set_asq_title(adv_data.ideaid_title.c_str());
        CDEBUG_LOG("after ideaid_title_to_asq_title:asq_title [%s]", im_ad_print.asq_title().c_str());
    }

    if ((g_switches_on(enable_title_normalize) || 
                g_switches_on(json_title_normalize)) &&
            g_switches_on(normalized_title_to_asq_title) &&
            !adv_data.normalized_title.empty()) {
        CDEBUG_LOG("before normalized_title_to_asq_title:asq_title [%s]", im_ad_print.asq_title().c_str());
        im_ad_print.set_asq_title(adv_data.normalized_title.c_str());
        CDEBUG_LOG("after normalized_title_to_asq_title:asq_title [%s]", im_ad_print.asq_title().c_str());
    }
    
    if (g_switches_on(program_fix_real_show_title)
            && (adv_data.is_program_idea || (g_switches_on(prog_super_framework) && adv_data.is_prog_adv))) {
        im_ad_print.set_asq_title(adv_data.program_real_show_title.c_str());
    }

    if (g_switches_on(pa_set_default_asq_title)) {
        if (!im_ad_print.asq_title().empty()) {
            im_ad_print.mutable_pa_feed_adv_info()->set_pa_ori_idea_title(im_ad_print.asq_title());
            CDEBUG_LOG("adv idea_id[%lu] set default pa_ori_idea_title from asq_title[%s]",
                    adv_data.idea_id, im_ad_print.asq_title().c_str());
        }
    }

    if (g_switches_on(pa_add_ori_idea_title) &&
        (adv_data.ad_type == PA_PRODUCT_AD_TYPE
        || adv_data.ad_type == PA_CAMPAIGN_AD_TYPE
        || adv_data.ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
        || adv_data.ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE
        || adv_data.ad_type == STORE_PRODUCT_AD_TYPE) && 
        !adv_data.pa_ori_idea_title.empty()) {
        im_ad_print.mutable_pa_feed_adv_info()->set_pa_ori_idea_title(adv_data.pa_ori_idea_title);
        CDEBUG_LOG("adv idea_id[%lu] set pa_ori_idea_title[%s]",
                   adv_data.idea_id, adv_data.pa_ori_idea_title.c_str());
    }

    im_ad_print.set_asq_desc1(adv_data.desc1.c_str());
    im_ad_print.set_asq_desc2(adv_data.desc2.c_str());

    im_ad_print.set_fcrank(adv_data.rank);
    im_ad_print.set_real_rank(adv_data.rank);

    im_ad_print.set_minbid(adv_data.minbid);

    //bsq_info
    logstr.clear();
    {
        logstr.appendf("%u%%%u%%%u%%%u",
                adv_data.bsq_value,
                adv_data.is_authentic_q,
                adv_data.predict_q_value,
                adv_data.mining_type);
        if (g_switches_on(record_customercenter_info)) {
            logstr.appendf("%%%u%%%.4f%%%.4f%%%.4f%%%.4f%%%u",
                    adv_data.ocpc_feedback_type,
                    adv_data.ori_reach_adjust_coe,
                    adv_data.customer_center_reach_adjust_coe,
                    adv_data.customer_center_cpa,
                    adv_data.customer_center_ocpc_bid_avg,
                    adv_data.customer_center_convert_num);
        }
    }
    if (g_switches_on(enable_feedbesroihq_coldboost)) {
        logstr.appendf("%%%u%%%u",
                adv_data.feedbesroihq_orig,
                adv_data.feedbesroihq_coldboost);
        CDEBUG_LOG("enable_feedbesroihq_coldboost im_ad_print ideaid[%lu], bsq_info[%s]",
                         adv_data.idea_id,
                         logstr.c_str());
    }
    CDEBUG_LOG("im_ad_print ideaid[%lu], bsq_info[%s]", adv_data.idea_id, logstr.c_str());
    im_ad_print.set_bs_q_value(logstr.c_str());

    // charge_method
    logstr.clear();
    logstr.appendf("%u", adv_data.charge_method);
    im_ad_print.set_charge_method(logstr.c_str());

    // qleft
    im_ad_print.set_ori_qleft(adv_data.orig_ctrq);

    // set_left_qvalue
    im_ad_print.set_left_qvalue(adv_data.pricesort_q);

    // set_ori_feedasq
    im_ad_print.set_orig_feedasq(adv_data.orig_asq);

    if (g_switches_on(ctrq_flt_to_log)) {
        im_ad_print.set_feedctrq_for_flt(adv_data.ctrq_flt);
    }

    // ad_cpm
    uint64_t ad_cpm = 0;
    if (g_switches_on(calc_ad_cpm)) {
        ad_cpm = adv_data.ad_cpm;
        CDEBUG_LOG("adv[%lu] ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else if (adv_data.bid_type == CPM_BID_TYPE
            || adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        ad_cpm = (uint64_t)(adv_data.price * (Q_FACTOR / 1000));
        CDEBUG_LOG("cpm_adv[%lu] calc ad_cpm[%lu]", adv_data.idea_id, ad_cpm);
    } else {
        ad_cpm = (uint64_t)(adv_data.price * adv_data.ctrq);
    }
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (cur_ctx && cur_ctx->ad_cpm_coefficient != 0) {
        ad_cpm = (uint64_t)(ad_cpm * cur_ctx->ad_cpm_coefficient);
    }
    im_ad_print.set_ad_cpm(ad_cpm);
    CDEBUG_LOG("im_ad_print ideaid[%lu] ad_cpm[%lu]", adv_data.idea_id, ad_cpm);

    // bes_delaydeeproiq
    if (g_switches_on(enable_bes_delaydeeproiq)) {
        bsl::string bes_delaydeeproiq_info = std::to_string(adv_data.delay_deeproiq).c_str();
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        asp_info->set_poiid(bes_delaydeeproiq_info.c_str());
        CDEBUG_LOG("adv[%lu] set bes_delaydeeproiq_asplog: [%s]", adv_data.idea_id, bes_delaydeeproiq_info.c_str());
    }

    // winq_param2
    if (g_switches_on(enable_bes_winq_param2)){
        // to asp log
        bsl::string bes_ad_dca_info;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();

        bes_ad_dca_info.appendf("%u", adv_data.winq);
        bes_ad_dca_info.appendf("_%u", adv_data.winq_param2);
        if(g_switches_on(enable_ori_ee_fc_adcpm)){
            bes_ad_dca_info.appendf("_%f", aspreq_data.ori_fc_ratio);
            bes_ad_dca_info.appendf("_%lu", adv_data.ori_ee_fc_adcpm);
        }

        asp_info->set_sales(bes_ad_dca_info.c_str());

        CDEBUG_LOG("adv[%lu] set winq: [%u], set winq_param2: [%u]", adv_data.idea_id, adv_data.winq, adv_data.winq_param2);      
    }else if (g_switches_on(enable_monitor_bes_winq)){
        // to asp log
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        asp_info->set_sales(std::to_string(adv_data.max_winq));
        CDEBUG_LOG("adv[%lu] set max_winq: [%u]", adv_data.idea_id, adv_data.max_winq);
    }

    // left_q_t
    logstr.clear();
    logstr.appendf("%0.1f", adv_data.q_t_value);
    im_ad_print.set_left_q_t(logstr.c_str());

    // target_url
    im_ad_print.set_target_url(adv_data.target_url);

    // target_url_sign
    im_ad_print.set_target_url_sign(adv_data.target_url_sign);

    if (FLAGS_multiquery_interface_update) {
        im_ad_print.mutable_multi_query_info()->set_triggered_query(adv_data.intent_package_info.query);
        im_ad_print.mutable_multi_query_info()->set_triggered_strategy(adv_data.intent_package_info.type);
        CDEBUG_LOG("im_ad_print triggered_query[%s], triggered_strategy[%u]",
            adv_data.intent_package_info.query.c_str(), adv_data.intent_package_info.type);
    }

    //只处理非闪投广告
    if ((adv_data.ad_type != PA_PRODUCT_AD_TYPE && adv_data.ad_type != PA_CAMPAIGN_AD_TYPE) && 
                (!g_switches_on(add_store_product) || (adv_data.ad_type != STORE_PRODUCT_AD_TYPE && 
                adv_data.ad_type != PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE && 
                adv_data.ad_type != PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) {
        im_ad_print.set_intent_query(adv_data.intent_keywords_info.query);
        CDEBUG_LOG("im_ad_print intent_query[%s]", adv_data.intent_keywords_info.query.c_str());
    }

    // 如果开关打开，且是由意图关键词触发的pa商品广告，将意图关键词的来源query打入asp日志
    if ((adv_data.ad_type == PA_PRODUCT_AD_TYPE || adv_data.ad_type == PA_CAMPAIGN_AD_TYPE 
             || (g_switches_on(add_store_product) && (adv_data.ad_type == STORE_PRODUCT_AD_TYPE || 
                 adv_data.ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE || 
                 adv_data.ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) &&
            adv_data.match_type == MATCH_TYPE_INTENT_KEYWORDS) {
        im_ad_print.set_intent_query(adv_data.pa_intent_keywords_info.query);
        CDEBUG_LOG("pa_im_ad_print intent_query[%s]",
            adv_data.pa_intent_keywords_info.query.c_str());
    }


    if (adv_data.product_set_id != 0) {
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_product_set_id(adv_data.product_set_id);
        CDEBUG_LOG("im_ad_print ideaid[%lu] pa_feed_adv_info.product_set_id[%lu]",
            adv_data.idea_id, adv_data.product_set_id);
    }
    for (uint32_t i = 0; i < adv_data.product_list.size(); i++) {
        im_ad_print.mutable_pa_feed_adv_info()
            ->add_product_list(adv_data.product_list[i]);
        CDEBUG_LOG("im_ad_print ideaid[%lu] pa_feed_adv_info.product_list[%lu]",
            adv_data.idea_id, adv_data.product_list[i]);
    }

    if (g_switches_on(enable_asp_log_add_dca_product_ids)
            && DcaProductIdPrintBlacklistDict::seek(adv_data.unit_id) == NULL){
        std::vector<uint64_t> product_ids_vector;
        parse_string_into_uint64_vector(adv_data.dxd_ori_product_id, product_ids_vector);
        for (uint32_t i = 0; i < product_ids_vector.size(); i++) {
            im_ad_print.mutable_pa_feed_adv_info()
                ->add_product_list(product_ids_vector[i]);
            CDEBUG_LOG("im_ad_print dca ideaid[%lu] pa_feed_adv_info.product_list[%lu]",
                adv_data.idea_id, product_ids_vector[i]);
        }
    }

    if (g_switches_on(adv_add_huitu)) {
        im_ad_print.mutable_pa_feed_adv_info()->set_huitu_id(adv_data.huitu_id);
        CDEBUG_LOG("adv_data.huitu_id is [%d].", adv_data.huitu_id);
    }

    im_ad_print.mutable_pa_feed_adv_info()->set_iad_id(td.aspreq_data.iad_id);
    CDEBUG_LOG("adv_data.iad_id is [%lu].", td.aspreq_data.iad_id);

    if (g_switches_on(adv_add_pa_pdsq)) {
        for (int i = 0; i < adv_data.pa_pdsq_list.size(); i++) {
            im_ad_print.mutable_pa_feed_adv_info()->add_pa_pdsq_list(adv_data.pa_pdsq_list[i]);
            CDEBUG_LOG("adv_data.pa_pdsq_list[i] is [%lu].", i, adv_data.pa_pdsq_list[i]);
        }
    }

    if (g_switches_on(pa_in_asp_response)) {

        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_bid_word_type(adv_data.pa_bid_word_type);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_extend_word_type(adv_data.pa_extend_word_type);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_adv_trigger_type(adv_data.pa_adv_trigger_type);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_app_filter_method(adv_data.app_filter_method);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_app_tag(adv_data.app_tag);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_app_timestamp(adv_data.app_timestamp);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_replace_picture_num(adv_data.pa_replace_picture_num);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_mt_id(adv_data.pa_mt_id);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_unit_info(adv_data.pa_unit_info);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_device_id(td.aspreq_data.device_id);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_poi_mct_lng(adv_data.pa_lng);
        im_ad_print.mutable_pa_feed_adv_info()
            ->set_pa_poi_mct_lat(adv_data.pa_lat);

        CDEBUG_LOG("im_ad_print ideaid[%lu]  pa_bid_word_type[%u] pa_extend_word_type[%u]"
                " pa_adv_trigger_type[%u] app_filter_method[%u] app_tag[%lu]"
                " app_timestamp[%u] pa_replace_picture_num[%u] is_water_mark[%d]"
                " is_floating_layer[%d] pa_mt_id[%lu] pa_unit_info[%lu]"
                " device_id[%s] pa_lat[%f] pa_lng[%f]",
                adv_data.unit_id, adv_data.pa_bid_word_type, adv_data.pa_extend_word_type,
                adv_data.pa_adv_trigger_type, adv_data.app_filter_method, adv_data.app_tag,
                adv_data.app_timestamp, adv_data.pa_replace_picture_num, adv_data.is_water_mark,
                adv_data.is_floating_layer, adv_data.pa_mt_id, adv_data.pa_unit_info,
                td.aspreq_data.device_id, adv_data.pa_lng, adv_data.pa_lat);

        if(g_switches_on(pa_nid_to_asplog)) {
            im_ad_print.mutable_pa_feed_adv_info()
                ->set_pa_nid(td.aspreq_data.article_id);
            CDEBUG_LOG("im_ad_print article_id[%lu]", td.aspreq_data.article_id);
        }

        for (uint32_t i = 0; i < adv_data.pa_product_trigger_type_list.size(); i++) {
            im_ad_print.mutable_pa_feed_adv_info()->add_pa_product_trigger_type(
                    adv_data.pa_product_trigger_type_list[i]);
            CDEBUG_LOG("im_ad_print ideaid[%lu] pa_feed_adv_info.product_trigger_type[%u]",
                    adv_data.idea_id, adv_data.pa_product_trigger_type_list[i]);
        }
    }

    // roiq & wconvq
    im_ad_print.set_roiq(adv_data.roiq);
    im_ad_print.set_wconvq(adv_data.wconvq);
    im_ad_print.set_video_quality_score(adv_data.video_quality_score);
    
    if (FLAGS_process_virtual_mt && g_switches_on(process_virtual_mt)) {
        for (uint32_t i = 0; i < adv_data.virtual_mt_ids.size(); i++) {
            im_ad_print.add_feed_virtual_mt_ids(adv_data.virtual_mt_ids[i]);
            CDEBUG_LOG("im_ad_print ideaid[%lu] virtual_mt_ids[%u]",
                    adv_data.idea_id, adv_data.virtual_mt_ids[i]);
        }
    }
    {
        im_ad_print.set_feed_ori_mt_id(adv_data.ori_mt_id);
        CDEBUG_LOG("im_ad_print ideaid[%lu] ori_mt_id[%u]", adv_data.idea_id, adv_data.ori_mt_id);
    }
    
    // set k12flq 
    im_ad_print.set_k12flq(adv_data.k12flq);   

    // set assistq
    if (g_switches_on(enable_unified_feedroiq_assist) && g_switches_on(enable_assistq_ecpc_bid_ratio) 
        && g_switches_on(enable_assistq_to_asplog)) {
        im_ad_print.set_assistq(adv_data.assistq);
        im_ad_print.set_assistq_bid_ratio(adv_data.assistq_bid_ratio);
    }

    // set grade value
    if (g_switches_on(enable_grade_assist_ecpc_bid_adjust) && g_switches_on(enable_grade_to_asplog)) {
        im_ad_print.set_grade_value(adv_data.grade_realtime_value);
        im_ad_print.set_grade_assist_ratio(adv_data.grade_assist_ratio);
    }
 
    // set accurate_ovlexp_id
    if (g_switches_on(enable_generate_accurate_ovlexp_id)){
        for (int i = 0; i < adv_data.ad_ovlexp_id_list.size(); i++){
            im_ad_print.add_ad_ovlexp_id_list(adv_data.ad_ovlexp_id_list[i]);
            CDEBUG_LOG("add ad_ovlexp_id_list to asplog adv[%lu], ad_ovl_exp_id[%s]", adv_data.idea_id, adv_data.ad_ovlexp_id_list[i].c_str());
        }
    }

    if(g_switches_on(enable_print_crowd_bid_info_to_asplog)){
        bsl::string logstr;
        logstr.clear();
        logstr.appendf("%s", adv_data.adx_adcpm_info.c_str());
        CDEBUG_LOG("print_crowd_bid_info_to_asplog: %s", logstr.c_str());
        if (g_switches_on(enable_bes_adcpm_divid_barrel)){
            logstr.appendf("DqnBegin_%s_DqnEnd", adv_data.adcpm_divid_info.c_str());
            CDEBUG_LOG("print_bes_adcpm_divid_barrel: %s", logstr.c_str());
        }
        if (g_switches_on(enable_bes_compet_vivo_log)){
            logstr.appendf("&&&%s", adv_data.adcpm_vivo_info.c_str());
            CDEBUG_LOG("print_bes_adcpm_vivo_info: %s", adv_data.adcpm_vivo_info.c_str());
        }
        im_ad_print.set_crowd_bid_info(logstr.c_str());
    }

    

    if (g_switches_on(enable_effectvie_tag_to_asp)) {
        im_ad_print.set_ztc_replace_flag(adv_data.bes_effective_q_tag);
        CDEBUG_LOG("im_ad_print unitid[%lu] bes_effective_q_tag[%u]", adv_data.unit_id, adv_data.bes_effective_q_tag);

        int effective_q_whitelist = ((adv_data.enable_effective_interaction_mock_cvrq ? 1 :0 ) << 1 ) | (adv_data.enable_effective_interaction_ctrq ? 1 : 0);
        im_ad_print.set_liveroiq_bid_ratio(effective_q_whitelist);
        CDEBUG_LOG("im_ad_print unitid[%lu] effective_q_whitelist[%d]", adv_data.unit_id, effective_q_whitelist); 
    } else {
        // set liveroiq bid ratio
        im_ad_print.set_liveroiq_bid_ratio(adv_data.liveroiq_bid_ratio);
        CDEBUG_LOG("im_ad_print ideaid[%lu] liveroiq_bid_ratio[%f]",  
                adv_data.idea_id, adv_data.liveroiq_bid_ratio); 
        // reuse shitu ztc_replace_flag to store image select_idx
        im_ad_print.set_ztc_replace_flag(adv_data.select_idx);
        CDEBUG_LOG("im_ad_print ideaid[%lu] select_idx[%u]", adv_data.idea_id, adv_data.select_idx);
    }
    

    // reuse shitu dynamic_creative_tag and dynamic_idea_sublink to record ord programmatic creative ad
    if (g_switches_on(is_programmatic_creative_valid)) {
        bsl::string logstr;
        logstr.clear();
        logstr.appendf("%u#%s", adv_data.is_hit_programmatic_creative, 
                adv_data.program_ori_title.c_str());
        im_ad_print.set_dynamic_idea_sublink(logstr.c_str());
        CDEBUG_LOG("im_ad_print ideaid[%lu] is_hit_programmatic_creative[%u] program_ori_title[%s]", 
                adv_data.idea_id, adv_data.is_hit_programmatic_creative, adv_data.program_ori_title.c_str());
    }
    if (g_switches_on(wuliao_strategy_ver)) {
        im_ad_print.set_wuliao_strategy_ver(adv_data.wuliao_strategy_ver.c_str());
        CDEBUG_LOG("add wuliao_strategy_ver[%s] to shitu succ", adv_data.wuliao_strategy_ver.c_str());
    }


    im_ad_print.set_lu_consume_ad_info(adv_data.dynamic_vcg_adv_info);
    CDEBUG_LOG("im_ad_print ideaid[%lu] dynamic_vcg_adv_info[%s] at lu_consume_ad_info",
            adv_data.idea_id, adv_data.dynamic_vcg_adv_info.c_str());

    {
        im_ad_print.set_trade2(adv_data.trade_id);
        CDEBUG_LOG("im_ad_print ideaid[%lu] trade_id[%u] at trade_id",
                adv_data.idea_id, adv_data.trade_id);
    }

    {
        im_ad_print.set_app_id(adv_data.app_category);
        CDEBUG_LOG("adv user[%u] set app_category[%s]", adv_data.user_id, im_ad_print.app_id().c_str());
    }


    // word_branch
    {
        im_ad_print.set_feed_word_branch(adv_data.word_branch);
        CDEBUG_LOG("adv user[%u] set feed_word_branch[%d]", adv_data.word_branch);
    }

    if (g_switches_on(enable_bes_roiq_logit_delta)) {
        im_ad_print.set_title_richq(adv_data.logit_delta_roiq);
        CDEBUG_LOG("adv [%lu] set asplog im_ad_print logit_delta_roiq[%u]",
                   adv_data.idea_id, im_ad_print.title_richq());
    }

    im_ad_print.set_msa_mtq(adv_data.orig_roiq);
    CDEBUG_LOG("adv unit[%lu] set orig_roiq[%u]", adv_data.unit_id, adv_data.orig_roiq);
    if(g_switches_on(remain_prem_ratio_log)) {
        im_ad_print.set_msa_ubmq(static_cast<uint32_t>(adv_data.remain_prem_ratio * 1000));
        CDEBUG_LOG("adv unit[%lu] set remain_prem_ratio[%u]", 
                        adv_data.unit_id, static_cast<uint32_t>(adv_data.remain_prem_ratio * 1000));
    } else {
        im_ad_print.set_msa_ubmq(adv_data.roi_sortq);
        CDEBUG_LOG("adv unit[%lu] set roi_sortq[%u]", adv_data.unit_id, adv_data.roi_sortq);
    }

    if (g_switches_on(dump_labelmodelq_into_asp)) {
        im_ad_print.set_feedroiq_labelmodel_convertq(adv_data.feedroiq_labelmodel_convertq);
        CDEBUG_LOG("adv unit[%lu] set feedroiq_labelmodel_convertq[%lu]", adv_data.unit_id, adv_data.feedroiq_labelmodel_convertq);
        im_ad_print.set_feedroiq_labelmodel_delayq(adv_data.feedroiq_labelmodel_delayq);
        CDEBUG_LOG("adv unit[%lu] set feedroiq_labelmodel_delayq[%u]", adv_data.unit_id, adv_data.feedroiq_labelmodel_delayq);
        im_ad_print.set_feedroiq_labelmodel_roiq(adv_data.feedroiq_labelmodel_roiq);
        CDEBUG_LOG("adv unit[%lu] set feedroiq_labelmodel_roiq[%u]", adv_data.unit_id, adv_data.feedroiq_labelmodel_roiq);
    }

    if (g_switches_on(dump_posterior_floats_to_asp)) {
        if (adv_data.slot_cvm_info_list.size() == 5) {
            set_posterior_floats_to_asp(q_ctx, adv_data, im_ad_print);
        } else {
            CDEBUG_LOG("adv_data.slot_cvm_info_list.size is not equal to 5");
        }
    }

    if (g_switches_on(dump_roideepq_into_shitu)) {
        im_ad_print.set_roideepq(adv_data.roideepq);
        CDEBUG_LOG("adv unit[%lu] set roideepq[%u] after roideepq[%u]",
           adv_data.unit_id, adv_data.roideepq, im_ad_print.roideepq());
    }

    if (g_switches_on(add_asroiq_type)) {
        im_ad_print.set_dsa_flag(adv_data.asroiq_type);
        CDEBUG_LOG("adv unit[%lu] set asroiq_type[%u]", adv_data.unit_id, adv_data.asroiq_type);
    }


    im_ad_print.set_at_flag(adv_data.trans_form);
    CDEBUG_LOG("adv unit[%lu] set trans_form[%u]", adv_data.unit_id, adv_data.trans_form);

    im_ad_print.set_wctrl(adv_data.wctrl);
    CDEBUG_LOG("adv user[%u] set wctrl[%s]", adv_data.user_id, im_ad_print.wctrl().c_str());

    uint32_t article_category_id = 0;
    if (td.aspreq_data.news_category_id[0] != '\0' &&
            convert_to_uint32(td.aspreq_data.news_category_id, &article_category_id) == 0) {
        //不打点文章类目的流量比如列表页
        std::string listpage_srcids = PD()->global_params_conf->listpage_srcids();
        if (!is_src_in_config(listpage_srcids, TD(q_ctx).aspreq_data.src_id[0])) {
            im_ad_print.set_text_sim(article_category_id);
            CDEBUG_LOG("detail page im_ad_print text_sim[%u]", im_ad_print.text_sim());
        } else {
            CDEBUG_LOG("list page no im_ad_print text_sim");
        }
    } else {
        CDEBUG_LOG("im_ad_print text_sim fail");
    }

    im_ad_print.set_ad_channel(adv_data.ad_lib_src);
    CDEBUG_LOG("adv ad channel [%u]", adv_data.ad_lib_src);

    //record ocpc_level reuse pricing_type in asplog
    im_ad_print.set_pricing_type(adv_data.ocpm_level);
    CDEBUG_LOG("adv[%lu] ad ocpm_level[%u]", adv_data.idea_id,
            adv_data.ocpm_level);
    
    im_ad_print.set_cali_price_q(adv_data.cali_price_q);
    CDEBUG_LOG("adv[%lu] ad cali_price_q[%u]", adv_data.idea_id,
            adv_data.cali_price_q);

    im_ad_print.set_pay_type(adv_data.pay_type);
    CDEBUG_LOG("adv[%lu] ad pay_type[%u]", adv_data.idea_id,
            adv_data.pay_type);

    if (g_switches_on(enable_feed_ad_entity_tag_asp_for_exp)){
        adv_data.entity_item_list.clear();
        adv_data.entity_item_list.emplace_back(adv_data.feed_ad_entity_tag, adv_data.feed_ad_entity_sign, 0.0);
        CDEBUG_LOG("adv ad entity_tag[%s]", adv_data.feed_ad_entity_tag.c_str());
    }

    if (g_switches_on(enable_bid_source_into_log)) {
        im_ad_print.set_bid_source(adv_data.bid_source);
        CDEBUG_LOG("adv[%lu] ad bid_source[%u]", adv_data.unit_id, adv_data.bid_source);
    }
    
    if (g_switches_on(enable_project_id)) {
        im_ad_print.set_project_id(adv_data.project_id);
        CDEBUG_LOG("adv[%lu] ad project_id[%lu]", adv_data.unit_id, adv_data.project_id);
    }
    
    if (g_switches_on(bes_add_feedback_agg_log)) {
        im_ad_print.set_feedback_agg_tag(adv_data.feedback_agg_tag);
        im_ad_print.set_feedback_agg_id(adv_data.feedback_agg_id);
        CDEBUG_LOG("adv[%lu] ad feedback_agg_tag[%u] feedback_agg_tag[%lu]",
                adv_data.unit_id, adv_data.feedback_agg_tag, adv_data.feedback_agg_id);
    }

    if (g_switches_on(enable_feed_ad_entity_tag_asp)) {
        bsl::string entity_list_info = "";
        bsl::string zhuida_entity_eshow_list_info = "";
        for (size_t i = 0; i < adv_data.entity_item_list.size(); ++i) {
            entity_list_info.appendf("%s;", adv_data.entity_item_list[i].entity_tag.c_str());
            CDEBUG_LOG("asp log add entity tag [%s]", entity_list_info.c_str());

            uint64_t zhuida_entity_sign = adv_data.entity_item_list[i].entity_sign;
            if (td.entity_sign_eshow_times.count(zhuida_entity_sign)) {
                const std::string& zhuida_entity_tag = adv_data.entity_item_list[i].entity_tag;
                const uint32_t& zhuida_entity_eshow = td.entity_sign_eshow_times[zhuida_entity_sign];
                zhuida_entity_eshow_list_info.appendf("%s:%u;", zhuida_entity_tag.c_str(), zhuida_entity_eshow);
                CDEBUG_LOG("asp log add zhuida_entity_tag [%s], zhuida_entity_eshow [%u]", zhuida_entity_tag.c_str(), zhuida_entity_eshow);
            }
        }

        entity_list_info = entity_list_info.substr(0, entity_list_info.length() - 1);
        if (!g_switches_on(whole_log_v2)) {
            im_ad_print.set_feed_ad_entity_tag(entity_list_info.c_str());
        }
        CDEBUG_LOG("asp log entity_list_info[%s]", entity_list_info.c_str());

        zhuida_entity_eshow_list_info = zhuida_entity_eshow_list_info.substr(0, zhuida_entity_eshow_list_info.length() - 1);
        im_ad_print.set_zhuida_entity_eshow(zhuida_entity_eshow_list_info.c_str());
        CDEBUG_LOG("asp log zhuida_entity_eshow_list_info [%s]", zhuida_entity_eshow_list_info.c_str());
    }

    if (g_switches_on(autobid_info_shitu)) {
        bsl::string autobid_info = "";
        if (g_switches_on(newadv_explore_autobid)) {
            autobid_info.appendf("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%f|%d",
                    adv_data.is_auto_bid,
                    adv_data.is_auto_bid_manual,
                    adv_data.auto_bid_lower_bound,
                    adv_data.auto_bid_upper_bound,
                    adv_data.auto_bid_deep_lower_bound,
                    adv_data.auto_bid_deep_upper_bound,
                    adv_data.orig_auto_bid_lower_bound,
                    adv_data.orig_auto_bid_upper_bound,
                    adv_data.orig_auto_bid_deep_lower_bound,
                    adv_data.orig_auto_bid_deep_upper_bound,
                    adv_data.reset_auto_bid_lower_bound,
                    adv_data.reset_auto_bid_upper_bound,
                    adv_data.reset_auto_bid_deep_lower_bound,
                    adv_data.reset_auto_bid_deep_upper_bound,
                    adv_data.autobid_personalized_ratio,
                    adv_data.is_auto_bid_explore);
            im_ad_print.set_autobid_info(autobid_info.c_str()); 
            CDEBUG_LOG("adv[%llu], autobid_explore info into shitu %s", adv_data.unit_id, autobid_info.c_str());
        } else {
            autobid_info.appendf("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%f",
                                adv_data.is_auto_bid,
                                adv_data.is_auto_bid_manual,
                                adv_data.auto_bid_lower_bound,
                                adv_data.auto_bid_upper_bound,
                                adv_data.auto_bid_deep_lower_bound,
                                adv_data.auto_bid_deep_upper_bound,
                                adv_data.orig_auto_bid_lower_bound,
                                adv_data.orig_auto_bid_upper_bound,
                                adv_data.orig_auto_bid_deep_lower_bound,
                                adv_data.orig_auto_bid_deep_upper_bound,
                                adv_data.reset_auto_bid_lower_bound,
                                adv_data.reset_auto_bid_upper_bound,
                                adv_data.reset_auto_bid_deep_lower_bound,
                                adv_data.reset_auto_bid_deep_upper_bound,
                                adv_data.autobid_personalized_ratio);
            im_ad_print.set_autobid_info(autobid_info.c_str());
            CDEBUG_LOG("autobid_per info into shitu %s", autobid_info.c_str());
        }
    }

    if (g_switches_on(enable_entityid_asp)) {
        std::string entity_asp = std::to_string(adv_data.entity_id_new);
        im_ad_print.set_feed_ad_interest_tag(entity_asp.c_str());
        CDEBUG_LOG("adv[%lu] log entity_id_new to asp feed_ad_interest_tag[%s]", 
                adv_data.idea_id, entity_asp.c_str());
    } else if (g_switches_on(add_content_center_interest)) {
        bsl::string interest_list_info = "";
        for (int i = 0; i < adv_data.interest_item_list.size(); i++) {
            interest_list_info.appendf("%s;", adv_data.interest_item_list[i].interest_tag.c_str());
            CDEBUG_LOG("asp log add interest tag[%s]",
                    adv_data.interest_item_list[i].interest_tag.c_str());
        }
        if (interest_list_info.length() >= 1) {
            interest_list_info = interest_list_info.substr(0, interest_list_info.length() - 1);
        }
        im_ad_print.set_feed_ad_interest_tag(interest_list_info.c_str());
        CDEBUG_LOG("asp log interest_list_info[%s]", interest_list_info.c_str());
    }

    if (g_switches_on(enable_video_support)) {
        im_ad_print.set_video_support_coe(adv_data.video_support_coe);
        CDEBUG_LOG("adv[%lu] ad video_support_coe[%f]",
                   adv_data.idea_id, adv_data.video_support_coe);
    }

    if (g_switches_on(auto_bid_ori_info)) {
        im_ad_print.set_auto_bid_bid_ori(adv_data.auto_bid_bid_ori);
        im_ad_print.set_auto_bid_deep_obid_ori(adv_data.auto_bid_deep_obid_ori);
        CDEBUG_LOG("adv[%lu] asp log auto_bid bid_ori[%u], deep_obid_ori[%u]",
                adv_data.idea_id, adv_data.auto_bid_bid_ori, adv_data.auto_bid_deep_obid_ori);
    }

    im_ad_print.set_union_video_adjust_ratio(adv_data.union_video_adjust_ratio);
    CDEBUG_LOG("adv[%lu] ad union_video_adjust_ratio[%f]",
            adv_data.idea_id, adv_data.union_video_adjust_ratio);

    // 行动号召新增打点asp日志
    if (g_switches_on(enable_call_to_action_tag_asp)) {
        if (g_switches_on(bes_bidding_ee_v1)) {
            bsl::string call_to_action_text_str;
            
            call_to_action_text_str.appendf("%u", adv_data.ee_fc_label);
            call_to_action_text_str.appendf("_%.6f", adv_data.ee_ratio);
            call_to_action_text_str.appendf("_%.6f", adv_data.ori_fc_ratio);
            call_to_action_text_str.appendf("_%.6f", adv_data.ee_fc_ratio);
            call_to_action_text_str.appendf("_%llu", adv_data.ee_fc_adcpm);
            if (g_switches_on(enable_unified_division)) {
                call_to_action_text_str.appendf("_%.4f", adv_data.explore_ratio);
                call_to_action_text_str.appendf("_%.4f", adv_data.mt_comp_ad_cpm_ratio);
                CDEBUG_LOG("im_ad_print adv[%llu] explore_ratio[%.4f] "
                    "mt_comp_ad_cpm_ratio[%.4f]", adv_data.idea_id, adv_data.explore_ratio,
                    adv_data.mt_comp_ad_cpm_ratio);
            }
            
            im_ad_print.set_call_to_action_text(call_to_action_text_str.c_str());
            CDEBUG_LOG("im_ad_print adv[%llu] set call_to_action_text[%s]", 
                    adv_data.idea_id, call_to_action_text_str.c_str());
        } else {
            im_ad_print.set_call_to_action_text(adv_data.call_to_action_text.c_str());
            CDEBUG_LOG("adv[%lu] call to action text[%s]",
                    adv_data.idea_id, adv_data.call_to_action_text.c_str());
        }
    }
    
    if (g_switches_on(enable_call_to_meg_trade2_asp)) {
        im_ad_print.set_meg_trade(adv_data.trade2_meg);
        CDEBUG_LOG("adv[%lu] call to meg_trade[%u]",
                adv_data.idea_id, adv_data.trade2_meg);
    }

    if (g_switches_on(enable_call_to_adv_candidate_info_asp)) {
        im_ad_print.set_ad_candidate_info(adv_data.ad_candidate_info);
        CDEBUG_LOG("adv[%lu] call to adv_candidate_info[%s]",
                adv_data.idea_id, adv_data.ad_candidate_info.c_str());
    }

    // zhangxiaoyi01 719点击区域标识打点asp日志
    std::string default_cca_sign = "-";
    im_ad_print.set_cca(default_cca_sign);
    CDEBUG_LOG("adv[%lu] set asplog default click area sign[%s]", 
            adv_data.idea_id, default_cca_sign.c_str());


    // zhangxiaoyi01 高级表单solutionId打点asp日志
    im_ad_print.set_form_front_sid(adv_data.front_general_sign);
    CDEBUG_LOG("adv[%lu] set asplog form front sid_sign[%s]", 
            adv_data.idea_id, adv_data.front_general_sign.c_str());

        im_ad_print.set_ori_closeq(adv_data.closeq);
        CDEBUG_LOG("adv[%lu] ad closeq[%u]", adv_data.idea_id, adv_data.closeq);

    if (adv_data.is_need_eplayq) {
        im_ad_print.set_eplayq(adv_data.eplayq);
        CDEBUG_LOG("adv[%lu] ad eplayq[%u]", adv_data.idea_id, adv_data.eplayq);
    }

    if (adv_data.is_need_eplay_convq) {
        im_ad_print.set_eplay_convq(adv_data.eplay_convq);
        im_ad_print.set_ori_eplay_convq(adv_data.ori_eplay_convq);
        CDEBUG_LOG("adv[%lu] ad eplay_convq[%u] ori_eplay_convq[%u]", adv_data.idea_id, adv_data.eplay_convq, adv_data.ori_eplay_convq);
    }
    if (adv_data.is_need_eplay_convq) {
        im_ad_print.set_ceplayq(adv_data.ceplayq);
        im_ad_print.set_ori_ceplayq(adv_data.ori_ceplayq);
        CDEBUG_LOG("adv[%lu] ad ceplayq[%u] ori_ceplayq[%u]", adv_data.idea_id, adv_data.ceplayq, adv_data.ori_ceplayq);
    }

    if (g_switches_on(enable_eplay_check_time_asp)) {
        im_ad_print.set_eplay_check_time(adv_data.eplay_check_time);
        CDEBUG_LOG("adv[%lu] ad eplay_check_time[%.2f]", adv_data.idea_id, adv_data.eplay_check_time);
    }

    if (g_switches_on(enable_attribution_info_to_asp)) {
        im_ad_print.set_attribute_list(adv_data.attribute_list);
        if (!g_switches_on(mt_comp_acb_control)) {
            im_ad_print.set_attribution_eshow_score(adv_data.attribution_eshow_score);
        }
        im_ad_print.set_eshow_convq(adv_data.eshow_convq);
        im_ad_print.set_ori_eshow_convq(adv_data.ori_eshow_convq);
        CDEBUG_LOG("adv[%lu] ad attribute_list[%u] attribution_eshow_score[%llu] eshow_convq[%llu] ori_eshow_convq[%llu]",
                adv_data.idea_id, adv_data.attribute_list, adv_data.attribution_eshow_score, adv_data.eshow_convq, adv_data.ori_eshow_convq);
    }

    if(g_switches_on(enable_click_price_in_asp)) {
        uint32_t clk_price;
        if (adv_data.click_price != 0) {
            clk_price = adv_data.click_price;
        } else if (adv_data.price_before_bank_accont > 0) {
            clk_price = adv_data.price_before_bank_accont;
        } else {
            clk_price = adv_data.price;
        }
        im_ad_print.set_adv_click_price(clk_price);
        CDEBUG_LOG("enable_click_price_in_asp adv[%lu] set_adv_click_price[%u]", adv_data.unit_id, clk_price);
    }

    if (g_switches_on(enable_bid_framework_info_to_asp)){
        im_ad_print.set_bid_fram_gap(adv_data.bid_fram_gap);
        im_ad_print.set_bid_fram_q_value(adv_data.bid_fram_q_value);
        im_ad_print.set_bid_fram_tag(adv_data.bid_fram_tag);
        CDEBUG_LOG("adv[%lu] ad bid_fram_gap[%.2f] bid_fram_q_value[%.2f] bid_fram_tag[%u]", 
                adv_data.unit_id, adv_data.bid_fram_gap, adv_data.bid_fram_q_value, adv_data.bid_fram_tag);
    }

    if (g_switches_on(enable_video_context_asp)) {
        im_ad_print.set_video_context(td.aspreq_data.video_context.c_str());
        CDEBUG_LOG("adv[%lu] ad video_context[%s]", adv_data.idea_id, td.aspreq_data.video_context.c_str());
    }

    if (g_switches_on(enable_entry_video_type)) {
        im_ad_print.set_entry_video_type(td.aspreq_data.entry_video_type.c_str());
        CDEBUG_LOG("adv[%lu] ad entry_video_type[%s]", adv_data.idea_id, td.aspreq_data.entry_video_type.c_str());
    }

    if (g_switches_on(enable_showq_to_asp)) {
        im_ad_print.set_showq(adv_data.showq);
        im_ad_print.set_is_selected_by_showq(adv_data.is_selected_by_showq);
        CDEBUG_LOG("adv[%lu] showq[%lu]", adv_data.idea_id, adv_data.showq);
    }

    if (g_switches_on(enable_mtq_eplay_to_asp)) {
        im_ad_print.set_mtq_eplay_value(adv_data.mtq_eplay_value);
        im_ad_print.set_mtq_eshow_value(adv_data.mtq_eshow_value);
        CDEBUG_LOG("mtq_eplay_value[%lu] mtq_eshow_value[%lu]", adv_data.mtq_eplay_value,
                adv_data.mtq_eshow_value);
    }

    if (g_switches_on(enable_videoq_mmdict)) {
        im_ad_print.set_video_mmdict(adv_data.video_mmdict.c_str());
        im_ad_print.set_title_mmdict(adv_data.title_mmdict.c_str());
        CDEBUG_LOG("adv[%lu] video_mmdict[%s] title_mmdict[%s]", adv_data.idea_id, adv_data.video_mmdict.c_str(), adv_data.title_mmdict.c_str());
    }
    if (g_switches_on(enable_splay_profile)) {
        im_ad_print.set_trade2_playtime_list(adv_data.trade2_playtime_list.c_str());
        im_ad_print.set_brand_playtime_list(adv_data.brand_playtime_list.c_str());
        CDEBUG_LOG("adv[%lu] trade2_playtime_list[%s] brand_playtime_list[%s]", 
            adv_data.idea_id, adv_data.trade2_playtime_list.c_str(), adv_data.brand_playtime_list.c_str());
    }

    im_ad_print.set_life_stage(adv_data.life_stage);
    CDEBUG_LOG("adv[%lu] ad life_stage[%u]", adv_data.idea_id, adv_data.life_stage);
    
    if (g_switches_on(enable_mini_prog_appid) &&
        adv_data.mprogid > 0) {
        im_ad_print.set_mprogid(adv_data.mprogid);
        CDEBUG_LOG("adv[%lu] ad mprogid[%u]", adv_data.idea_id, adv_data.mprogid);
    }
    im_ad_print.set_scvr(adv_data.scvr);
    im_ad_print.set_ori_scvr(adv_data.ori_scvr);
    CDEBUG_LOG("adv[%lu] scvr[%lu] ori_scvr[%lu]", adv_data.idea_id, adv_data.scvr, adv_data.ori_scvr);
    // write eq
    im_ad_print.set_eq(adv_data.orig_eq);
    im_ad_print.set_session_id(0);
    CDEBUG_LOG("adv[%lu] eq_value[%lu] session_id[0]", 
        adv_data.idea_id, adv_data.orig_eq);
    // write asq_embedding
    src_id = td.aspreq_data.src_id[0];
    if (TD(q_ctx).is_eq_affected_flow) {
        size_t idx_tmp = 0;
        for (std::vector<float>::iterator it_value = adv_data.asq_embedding_list.begin();
            it_value != adv_data.asq_embedding_list.end(); ++it_value) {
            im_ad_print.add_asq_embedding(*it_value);
            CDEBUG_LOG("asq_emb vec idx[%lu] value[%.6f]", idx_tmp, *it_value);
            ++idx_tmp;
        }
    }

    if (g_switches_on(unbiased_flow)) {
        im_ad_print.set_unbiased_tag(adv_data.is_unbiased_flow);
        CDEBUG_LOG("adv[%lu] unbiased_flow[%u]", 
                adv_data.idea_id, adv_data.is_unbiased_flow);
    }
    if (g_switches_on(new_ocpm_roiq_field)) {
        im_ad_print.set_ocpm_roiq(adv_data.ocpm_roiq);
        CDEBUG_LOG("adv[%lu] ocpm_roiq[%u]", adv_data.idea_id, adv_data.ocpm_roiq);
    }

    im_ad_print.set_ad_pic_width(adv_data.ad_pic_width);
    im_ad_print.set_ad_pic_height(adv_data.ad_pic_height);
    CDEBUG_LOG("adv[%lu] ad_pic_width [%u] ad_pic_height [%u]", 
            adv_data.idea_id, adv_data.ad_pic_width, adv_data.ad_pic_height);

    im_ad_print.set_feed_upload_news_id(TD(q_ctx).aspreq_data.feed_upload_news_id.c_str());
    im_ad_print.set_feed_upload_title(TD(q_ctx).aspreq_data.feed_upload_title.c_str());
    im_ad_print.set_feed_upload_category(TD(q_ctx).aspreq_data.feed_upload_category.c_str());
    im_ad_print.set_feed_upload_category_2(TD(q_ctx).aspreq_data.feed_upload_category_2.c_str());
    im_ad_print.set_feed_upload_src(TD(q_ctx).aspreq_data.feed_upload_src.c_str());
    im_ad_print.set_feed_upload_author_id(TD(q_ctx).aspreq_data.feed_upload_author_id.c_str());
    im_ad_print.set_feed_upload_tag(TD(q_ctx).aspreq_data.feed_upload_tag.c_str());
    im_ad_print.set_feed_upload_clk(TD(q_ctx).aspreq_data.feed_upload_clk.c_str());
    im_ad_print.set_feed_upload_news_mt(TD(q_ctx).aspreq_data.feed_upload_news_mt.c_str());
    im_ad_print.set_feed_upload_show_ts(TD(q_ctx).aspreq_data.feed_upload_show_ts.c_str());
    im_ad_print.set_feed_upload_clk_ts(TD(q_ctx).aspreq_data.feed_upload_clk_ts.c_str());
    im_ad_print.set_feed_upload_refresh_count(TD(q_ctx).aspreq_data.feed_upload_refresh_count.c_str());

    if (g_switches_on(parse_news_show_clk)) {
        im_ad_print.set_news_show_clk(TD(q_ctx).aspreq_data.news_show_clk.c_str());
        im_ad_print.set_newstype_show_clk(TD(q_ctx).aspreq_data.news_type_show_clk.c_str());
        im_ad_print.set_newscate_show_clk(TD(q_ctx).aspreq_data.news_cate_show_clk.c_str());
        im_ad_print.set_newssubcate_show_clk(TD(q_ctx).aspreq_data.news_subcate_show_clk.c_str());
    }

    if (g_switches_on(parse_async_news_show_clk)) {
        im_ad_print.set_async_news_show_clk(TD(q_ctx).aspreq_data.async_news_show_clk.c_str());
        im_ad_print.set_async_newstype_show_clk(TD(q_ctx).aspreq_data.async_news_type_show_clk.c_str());
        im_ad_print.set_async_newscate_show_clk(TD(q_ctx).aspreq_data.async_news_cate_show_clk.c_str());
        im_ad_print.set_async_newssubcate_show_clk(TD(q_ctx).aspreq_data.async_news_subcate_show_clk.c_str());
    }

    if (g_switches_on(log_plid_chid)) {
        im_ad_print.set_place_id(TD(q_ctx).aspreq_data.place_id);
        im_ad_print.set_channel_id(TD(q_ctx).aspreq_data.channel_id);
    }

    im_ad_print.set_is_feed_async_ad(TD(q_ctx).aspreq_data.is_feed_async_ad);
    if (g_switches_on(parse_device_charac)) {
        im_ad_print.set_device_charac(TD(q_ctx).aspreq_data.device_charac);
        im_ad_print.set_scroll_trace(TD(q_ctx).aspreq_data.scroll_trace);
    }

    if (g_switches_on(bes_media_package)) {
        im_ad_print.set_media_package_tag(adv_data.media_package_tag);
        im_ad_print.set_media_package_tag_version(adv_data.media_package_tag_version);
        CDEBUG_LOG("media_package_tag:[%lu] media_package_tag_version[%u]",
                adv_data.media_package_tag, adv_data.media_package_tag_version);
    }

    if (g_switches_on(log_reach_coe)) {
        char value_buf[NORMAL_BUFFER_LEN] = {'\0'};
        snprintf(value_buf, NORMAL_BUFFER_LEN, "%0.3f#%0.3f", adv_data.reach_adjust_coe, adv_data.ocpc_bid_ratio);
        im_ad_print.set_ocpc_bidding(value_buf);
    }
    
    im_ad_print.set_feed_mt_trans_tag(adv_data.feed_mt_trans_tag);
    CDEBUG_LOG("adv[%lu] im_ad_print set feed_mt_trans_tag[%d]", adv_data.idea_id, im_ad_print.feed_mt_trans_tag());

    
    if (g_switches_on(enable_effectvie_tag_to_asp)) {
        im_ad_print.set_dynamic_interval_floor(adv_data.bes_effective_interaction_time);
        im_ad_print.set_dynamic_stepback_features(adv_data.effective_interaction_time_series);
        CDEBUG_LOG("adv[%lu] set asplog bes_effective_interaction_time[%u] effective_interaction_time_series[%s]", 
                adv_data.idea_id, adv_data.bes_effective_interaction_time, adv_data.effective_interaction_time_series.c_str());
    } else {
        // 719 动态退楼字段
        im_ad_print.set_dynamic_interval_floor(adv_data.dynamic_interval_floor);
        // dynamic_stepback_features字段没有使用，复用该字段落bes行动号召按钮文案日志
        im_ad_print.set_dynamic_stepback_features(adv_data.dynamic_stepback_features);
        CDEBUG_LOG("adv[%lu] set asplog dynamic_interval_floor[%u] dynamic_stepback_features[%s]", 
                adv_data.idea_id, adv_data.dynamic_interval_floor, adv_data.dynamic_stepback_features.c_str());
    }

    

    const std::string &print_mt_trans_aeid_srcid_whitelist = PD()->global_params_conf->print_mt_trans_aeid_srcid_whitelist();

    bsl::string bes_mt_trans;
    bes_mt_trans.clear();
    bes_mt_trans.appendf("%u", adv_data.bes_mt_product_type);
    for (int i = 0; i < adv_data.bes_mt_transform_candidate.size(); ++i) {
        bes_mt_trans.appendf("#%u", adv_data.bes_mt_transform_candidate[i].mt_id);
    }
    im_ad_print.set_bes_mt_trans(bes_mt_trans.c_str());
    CDEBUG_LOG("im_ad_print set bes_mt_trans[%s]", bes_mt_trans.c_str());


    if (g_switches_on(enable_videoq_title_emb)) {
        int src_id = td.aspreq_data.src_id[0];
        std::string title_emb_srcids = PD()->global_params_conf->videoq_title_emb_srcids();
        if (td.is_setvideoq_emb && is_src_in_config(title_emb_srcids, src_id)) {
            bsl::string videoq_emb_vec_log;
            videoq_emb_vec_log.clear();
            int videoq_emb_vec_size = td._videoq_emb_data.size();
            for (int i = 0; i < videoq_emb_vec_size; ++i) {
                if (i == 0) {
                    videoq_emb_vec_log.appendf("%.6f", td._videoq_emb_data[i]);
                } else {
                    videoq_emb_vec_log.appendf(",%.6f", td._videoq_emb_data[i]);
                }
            }
            im_ad_print.set_ad_image_class_970_top1_label(videoq_emb_vec_log.c_str());
            CDEBUG_LOG("im_ad_print set videoq_title_emb[%s]", videoq_emb_vec_log.c_str());
        } 
    }
    if (g_switches_on(msa_pegasus_ctrq)) {
        im_ad_print.set_msa_pegasus_ctrq(adv_data.product_type);
        CDEBUG_LOG("adv product_type[%d] set msa_pegasus_ctrq[%d]", adv_data.product_type,
                im_ad_print.msa_pegasus_ctrq());
    }
    if (g_switches_on(fix_asp_log_on)){
        im_ad_print.set_ztc_cpa_info(adv_data.mt_reserved);
        CDEBUG_LOG("im_ad_print ideaid[%lu] mt_reserved[%s]",
            adv_data.idea_id, adv_data.mt_reserved);
    }
    
    if (g_switches_on(enable_parse_tieba_context)) {
        int src_id = td.aspreq_data.src_id[0];
        std::string tieba_srcids = PD()->global_params_conf->tieba_info_srcids();
        if (is_src_in_config(tieba_srcids, src_id)) {
            std::string title  = boost::join(td.aspreq_data.tieba_context_title, "#");
            im_ad_print.set_feed_upload_title(STR_DEFAULT(title.c_str(), "-"));
            std::string fname  = boost::join(td.aspreq_data.tieba_context_fname, "#");
            im_ad_print.set_feed_upload_category(STR_DEFAULT(fname.c_str(), "-"));
            if (td.aspreq_data.tieba_context_abstract.size() > 0) {
                b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
                std::string desc  = td.aspreq_data.tieba_context_abstract[0];
                sp_page_content_info->set_sp_content_description(STR_DEFAULT(desc.c_str(), "-"));
                CDEBUG_LOG("im_ad_print tieba_desc[%s]", STR_DEFAULT(desc.c_str(), "-"));
            }
            if (g_switches_on(enable_tbq_update)) {
                if (td.aspreq_data.tieba_context_abstract.size() == 0) {
                    b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
                    if (sp_page_content_info != NULL) {
                        sp_page_content_info->set_sp_content_description("-");
                        CDEBUG_LOG("im_ad_print tieba_desc[-]");
                    }
                }
            }
            std::string author  = boost::join(td.aspreq_data.tieba_context_authorid, "#");
            im_ad_print.set_feed_upload_author_id(STR_DEFAULT(author.c_str(), "-"));
            std::string video  = boost::join(td.aspreq_data.tieba_context_video_duration, "#");
            im_ad_print.set_feed_upload_show_ts(STR_DEFAULT(video.c_str(), "-"));
            CDEBUG_LOG("im_ad_print tieba_title[%s] fname[%s] author[%s] video[%s]",
                STR_DEFAULT(title.c_str(), "-"),STR_DEFAULT(fname.c_str(), "-"),
                STR_DEFAULT(author.c_str(), "-"),STR_DEFAULT(video.c_str(), "-"));
        }
    }

    b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
    std::string xpd_querycate_srcids = PD()->global_params_conf->xpd_querycate_srcids();
    if (is_src_in_config(xpd_querycate_srcids, src_id)) {
        std::string xpd_querycate_str = td.aspreq_data.xpd_querycate;
        sp_page_content_info->set_sp_content_wd_title(xpd_querycate_str);
        CDEBUG_LOG("sp_page_content_info set_sp_content_wd_title[%s]", sp_page_content_info->sp_content_wd_title().c_str());
    } else {
        CDEBUG_LOG("sp_page_content_info srcid not in xpd_querycate_srcids");
    }

    if (g_switches_on(parse_hc_fenlei)) {
        b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
        if (NULL != sp_page_content_info){
            int src_id = td.aspreq_data.src_id[0];
            std::string hc_fenlei_srcids = PD()->global_params_conf->hc_fenlei_srcids();
            if (is_src_in_config(hc_fenlei_srcids, src_id)) {
                //将vn字段替换page_id落日志
                uint64_t huichuan_vn_int = 0;
                if (0 != convert_to_uint64(td.aspreq_data.huichuan_vn.c_str(), &huichuan_vn_int)) {
                    CDEBUG_LOG("convert huichuan_vn[%s] failed, use 0 instead", td.aspreq_data.huichuan_vn.c_str());
                }
                sp_page_content_info->set_sp_content_page_id(huichuan_vn_int);
                CDEBUG_LOG("sp_page_content_info set_sp_content_page_id[%d]", sp_page_content_info->sp_content_page_id());
            } else {
                CDEBUG_LOG("sp_page_content_info srcid not in hc_fenlei_srcids");
            }
        }
    }
    
    // 对指定流量，用前链query替换wd_title写入日志
    if (g_switches_on(regard_ori_query_as_wd_title)) {
        b2log::PageContentFeature* sp_page_content_info = im_ad_print.mutable_sp_page_content_info();
        if (NULL != sp_page_content_info) {
            uint32_t src_id = td.aspreq_data.src_id[0];
            std::string ori_query_as_wd_title_srcids = PD()->global_params_conf->ori_query_as_wd_title_srcids();
            if (is_src_in_config(ori_query_as_wd_title_srcids, src_id)) {
                sp_page_content_info->set_sp_content_wd_title(td.aspreq_data.befor_minning_original_query);
                CDEBUG_LOG("sp_page_content_info set_sp_content_wd_title[%s]", sp_page_content_info->sp_content_wd_title().c_str());
            } else {
                CDEBUG_LOG("sp_page_content_info srcid not in ori_query_as_wd_title_srcids");
            }
        }
    }
 
    if (g_switches_on(im_price_position)) {
        im_ad_print.set_im_price(adv_data.price());
        CDEBUG_LOG("im_price_check adv[%llu] price[%u]", adv_data.unit_id, adv_data.price());
    }

    if (g_switches_on(enable_bes_feed_csid)) {
        CDEBUG_LOG("im_ad_print bes feed_csid");
        for (uint32_t i = 0; i < adv_data.pic_csid64.size(); i++) {
            uint64_t csid = adv_data.pic_csid64[i];
            im_ad_print.add_feed_csid(csid);
            CDEBUG_LOG("adv user[%u] add feed csid[%lu]", adv_data.user_id, csid);
        }
    }

    if (g_switches_on(fix_one_click_lift_asp)) {
        bsl::string lift_budget_info;
        if (adv_data.is_enter_one_click_lift) {
            lift_budget_info.appendf("%u_%lu_%lu_%u_%.4f_%.4f_%.4f_%.4f_%lu",
                    adv_data.is_one_click_lift_consume,
                    adv_data.lift_budget_id,
                    adv_data.lift_start_time,
                    adv_data.is_enter_one_click_lift, 
                    adv_data.one_click_lift_pid_ratio, 
                    adv_data.one_click_lift_personalized_ratio, 
                    adv_data.one_click_lift_reference_ratio, 
                    adv_data.one_click_lift_consume_ratio, 
                    adv_data.lift_budget);
        } else {
            lift_budget_info.appendf("%u_%lu_%lu_%.4f",
                    adv_data.is_one_click_lift_consume,
                    adv_data.lift_budget_id,
                    adv_data.lift_start_time,
                    adv_data.one_click_lift_ratio);
        }
        im_ad_print.set_lift_budget(lift_budget_info.c_str());
        CDEBUG_LOG("asp_log adv[%lu] set lift_budget[%s]",
                adv_data.plan_id, lift_budget_info.c_str());
    }

    if (g_switches_on(bes_add_boost_log)) {
        // bes_boost_log
        im_ad_print.set_boost_id(adv_data.bes_boost_info.bes_boost_id);
        // bes_support_type
        if (g_switches_on(bes_support_v2)) {
            im_ad_print.set_boost_type(adv_data.bes_support_type_new);
            CDEBUG_LOG("bes_support_v2-add asp, asp_log->adv[%lu], boost_id[%lu] boost_type[%u]",
                    adv_data.idea_id, adv_data.bes_boost_info.bes_boost_id, adv_data.bes_support_type_new);
        } else {
            im_ad_print.set_boost_type(adv_data.bes_support_type);
        }
        // bes_boost_target_budget
        im_ad_print.set_boost_target_budget(adv_data.bes_boost_info.bes_boost_target_budget);
        // bes_boost_spend_budget
        im_ad_print.set_boost_budget_cost(adv_data.bes_boost_info.bes_boost_spend_budget);
        // bes_cpm_delta
        im_ad_print.set_boost_cpm_delta((double)adv_data.bes_cpm_delta);
        // bes_boost_cpm_spend
        im_ad_print.set_boost_spend_budget(adv_data.bes_boost_info.bes_boost_cpm_spend);
        // bes_boost_exit_status
        im_ad_print.set_boost_exit_status(adv_data.bes_boost_info.bes_boost_exit_status);
        // is_bes_boost_adv
        im_ad_print.set_is_boost_adv(adv_data.bes_boost_info.is_bes_boost_adv);
        CDEBUG_LOG("asp_log->adv[%lu], boost_id[%lu] boost_type[%u] "
                "boost_target_budget[%lu] boost_budget_cost[%lu] "
                "boost_cpm_delta[%.1f] bes_boost_cpm_spend[%d] "
                "boost_exit_status[%u] is_boost_adv[%u]",
                adv_data.idea_id, adv_data.bes_boost_info.bes_boost_id, adv_data.bes_support_type, 
                adv_data.bes_boost_info.bes_boost_target_budget, adv_data.bes_boost_info.bes_boost_spend_budget,
                (double)adv_data.bes_cpm_delta, adv_data.bes_boost_info.bes_boost_cpm_spend,
                adv_data.bes_boost_info.bes_boost_exit_status, adv_data.bes_boost_info.is_bes_boost_adv); 
        im_ad_print.set_reach_adjust_coe_tag(adv_data.reach_adjust_coe_tag);
        im_ad_print.set_reach_adjust_coe(adv_data.reach_adjust_coe);
        im_ad_print.set_ocpx_shallow_feedback_coe(adv_data.shallow_reach_adjust_coe);
        im_ad_print.set_ocpx_deep_feedback_coe(adv_data.ocpc_deep_ad_coef);
        CDEBUG_LOG("asp_log->adv[%lu], reach_adjust_coe_tag[%u], reach_adjust_coe[%f], "
                "ocpx_shallow_feedback_coe[%f], ocpx_deep_feedback_coe[%f].",
                adv_data.idea_id,
                adv_data.reach_adjust_coe_tag, adv_data.reach_adjust_coe, 
                adv_data.shallow_reach_adjust_coe, adv_data.ocpc_deep_ad_coef);

        if (g_switches_on(add_mt_comp_level_asp_log)) {
            int64_t mt_comp_level = (int64_t)adv_data.mt_comp_level;
            im_ad_print.set_boost_target_effect(mt_comp_level);
            CDEBUG_LOG("asp_log->adv[%lu], boost_target_effect[%lu]", adv_data.idea_id, mt_comp_level);
        }

        if (g_switches_on(mt_comp_acb_control)) {
            im_ad_print.set_attribution_eshow_score(adv_data.mt_comp_exit_status);
            CDEBUG_LOG("asp_log->adv[%lu], mt_comp_exit_status[%lu]", 
                adv_data.idea_id, adv_data.mt_comp_exit_status);
        }

        if (g_switches_on(enable_compet_info_asp_log)) {
            bsl::string compet_info_str;
            if (g_switches_on(bes_change_winlose_source)) {
                compet_info_str.appendf("%u|%llu|%u|%u|%s|%s|%u|%u", 
                        td.aspreq_data.compet_dsp, td.aspreq_data.compet_ecpm,
                        td.aspreq_data.compet_type, td.aspreq_data.compet_status,
                        td.aspreq_data.compet_brand.c_str(), td.aspreq_data.compet_title.c_str(),
                        td.aspreq_data.compet_log, td.aspreq_data.compet_cnt);
            } else if (g_switches_on(parse_competition_info_supplement)) {
                compet_info_str.appendf("%u|%llu|%u|%u|%s|%s", td.aspreq_data.compet_dsp, td.aspreq_data.compet_ecpm,
                td.aspreq_data.compet_type, td.aspreq_data.compet_status, 
                td.aspreq_data.compet_brand.c_str(), td.aspreq_data.compet_title.c_str());
            } else {
                compet_info_str.appendf("%u|%llu|%u|%u", td.aspreq_data.compet_dsp, td.aspreq_data.compet_ecpm,
                        td.aspreq_data.compet_type, td.aspreq_data.compet_status);
            }
            im_ad_print.set_entry_video_type(compet_info_str.c_str());
            CDEBUG_LOG("adv[%lu] new add compet_info_str[%s]", adv_data.idea_id, compet_info_str.c_str());
        }

        if (g_switches_on(enable_mobads_info_asp_log)) {
            std::string mobads_info_str;
            if (td.aspreq_data.mobads_info_vec.empty()) {
                CDEBUG_LOG("mobads_info_vec is empty");
            } else  {
                for (std::vector<std::string>::iterator it = aspreq_data.mobads_info_vec.begin();
                        it != aspreq_data.mobads_info_vec.end(); it++) {
                    mobads_info_str += *it;
                    mobads_info_str += "#";
                }
                im_ad_print.set_feed_upload_tag(mobads_info_str.c_str());
                CDEBUG_LOG("adv[%lu] new add mobads_info_str[%s]", adv_data.idea_id, mobads_info_str.c_str());
            }

            std::string comp_info_str;
            if (td.aspreq_data.compet_info_vec.empty()) {
                CDEBUG_LOG("compet_info_vec is empty");
            } else  {
                for (std::vector<std::string>::iterator it = aspreq_data.compet_info_vec.begin();
                        it != aspreq_data.compet_info_vec.end(); it++) {
                    comp_info_str += *it;
                    comp_info_str += "#";
                }
                im_ad_print.set_feed_upload_src(comp_info_str.c_str());
                CDEBUG_LOG("adv[%lu] new add comp_info_str[%s]", adv_data.idea_id, comp_info_str.c_str());
            }
        }

        if (g_switches_on(enable_persuit_log)) {
            im_ad_print.set_inheritor_state(adv_data.persuit_comp_level);
            CDEBUG_LOG("adv[%lu] im_ad_print set persuit_comp_level[%u]",
                    adv_data.idea_id, adv_data.persuit_comp_level);
        }
        if (g_switches_on(enable_profit_promotion_asp_log)) {
            im_ad_print.set_ori_closeq(adv_data.is_profit_select_first);
            im_ad_print.set_ad_cpm_ratio(adv_data.ad_cpm_ratio());
            CDEBUG_LOG("adv[%lu] im_ad_print set is_profit_select_first[%u], ad_cpm_ratio[%.4f]",
                    adv_data.idea_id, adv_data.is_profit_select_first, adv_data.ad_cpm_ratio());
        }
        if (g_switches_on(enable_eshow_freq_control)) {
            im_ad_print.set_mt_product_type(adv_data.is_eshow_freq_control);
            CDEBUG_LOG("adv[%lu] im_ad_print set is_eshow_freq_control[%u]",
                    adv_data.idea_id, adv_data.is_eshow_freq_control);
        }
    }

    if (g_switches_on(bes_asp_add_rta_obid)) {
        im_ad_print.set_rta_bid_type(adv_data.rta_bid_type);
        im_ad_print.set_ori_obid(adv_data.ori_ocpc_bid);
        CDEBUG_LOG("asp_log->adv[%lu], rta_bid_type[%lu] ori_obid[%lu]"
                , adv_data.user_id, adv_data.rta_bid_type, adv_data.ori_ocpc_bid);
    }
    if (g_switches_on(assistq_add_simulation_and_asp_log)) {
        bsl::string logstr;
        logstr.clear();
        if (g_switches_on(assistq_add_cpm_asp_log)) {
            if(g_switches_on(bes_assistq_count)) {
                logstr.appendf("%.4lf_%.4lf_", adv_data.gsp_score, adv_data.gsp_score_without_assist);
            } else {
                logstr.appendf("%.4lf_%.4lf_", adv_data.price_cpm, td.max_price_cpm_without_assistq);
            }
        }

        if (g_switches_on(enable_split_assistq_request_and_apply)) {
            if (adv_data.need_apply_assistq_strategy) {
                for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                    logstr.appendf("%u_%u_%.2lf_%.4lf_%u_",
                            adv_data.assistq_value[i].valid ? 1 : 0,
                            adv_data.assistq_value[i].qvalue,
                            adv_data.assistq_value[i].params.k,
                            adv_data.assistq_value[i].params.bid_ratio,
                            adv_data.assistq_value[i].model_id);
                }
            } else {
                for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                    logstr.appendf("0_0_1.00_1.0000_4294967295_");
                }
            }
        } else if (g_switches_on(assistq_add_model_id_to_simulation_and_asp_log)) {
            for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                CDEBUG_LOG("%u_%u", i, adv_data.assistq_value[i].model_id);
                logstr.appendf("%u_%u_%.2lf_%.4lf_%u_",
                        adv_data.assistq_value[i].valid ? 1 : 0,
                        adv_data.assistq_value[i].qvalue,
                        adv_data.assistq_value[i].params.k,
                        adv_data.assistq_value[i].params.bid_ratio,
                        adv_data.assistq_value[i].model_id);
                        if (g_switches_on(enable_bes_entity_dev)) {
                            logstr.appendf("%u_", adv_data.assistq_value[i].params.his_val);
                        }
            }
            // 追加打印antiq字段
            if (g_switches_on(enable_bes_antiq_seek)) {
                for (int i = 0; i < PD()->global_params_conf->antiq_num(); ++i) {
                    CDEBUG_LOG("%u_%u", i, adv_data.antiq_value[i].model_id);
                    logstr.appendf("%u_%u_0.00_0.0000_%u_",
                            adv_data.antiq_value[i].valid ? 1 : 0,
                            adv_data.antiq_value[i].qvalue,
                            adv_data.antiq_value[i].model_id);
                            if (g_switches_on(enable_bes_entity_dev)) {
                                logstr.appendf("%u_", 0);
                            }
                }
            }
            // 追加打印vvq字段
            if (g_switches_on(enable_bes_vvq_seek)) {
                for (int i = 0; i < PD()->global_params_conf->vvq_num(); ++i) {
                    CDEBUG_LOG("%u_%u", i, adv_data.vvq_value[i].model_id);
                    logstr.appendf("%u_%u_0.00_0.0000_%u_",
                            adv_data.vvq_value[i].valid ? 1 : 0,
                            adv_data.vvq_value[i].qvalue,
                            adv_data.vvq_value[i].model_id);
                            if (g_switches_on(enable_bes_entity_dev)) {
                                logstr.appendf("%u_", 0);
                            }
                }
            }


        } else {
            for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                logstr.appendf("%u_%u_%.2lf_%.4lf_",
                        adv_data.assistq_value[i].valid ? 1 : 0,
                        adv_data.assistq_value[i].qvalue,
                        adv_data.assistq_value[i].params.k,
                        adv_data.assistq_value[i].params.bid_ratio);
            }
        }


        // 临时使用助攻打点, 后续会迁移
        if (g_switches_on(unable_original_mobileid_into_assistq_log)) {
            CDEBUG_LOG("adv[%lu] unable original_mobileid", adv_data.winfo_id);
        } else {
            if (g_switches_on(parse_original_mobileid)) {
                logstr.appendf("%s_%s_%s_%s_%s_%s_",
                        aspreq_data.raw_imei, aspreq_data.raw_imei_md5,
                        aspreq_data.raw_oaid, aspreq_data.raw_oaid_md5, 
                        aspreq_data.raw_idfa, aspreq_data.raw_idfa_md5);
            }
        }
        CDEBUG_LOG("adv[%lu] set assistq asp_log[%s]", adv_data.winfo_id, logstr.c_str());
        im_ad_print.set_bes_assistq_info(logstr.c_str());
    }

    if (g_switches_on(add_new_assistq_info_to_asplog)) {
        bsl::string logstr;
        logstr.clear();
        for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
            logstr.appendf("%u_%u_%u_", adv_data.assistq_value[i].model_id, adv_data.assistq_value[i].qvalue,
                adv_data.assistq_predictor_type[i]);
        }
        CDEBUG_LOG("adv[%lu] set assistq asp_log[%s]", adv_data.unit_id, logstr.c_str());
        im_ad_print.set_new_assistq_info(logstr.c_str());
    }
    
    if (g_switches_on(bes_add_remain_deeproiq_log)) {
        im_ad_print.set_bes_remain_deeproiq(adv_data.remain_deeproiq);
        CDEBUG_LOG("adv[%lu] set bes_remain_deeproiq[%u].",
                adv_data.winfo_id, adv_data.remain_deeproiq);
    }

    if (g_switches_on(enable_bes_dxd_query_etc_log)) {
        bsl::string bes_entity_fea;
        bes_entity_fea.appendf("%s||%s||%s||%s||%s||%s||%s||%s||%s||%s", 
            adv_data.dxd_prod_cate1.c_str(), adv_data.dxd_prod_cate2.c_str(),
            adv_data.dxd_prod_name.c_str(), adv_data.dxd_has_discounts.c_str(),
            adv_data.dxd_prod_price.c_str(), adv_data.seller_name.c_str(),
            adv_data.shop_name.c_str(), adv_data.prod_brand.c_str(),
            adv_data.ads_entity.c_str(), adv_data.ads_cate.c_str());
        im_ad_print.set_vc_control_info(bes_entity_fea.c_str());
        CDEBUG_LOG("adv[%lu] set ad_entity_and_prod_info[%s].",
                adv_data.winfo_id, bes_entity_fea.c_str());
    }

    if (g_switches_on(enable_bes_wz_media_userid_label_log)){
        bsl::string wz_userid_label_profile;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        wz_userid_label_profile.appendf("%s||%s||%u", adv_data._appsid_property.trade1.c_str(), 
                                    adv_data._appsid_property.trade2.c_str(), adv_data._appsid_property.if_wangzhuan);
        asp_info->set_merger_info(wz_userid_label_profile.c_str());
        CDEBUG_LOG("adv userid[%lu] set bes_wz_userid_label_asplog: [%s]", adv_data.user_id, wz_userid_label_profile.c_str());
    }

    if (g_switches_on(enable_new_trade_profile_v1)){
        bsl::string new_trade_userid_profile;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        new_trade_userid_profile.appendf("%s||%s||%u", adv_data.newtrade_point.c_str(), 
                                    adv_data.newtrade_entity.c_str(), adv_data.newtrade_tag);
        asp_info->set_discounted_price(new_trade_userid_profile.c_str());
        CDEBUG_LOG("adv userid[%lu] set new_trade_userid_profile_asplog: [%s]", adv_data.user_id, new_trade_userid_profile.c_str());
    }

    if (g_switches_on(enable_bes_ocr_log)){
        bsl::string bes_ocr;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        if (g_switches_on(enable_bes_ocr_default)){
            bes_ocr.appendf("%s||%s||%s||%s||%s", STR_DEFAULT(adv_data.image_entity.c_str(), "-"), STR_DEFAULT(adv_data.image_category_2rd.c_str(), "-"),
                    STR_DEFAULT(adv_data.image_category_3rd.c_str(), "-"), STR_DEFAULT(adv_data.ocr_filter_text.c_str(), "-"), STR_DEFAULT(adv_data.ocr_raw_text.c_str(), "-"));
        } else {
            bes_ocr.appendf("%s||%s||%s||%s||%s", adv_data.image_entity.c_str(), adv_data.image_category_2rd.c_str(),
                    adv_data.image_category_3rd.c_str(), adv_data.ocr_filter_text.c_str(), adv_data.ocr_raw_text.c_str());
        }
        asp_info->set_dealid(bes_ocr.c_str());
        CDEBUG_LOG("adv ideaid[%lu] set bes_ocr_asplog: [%s]", adv_data.idea_id, bes_ocr.c_str());
    }
    
    if (g_switches_on(enable_sdpa_union_feature_info_asplog)) {
        bsl::string sdpa_info;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();

        CDEBUG_LOG("adv userid[%lu], product_list_size[%u]", adv_data.user_id, adv_data.product_list.size());        

        sdpa_info.appendf("%s", adv_data.sdpa_union_info.product_name.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_category.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_orig_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_content_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_seller_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_price_hot_tags.c_str());

        asp_info->set_context_poi_id(sdpa_info.c_str());
        CDEBUG_LOG("adv userid[%lu] set sdpa_union_feature_info_asplog: [%s]", adv_data.user_id, sdpa_info.c_str());
    }
 
    if (g_switches_on(enable_sdpa_union_feature_info_asplog_fix)) {
        bsl::string sdpa_info;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();

        sdpa_info.appendf("%s", adv_data.sdpa_union_info.product_name.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_category.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_orig_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_content_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_seller_tags.c_str());
        sdpa_info.appendf("||%s", adv_data.sdpa_union_info.product_price_hot_tags.c_str());
        sdpa_info.appendf("||%s", STR_DEFAULT(adv_data.dxd_product_id.c_str(), "-"));

        asp_info->set_context_poi_id(sdpa_info.c_str());
        CDEBUG_LOG("adv userid[%lu] set sdpa_union_feature_info_asplog_fix: [%s]", adv_data.user_id, sdpa_info.c_str());
    }

    if (g_switches_on(enable_bes_tu_ad_sessionbox)){
        bsl::string bes_tu_ad_profile;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();
        bes_tu_ad_profile.appendf("%s||%s||%s||%s||%s||%s||%s||%s",
            adv_data.tu_userid_8h_profile_schema.c_str(), adv_data.tu_userid_4h_profile_schema.c_str(),
            adv_data.tu_userid_2h_profile_schema.c_str(), adv_data.tu_userid_1h_profile_schema.c_str(),
            adv_data.tu_unitid_8h_profile_schema.c_str(), adv_data.tu_unitid_4h_profile_schema.c_str(),
            adv_data.tu_unitid_2h_profile_schema.c_str(), adv_data.tu_unitid_1h_profile_schema.c_str());
        asp_info->set_dz_merger_info(bes_tu_ad_profile.c_str());
        CDEBUG_LOG("adv userid[%lu] set bes_tu_ad_profile_asplog: [%s]", adv_data.user_id, bes_tu_ad_profile.c_str());
    }

    if (g_switches_on(enable_bes_ad_dca_info_asplog)) {
        //dca特征展开
        bsl::string bes_ad_dca_info;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();

        const std::string& adv_dca_schemaid = PD()->global_params_conf->adv_dca_schemaid_list();
        std::vector<uint32_t> adv_dca_schemaid_list;
        parse_string_into_int_vector(adv_dca_schemaid, adv_dca_schemaid_list);

        bes_ad_dca_info.appendf("%s", std::to_string(adv_data.dca_info.schemaid).c_str());
        bes_ad_dca_info.appendf("||%s", std::to_string(adv_data.dca_info.product_id).c_str());
        bes_ad_dca_info.appendf("||%s", std::to_string(adv_data.dca_info.userid).c_str());
        bes_ad_dca_info.appendf("||%s", std::to_string(adv_data.dca_info.catalogid).c_str());

        for (uint32_t index = 0; index < adv_dca_schemaid_list.size(); ++index) {
            if (adv_data.dca_info.schemaid == adv_dca_schemaid_list[index]) {
                
                bes_ad_dca_info.appendf("||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s", 
                                adv_data.dca_info.dca_name.c_str(),
                                adv_data.dca_info.dca_brand.c_str(),
                                adv_data.dca_info.bizcategory.c_str(),
                                adv_data.dca_info.sellername.c_str(),
                                adv_data.dca_info.actor.c_str(),
                                adv_data.dca_info.director.c_str(),
                                adv_data.dca_info.tags.c_str(),
                                adv_data.dca_info.category.c_str(),
                                adv_data.dca_info.subcategory.c_str(),
                                adv_data.dca_info.thirdcategory.c_str(),
                                std::to_string(adv_data.dca_info.price).c_str(),
                                std::to_string(adv_data.dca_info.ori_price).c_str(),
                                std::to_string(adv_data.dca_info.discount).c_str()
                                );

            } else {
                bes_ad_dca_info.appendf("||-||-||-||-||-||-||-||-||-||-||-||-||-");
            }

        }

        asp_info->set_shopname(bes_ad_dca_info.c_str());

        CDEBUG_LOG("adv userid[%lu] set bes_ad_dca_info_asplog: [%s]", adv_data.user_id, bes_ad_dca_info.c_str());
    }

    if (g_switches_on(enable_bes_ad_dca_axe_info_asplog)) {
        //简化dca特征
        bsl::string bes_ad_dca_axe_info;
        b2log::ZtcFeature* asp_info = im_ad_print.mutable_ztc_feature();

        bes_ad_dca_axe_info.appendf("%s", std::to_string(adv_data.dca_info.schemaid).c_str());
        bes_ad_dca_axe_info.appendf("||%s", std::to_string(adv_data.dca_info.product_id).c_str());
        bes_ad_dca_axe_info.appendf("||%s", std::to_string(adv_data.dca_info.userid).c_str());
        bes_ad_dca_axe_info.appendf("||%s", std::to_string(adv_data.dca_info.catalogid).c_str()); 
        bes_ad_dca_axe_info.appendf("||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%s", 
                                adv_data.dca_info.dca_name.c_str(),
                                adv_data.dca_info.dca_brand.c_str(),
                                adv_data.dca_info.bizcategory.c_str(),
                                adv_data.dca_info.sellername.c_str(),
                                adv_data.dca_info.actor.c_str(),
                                adv_data.dca_info.director.c_str(),
                                adv_data.dca_info.tags.c_str(),
                                adv_data.dca_info.category.c_str(),
                                adv_data.dca_info.subcategory.c_str(),
                                adv_data.dca_info.thirdcategory.c_str(),
                                std::to_string(adv_data.dca_info.price).c_str(),
                                std::to_string(adv_data.dca_info.ori_price).c_str(),
                                std::to_string(adv_data.dca_info.discount).c_str()
                                );

        asp_info->set_original_price(bes_ad_dca_axe_info.c_str());
        CDEBUG_LOG("adv userid[%lu] set bes_ad_dca_axe_info_asplog: [%s]", adv_data.user_id, bes_ad_dca_axe_info.c_str());
    }

    if (g_switches_on(enable_bes_dev_entity_shop_log)) {
        bsl::string bes_shop_feautre;
        bes_shop_feautre.appendf("%s||%s||%s||%s||%s||%s||%s||%s||%s||%s||%u", 
            adv_data.bes_shop_bundle_id.c_str(), adv_data.bes_shop_market_id.c_str(),
            adv_data.bes_shop_app_name.c_str(), adv_data.bes_shop_app_base_category.c_str(),
            adv_data.bes_shop_app_download_num.c_str(), adv_data.bes_shop_app_comment_score.c_str(),
            adv_data.bes_shop_app_comment_count.c_str(), adv_data.bes_shop_app_dev_name.c_str(),
            adv_data.bes_shop_app_size.c_str(), adv_data.bes_shop_is_sale.c_str(), adv_data.is_zhitou);
        im_ad_print.set_ads_entity(bes_shop_feautre.c_str());
        CDEBUG_LOG("adv[%lu] set bes_shop_feautre[%s].",
                adv_data.idea_id, bes_shop_feautre.c_str());
    }

    if(g_switches_on(enable_get_ad_idtype_from_monitor_url)) {
        bsl::string bes_ad_idtype_feas;
        bes_ad_idtype_feas.appendf("%s||%s||%s||%s||%s", adv_data.all_idtype_info.c_str(),
                adv_data.ad_media_matched_idtype_info.c_str(), 
                adv_data.ad_media_matched_valid_idtype_info.c_str(),
                adv_data.ad_idtype_num.c_str(),
                adv_data.ad_media_matched_idtype_num.c_str());
        im_ad_print.set_lu_consume_ad_info(bes_ad_idtype_feas.c_str());
        CDEBUG_LOG("adv[%lu], set ad_idtype_feas[%s]",
                adv_data.idea_id, bes_ad_idtype_feas.c_str());
    }
    
    if(g_switches_on(enable_bes_app_pair_to_asp)) {
        bsl::string bes_app_pair_feas;
        bes_app_pair_feas.appendf("%s|%s|%s|%s|%s|%s", adv_data.app_pair_sniff_pos.c_str(),
                adv_data.app_pair_sniff_neg.c_str(),
                adv_data.app_pair_visit_pos.c_str(),
                adv_data.app_pair_visit_neg.c_str(),
                adv_data.app_pair_active_pos.c_str(),
                adv_data.app_pair_active_neg.c_str());
        im_ad_print.set_mua_do_pricing(bes_app_pair_feas.c_str());
        CDEBUG_LOG("adv[%lu] set bes_app_pair_feas[%s]",
                adv_data.idea_id, bes_app_pair_feas.c_str());
    }
    
    if (g_switches_on(bes_deep_roiq_prem_double)) {
        im_ad_print.set_deepq_prem_ratio(adv_data.deepq_prem_ratio);
        CDEBUG_LOG("adv[%lu] set deepq_prem_ratio[%f].",
                adv_data.winfo_id, adv_data.deepq_prem_ratio);
    }
    
    if (g_switches_on(enable_bes_ocpc_deep_obid)) {
        im_ad_print.set_bes_deep_mode(adv_data.bes_deep_mode);
        CDEBUG_LOG("adv[%lu] set bes_deep_mode[%u].",
                adv_data.winfo_id, adv_data.bes_deep_mode);
    }

    if (g_switches_on(print_eplay_deep_to_asp)) {
        im_ad_print.set_eplay_bid(adv_data.eplay_bid);
        im_ad_print.set_eplay_deep_bid(adv_data.eplay_deep_bid);
        im_ad_print.set_eplay_deepq_prem_ratio(adv_data.eplay_deepq_prem_ratio);
        CDEBUG_LOG("adv[%lu] set eplay_bid[%u] eplay_deep_bid[%u] eplay_deepq_prem_ratio[%f]",
                adv_data.winfo_id, adv_data.eplay_bid, adv_data.eplay_deep_bid, adv_data.eplay_deepq_prem_ratio);
    }

    if (g_switches_on(enable_bes_cache_adv_asplog)) {
        im_ad_print.set_is_bes_cache_adv(adv_data.is_bes_cache_adv);
        CDEBUG_LOG("adv[%lu] set is_bes_cache_adv[%u].",
                adv_data.winfo_id, adv_data.is_bes_cache_adv);
    }
    
    if (g_switches_on(bes_deeproiq_thr_append_log)) {
        im_ad_print.set_bes_deeproiq_thr(adv_data.bes_deeproiq_thr);
        CDEBUG_LOG("adv[%lu] set deeproiq_thr[%u]",
                adv_data.winfo_id, adv_data.bes_deeproiq_thr);
    }
        
    // adcpm_type
    if (g_switches_on(is_set_adcpm_type)) {
        im_ad_print.set_adcpm_type(adv_data.adcpm_type);
        CDEBUG_LOG("im_ad_print:set_adcpm_type[%u]", adv_data.adcpm_type);
    }

    // bes_ori_ad_cpm
    if (g_switches_on(is_set_bes_ori_ad_cpm_asp)) {
        im_ad_print.set_feed_ori_adcpm(adv_data.bes_ori_ad_cpm);
        CDEBUG_LOG("im_ad_print:set_bes_ori_ad_cpm[%lu]", adv_data.bes_ori_ad_cpm);
    }

    //ad price tag
    if (g_switches_on(ad_cpm_layer_fix)) {
        bsl::string logstr;
        logstr.clear();
        
        if (g_switches_on(enable_ad_cpm_ratio_settingid_to_novel_price_tag)) {
            std::vector<uint32_t> ssp_setting_list = aspreq_data.ssp_setting_list;
            std::string setting_id_log;
            if (ssp_setting_list.empty()) {
                CDEBUG_LOG("ssp_setting_list no settingids");
            } else {
                for (size_t i = 0; i < ssp_setting_list.size(); ++i) {
                    uint32_t setting_id = ssp_setting_list[i];
                    base::string_appendf(&setting_id_log, "%u,", setting_id);
                }
            }
            logstr.appendf("%lu_%lu_%.2f_%.2f_%s", adv_data.ad_bid_layer, aspreq_data.expected_min_cpm, \
                            aspreq_data.divide_ratio, adv_data.ad_cpm_ratio(), setting_id_log.c_str());
        } else if (g_switches_on(enable_divide_ratio_to_novel_price_tag)) {
            logstr.appendf("%lu_%lu_%.2f", adv_data.ad_bid_layer, aspreq_data.expected_min_cpm, aspreq_data.divide_ratio);
        } else {
            logstr.appendf("%lu_%lu", adv_data.ad_bid_layer, aspreq_data.expected_min_cpm);
        }
        if (g_switches_on(enable_minicard_log_to_novel_price_tag)) {
            logstr.appendf("_0_0");
        }
        if (g_switches_on(is_bes_add_adx_strategy_ratio_log)) {
            logstr.appendf("_%.2f", adv_data.bes_adx_strategy_ratio);
            CDEBUG_LOG("novel_price_tag add bes_adx_strategy_ratio:[%.2f]", adv_data.bes_adx_strategy_ratio);
        }
        if (g_switches_on(enable_media_attribute_log)) {
            // crowd_package_status
            logstr.appendf("_%d", aspreq_data.crowd_package_status);

            // crowd_package_ids
            std::string crowd_package_ids_str;
            for (std::vector<std::string>::iterator it = aspreq_data.crowd_package_ids.begin();
                    it != aspreq_data.crowd_package_ids.end(); it++) {
                crowd_package_ids_str += *it;
                crowd_package_ids_str += ",";
            }
            logstr.appendf("_%s", crowd_package_ids_str.c_str());

            // app_info
            std::string app_info_str;
            for (std::vector<std::pair<float, std::string>>::iterator it = aspreq_data.app_info.begin();
                    it != aspreq_data.app_info.end(); it++) {
                app_info_str += to_string((*it).first);
                app_info_str += "#";
                app_info_str += (*it).second;
                app_info_str += ",";
            }
            logstr.appendf("_%s", app_info_str.c_str());

            // category_first
            logstr.appendf("_%s", aspreq_data.category_first);

            // category_second
            logstr.appendf("_%s", aspreq_data.category_second);
        }
        if (g_switches_on(is_bes_add_multi_adcpm_tu_log)) {
            logstr.appendf("_%u", td._is_multi_adcpm_tu);
            CDEBUG_LOG("novel_price_tag add _is_multi_adcpm_tu:[%u]", td._is_multi_adcpm_tu);
        }
        im_ad_print.set_novel_price_tag(logstr.c_str());
        CDEBUG_LOG("im_ad_print:set_novel_price_tag:[%s]", logstr.c_str());
    }

    if (g_switches_on(bes_target_tag_log)) {
        im_ad_print.set_adv_target_tag(adv_data.bes_target_tag);
        CDEBUG_LOG("im_ad_print.set_adv_target_tag:[%u]", adv_data.bes_target_tag);
    }

    if (g_switches_on(enable_add_cold_hot_adv_info_asp)) {
        im_ad_print.set_cold_hot_adv_type(adv_data.cold_hot_adv_type);
        CDEBUG_LOG("asp_log cold_hot_adv_type[%u]", adv_data.cold_hot_adv_type);
    }

    if (g_switches_on(enable_add_bes_unifide_sortq_asp)) {
        im_ad_print.set_cold_hot_adv_sortq(adv_data.cold_hot_adv_sortq);
        CDEBUG_LOG("asp_log cold_hot_adv_sortq[%.2f]", adv_data.cold_hot_adv_sortq);
    }

    if (g_switches_on(bes_effective_interaction_into_asp)) {
        im_ad_print.set_unified_support_tag(adv_data.bes_effective_interaction);
        CDEBUG_LOG("asp_log bes_effective_interaction[%u]", adv_data.bes_effective_interaction);
    }

    {
        bsl::string is_bes_cold_boot_str;
        is_bes_cold_boot_str.clear();
        is_bes_cold_boot_str.appendf("%d", adv_data.is_bes_cold_boot);
        im_ad_print.set_bes_coldboot(is_bes_cold_boot_str.c_str());
        CDEBUG_LOG("im_ad_print.set_bes_coldboot:[%d]", adv_data.is_bes_cold_boot);
        
        if (g_switches_on(unitid_create_time_fix_bes)) {
            //unitid_created_time add to bes, fix
            if (g_switches_on(parse_unit_add_time)) {
                im_ad_print.set_unitid_created_time(adv_data.unitid_created_time);
                CDEBUG_LOG("fix bes unitid[%lu] set unitid_created_time[%u]", 
                            adv_data.unit_id, adv_data.unitid_created_time);
            }
            //ideaid_created_time add to bes, fix
            if (g_switches_on(ideaid_created_time)) {
                im_ad_print.set_ideaid_created_time(adv_data.ideaid_created_time);
            }
        }
    }

    if (g_switches_on(is_media_support_deeplink)) {
        bsl::string deeplinklog;
        deeplinklog.clear();
        //deeplinklog.appendf("%u,%u,%u,%u", adv_data.only_deeplink, adv_data.is_deeplink, adv_data.app_name, adv_data.app_action_type);
        deeplinklog.appendf("%u,%u", adv_data.only_deeplink, adv_data.is_deeplink);
        im_ad_print.set_deeplink_ads_msg(deeplinklog.c_str());
        CDEBUG_LOG("im_ad_print.set_deeplink_ads_msg:[%s]", deeplinklog.c_str());
    }

    // ubmq_right
    im_ad_print.set_feed_ubmq_right(adv_data.ubmq);
    CDEBUG_LOG("im_ad_print:set ubmq_right[%u]", adv_data.ubmq);

    if (g_switches_on(bes_zhitou_url)) {
        im_ad_print.set_bes_zhitou_url(STR_DEFAULT(adv_data.bes_zhitou_dev.c_str(), "-"));
        CDEBUG_LOG("im_ad_print:set zhitou_dev[%s]", adv_data.bes_zhitou_dev.c_str());
    }

    if (g_switches_on(parse_floating_tags)) {
        im_ad_print.set_floating_subtitle(adv_data.floating_subtitle);
        CDEBUG_LOG("im_ad_print:set floating_subtitle[%lu]", adv_data.floating_subtitle);
    }
   
    if (g_switches_on(parse_floating_tags)) {
        im_ad_print.set_floating_button(adv_data.floating_button);
        CDEBUG_LOG("im_ad_print:set floating_button[%lu]", adv_data.floating_button);
        im_ad_print.set_floating_title(adv_data.floating_title);
        CDEBUG_LOG("im_ad_print:set floating_title[%lu]", adv_data.floating_title);
        im_ad_print.set_floating_icon(adv_data.floating_icon);
        CDEBUG_LOG("im_ad_print:set floating_icon[%lu]", adv_data.floating_icon);
    }

    im_ad_print.set_user_activity_level(td.aspreq_data.user_activity_level);
    CDEBUG_LOG("im_ad_print:set user_activity_level[%s]", td.aspreq_data.user_activity_level.c_str());

    // 在打印asp日志之前计算一次，随后填充到asp和als两个地方。    
    if (g_switches_on(agile_feedback_control)) {
        const uint32_t& agile_card_num_limit = PD()->global_params_conf->agile_card_num_limit();
        const float& agile_card_random_prob = PD()->global_params_conf->agile_card_random_prob();
        set_agile_bitmap(q_ctx, adv_data, im_ad_print, agile_card_num_limit, agile_card_random_prob);
    }

    if (g_switches_on(enable_vc_cvrq_asp_log)) {
        im_ad_print.set_vc_cvrq(adv_data.vc_cvrq);
        CDEBUG_LOG("im_ad_print:set vc_cvrq[%u]", adv_data.vc_cvrq);
    }

    if (g_switches_on(enable_rebate_style_asp_log)) {
        im_ad_print.set_is_rebate_adv(adv_data.is_rebate_adv);
        im_ad_print.set_rebate_method(adv_data.rebate_method);
        im_ad_print.set_rebate_proportion(adv_data.rebate_proportion);
        CDEBUG_LOG("im_ad_print:set is_rebate_adv[%d] rebate_method[%u] rebate_proportion[%f]", 
            adv_data.is_rebate_adv, adv_data.rebate_method, adv_data.rebate_proportion);
    }
   

    im_ad_print.set_floor_ctrl_time_interval(td.floor_ctrl_time_interval);
    im_ad_print.set_floor_interval_lower_limit(td.floor_interval_lower_limit);
    im_ad_print.set_floor_interval_upper_limit(td.floor_interval_upper_limit);
    im_ad_print.set_floor_request_trigger_count(td.floor_request_trigger_count);
    im_ad_print.set_refresh_first_floor(td.refresh_first_floor);
    im_ad_print.set_boot_first_floor(td.boot_first_floor);
    CDEBUG_LOG("im_ad_print set haokan_floor_ctrl params");

    if (g_switches_on(enable_add_mock_cvrq_to_asp_log)){
        im_ad_print.set_bes_orig_ctrq(adv_data.mock_cvrq);
        CDEBUG_LOG("im_ad_print set bes_orig_ctrq[%u] for adv[%lu]", adv_data.mock_cvrq, adv_data.idea_id);
    }else if (g_switches_on(enable_add_bes_orig_ctrq_to_asp_log)) {
        im_ad_print.set_bes_orig_ctrq(adv_data.bes_orig_ctrq);
        CDEBUG_LOG("im_ad_print set bes_orig_ctrq[%u] for adv[%lu]", adv_data.bes_orig_ctrq, adv_data.idea_id);
    } 

    if (g_switches_on(enable_mock_time_cvrq)){
        im_ad_print.mutable_pa_feed_adv_info()->set_pa_bid_word_type(adv_data.mock_time_level);
        CDEBUG_LOG("im_ad_print set pa_bid_word_type[%d] for adv[%lu]", \
            im_ad_print.pa_feed_adv_info().pa_bid_word_type(), adv_data.idea_id);

    }

    // dxd_product_id & dxd_adv_type
    if (g_switches_on(enable_dxd_info_to_log)) {
        int dxd_adv_type = 0; 
        if (adv_data.is_hit_dxd_order_opt){ // 
            if (adv_data.is_dxd_order_opt_whitelist) {
                dxd_adv_type = DUXIAODIAN_ADV_TYPE;  //度小店
            } else {
                dxd_adv_type = ERDIAN_ADV_TYPE;  //二电
            }
        } else {
            dxd_adv_type = OTHERS_ADV_TYPE; //其他
        }
        im_ad_print.set_dxd_adv_type(dxd_adv_type);
        im_ad_print.set_dxd_product_id(adv_data.dxd_ori_product_id);
        CDEBUG_LOG("im_ad_print:set dxd_product_id[%s] dxd_adv_type[%u]", 
            adv_data.dxd_ori_product_id.c_str(),dxd_adv_type);
    }

    if (g_switches_on(print_boost_info_to_asp)) {
        im_ad_print.set_boost_unit_score(adv_data.boost_info.boost_unit_score);
        CDEBUG_LOG("im_ad_print set boost_unit_score[%f] for idea_id[%lu]",
            adv_data.boost_info.boost_unit_score, adv_data.idea_id);
    }

    if (g_switches_on(enable_cuid_sequential_event)) {
        im_ad_print.set_show_list(adv_data.show_sequence);
        im_ad_print.set_click_list(adv_data.click_sequence);
        im_ad_print.set_conv_list(adv_data.conv_sequence);
        CDEBUG_LOG("im_ad_print set cuid sequential event show_sequence[%u] click_sequence[%u] conv_sequence[%u] for adv[%lu]", 
            adv_data.show_sequence, adv_data.click_sequence, adv_data.conv_sequence, adv_data.idea_id);
    }

    if (g_switches_on(enable_cuid_sequential_event_entity)) {
        im_ad_print.set_entity_eshow_sequence(adv_data.entity_eshow_sequence);
        im_ad_print.set_entity_click_sequence(adv_data.entity_click_sequence);
        im_ad_print.set_entity_conv_sequence(adv_data.entity_conv_sequence);
        CDEBUG_LOG("im_ad_print set cuid sequential event entity_eshow_sequence[%u] entity_click_sequence[%u] entity_conv_sequence[%u] for adv[%lu]", 
            adv_data.entity_eshow_sequence, adv_data.entity_click_sequence, adv_data.entity_conv_sequence, adv_data.idea_id);
    }

    if (g_switches_on(enable_cuid_sequential_event_brand)) {
        im_ad_print.set_brand_eshow_sequence(adv_data.brand_eshow_sequence);
        im_ad_print.set_brand_clk_sequence(adv_data.brand_click_sequence);
        im_ad_print.set_brand_conv_sequence(adv_data.brand_conv_sequence);
        CDEBUG_LOG("im_ad_print set cuid sequential event brand_eshow_sequence[%u] brand_click_sequence[%u] brand_conv_sequence[%u] for adv[%lu]", 
            adv_data.brand_eshow_sequence, adv_data.brand_click_sequence, adv_data.brand_conv_sequence, adv_data.idea_id);
    }
    if (g_switches_on(enable_quant_mmdict)) {
        im_ad_print.set_title_quant_cluster_list(adv_data.title_quant_cluster_list);
        CDEBUG_LOG("im_ad_print set set_title_quant_cluster_list title_quant_cluster_list[%s]", 
            adv_data.title_quant_cluster_list.c_str());
    }

    if (g_switches_on(enable_video_content_tag_profile)) {
        im_ad_print.set_mmdict_subid_all(adv_data.mmdict_subid_all);
        CDEBUG_LOG("im_ad_print set mmdict_subid_all[%s]", adv_data.mmdict_subid_all.c_str());

        im_ad_print.set_format(adv_data.format);
        CDEBUG_LOG("im_ad_print set format[%s]", adv_data.format.c_str());

        im_ad_print.set_content_type(adv_data.content_type);
        CDEBUG_LOG("im_ad_print set content_type[%s]", adv_data.content_type.c_str());
    }

    if (g_switches_on(print_boost_unit_score_bs_to_asp)) {
        im_ad_print.set_boost_unit_score_bs(adv_data.boost_info_bundle.boost_unit_score_bs());
        CDEBUG_LOG("im_ad_print set boost_unit_score_bs[%f] for idea_id[%lu]",
            adv_data.boost_info_bundle.boost_unit_score_bs(), adv_data.idea_id);
    }

    if (g_switches_on(print_bid_before_trunc_into_asp)) {
        im_ad_print.set_bid_before_trunc(adv_data.bid_before_trunc);
        CDEBUG_LOG("im_ad_print set bid_before_trunc[%u] for idea_id[%lu]",
            adv_data.bid_before_trunc, adv_data.idea_id);
        CDEBUG_LOG("im_ad_print print bid_before_trunc into asp");
    }
 
    if (g_switches_on(enable_add_has_deeplink)) {
        im_ad_print.set_has_deeplink(adv_data.is_deeplink);
        CDEBUG_LOG("add has_deeplink to asplog ideaid[%lu] has_deeplink[%u]",
                        adv_data.idea_id, adv_data.is_deeplink);
    }

    if (g_switches_on(enable_realtime_cuid_sequence)) {
        im_ad_print.set_realtime_subject_eshow_sequence(adv_data.realtime_subject_eshow_sequence);
        im_ad_print.set_realtime_subject_click_sequence(adv_data.realtime_subject_click_sequence);
        im_ad_print.set_realtime_entity_eshow_sequence(adv_data.realtime_entity_eshow_sequence);
        im_ad_print.set_realtime_entity_click_sequence(adv_data.realtime_entity_click_sequence);
        im_ad_print.set_realtime_brand_eshow_sequence(adv_data.realtime_brand_eshow_sequence);
        im_ad_print.set_realtime_brand_click_sequence(adv_data.realtime_brand_click_sequence);
        CDEBUG_LOG("im_ad_print set realtime sequential event realtime_subject_eshow_sequence[%u] realtime_subject_click_sequence[%u] realtime_entity_eshow_sequence[%u] realtime_entity_click_sequence[%u] realtime_brand_eshow_sequence[%u] realtime_brand_click_sequence[%u] for adv[%lu]", 
            adv_data.realtime_subject_eshow_sequence, adv_data.realtime_subject_click_sequence, adv_data.realtime_entity_eshow_sequence, adv_data.realtime_entity_click_sequence, adv_data.realtime_brand_eshow_sequence, adv_data.realtime_brand_click_sequence, adv_data.idea_id);
    }

    if (g_switches_on(enable_collaborate_recall_asp_log)) {
        im_ad_print.set_collaborate_recall_repeat_type(adv_data.collaborate_recall_repeat_type);
        CDEBUG_LOG("adv[%lu] user_id[%lu] set asp collaborate_recall_repeat_type[%lu].",
                adv_data.winfo_id, adv_data.user_id, adv_data.collaborate_recall_repeat_type);
        CDEBUG_LOG("adv[%lu] user_id[%lu] set asp collaborate_recall_repeat_type[%lu].",
                adv_data.winfo_id, adv_data.user_id, adv_data.collaborate_recall_repeat_type);
    }

    if (g_switches_on(global_bid_adjustment_to_asp)) {
    	if (adv_data.global_bid_adjustment.is_adjusted_at_bs() || adv_data.global_bid_adjustment.is_adjusted_at_as()) {
            bsl::string global_adjusted_bids_formatted;
            const auto& global_adjusted_bid = adv_data.global_bid_adjustment.adjusted_bid();
            global_adjusted_bids_formatted.appendf("%u#%u",
                global_adjusted_bid.ocpc_bid(), global_adjusted_bid.deep_ocpc_bid());
            im_ad_print.set_global_adjusted_bids(global_adjusted_bids_formatted.c_str());
            CDEBUG_LOG("adv[%lu] im_ad_print set global_adjusted_bids[%s]", adv_data.idea_id, global_adjusted_bids_formatted.c_str());

            if (adv_data.global_bid_adjustment.is_adjusted_at_bs()) {
                const auto& global_bid_ratios_formatted = get_global_bid_ratios_formatted(adv_data.global_bid_adjustment.bs_ratio());
                im_ad_print.set_global_bid_ratios_bs(global_bid_ratios_formatted.c_str());
                CDEBUG_LOG("adv[%lu] im_ad_print set global_bid_ratios_bs[%s]", adv_data.idea_id, global_bid_ratios_formatted.c_str());
            }

            if (adv_data.global_bid_adjustment.is_adjusted_at_as()) {
                const auto& global_bid_ratios_formatted = get_global_bid_ratios_formatted(adv_data.global_bid_adjustment.as_ratio());
                im_ad_print.set_global_bid_ratios_as(global_bid_ratios_formatted.c_str());
                CDEBUG_LOG("adv[%lu] im_ad_print set global_bid_ratios_as[%s]", adv_data.idea_id, global_bid_ratios_formatted.c_str());
            }
        }
    }

    if (g_switches_on(mmdict_cluster)) {
        im_ad_print.set_title_mmdict_cluster(adv_data.title_mmdict_cluster);
        im_ad_print.set_url_mmdict_cluster(adv_data.url_mmdict_cluster);
        CDEBUG_LOG("adv[%lu] im_ad_print set title_mmdict_cluster[%s], url_mmdict_cluster[%s]", 
            adv_data.idea_id, adv_data.title_mmdict_cluster.c_str(), adv_data.url_mmdict_cluster.c_str());
    }
    
    if (g_switches_on(buy_sell_asp_log_v7)) {
        std::string temp_adv_tags;
        for (auto tag: adv_data.trade_tags) {
            base::string_appendf(&temp_adv_tags, "%u|", tag);
        }
        im_ad_print.set_title_mmdict_cluster(temp_adv_tags.c_str());
        im_ad_print.set_vc_cali_ctrq(adv_data.trigger_signal_mining_type);
        CDEBUG_LOG("set user_info trade_tags[%s] trigger_signal_mining_type[%u]",
                    temp_adv_tags.c_str(), adv_data.trigger_signal_mining_type);
    }

    if (g_switches_on(enable_video_mmdict_profile) && td.is_need_video_mmdict_profile) {
        im_ad_print.set_title_mmdict_cluster_stat(adv_data.title_mmdict_cluster_stat);
        im_ad_print.set_title_mmdict_first_cluster_stat(adv_data.title_mmdict_first_cluster_stat);
        im_ad_print.set_title_mmdict_second_cluster_stat(adv_data.title_mmdict_second_cluster_stat);
        im_ad_print.set_title_mmdict_third_cluster_stat(adv_data.title_mmdict_third_cluster_stat);
        im_ad_print.set_title_mmdict_fourth_cluster_stat(adv_data.title_mmdict_fourth_cluster_stat);
        im_ad_print.set_url_mmdict_cluster_stat(adv_data.url_mmdict_cluster_stat);
        im_ad_print.set_url_mmdict_first_cluster_stat(adv_data.url_mmdict_first_cluster_stat);
        im_ad_print.set_url_mmdict_second_cluster_stat(adv_data.url_mmdict_second_cluster_stat);
        im_ad_print.set_url_mmdict_third_cluster_stat(adv_data.url_mmdict_third_cluster_stat);
        im_ad_print.set_url_mmdict_fourth_cluster_stat(adv_data.url_mmdict_fourth_cluster_stat);
        im_ad_print.set_title_url_mmdict_cluster_stat(adv_data.title_url_mmdict_cluster_stat);
        CDEBUG_LOG("adv[%lu] im_ad_print set mmdict [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s], [%s]", 
            adv_data.idea_id, adv_data.title_mmdict_cluster_stat.c_str(), adv_data.title_mmdict_first_cluster_stat.c_str(),
            adv_data.title_mmdict_second_cluster_stat.c_str(), adv_data.title_mmdict_third_cluster_stat.c_str(),
            adv_data.title_mmdict_fourth_cluster_stat.c_str(), adv_data.url_mmdict_cluster_stat.c_str(),
            adv_data.url_mmdict_first_cluster_stat.c_str(), adv_data.url_mmdict_second_cluster_stat.c_str(),
            adv_data.url_mmdict_third_cluster_stat.c_str(), adv_data.url_mmdict_fourth_cluster_stat.c_str(),
            adv_data.title_url_mmdict_cluster_stat.c_str());
    }

    if (g_switches_on(proxy_assistq_model) && td.is_need_proxy_assistq) {
        im_ad_print.set_proxy_assistq_info(adv_data.proxy_assistq_info);
        CDEBUG_LOG("adv[%lu] assistq info [%s]", adv_data.idea_id, adv_data.proxy_assistq_info.c_str());
    }

    if (g_switches_on(index_assistq_model)) {
        im_ad_print.set_index_assistq_info(adv_data.index_assistq_info);
        CDEBUG_LOG("adv[%lu] asp index assistq [%s]", adv_data.idea_id, adv_data.index_assistq_info.c_str());
    }

    if (g_switches_on(print_inheritance_info_to_asp) || g_switches_on(enable_one_click_inherit) 
        || g_switches_on(enable_one_click_inherit_only_q)) {
        if (adv_data.is_being_inherited) {
            im_ad_print.set_is_being_inherited(adv_data.is_being_inherited);
            CDEBUG_LOG("one_click_inherit adv[%lu] im_ad_print set is_being_inherited[%u]", adv_data.idea_id, adv_data.is_being_inherited);
        }

        if (g_switches_on(enable_one_click_inherit_asp_parent_unitid)) {
            im_ad_print.set_is_being_inherited(td.is_satisfy_q_inheritance_condition);
            CDEBUG_LOG("one_click_inherit im_ad_print set is_being_inherited[%u] is_satisfy_q_inheritance_condition", td.is_satisfy_q_inheritance_condition);
        }

        if (adv_data.inheritor_state != INHERITOR_STATE_NONE) {
            im_ad_print.set_inheritor_state(adv_data.inheritor_state);
            im_ad_print.set_unit_id_inherited_from(adv_data.final_unit_id_inherited_from);
            CDEBUG_LOG("one_click_inherit adv[%lu] im_ad_print set inheritor_state[%u] final_unit_id_inherited_from[%lu]", 
                adv_data.idea_id, adv_data.inheritor_state, adv_data.final_unit_id_inherited_from);
        } else {
            if (g_switches_on(enable_one_click_inherit_asp_parent_unitid)) {
                im_ad_print.set_unit_id_inherited_from(adv_data.inherit_unitid_child);
                CDEBUG_LOG("one_click_inherit adv unit_id[%lu] im_ad_print set inherit_unitid_child[%lu]", 
                    adv_data.unit_id, adv_data.inherit_unitid_child);
            }
        }
    }

     if (g_switches_on(bes_adapt_honor_oaid_to_asp_log)) {
         im_ad_print.set_is_hit_honor_oaid_whitelist(adv_data.is_hit_huawei_oaid_whitelist);
         CDEBUG_LOG("im_ad_print, is_hit_honor_oaid_whitelist[%d]", 
                 adv_data.is_hit_huawei_oaid_whitelist);
     }

    return 0;
}

int ResponseProcessModule::pack_asp_res_idl(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    feedas_feed::asp_res_t* asp_res_idl = td.asp_res_idl;
    CHECK_STAT(asp_res_idl != NULL, -1, "asp_res_idl is NULL");

    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (!cur_ctx) {
        CFATAL_LOG("cur_ctx is null");
        return -1;
    }
    bsl::mempool* mempool = q_ctx->get_mem_pool();

    try {
        // 1. load
        cur_ctx->asp_res_writer =
            itp::res_writer_t<feedas_feed::asp_res_t>::create(mempool);
        // 2. set_user_data
        CHECK_FUNC(cur_ctx->asp_res_writer->set_user_data(asp_res_idl),
                -1, "failed to set_asp_res_idl");

        // debugpf
        if (FLAGS_debugpf && q_ctx->is_need_debugpf_info()) {
            const void *buf = NULL;
            uint32_t size = 0;
            CHECK_WARNING_RETURN_REMIX(D_PACK(buf, size) == 0);
            cur_ctx->asp_res_writer->set_flag(1);
            if (buf && size) {
                cur_ctx->asp_res_writer->set_debug_res(buf, size);
                CDEBUG_LOG("write %u bytes as debugpf response payload", size);
            }
        }

        if (FLAGS_bda_test && td._qa_is_xbox_talk_fail) {
            cur_ctx->asp_res_writer->set_time_info("XBOX", 0, false);
        }
        if (FLAGS_bda_test && FLAGS_open_gst_trace && FLAGS_copy_gst_data && 
                FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
            td._qa_asp_res_writer = cur_ctx->asp_res_writer; // then gst_data_handler() can get asp_res_writer easily
            td.mri_qcm.end();
            td._qa_asp_res_writer = NULL;
        }

        // 3. pack
        im::remix::buffer* response_buff = GET_REMIX_RESPONSE(q_ctx);
        char* response_body = response_buff->c_str();


        int body_len = cur_ctx->asp_res_writer->pack_data(
                    response_body, response_buff->capacity());
        if (!(body_len >= 0)) {
            CWARNING_LOG("failed to pack_res_dat %d", body_len);
            print_debug_info<feedas_feed::asp_res_t>(asp_res_idl);
            body_len = 0;
        }
        response_buff->set_used(body_len + sizeof(nshead_t));
        CDEBUG_LOG("response has len:%lu", body_len + sizeof(nshead_t));

        nshead_t *ns_head = (nshead_t *) response_body;
        ns_head->id = feedas_feed::ASP_IDL_MAGICNUM;
        if (g_switches_on(add_data_monitor)) {
            td._response_len = body_len + sizeof(nshead_t);
            CDEBUG_LOG("body_len:%d, nshead_body_len::%d, total_len:%u", body_len,
                    (int)ns_head->body_len, td._response_len);
        } else {
            CDEBUG_LOG("body_len:%d, nshead_body_len::%d", body_len, (int)ns_head->body_len);
        }

        // 5. debug
        CDEBUG_LOG("response body is :");
        print_debug_info<feedas_feed::asp_res_t>(asp_res_idl);

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log_for_itp(td.aspreq_data.qid_64, "besas", FETE_TRACE_RESPONSE, asp_res_idl);
        }
        ////////// FETE_TRACE_LOG //////////

    } catch (bsl::Exception& cre) {
        CWARNING_LOG("failed to parse buffer to idl, error:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("parse buffer to idl ERROR");
        return -1;
    }

    return 0;
}

int ResponseProcessModule::pack_realtime_asp_res_pb(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    feed::tianlu::showlog::RealtimeAsplog realtime_asplog;
    realtime_asplog.set_search_id(td.aspreq_data.qid_64);
    realtime_asplog.set_show_time(td.aspreq_data.request_time);
    if (FLAGS_bda_test){
        realtime_asplog.set_show_time(1551784000000);
    }
    
    if (td.aspreq_data.mob_cuid[0] != 0) {
        realtime_asplog.set_cuid(td.aspreq_data.mob_cuid);
    }
    if (td.aspreq_data.baidu_id[0] != 0) {
        realtime_asplog.set_baidu_id(td.aspreq_data.baidu_id);
    }
    realtime_asplog.set_device_id(td.aspreq_data.device_id);

    if (g_switches_on(uc_agg_session_info)) {
        feed::tianlu::showlog::Common* common = realtime_asplog.mutable_common();
        CHECK_WARNING_RETURN(common);
        common->set_timestamp(td.aspreq_data.request_time);
    }
    src_res_t& src_res = td.src_adv_res;
    uint32_t adv_count = 0;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();

        feed::tianlu::showlog::SrcInfo* src_info_pb = realtime_asplog.add_src_infos();
        CHECK_STAT(src_info_pb != NULL, im::remix::REMIX_ERROR,
                "src_info_pb is NULL");
        src_info_pb->set_cmatch(src_info.cmatch);

        for (; it != show_advlist.end(); ++it) {
            feed::tianlu::showlog::Adv* adv_pb = src_info_pb->add_advs();
            advt_data_t *adv_data =  *it;
            adv_pb->set_planid(adv_data->plan_id);
            adv_pb->set_ideaid(adv_data->idea_id);
            adv_pb->set_winfoid(adv_data->winfo_id);
            adv_pb->set_userid(adv_data->user_id);
            adv_pb->set_match_type(adv_data->match_type);
            if (g_switches_on(print_unitid_to_usercenter_log)) {
                adv_pb->set_unitid(adv_data->unit_id);
            }

            if (g_switches_on(enable_aigc_product_title) && !(adv_data->aigc_prod_title.empty())) {
                adv_pb->set_asq_title(adv_data->aigc_prod_title.c_str());
            } else if (g_switches_on(enable_aigc_title) && g_switches_on(aigc_title_replace_for_model) 
                    && !(adv_data->aigc_title.empty())) {
                adv_pb->set_asq_title(adv_data->aigc_title.c_str());
            } else {
                adv_pb->set_asq_title(adv_data->ori_title.c_str());
            }
            if (g_switches_on(smart_title) &&
                g_switches_on(ideaid_title_to_asq_title) && 
                !adv_data->ideaid_title.empty()) {
                adv_pb->set_asq_title(adv_data->ideaid_title.c_str());
            }
            if ((g_switches_on(enable_title_normalize) || 
                g_switches_on(json_title_normalize)) &&
                g_switches_on(normalized_title_to_asq_title) &&
                !adv_data->normalized_title.empty()) {
                adv_pb->set_asq_title(adv_data->normalized_title.c_str());
            }
            if (g_switches_on(program_fix_real_show_title)
                && (adv_data->is_program_idea || (g_switches_on(prog_super_framework) && adv_data->is_prog_adv))) {
                adv_pb->set_asq_title(adv_data->program_real_show_title.c_str());
            }
            CDEBUG_LOG("print_asq_title_usercenter_log:asq_title [%s]", adv_pb->asq_title().c_str());

            if (g_switches_on(uc_agg_session_info)) {
                adv_pb->set_trade1(adv_data->trade1);
                adv_pb->set_trade2(adv_data->trade2);
                adv_pb->set_brand(adv_data->brand.c_str());
                adv_pb->set_title(adv_data->title.c_str());

                // feed xiangqing info
                if (g_switches_on(add_title_to_pamixer)) {
                    adv_pb->set_thread_title(td.aspreq_data.thread_title);
                    adv_pb->set_union_title_forum_dir(td.aspreq_data.forum_dir);
                    adv_pb->set_union_title_forum_second_dir(td.aspreq_data.forum_second_dir);
                } else {
                    char thread_title[FEED_MAX_QUERY_LEN] = {'\0'};
                    char forum_dir[FEED_MAX_QUERY_LEN] = {'\0'};
                    char forum_second_dir[FEED_MAX_QUERY_LEN] = {'\0'};
                    if (td.aspreq_data.content_title[0] != '\0') {
                        snprintf(thread_title, sizeof(thread_title), "%s", td.aspreq_data.content_title);
                        snprintf(forum_dir, sizeof(forum_dir), "%s", td.aspreq_data.news_category);
                        snprintf(forum_second_dir, sizeof(forum_second_dir), "%s",
                                td.aspreq_data.news_sub_category);
                    } else if (td.aspreq_data.video_title[0] != '\0') {
                        snprintf(thread_title, sizeof(thread_title), "%s", td.aspreq_data.video_title);
                        snprintf(forum_dir, sizeof(forum_dir), "%s", td.aspreq_data.video_first_level_trade);
                        snprintf(forum_second_dir, sizeof(forum_second_dir), "%s",
                                td.aspreq_data.video_second_level_trade);
                    } else if (td.aspreq_data.bes_arti_title[0] != '\0') {
                        snprintf(thread_title, sizeof(thread_title), "%s", td.aspreq_data.bes_arti_title);
                        snprintf(forum_dir, sizeof(forum_dir), "%s", td.aspreq_data.bes_arti_category);
                    } else {
                        CDEBUG_LOG("feed xiangqing info is empty");
                    }
                    adv_pb->set_thread_title(thread_title);
                    adv_pb->set_union_title_forum_dir(forum_dir);
                    adv_pb->set_union_title_forum_second_dir(forum_second_dir);
                }
            }
            adv_count++;
        }
    }
    feedas_feed::asp_res_t* asp_res_idl = td.asp_res_idl;
    std::string serialize_buf;
    CHECK_STAT(asp_res_idl != NULL, im::remix::REMIX_ERROR,
            "asp_res_idl is NULL");
    realtime_asplog.SerializeToString(&serialize_buf);
    CDEBUG_LOG("realtime asplog pb debug %s", realtime_asplog.DebugString().c_str());
    if (g_switches_on(uc_agg_session_info)) {
        if (adv_count > 0) {
            asp_res_idl->set_realtime_im_res_field_pb(
                   serialize_buf.c_str(), serialize_buf.size());
        } else {
            return 0;
        }
    } else {
        asp_res_idl->set_realtime_im_res_field_pb(
                serialize_buf.c_str(), serialize_buf.size());
    }
    
    return 0;
}

// 填充本module的监控项
void ResponseProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::RESPONSE_PROCESS_TIME, _mod_query_time.usec_elapsed());
    FEEDAS_ADD_MONITOR(ubmonitor::TOTAL_PROCESS_TIME, q_ctx->_all_mods_query_time.usec_elapsed());
    return;
}

int ResponseProcessQueryCtx::get_filter_notice(
        im::remix::QueryContext *q_ctx,
        bsl::string& filter_info) {
    ThreadData& td = TD(q_ctx);
    try {

        // adv filter
        bsl::string adv_filter;
        bsl::string adv_tmp;
        if (g_switches_on(open_bes_level)) {
            for (int k = 0; k < ADV_FILTER_COUNT; ++k) {
                if (td.all_adv_filter_monitor[k] > 0) {
                    adv_filter.appendf("%d:%d#", k, td.all_adv_filter_monitor[k]);
                }
            }
        } else {
            for (int k = 0; k < ADV_FILTER_COUNT; ++k) {
                int count = 0;
                for (int i = 1; i < BS_ADV_COUNT; ++i) { // i=0 PA_AD
                    count += TD(q_ctx).adv_filter_monitor[i][k];
                }

                if (count > 0) {
                    adv_filter.appendf("%d:%d#", k, count);
                }
            }
        }

        filter_info.appendf("af=%s", adv_filter.c_str());

        if (g_switches_on(record_adv_info_for_proxy)) {
            bsl::string qry_adv_filter;
            bsl::string pkg_adv_filter;
            bsl::string it_adv_filter;
            for (int i = 0; i < ADV_FILTER_COUNT; i++) {
                qry_adv_filter.appendf("%d#", TD(q_ctx).adv_filter_monitor[MATCH_TYPE_QUERY][i]);
                pkg_adv_filter.appendf("%d#", TD(q_ctx).adv_filter_monitor[MATCH_TYPE_PACKAGE][i]);
                it_adv_filter.appendf("%d#", TD(q_ctx).adv_filter_monitor[MATCH_TYPE_IT][i]);
            }
            filter_info.appendf(" qryf=%s", qry_adv_filter.c_str());
            filter_info.appendf(" pkgf=%s", pkg_adv_filter.c_str());
            filter_info.appendf(" itf=%s", it_adv_filter.c_str());
            filter_info.appendf(" apn=%d|%d", 
                    TD(q_ctx).pkg_after_prod_num, 
                    TD(q_ctx).it_after_prod_num);
        }

        bsl::string adv_ocpc_plus_remain;
        bsl::string adv_ocpc_remain;
        for (int k=0; k<ADV_FLT_REMAIN_TYPE_CNT; ++k) {
            for (int i=0; i<ADV_FLT_REMAIN_REASON_CNT; ++i) {
                int adv_remain_num = TD(q_ctx).ocpc_adv_remain_statistics[i][k];
                CDEBUG_LOG("ocpc_filter_remain_monitor i[%u], k[%u], adv_remain_num[%u]", i, k ,adv_remain_num);
                if (k == OCPC_REMAIN) {
                    adv_ocpc_remain.appendf("%d#", adv_remain_num);
                } else if (k == OCPC_LAB_REMAIN) {
                    adv_ocpc_plus_remain.appendf("%d#", adv_remain_num);
                }
            }
        }
        filter_info.appendf("|ocpc_lab_remain=%s|ocpc_remain=%s", adv_ocpc_plus_remain.c_str(),
                            adv_ocpc_remain.c_str());

        // program adv monitor
        if (g_switches_on(program_adv_filter_remain_monitor)) {
            bsl::string program_idea_remain;
            for (int k=0; k<ADV_FLT_REMAIN_TYPE_CNT; ++k) {
                for (int i=0; i<ADV_FLT_REMAIN_REASON_CNT; ++i) {
                    int adv_remain_num = TD(q_ctx).ocpc_adv_remain_statistics[i][k];
                    CDEBUG_LOG("prog_filter_remain_monitor i[%d], k[%d], adv_remain_num[%d]", i, k ,adv_remain_num);
                    if (k == PROGRAM_IDEA_REMAIN) {
                        program_idea_remain.appendf("%d#", adv_remain_num);
                    }
                }
            }
            filter_info.appendf("|prog_remain=%s", program_idea_remain.c_str());
        }

        //ocpc preselect adv monitor
        if (g_switches_on(ocpc_preselect_adv_monitor)) {
            bsl::string ocpc_preselect_monitor;
            ocpc_preselect_monitor.appendf("%d|%d", TD(q_ctx).before_ocpc_preselect_adv_num, TD(q_ctx).before_ocpc_preselect_ocpc_adv_num);
            filter_info.appendf(" opres=%s", ocpc_preselect_monitor.c_str());
        }

        CDEBUG_LOG("filter_info:%s", filter_info.c_str());
    } catch (...) {
        CWARNING_LOG("get_filter_info failed");
        return -1;
    }
    return 0;
}


///
int ResponseProcessQueryCtx::get_filter_info(
        im::remix::QueryContext *q_ctx,
        bsl::string& filter_info) {
    ThreadData& td = TD(q_ctx);
    try {
        // set bda_nodiff
        int af_count = ADV_FILTER_COUNT;
        int at_count = BS_ADV_COUNT;
        if (g_switches_on(set_bda_nodiff_filter)) {
            af_count = FLAGS_af_count;
            at_count = FLAGS_at_count;
            CDEBUG_LOG("set bda_nodiff af[%d],at[%d]",
                     af_count, at_count);
        }
        // adv filter
        bsl::string adv_tmp;
        bsl::string au_adv_tmp;
        for (int k = 0; k < af_count; ++k) {
            for (int i = 0; i < at_count; ++i) {
                if (i == 0) {
                    adv_tmp.appendf("%d:%d", k, TD(q_ctx).adv_filter_monitor[i][k]);
                    au_adv_tmp.appendf("%d:%d", k, TD(q_ctx).authentic_adv_filter_monitor[i][k]);
                } else if (i == (at_count - 1) && k != (af_count - 1)){
                    adv_tmp.appendf(",%d&", TD(q_ctx).adv_filter_monitor[i][k]);
                    au_adv_tmp.appendf(",%d&", TD(q_ctx).authentic_adv_filter_monitor[i][k]);
                } else {
                    adv_tmp.appendf(",%d", TD(q_ctx).adv_filter_monitor[i][k]);
                    au_adv_tmp.appendf(",%d", TD(q_ctx).authentic_adv_filter_monitor[i][k]);
                }
            }
        }

        filter_info.appendf("af=%s", adv_tmp.c_str());
        CDEBUG_LOG("filter_info:%s", filter_info.c_str());

    } catch (...) {
        CWARNING_LOG("get_filter_info failed");
        return -1;
    }
    return 0;
}

int ResponseProcessQueryCtx::get_csr_matrix(im::remix::QueryContext *q_ctx, bsl::string& filter_info) {
    ThreadData& td = TD(q_ctx);
    try {
        //set bda_nodiff
        int af_count = ADV_FILTER_COUNT;
        int at_count = BS_ADV_COUNT;
        if (g_switches_on(set_bda_nodiff_filter)) {
            af_count = FLAGS_af_count;
            at_count = FLAGS_at_count;
            CDEBUG_LOG("set bda_nodiff af[%d],at[%d]", af_count, at_count);
        }

        //adv_filter
        int mSize = at_count;
        int nSize = af_count;
        int index = 0;
        int total_non_zeros = 0;

        for (int i = 0; i < mSize; i++) {
            for (int j = 0; j < nSize; j++) {
                if (TD(q_ctx).adv_filter_monitor[i][j] != 0)
                    total_non_zeros++;
            }
        }

        std::vector<uint32_t> val;
        val.resize(total_non_zeros);
        std::vector<uint32_t> col_idx;
        col_idx.resize(total_non_zeros);
        std::vector<uint32_t> row_ptr;
        row_ptr.resize(mSize+1);
        row_ptr[0] = 0;

        for (int i = 0; i < mSize; i++) {
            for (int j = 0; j < nSize; j++) {
                if (TD(q_ctx).adv_filter_monitor[i][j] != 0){
                    val[index] = TD(q_ctx).adv_filter_monitor[i][j];
                    col_idx[index] = j;
                    index++;
                }
            }
            row_ptr[i+1]=index;
        }

        //filter_info按照val&col&offset join
        bsl::string adv_tmp;
        for (int i = 0; i < total_non_zeros; i++) {
            if (i == 0) {
                adv_tmp.appendf("val:%d", val[i]);
            } else if (i == (total_non_zeros - 1)) {
                adv_tmp.appendf(",%d&", val[i]);
            } else {
                adv_tmp.appendf(",%d", val[i]);
            }
        }

        for (int i = 0; i < total_non_zeros; i++) {
            if (i == 0) {
                adv_tmp.appendf("col:%d", col_idx[i]);
            } else if (i == (total_non_zeros - 1)) {
                adv_tmp.appendf(",%d&", col_idx[i]);
            } else {
                adv_tmp.appendf(",%d", col_idx[i]);
            }
        }

        for (int i = 0; i < mSize+1; i++) {
            if (i == 0) {
                adv_tmp.appendf("row_ptr:%d", row_ptr[i]);
            } else if (i == mSize) {
                adv_tmp.appendf(",%d", row_ptr[i]);
            } else {
                adv_tmp.appendf(",%d", row_ptr[i]);
            }
        }

        filter_info.appendf("af=%s", adv_tmp.c_str());
        CDEBUG_LOG("csr_filter_info:%s", filter_info.c_str());

    } catch (...) {
        CWARNING_LOG("get_csr_filter_info failed");
        return -1;
    }

    return 0;
}

char TOP_APPSID_LIST[] = "top_appsid_list";
int ResponseProcessQueryCtx::judge_top_appsid(const std::string& appsid) {
    const feed::feedas::new_dict::z::TopAppsidList::V* top_appsid_res_ptr = nullptr;
    if ((top_appsid_res_ptr = TopAppsidList::seek(appsid.c_str())) != nullptr) {
        CDEBUG_LOG("[%s] is in top list appsid", appsid.c_str());
        return 1;
    }
    CDEBUG_LOG("[%s] is not in top list appsid", appsid.c_str());
    return 0;
}

void ResponseProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {

    record_all_modules_time(q_ctx);
    record_all_netwait_time(q_ctx);
    // 不再打印pt
    ThreadData& td = TD(q_ctx);

    bsl::string& notice_log = td.notice_log_buffer;

    bsl::string filter_info;
    get_filter_notice(q_ctx, filter_info);
    notice_log.appendf("[%s] ", filter_info.c_str());

    bsl::string filter_tmp;
    src_res_t& src_res = TD(q_ctx).src_adv_res;
    
    // 已展现广告的q，bid暂时未记录，这里补充
    PaAdrestProcessQueryCtx* pa_adrest_ctx = dynamic_cast<PaAdrestProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));

    if (g_switches_on(add_bvar_cnt)) {
        std::string trochi_index = std::to_string(td.aspreq_data.bes_stra.trochi_index); //bes没有双src的情况，所以每次pv用一个trochi_idx
        std::string appsid_str = "other";
        std::string app_sid = td.aspreq_data.app_sid;
        if (g_switches_on(add_top_appsid_bvar_fix)) {
            CDEBUG_LOG("use fix appsid");
            app_sid = td.aspreq_data.chargelog[0].app_sid;
        }
        if (g_switches_on(add_top_appsid_bvar) && judge_top_appsid(app_sid) == 1) {
            appsid_str = app_sid;
        }
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& advlist = src_info.src_advlist;
            std::string cmatch_str = std::to_string(src_info.cmatch);
            if (feedas_pv_cnt) {
                auto metric = feedas_pv_cnt->get_stats({ trochi_index, cmatch_str, appsid_str });
                if (metric) {
                    *metric << 1;
                    CDEBUG_LOG("besas_pv_cnt record cmatch[%s] pv[1]", cmatch_str.c_str());
                }
            }
            const auto ad_res = advlist.size();
            if (0 < ad_res && feedas_res_cnt) {
                auto metric = feedas_res_cnt->get_stats({ trochi_index, cmatch_str, appsid_str });
                if (metric) {
                    *metric << ad_res;
                    CDEBUG_LOG("besas_res_cnt record cmatch[%s] res[%zu]", cmatch_str.c_str(), ad_res);
                }
            }
            if (0 < ad_res && feedas_epv_cnt) {
                auto metric = feedas_epv_cnt->get_stats({ trochi_index, cmatch_str, appsid_str });
                if (metric) {
                    *metric << 1;
                    CDEBUG_LOG("besas_epv_cnt record cmatch[%s] res[1]", cmatch_str.c_str());
                }
            }
        }

        std::string cmatch_str = std::to_string(td.aspreq_data.cmatch[0]);
        auto metric = feedproxy_res_cnt->get_stats({ trochi_index, cmatch_str, appsid_str });
        if (metric) {
            *metric << td.proxy_res_adv_num;
        }
    }

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& advlist = src_info.src_advlist;
        for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                continue;
            }
            // 闪投/门店最终展现统计
            if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
                if (pa_adrest_ctx != NULL 
                        && (adv->is_pa_refactor || adv->is_store_refactor) 
                        && adv->is_valid_pastore) {
                    pa_adrest_ctx->get_monitor().record_shown_adv(*adv);
                }
            }
        }
    }

    if (g_switches_on(download_filter)) {
        notice_log.appendf("dfm=(%u|%u) ", 
                td.download_filter_work, td.download_filter_count);
    }

    // 打印广告队列信息        
#define FEEDAS_PRINT_RES_ADV_INFO(name, format, args...) \
do { \
notice_log.appendf(name); \
for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) { \
    src_adv_t& src_info = src_res.src_info[src_idx]; \
    adv_list_t& advlist = src_info.src_advlist; \
    if (advlist.size() == 0) { \
        notice_log.appendf("%s", "#"); \
        continue; \
    } \
    for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) { \
        advt_data_t* adv = *iter; \
        if (adv == NULL) { \
            continue; \
        } \
        notice_log.appendf(format, ##args); \
    } \
    notice_log[notice_log.size() - 1] = '#'; \
} \
notice_log.appendf(" "); \
} while (0)

    FEEDAS_PRINT_RES_ADV_INFO("idea=", "%lu,", adv->idea_id);
    FEEDAS_PRINT_RES_ADV_INFO("unit=", "%lu,", adv->unit_id);
    FEEDAS_PRINT_RES_ADV_INFO("usr=", "%u,", adv->user_id);
    FEEDAS_PRINT_RES_ADV_INFO("type=", "%u|%d,", adv->ad_flag, adv->ad_type);
    FEEDAS_PRINT_RES_ADV_INFO("ftype=", "%u,", adv->ad_lib_src);
    FEEDAS_PRINT_RES_ADV_INFO("match=", "%u,", adv->match_type);
    FEEDAS_PRINT_RES_ADV_INFO("mt=", "%u|%u,", adv->ori_mt_id, adv->mt_id);
    
    if (g_switches_on(enable_bid_trace_notice_log)) {
        FEEDAS_PRINT_RES_ADV_INFO("bid=", "%u|%u|%u|%s,", adv->ori_bid, 
            adv->bid(), adv->bid_type, adv->bid.get_text().c_str());
    } else {
        FEEDAS_PRINT_RES_ADV_INFO("bid=", "%u|%u|%u,", adv->ori_bid, adv->bid(), adv->bid_type);
    }
    if (g_switches_on(enable_bank_account_price_notice)){
        FEEDAS_PRINT_RES_ADV_INFO("bat=", "%d|%u|%u|%s#", adv->price_adjust_mode,
                adv->price_before_bank_accont,
                adv->price(), adv->notice_bc_result_info.c_str());
    }
    
    //小流量使用，不推全
    if (g_switches_on(bes_third_adx_update_fix_notice)) {
        CDEBUG_LOG("bes_third_adx_update_fix");
        FEEDAS_PRINT_RES_ADV_INFO("third=", "%.5f|%.5f,",
                                  adv->adv_price_bid_ratio,
                                  adv->adv_price_bid_ratio_adjust);
    }
    if (g_switches_on(add_log_ocpc_transtype)) {
        if(g_switches_on(enable_ocpc_explore)) {
            FEEDAS_PRINT_RES_ADV_INFO("ocpc=", "%u|%u|%u|%u|%u,",
            adv->ocpc_bid, adv->ocpc_level, adv->trans_form, adv->trans_type, adv->ocpc_explore_status);
        }else {
            FEEDAS_PRINT_RES_ADV_INFO("ocpc=", "%u|%u|%u|%u,",
            adv->ocpc_bid, adv->ocpc_level, adv->trans_form, adv->trans_type);
        }
    }else {
        FEEDAS_PRINT_RES_ADV_INFO("ocpc=", "%u|%u|%u,", adv->ocpc_bid, adv->ocpc_level, adv->trans_form); 
    }
    if (g_switches_on(enable_notice_for_strategyqa)) {
        FEEDAS_PRINT_RES_ADV_INFO("price=", "%u,", adv->price());
    }
    
    FEEDAS_PRINT_RES_ADV_INFO("ad_cpm=", "%lu,", adv->ad_cpm);
    if (g_switches_on(enable_notice_for_strategyqa)) {
        FEEDAS_PRINT_RES_ADV_INFO("ctrq=", "%u|%u,", adv->orig_ctrq, adv->ctrq);
        FEEDAS_PRINT_RES_ADV_INFO("roi_sortq=", "%u,", adv->roi_sortq);
    }

    if (g_switches_on(enable_unified_feedroiq_assist) && g_switches_on(enable_assistq_ecpc_bid_ratio) 
        && g_switches_on(print_assistq_to_simulation)) {
        FEEDAS_PRINT_RES_ADV_INFO("assitq=", "%u|%.2f,", adv->assistq, adv->assistq_bid_ratio);
    }

    FEEDAS_PRINT_RES_ADV_INFO("query_title_sim=", "%.1f", adv->query_title_sim);
    CDEBUG_LOG("print query_title_sim to notice");

    if (g_switches_on(enable_novel_bid_layer)) {
        FEEDAS_PRINT_RES_ADV_INFO("cpm_tag=", "%lu,", adv->ad_bid_layer);
    }
    if (g_switches_on(add_bes_ad_cpm_log)) {
        FEEDAS_PRINT_RES_ADV_INFO("bl_cpm=", "%lu,", adv->bid_layer_to_cpm);
    }
    
    FEEDAS_PRINT_RES_ADV_INFO("eplay_convq=", "%u|%u,", adv->ori_eplay_convq, adv->eplay_convq);

    FEEDAS_PRINT_RES_ADV_INFO("ceplayq=", "%u|%u,", adv->ori_ceplayq, adv->ceplayq);

    if (g_switches_on(eshow_attribution_add_log)){
        FEEDAS_PRINT_RES_ADV_INFO("eshow_convq=", "%lu|%lu,",
                adv->ori_eshow_convq, adv->eshow_convq);
        FEEDAS_PRINT_RES_ADV_INFO("eplay_eshow_bid=", "%u|%u|%u,",
                adv->eplay_bid, adv->eshow_bid, adv->bid()); 
    }

    if (g_switches_on(add_notice_log_is_feed_prev_fc)){
        notice_log.appendf("prev_fc=(%d) ", td.aspreq_data.feed_prev_fc);
    }    
    if (g_switches_on(add_notice_log_is_white_ad_floor4)) {
        FEEDAS_PRINT_RES_ADV_INFO("pos=", "%u|%u|%u|%u|%d|%d|%u,",
                adv->position, adv->position_step, adv->position_change_reason,
                adv->positionq, td.feed_eshow_level, td.feed_charge_level, adv->is_white_ad_floor4);
    } else if (g_switches_on(positionq_log_print)) {
        FEEDAS_PRINT_RES_ADV_INFO("pos=", "%u|%u|%u|%u|%d|%d,", 
                adv->position, adv->position_step, adv->position_change_reason,
                adv->positionq, td.feed_eshow_level, td.feed_charge_level); 
    } else {
        FEEDAS_PRINT_RES_ADV_INFO("pos=", "%u|%u|%u,", 
                adv->position, adv->position_step, adv->position_change_reason); 
    }
    
    FEEDAS_PRINT_RES_ADV_INFO("ocpm=", "%u,", adv->ocpm_level);

    if (FLAGS_program_idea && g_switches_on(program_idea)) {
        if (g_switches_on(program_architecture_master_base)
         && g_switches_on(arch_master_reset_prog_strategy_print_log)) {
            if (g_switches_on(prog_super_framework)) {
                FEEDAS_PRINT_RES_ADV_INFO("prog=", "%d|%d|%d|%u|%u|%d|%u|%lu,",
                        adv->is_program_idea,
                        adv->is_program_idea_req_xbox,
                        adv->is_program_idea_req_xbox_succ,
                        (adv->archi_tag << 10) + adv->program_strategy,
                        adv->archi_tag,
                        adv->is_prog_adv,
                        adv->program_strategy,
                        adv->idea_open_flag);
            } else {
                FEEDAS_PRINT_RES_ADV_INFO("prog=", "%d|%d|%d|%u|%u|%lu,",
                        adv->is_program_idea,
                        adv->is_program_idea_req_xbox,
                        adv->is_program_idea_req_xbox_succ,
                        (adv->archi_tag << 10) + adv->program_strategy,
                        adv->archi_tag,
                        adv->idea_open_flag);
            }
        } else {
            FEEDAS_PRINT_RES_ADV_INFO("prog=", "%d|%d|%d|%u,",
                    adv->is_program_idea,
                    adv->is_program_idea_req_xbox,
                    adv->is_program_idea_req_xbox_succ,
                    adv->program_strategy);
        }
        
        if (g_switches_on(add_program_notice_log)) {
            FEEDAS_PRINT_RES_ADV_INFO("proq_moni=", "%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u,",
                    adv->adrest_res_title_ele_num,
                    adv->adrest_res_pic_ele_num,
                    adv->prog_after_freq_title_num,
                    adv->prog_after_freq_pic_num,
                    adv->prog_exit_title_num,
                    adv->prog_exit_pic_num,
                    adv->prog_total_comb_num,
                    adv->prog_curr_batch_num,
                    adv->prog_exit_comb_num,
                    adv->prog_first_stage_comb_num,
                    adv->prog_sec_stage_comb_num);
        }
    }

    if (g_switches_on(ecom_prod_price_bid_ratio_log_print)) {
        FEEDAS_PRINT_RES_ADV_INFO("ecom_br=", "%f", adv->ecom_ads_price_bid_ratio);
    }
    
    if (g_switches_on(trans_to_rotation_log)) {
        notice_log.appendf("rotation=%lu|%lu|%lu|%lu ", 
            td._can_trans_to_rotation_mt_adv_num, 
            td._hit_trans_to_rotation_dict_adv_num, 
            td._trans_to_rotation_adv_num, 
            td._fail_trans_to_rotation_adv_num); 
    }

    if (g_switches_on(enable_ue_threshold_notice)) {
        const std::string& ue_threshold_srcids = PD()->global_params_conf->ue_threshold_srcids();
        if (is_src_in_config(ue_threshold_srcids, td.aspreq_data.src_id[0])) {
            notice_log.appendf("uethr_size=(%d|%d) ", td.ue_entity_threshold_map.size(), td.ue_trade_threshold_map.size());
        }
    }

    if (g_switches_on(enable_haokan_new_user_floor_strategy_notice)) {
        const std::string& haokan_new_user_srcids = PD()->global_params_conf->haokan_new_user_srcids();
        if (is_src_in_config(haokan_new_user_srcids, td.aspreq_data.src_id[0])) {
            notice_log.appendf("hknu=(%u) ", TD(q_ctx).aspreq_data.is_haokan_new_user);
        }
    }

    if (g_switches_on(notice_record_is_external_invoke)) {
        notice_log.appendf("invoke=(%s) ",td.aspreq_data.is_external_invoke);
    }

    if (g_switches_on(enable_add_q_cache_monitor)) {
        notice_log.appendf("qca_flt=(%u|%u|%u|%u|%u|%u|%u|%u) ", td.filter_cache_unit_monitor_set.size(), 
                td.filter_cache_idea_monitor_set.size(),td.proxy_resp_cache_unit_num, td.proxy_resp_cache_idea_num,
                td.filt_cache_write_unit_num, td.filt_cache_write_idea_num,
                td.show_control_cache_unit_num, td.show_control_cache_idea_num);
    }

    if (g_switches_on(process_7to5_async_process_position_dynamic)) {
        FEEDAS_PRINT_RES_ADV_INFO("async_pos=", "%d|%d|%d|%d,",
                td.aspreq_data.feed_async_rank, td.aspreq_data.feed_async_position_step,
                td.aspreq_data.feed_async_pos_min_val, td.aspreq_data.feed_async_pos_max_val); 
    }

    if (g_switches_on(notice_log_feed_gr_adv_control_info)) {
        notice_log.appendf("gr_adv_cinfo=%d|%d|%d ",
                td.aspreq_data.feed_gr_user_type, td.aspreq_data.feed_gr_highest_allow_pos, 
                td.aspreq_data.feed_gr_allow_ads_flag);
    }


    if (g_switches_on(print_imageq_to_notice)) {
        FEEDAS_PRINT_RES_ADV_INFO("imageq=", "%u|%u|%u|%u,",
            adv->dynamic_ad, adv->imageq, adv->imageq_after_calib, adv->imageq_quality);
    }

    if (g_switches_on(bes_target_tag_log)) {
        FEEDAS_PRINT_RES_ADV_INFO("bes_adv_tag=", "%u,", adv->bes_target_tag);
    }

    if (g_switches_on(ocpc_deep_print_log)) {
        FEEDAS_PRINT_RES_ADV_INFO("odeep=", "%u|%u,", adv->is_ocpc_deep, adv->deeproiq);
    }
    if (g_switches_on(enable_ocpc_deep_obid_pk)) {
        FEEDAS_PRINT_RES_ADV_INFO("dbid=", "%u|%u,", adv->is_deep_bid, adv->loser_bid);
    }
    
    if (g_switches_on(new_trade2_meg_in_notice_log)) {
        // new trade2_meg record
        FEEDAS_PRINT_RES_ADV_INFO("trade2_meg=", "%u,", adv->trade2_meg);
    } else {
        // meg_trade2 record
        FEEDAS_PRINT_RES_ADV_INFO("meg_trade2=", "%u,", adv->meg_trade2);
    }
    
    // entity_id_new record
    if (g_switches_on(enable_print_adv_entity_id_new)) {
        FEEDAS_PRINT_RES_ADV_INFO("enti_id=", "%u,", adv->entity_id_new);
    }

    if (g_switches_on(is_set_ad_cpm_ratio_notice)) {
        FEEDAS_PRINT_RES_ADV_INFO("adcpm_ratio=","%.2f,", adv->ad_cpm_ratio());
    }

    if (g_switches_on(rta_status_notice_log)) {
        FEEDAS_PRINT_RES_ADV_INFO("rta_status=", "%u,", adv->rta_status);
    }

    if (g_switches_on(enable_calc_first_price)) {
        FEEDAS_PRINT_RES_ADV_INFO("charge_method=", "%d,", adv->charge_method);
    }
    

    if (g_switches_on(enable_slideq)) {
        FEEDAS_PRINT_RES_ADV_INFO("slideq=", "%u,", adv->slideq);
    }

    if (g_switches_on(enable_vc_novelcvrq)
            || g_switches_on(enable_vc_rewardcvrq)
            || g_switches_on(enable_vc_tbcvrq)) {
        FEEDAS_PRINT_RES_ADV_INFO("vc_cvrq=", "%u, ", adv->vc_cvrq);
    }
    
    if (g_switches_on(enable_roiq_idmapping_info_to_notice)) {
        notice_log.appendf("idmp=(%lu|%lu|%lu|%lu|%lu) ", td.adv_num, td.new_adv_num, td.ideaid_mapping_adv_num, 
                td.brand_title_mapping_adv_num, td.title_mapping_adv_num);
    }

   // 打印广告队列大小
    notice_log.appendf("res="); 
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
        notice_log.appendf("(");
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& advlist = src_info.src_advlist;
        notice_log.appendf("%u,", advlist.size());
        notice_log.appendf(")");
    }
    notice_log.appendf(" ");
    
    if (g_switches_on(comp_info_from_bs_notice) && g_switches_on(enable_notice_for_strategyqa)) {
        notice_log.appendf("bs_nst=");
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
            notice_log.appendf("(");
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& advlist = src_info.src_advlist;
            for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                advt_data_t* adv = *iter;
                if (adv == NULL) {
                    continue;
                }
                bsl::string comp_info_str = "";
                for (int i = 0; i < adv->comp_info.size(); ++i) {
                    comp_info_str.appendf("%u,", adv->comp_info[i].comp_mt_id);
                }
                notice_log.appendf("%s|", comp_info_str.c_str());
            }
            notice_log.appendf(")");
        }
        notice_log.appendf(" ");
    }
    
    if (g_switches_on(multarget_weight_price)) {
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& advlist = src_info.src_advlist;
            uint32_t change_num = 0;
            for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                advt_data_t* adv = *iter;
                if(adv != NULL && adv->is_multarget_weight_score) {
                    change_num += 1;
                }
            }
            notice_log.appendf("multarget_rank_flt=(%d|%d)", change_num, advlist.size());
        }
    }
    

    if (g_switches_on(nl_add_notice_log)) {
        notice_log.appendf("nl_reason=(");

        for (int i=0; i< ADV_FILTER_COUNT; ++i) {
            notice_log.appendf("%u|", td.nl_all_adv_filter_monitor[i]);
        }
        notice_log.appendf(") ");
        notice_log.appendf("nl_remain_adv_count=%u ", td.nl_all_adv_filter_monitor[ADV_REAMIN_NUM]);
    }

#undef FEEDAS_PRINT_RES_ADV_INFO

    // 非广告队列信息请在所属模块打印
    
    notice_log.appendf("inu=%u ", td.aspreq_data.is_new_user);
    
    //zhangxiaoyi01 打印go_gd字段到notice log
    if (g_switches_on(rec_gogd)) {
        notice_log.appendf("go_gd=%u ", td.aspreq_data.go_gd);
        CDEBUG_LOG("record go_gd[%u] to notice log", td.aspreq_data.go_gd);
    }
    
    
    if (!FLAGS_use_baidu_rpc) {
        component_pendingpool_t *p_pendingpool = 
            im::remix::Environment::get_instance()->get_pendingpool();
        if (p_pendingpool != NULL) {
            notice_log.appendf("ft=%d ", p_pendingpool->get_freethread_cnt());
        }
    }
    
    notice_log.appendf("epvq_level=%d|%d ", td.aspreq_data.epvq_level, 
            (td.elastic_manager.flow_degraded_desc() ? 
            td.elastic_manager.flow_degraded_desc()->epvq_level_upper_limit() : 0));

    if (g_switches_on(adjust_bes_level) && td.aspreq_data.bes_stra.original_bes_level) {
        notice_log.appendf("original_bes_level=%u ", td.aspreq_data.bes_stra.original_bes_level);
    }
    if (FLAGS_is_besas) {
        notice_log.appendf("trans_bes_level=%u ", td.aspreq_data.bes_stra.trans_bes_level);
    }
    notice_log.appendf("bes_level=%u ", td.aspreq_data.bes_stra.bes_level);
    notice_log.appendf("spamq=%d ", td.aspreq_data.spamq_level);
    
    if (g_switches_on(replace_old_adv)) {
        notice_log.appendf("roa=%d|%d|%d|%d ", 
                td.as_entry_have_boost_adv_subject_num, td.as_end_have_boost_adv_subject_num, td.boost_adv_num, td.final_replace_old_num);
    }

    if (g_switches_on(eureka_cache_update_add_notice)) {
        notice_log.appendf("redis_info=%d|%d|%d|%d ",
                            td.eureka_cache_unit_size,
                            td.eureka_cache_idea_size,
                            td.eureka_cache_cur_pv_unit_size,
                            td.eureka_cache_cur_pv_idea_size); 
    }


    if (g_switches_on(pa_notice_add_matchtype_adtype)) {
        std::map<uint32_t, std::array<int, PA_ADTYPE_CNT>> pa_match_type_adtype_cnt;
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
            src_adv_t &src_info = src_res.src_info[src_idx];
            adv_list_t &advlist = src_info.src_advlist;
            for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                advt_data_t *adv = *iter;
                if (adv == NULL) {
                    continue;
                }
                int ad_type = adv->ad_type;
                if (!(ad_type == PA_PRODUCT_AD_TYPE
                      || ad_type == PA_CAMPAIGN_AD_TYPE
                      || ad_type == STORE_PRODUCT_AD_TYPE
                      || ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                      || ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE)) {
                    continue;
                }
                uint32_t pa_adv_trigger_type = adv->pa_adv_trigger_type;
                auto match_ad_iter = pa_match_type_adtype_cnt.find(pa_adv_trigger_type);
                if (match_ad_iter == pa_match_type_adtype_cnt.end()) {
                    std::array<int, PA_ADTYPE_CNT> tmp_array;
                    tmp_array.fill(0);
                    auto ret = pa_match_type_adtype_cnt.insert(std::make_pair(pa_adv_trigger_type, tmp_array));
                    if (!ret.second) {
                        CWARNING_LOG("insert pa_match_type_adtype_cnt failed.");
                        continue;
                    }
                    match_ad_iter = ret.first;
                }

                auto &ad_type_map = match_ad_iter->second;
                if (ad_type_map.size() < PA_ADTYPE_CNT) {
                    CFATAL_LOG("pa invalid map size[%lu].", ad_type_map.size());
                    continue;
                }
                switch (ad_type) {
                    case PA_PRODUCT_AD_TYPE:
                        ++ad_type_map[PA_PRODUCT_IDX];
                        break;
                    case PA_CAMPAIGN_AD_TYPE:
                        ++ad_type_map[PA_CAMPAIGN_IDX];
                        break;
                    case PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE:
                        if (adv->eshop_type == DIRECT_ESHOP_TYPE) {
                            ++ad_type_map[PA_ESHOP_DIRECT_IDX];
                        } else {
                            ++ad_type_map[PA_ESHOP_RE_IDX];
                        }
                        break;
                    case STORE_PRODUCT_AD_TYPE:
                        ++ad_type_map[PA_STORE_IDX];
                        break;
                    default:
                        // 暂时没有PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE
                        break;
                }
            }
        }
        notice_log.appendf("pa_ma_cnt=");
        for (const auto iter : pa_match_type_adtype_cnt) {
            notice_log.appendf("%lu|", iter.first);
            for (auto cnt : iter.second) {
                notice_log.appendf("%lu|", cnt);
            }
            notice_log.appendf("#");
        }
        notice_log.appendf(" ");
    }

    if (g_switches_on(check_looklike_crowd)) {
        notice_log.appendf("c_stat=%d", td.c_stat);
    }
    add_model_monitor(notice_log, td);
   
    return;
}

void ResponseProcessQueryCtx::add_model_monitor(bsl::string& notice_log, ThreadData& td) {
    //新加q在末尾添加
    notice_log.appendf(" qs=");
    for (int idx = 0; idx < MODULE_MONITOR_NUM; idx++){
        if (td.predictor_status.count(MODULE_MONITOR_NAME[idx]) > 0){
            notice_log.appendf("%d|",td.predictor_status[MODULE_MONITOR_NAME[idx]]);
        } else {
            notice_log.appendf("0|");
        }
    }
}

void ResponseProcessQueryCtx::record_all_modules_time(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    
    //pengding time字段，该条请求在队列等待的时间
    notice_log.appendf("pending=%ld ", q_ctx->get_pending_wait_time());
    
    // tt 字段，该条请求所有处理耗时
    notice_log.appendf("tt=%ld ", q_ctx->_all_mods_query_time.usec_elapsed());
    if (FLAGS_enable_cputime_trace) {
        notice_log.appendf("cpu=%ld|%ld ",
                td.query_cputime.load(std::memory_order_relaxed),
                td.main_search_thread_cputime);
    }

    // tm字段，每个Module的耗时
    notice_log.appendf("tm=");
#ifndef FEEDAS_RECORD_MODULE_TIME
#define FEEDAS_RECORD_MODULE_TIME(module, ctx)\
    {\
    ctx* m_ctx =\
        dynamic_cast<ctx*>(GET_MODULE_CONTEXT(q_ctx, module));\
    if (m_ctx) {\
        notice_log.appendf("%ld|", m_ctx->_mod_query_time.usec_elapsed());\
    }\
    }\
    
    // 更新模块顺序，并且设置默认占位符
    // 开始添加各Module的耗时,后续新增module不论执行顺序，一律添加到这里最后
    FEEDAS_RECORD_MODULE_TIME(ReqProcessModule, ReqProcessQueryCtx);

    notice_log.appendf("0|"); // ums offline

    if (g_switches_on(enable_uas)) {
        FEEDAS_RECORD_MODULE_TIME(UasProcessModule, UasProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    
    FEEDAS_RECORD_MODULE_TIME(UpinProcessModule, UpinProcessQueryCtx);

    notice_log.appendf("0|"); // goldengate offline

    if (FLAGS_use_user_embedding) {
        FEEDAS_RECORD_MODULE_TIME(UserEmbeddingProcessModule, UserEmbeddingProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    
    
    if (FLAGS_enable_feedproxy &&
            g_switches_on(feedproxy_switch)) {
       FEEDAS_RECORD_MODULE_TIME(FeedProxyProcessModule, FeedProxyProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }

    if (g_switches_on(use_adrest)) {
        FEEDAS_RECORD_MODULE_TIME(AdrestProcessModule, AdrestProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    
    FEEDAS_RECORD_MODULE_TIME(StrategyProcessModule, StrategyProcessQueryCtx);
    FEEDAS_RECORD_MODULE_TIME(PostProcessModule, PostProcessQueryCtx);
    FEEDAS_RECORD_MODULE_TIME(ResponseProcessModule, ResponseProcessQueryCtx);
    FEEDAS_RECORD_MODULE_TIME(UserCenterProcessModule, UserCenterProcessQueryCtx);
    if (FLAGS_enable_xboxcenter && g_switches_on(enable_xboxcenter)) {
        FEEDAS_RECORD_MODULE_TIME(XboxCenterProcessModule, XboxCenterProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }

    // lite-kaiwu place-holder
    notice_log.appendf("0|0|");
    if (g_switches_on(enable_intentservice)) {
        FEEDAS_RECORD_MODULE_TIME(IntentServiceProcessModule, IntentServiceProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    if (FLAGS_enable_litesearch_redis && g_switches_on(add_litesearch_redis_module)){
        FEEDAS_RECORD_MODULE_TIME(LiteSearchRedisProcessModule, LiteSearchRedisProcessQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    if (FLAGS_enable_feed_user_xbox_center && g_switches_on(add_user_xbox_center)){
        FEEDAS_RECORD_MODULE_TIME(FeedUserXboxCenterModule, FeedUserXboxCenterQueryCtx);
    } else {
        notice_log.appendf("0|");
    }
    notice_log.appendf("0|0|0|");

    if (g_switches_on(enable_lite_intentservice)) {
        LiteIntentServiceClientCtx* lite_intent_service_ctx = td.lite_intent_service_client.get_self_context(q_ctx);
        if (lite_intent_service_ctx) {
            notice_log.appendf("%ld|", lite_intent_service_ctx->_mod_query_time.usec_elapsed());
        } else {
            notice_log.appendf("0|");
        }
    } else {
        notice_log.appendf("0|");
    }

#undef FEEDAS_RECORD_MODULE_TIME
#endif // FEEDAS_RECORD_MODULE_TIME
    notice_log.appendf(" ");

    if (g_switches_on(tmp_cache_info_notice)) {
        // filter_cache_info 涮次缓存
        if (g_switches_on(filter_cache_info)) {
            notice_log.appendf("fci=");
            notice_log.appendf("%d|", td.filter_ori_len);
            notice_log.appendf("%d|", td.valid_filter_len);
            notice_log.appendf("%d|", td.filter_write_len);
            notice_log.appendf("%d|", td.filter_dedup_len);
            notice_log.appendf("%d|", td.filnal_filter_write_len);
            notice_log.appendf(" ");
        }
        
        // q_cache_info
        if (g_switches_on(qcache_info)) {
            notice_log.appendf("qci=");
            notice_log.appendf("%d|", td.qcache_ori_len);
            notice_log.appendf("%d|", td.valid_qcache_len);
            notice_log.appendf("%d|", td.qcache_write_len);
            notice_log.appendf("%d|", td.qcache_dedup_len);
            notice_log.appendf("%d|", td.filnal_qcache_write_len);
            notice_log.appendf(" ");
        }
    }

    if (g_switches_on(use_qcache)) {
        if (g_switches_on(deep_ad_cnt)) {
            notice_log.appendf("dci(%u|%u) ", td.deep_cache_cnt, td.deep_hit_cnt);
        }
        // hit_qcache_cnt
        notice_log.appendf("hqc(%d) ", td.hit_qcache_cnt);
        if (g_switches_on(qcache_diff_debug)) {
            // real q total
            notice_log.appendf(" rqt(%lu|%lu|%lu|%lu)", td.real_ctrq_total, td.real_roiq_total, td.real_deeproiq_total, td.real_eplayq_total);
            // cache q total
            notice_log.appendf(" cqt(%lu|%lu|%lu|%lu)", td.cache_ctrq_total, td.cache_roiq_total, td.cache_deeproiq_total, td.cache_eplayq_total);
        }
    }

    //各个阶段的耗时时间
    if (FLAGS_add_phase_time && g_switches_on(rm_ann_search) && g_switches_on(enable_notice_for_debug)) {
        notice_log.appendf("tp=");
        for (size_t i = 0; i < FLAGS_phase_count; ++i) {
            if (i == 0) {
                if (i < q_ctx->_all_phase_time.size()) {
                    notice_log.appendf("%lu", q_ctx->_all_phase_time[i]);
                } else {
                    notice_log.appendf("%lu", 0);
                }
            } else {
                if (i < q_ctx->_all_phase_time.size()) {
                    notice_log.appendf("|%lu", q_ctx->_all_phase_time[i]);
                } else {
                    notice_log.appendf("|%lu", 0);
                }
            }
        } 
    }
    return;
}

// 生成有网络交互的网络时间
void ResponseProcessQueryCtx ::record_all_netwait_time(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;

    // it字段，有网络交互的耗时

    if (g_switches_on(enable_notice_for_debug)) {

        notice_log.appendf(" it=");
#ifndef FEEDAS_RECORD_NET_TIME
#define FEEDAS_RECORD_NET_TIME(module, ctx)\
        {\
        ctx* m_ctx =\
            dynamic_cast<ctx*>(GET_MODULE_CONTEXT(q_ctx, module));\
        if (m_ctx) {\
            notice_log.appendf("%ld|", m_ctx->_wait_response_time.usec_elapsed());\
        }\
        }\

        // 更新模块顺序，并且设置默认占位符
        // 开始添加各Module的耗时,后续新增module不论执行顺序，一律添加到这里最后
        if (g_switches_on(enable_uas)) {
            FEEDAS_RECORD_NET_TIME(UasProcessModule, UasProcessQueryCtx);
        } else {
            notice_log.appendf("0|");
        }
        
        FEEDAS_RECORD_NET_TIME(UpinProcessModule, UpinProcessQueryCtx);

        notice_log.appendf("0|0|");

        if (FLAGS_use_user_embedding) {
            FEEDAS_RECORD_NET_TIME(UserEmbeddingProcessModule, UserEmbeddingProcessQueryCtx);
        } else {
            notice_log.appendf("0|");
        }

        if (FLAGS_enable_feedproxy &&
                g_switches_on(feedproxy_switch)) {
            FEEDAS_RECORD_NET_TIME(FeedProxyProcessModule, FeedProxyProcessQueryCtx);
        } else {
            notice_log.appendf("0|");
        }

        if (g_switches_on(use_adrest)) {
            FEEDAS_RECORD_NET_TIME(AdrestProcessModule, AdrestProcessQueryCtx);
        } else {
            notice_log.appendf("0|");
        }
        StrategyProcessQueryCtx * strategy_process_q_ctx =
            dynamic_cast<StrategyProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));

        if (strategy_process_q_ctx) {
            notice_log.appendf("%ld|", strategy_process_q_ctx->_predictor_wait_time.usec_elapsed());
        } else {
            notice_log.appendf("0|");
        }
        if (strategy_process_q_ctx) {
            notice_log.appendf("%ld|", strategy_process_q_ctx->_strategy_xbox_wait_time.usec_elapsed());
        } else {
            notice_log.appendf("0|");
        }
        FEEDAS_RECORD_NET_TIME(UserCenterProcessModule, UserCenterProcessQueryCtx);

        if (strategy_process_q_ctx) {
            
            notice_log.appendf("%ld|", strategy_process_q_ctx->_nnimageq_wait_time.usec_elapsed());
        } else {
            notice_log.appendf("0|");
        }

        if (g_switches_on(qa_notice_placeholder)) {
            notice_log.appendf("0|");
        }

        // lite-kaiwu place-holder
        notice_log.appendf("0|0|");
        if (g_switches_on(enable_intentservice)){
            FEEDAS_RECORD_NET_TIME(IntentServiceProcessModule, IntentServiceProcessQueryCtx);
        } else {
            notice_log.appendf("0|");
        }
        notice_log.appendf("0|");
#undef FEEDAS_RECORD_NET_TIME
#endif // FEEDAS_RECORD_NET_TIME

        notice_log.appendf("%s", TD(q_ctx).strategy_predictor->get_model_times().c_str());
        notice_log.appendf(" s_p=");
        for (size_t i = 0; i < td._strategy_phase_times.size(); ++i) {
            if (i == 0) {
                notice_log.appendf("%lu", td._strategy_phase_times[i]); 
            } else {
                notice_log.appendf("|%lu", td._strategy_phase_times[i]); 
            }
        }

        if (FLAGS_enable_new_strategy_framework && 
                td.new_strategy_framework_stats && 
                !td.new_strategy_framework_stats->phases.empty()) {
            auto& phases = td.new_strategy_framework_stats->phases;
            notice_log.appendf(" new_stra_f=");
            for (auto&& ph : phases) {
                notice_log.appendf("(%u|%u|%u|%u)",
                    ph.enable_parallel,
                    ph.ori_adv_num,
                    ph.fin_adv_num,
                    ph.latency);
            }
        }
        notice_log.appendf(" s_plg=%s", td._strategy_plugin_time.c_str());
        notice_log.appendf(" s_plg_adv=%s", td._strategy_plugin_adv_num.c_str());

        if (TD(q_ctx).usq_predictor != NULL) {
            // 打印usq phase各模型的消耗时间
            notice_log.appendf(TD(q_ctx).usq_predictor->get_model_times().c_str());
        }
    } // enable_notice_for_debug

    return;
}

void ResponseProcessModule::record_all_monitor_item(im::remix::QueryContext *q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);

//添加各个module的notice日志
#ifndef FEEDAS_RECORD_MODULE_MONITOR
#define FEEDAS_RECORD_MODULE_MONITOR(module, ctx)\
    {\
    ctx* m_ctx =\
        dynamic_cast<ctx*>(GET_MODULE_CONTEXT(q_ctx, module));\
    if (m_ctx) {\
        m_ctx->record_monitor_items(q_ctx);\
    }\
    }\

    // 开始添加各Module的notice日志,后续新增module不论执行顺序，一律添加到这里最后
    FEEDAS_RECORD_MODULE_MONITOR(ReqProcessModule, ReqProcessQueryCtx);
    FEEDAS_RECORD_MODULE_MONITOR(UpinProcessModule, UpinProcessQueryCtx);
    FEEDAS_RECORD_MODULE_MONITOR(StrategyProcessModule, StrategyProcessQueryCtx);
    FEEDAS_RECORD_MODULE_MONITOR(PostProcessModule, PostProcessQueryCtx);
    FEEDAS_RECORD_MODULE_MONITOR(ResponseProcessModule, ResponseProcessQueryCtx);

    if (g_switches_on(use_adrest)) {
        FEEDAS_RECORD_MODULE_MONITOR(AdrestProcessModule, AdrestProcessQueryCtx);
    }
    if (g_switches_on(enable_uas)) {
        FEEDAS_RECORD_MODULE_MONITOR(UasProcessModule, UasProcessQueryCtx);
    }
    
    if (FLAGS_use_user_embedding) {
        FEEDAS_RECORD_MODULE_MONITOR(UserEmbeddingProcessModule, UserEmbeddingProcessQueryCtx);
    }
    if (FLAGS_enable_feedproxy &&
            g_switches_on(feedproxy_switch)) {
        FEEDAS_RECORD_MODULE_MONITOR(FeedProxyProcessModule, FeedProxyProcessQueryCtx);
    }
    FEEDAS_RECORD_MODULE_MONITOR(UserCenterProcessModule, UserCenterProcessQueryCtx);
    if (FLAGS_enable_redis && g_switches_on(enable_redis)) {
        FEEDAS_RECORD_MODULE_MONITOR(RedisProcessModule, RedisProcessQueryCtx);
    }
    if (FLAGS_enable_xboxcenter && g_switches_on(enable_xboxcenter)) {
        FEEDAS_RECORD_MODULE_MONITOR(XboxCenterProcessModule, XboxCenterProcessQueryCtx);
    }
    if (FLAGS_enable_feed_user_xbox_center && g_switches_on(add_user_xbox_center)){
        FEEDAS_RECORD_MODULE_MONITOR(FeedUserXboxCenterModule, FeedUserXboxCenterQueryCtx);
    }

    if (g_switches_on(enable_intentservice)) {
        FEEDAS_RECORD_MODULE_MONITOR(IntentServiceProcessModule, IntentServiceProcessQueryCtx);
    }
    if (FLAGS_enable_pa_pre_process && g_switches_on(enable_pa_pre_process)) {
        FEEDAS_RECORD_MODULE_MONITOR(PaPreProcessModule, PaPreProcessQueryCtx);
    }
    if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
        FEEDAS_RECORD_MODULE_MONITOR(PaAdrestProcessModule, PaAdrestProcessQueryCtx);
    }
    if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
        FEEDAS_RECORD_MODULE_MONITOR(PaBdrpProcessModule, PaBdrpProcessQueryCtx);
    }
    if (FLAGS_enable_request_pat && g_switches_on(enable_request_pat)) {
        FEEDAS_RECORD_MODULE_MONITOR(PatProcessModule, PatProcessQueryCtx);
    }

#undef FEEDAS_RECORD_MODULE_MONITOR
#endif // FEEDAS_RECORD_MODULE_MONITOR

}

void ResponseProcessModule::record_all_notice_log(im::remix::QueryContext *q_ctx) {
    CHECK_NULL_VOID(q_ctx);

//添加各个module的notice日志
#ifndef FEEDAS_RECORD_MODULE_NOTICE
#define FEEDAS_RECORD_MODULE_NOTICE(module, ctx)\
    {\
    ctx* m_ctx =\
        dynamic_cast<ctx*>(GET_MODULE_CONTEXT(q_ctx, module));\
    if (m_ctx) {\
        m_ctx->record_notice_log(q_ctx);\
    }\
    }\
    
    // 开始添加各Module的notice日志,后续新增module不论执行顺序，一律添加到这里最后
    FEEDAS_RECORD_MODULE_NOTICE(ReqProcessModule, ReqProcessQueryCtx);

    if (g_switches_on(enable_uas)) {
        FEEDAS_RECORD_MODULE_NOTICE(UasProcessModule, UasProcessQueryCtx);
    }
    
    FEEDAS_RECORD_MODULE_NOTICE(UpinProcessModule, UpinProcessQueryCtx);

    if (g_switches_on(enable_rtaserver)) {
        FEEDAS_RECORD_MODULE_NOTICE(RtaserverProcessModule, RtaserverProcessQueryCtx);
    }

    if (FLAGS_enable_feedproxy &&
            g_switches_on(feedproxy_switch)) {
        FEEDAS_RECORD_MODULE_NOTICE(FeedProxyProcessModule, FeedProxyProcessQueryCtx);
    }
    
    if (g_switches_on(use_adrest)) {
        FEEDAS_RECORD_MODULE_NOTICE(AdrestProcessModule, AdrestProcessQueryCtx);
    }

    FEEDAS_RECORD_MODULE_NOTICE(StrategyProcessModule, StrategyProcessQueryCtx);
    FEEDAS_RECORD_MODULE_NOTICE(PostProcessModule, PostProcessQueryCtx);
    FEEDAS_RECORD_MODULE_NOTICE(ResponseProcessModule, ResponseProcessQueryCtx);
    FEEDAS_RECORD_MODULE_NOTICE(UserCenterProcessModule, UserCenterProcessQueryCtx);
    if (FLAGS_enable_redis && g_switches_on(enable_redis)) {
        FEEDAS_RECORD_MODULE_NOTICE(RedisProcessModule, RedisProcessQueryCtx);
    }

    ThreadData& td = TD(q_ctx);
    if (g_switches_on(add_terminal_task)
            || (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id())) {
        td.elastic_manager.record_notice_log(&td.notice_log_buffer);
    }

    if (g_switches_on(enable_besas_flow_control)) {
        td.flow_control_manager.record_notice_log(&td.notice_log_buffer);
    }

    if (g_switches_on(enable_lite_intentservice)) {
        LiteIntentServiceClientCtx* lite_intent_service_ctx = td.lite_intent_service_client.get_self_context(q_ctx);
        lite_intent_service_ctx->record_notice_log(q_ctx);
    }
    if (FLAGS_enable_xboxcenter && g_switches_on(enable_xboxcenter)) {
        FEEDAS_RECORD_MODULE_NOTICE(XboxCenterProcessModule, XboxCenterProcessQueryCtx);
    }
    if (FLAGS_enable_feed_user_xbox_center && g_switches_on(add_user_xbox_center)){
        FEEDAS_RECORD_MODULE_NOTICE(FeedUserXboxCenterModule, FeedUserXboxCenterQueryCtx);
    }

    if (g_switches_on(enable_intentservice)){
        FEEDAS_RECORD_MODULE_NOTICE(IntentServiceProcessModule, IntentServiceProcessQueryCtx);
    }
    if (FLAGS_enable_litesearch_redis && g_switches_on(add_litesearch_redis_module)){
        FEEDAS_RECORD_MODULE_NOTICE(LiteSearchRedisProcessModule, LiteSearchRedisProcessQueryCtx);
    }
    if (g_switches_on(get_union_id)) {
        FEEDAS_RECORD_MODULE_NOTICE(UnionidProcessModule, UnionidProcessQueryCtx);
    }
    if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
        FEEDAS_RECORD_MODULE_NOTICE(PaAdrestProcessModule, PaAdrestProcessQueryCtx);
    }
    if (FLAGS_enable_redis_cluster && 
        (g_switches_on(enable_redis_cluster) || g_switches_on(enable_redis_cluster_async))) {
        FEEDAS_RECORD_MODULE_NOTICE(RedisClusterProcessModule, RedisClusterProcessQueryCtx);
    }
    if (FLAGS_enable_request_pat && g_switches_on(enable_request_pat)) {
        FEEDAS_RECORD_MODULE_NOTICE(PatProcessModule, PatProcessQueryCtx);
    }
    if (g_switches_on(enable_nearline_module)) {
        FEEDAS_RECORD_MODULE_NOTICE(NearLineProcessModule, NearLineProcessQueryCtx);
    }

#undef FEEDAS_RECORD_MODULE_NOTICE
#endif // FEEDAS_RECORD_MODULE_NOTICE

}

int ResponseProcessModule::write_notice_log(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);

    record_all_notice_log(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;

    if (g_switches_on(func_time_pblog) || g_switches_on(func_time_pblog_new)) {
        notice_log.appendf("func=%s", get_func_time_log(q_ctx).c_str());
    }
    notice_log.appendf("as_alloc=%ld ", TD(q_ctx).mempool->get_alloc_tm());
    if (g_switches_on(add_data_monitor)) {
        notice_log.appendf("res_l=%u ", td._response_len);
    }
    notice_log.appendf("remix_alloc=%ld ", q_ctx->get_mem_alloc_total_time());
    if (FLAGS_advpool_to_objectpool) {
        notice_log.appendf("advpool_size=%u ", td.adv_pool.object_pool_size());
    }
    if (g_switches_on(fix_qimao_cache)) {
        ls_cache_info& cache_info = td._ls_cache_info;
        if (cache_info.cache_priority == FIRST_PRIORITY || cache_info.cache_priority == BES_CACHE_PRIORITY
) {
            notice_log.appendf("write_redis_status=%u ", cache_info.write_redis_status); 
            notice_log.appendf("write_tu_group=%s ", cache_info.tu_group.c_str()); 
            notice_log.appendf("ori_adv_num=%u ", cache_info.ori_adv_num); 
            notice_log.appendf("cache_count=%u ", cache_info.cache_count); 
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)
                    && cache_info.cache_product != 0) {
                notice_log.appendf("prod_cache_cnt=(%u,%u,%u) ", 
                        cache_info.product_cache_count[CACHE_PRODUCT_BES_OR_FEED],
                        cache_info.product_cache_count[CACHE_PRODUCT_PA],
                        cache_info.product_cache_count[CACHE_PRODUCT_PA_COMMON]
                        ); 

            }
        }
    }

    if (!FLAGS_new_nl_platform && FLAGS_nl_post_processing && g_switches_on(nl_post_processing)) {
        notice_log.appendf("nlp_advs=%u ", td.nl_write_2_redis_count);
        notice_log.appendf("pvcmc=%d ", td.has_write_pv_com_cache);
    }
    notice_log.appendf("rfs=%s ", td.aspreq_data.refresh_state);

    // video_funnel_info 日志，最后带一个空格
    notice_log.append(td.video_funnel_info_notice_str);

    if ((g_switches_on(zhongcao_article_tag) || g_switches_on(enable_zc_adv_nid)) && cur_ctx->zhongcao_ad_cnt > 0) {
        notice_log.appendf("zc_cnt=(%u|%u|%u)",
                cur_ctx->zhongcao_ad_cnt,
                cur_ctx->zhongcao_unitid_in_cnt,
                cur_ctx->zhongcao_nid_valid_cnt);
    }
    
    if (FLAGS_new_nl_platform || FLAGS_nl_post_processing) {
        bsl::string log;
        td._write_handler->get_status_info(log);
        notice_log.appendf("nl_st=%s ", log.c_str());
    }

    notice_log.appendf("u_active=%s ", td.aspreq_data.user_activity_level.c_str());

    if (g_switches_on(record_crowd_info)) {
        notice_log.appendf("crowd_idx=");
        for (auto idx : td.record_crowd_index_set) {
            notice_log.appendf("%lu_", idx);
        }
        notice_log.appendf(" ");
    }
    
    // q_cache_info
    if (g_switches_on(qcache_info)) {
        notice_log.appendf("qci(");
        notice_log.appendf("%d|", td.qcache_ori_len);
        notice_log.appendf("%d|", td.valid_qcache_len);
        notice_log.appendf("%d|", td.qcache_write_len);
        notice_log.appendf("%d|", td.qcache_dedup_len);
        notice_log.appendf("%d|", td.filnal_qcache_write_len);
        notice_log.appendf(") ");
    }

    if (td.pcache_info.update_predictor_cache_redis) {
        notice_log.appendf("hit_pcache=%d ", (int)TD(q_ctx).pcache_info.is_hit_predictor_cache);
        notice_log.appendf("pcache_len=%d ", td.pcache_info.predictor_cache_len);
        if (td.pcache_info.predictor_cache_total_adv_num != 0) {
            notice_log.appendf("pcache_adv_len_avg=%d ",
                    int(td.pcache_info.predictor_cache_len / td.pcache_info.predictor_cache_total_adv_num));
        }
    }

    if (td.hit_tu_level) {
        notice_log.appendf("rres=");
        for (auto i = 0; i < cur_ctx->_write_res_num.size(); i++) {
            if (i != cur_ctx->_write_res_num.size() - 1) {
                notice_log.appendf("%u|", cur_ctx->_write_res_num[i]);
                continue;
            }
            notice_log.appendf("%u", cur_ctx->_write_res_num[i]);
        }
        notice_log.appendf(" ");
    }

    // post_process 在打包asp_log后, 这部分落点离线是不可见的，此时落日志仅在notice中做排查用
    if (g_switches_on(buy_sell_asp_log_v8)) {
        if (g_switches_on(buy_sell_notice_log)) {
            std::string temp;
            uint32_t reply_size = td.iaa_buy_redis.get_response()->reply_size();
            if (reply_size > 0) {
                get_redis_reply_text(td.iaa_buy_redis.get_response()->reply(0), temp);
            }

            base::string_appendf(&td.iaa_buy_redis_write_info, "%u|%u|%u|%u|%s|", 
                    td.iaa_buy_redis.redis_recv_stat, // 是否join
                    td.iaa_buy_redis.get_cntl()->Failed(), // 请求是否成功
                    td.iaa_buy_redis.redis_response_value, // redis返回值
                    reply_size, // redis实际返回数量
                    temp.c_str() // redis第一个返回值
                );

            bsl::string& notice_log = td.notice_log_buffer;
            notice_log.appendf("buy_sell=(%s %s) ", 
                        td.iaa_buy_redis_read_info.c_str(),
                        td.iaa_buy_redis_write_info.c_str());
        }
    }
    

    ul_writelog(UL_LOG_NOTICE, "%s", td.notice_log_buffer.c_str());
    return 0;
}

void ResponseProcessModule::write_index_log(im::remix::QueryContext *q_ctx)
{
    if (!g_switches_on(write_index_log)) {
        return;
    }

    write_strategy_log(q_ctx);

    write_system_index_log(q_ctx);

    write_price_index_log(q_ctx);

    ThreadData& td = TD(q_ctx);
    std::list< std::pair<std::string, std::string> >::iterator item;
    std::string slog ="";

    for (item = td.index_log_buffer.begin(); item != td.index_log_buffer.end(); ++item) {

        std::pair<std::string, std::string> sPair = *item;
        std::string sKey = std::string("\"") + sPair.first + std::string("\"");
        std::string sVal = std::string("\"") + sPair.second + std::string("\"");
        if (0 == slog.size()){
           slog = sKey + std::string(":") + sVal;
        }else{
           slog += std::string(",") + sKey + std::string(":") + sVal;
        }
    }

    slog = std::string("{") + slog + std::string("}");
    CWARNING_LOG("index_log[%s]", slog.c_str());
}


uint32_t ResponseProcessModule::get_func_time_index_id(
        std::map<std::string, uint32_t>& translate, std::string& index_name)
{
    uint32_t result = 0;
    std::map<std::string, uint32_t>::iterator item;

    item = translate.find(index_name);
    if (item != translate.end()) {
        result = item->second;
        CDEBUG_LOG("get_func_time_index_id: name[%s],id[%d]", index_name.c_str(), result);
    }

    return result;
}


std::map<std::string, uint32_t> ResponseProcessModule::ini_translate() {

    std::map<std::string, uint32_t> funcTranslate;
    for (int i = 0; i < PD()->_funcTranslateConf->translate_infos_size(); i++) {

        std::string name = PD()->_funcTranslateConf->translate_infos(i).name().c_str();
        uint32_t id = PD()->_funcTranslateConf->translate_infos(i).id();

        std::map<std::string, uint32_t>::iterator item;
        item = funcTranslate.find(name);
        if (item == funcTranslate.end()) {
            funcTranslate.insert(std::pair<std::string, uint32_t>(name, id));
            CDEBUG_LOG("FuncIndexName: name[%s],id[%d]", name.c_str(), id);
        }
    }

    return funcTranslate;
}

std::string ResponseProcessModule::get_func_time_log(im::remix::QueryContext *q_ctx)
{
    std::string slog = "";
    ThreadData& td = TD(q_ctx);
    std::map<std::string, uint32_t> otranslate =  ini_translate();

    if (g_switches_on(func_time_pblog_new)) {
        FuncTimeTrackerMap::const_iterator it;
        for (it = td._func_time_tracker._track_map.begin();
            it != td._func_time_tracker._track_map.end(); ++it) {
            std::pair<std::string, track_t> func_time_item = *it;
            uint32_t id = get_func_time_index_id(otranslate, func_time_item.first);
            if (0 == id){
                CDEBUG_LOG("func_time_index not in translate file: index_name [%s]. ",
                        func_time_item.first.c_str());
                continue;
            }

            std::stringstream id_buff;
            id_buff << id;
            std::string sKey = std::string("\"") + id_buff.str() + std::string("\"");

            std::stringstream val_buff;
            val_buff << func_time_item.second.total_time;
            std::string sVal = std::string("\"") + val_buff.str() + std::string("\"");

            if (0 == slog.size()){
               slog = sKey + std::string(":") + sVal;
            }else{
               slog += std::string(",") + sKey + std::string(":") + sVal;
            }
        }
    } else {
        std::map<std::string, long long>::iterator item;
        for (item = td.func_time_log_buffer.begin();
            item != td.func_time_log_buffer.end(); ++item) {

            std::pair<std::string, long long> sPair = *item;
            uint32_t id = get_func_time_index_id(otranslate, sPair.first);
            if (0 == id){
                CDEBUG_LOG("func_time_index not in translate file: index_name [%s]. ",
                        sPair.first.c_str());
                continue;
            }

            std::stringstream id_buff;
            id_buff << id;
            std::string sKey = std::string("\"") + id_buff.str() + std::string("\"");

            std::stringstream val_buff;
            val_buff << sPair.second;
            std::string sVal = std::string("\"") + val_buff.str() + std::string("\"");

            if (0 == slog.size()){
               slog = sKey + std::string(":") + sVal;
            }else{
               slog += std::string(",") + sKey + std::string(":") + sVal;
            }
        }

    }

    if (slog.empty()) {
        return slog;
    }

    slog = std::string("{") + slog + std::string("}");
    return slog;
}

void ResponseProcessModule::write_strategy_log(im::remix::QueryContext *q_ctx)
{
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    for (int srategy_index = 1; srategy_index < ADV_FILTER_COUNT; ++srategy_index) {
        int count = 0;
        for (int match_type = 0; match_type < BS_ADV_COUNT; ++match_type) {
            count += td.adv_filter_monitor[match_type][srategy_index];
        }

        std::stringstream index_name;
        index_name << "srategy_index_" << srategy_index;
        INDEX_LOG(td, index_name.str(), count);
    }
}

void ResponseProcessModule::write_price_index_log(im::remix::QueryContext *q_ctx)
{
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    uint32_t price_sum = 0;
    uint32_t price_average = 0;
    uint32_t adv_no = 0;
    uint32_t price_err_no = 0;

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            advt_data_t *adv_data =  *it;
            if (!adv_data) {
               continue; 
            }
            price_sum = price_sum + adv_data->price;
            ++adv_no;
            if (0 == adv_data->price){
                 ++price_err_no;
            }
        }
    }

    if (0 < adv_no){
        price_average = price_sum / adv_no;
    }

    INDEX_LOG(td, g_index_name(response_price), price_average);
    INDEX_LOG(td, g_index_name(response_price_err_no), price_err_no);
}

void ResponseProcessModule::write_system_index_log(im::remix::QueryContext *q_ctx)
{
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    time_t now_time;
    time(&now_time);
    std::stringstream search_id;
    search_id << td.aspreq_data.search_id << now_time;
    INDEX_LOG(td, g_index_name(search_id), search_id.str());
    INDEX_LOG(td, g_index_name(src_id), td.aspreq_data.src_id[0]);
}


im::remix::remix_ret_t ResponseProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::response_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for response_process");

    return im::remix::REMIX_GO_ON;
}

char BES_PHONE_LOC_DICT[] = "bes_phone_loc_dict";
int ResponseProcessModule::set_bes_phone_loc_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_bes_phone_loc_log)) {
        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }
        // 合并好的手机归属地信号落视图
        std::string bes_phone_loc;
        base::string_appendf(&bes_phone_loc, "%u||%u||%u", td.merged_phone_loc_pid, td.merged_phone_loc_cid, td.merged_phone_loc_source);
        
        gs_session_extend->set_uiurl_subinfo_list(bes_phone_loc.c_str());
        CDEBUG_LOG("bes_phone_loc set asplog: [%s]", bes_phone_loc.c_str());
    }
    return 0;
}

int ResponseProcessModule::set_default_feedprofile(
        b2log::ImResField& im_res_print) {
    try {
        b2log::FeedProfile* feed_profile = im_res_print.mutable_feedprofile();
        if (feed_profile == NULL) {
            CWARNING_LOG( "feed_profile is null");
            return -1;
        }
        feed_profile->set_total_profile("-");
        feed_profile->set_fid_profile("-");
        feed_profile->set_ideaid_profile("-");
        feed_profile->set_mtid_profile("-");
        feed_profile->set_cmatch_profile("-");
        feed_profile->set_rank_profile("-");
        feed_profile->set_cmatch_rank_profile("-");
        feed_profile->set_title_profile("-");
        feed_profile->set_word_profile("-");
        feed_profile->set_category_profile("-");
        feed_profile->set_tag_profile("-");
        feed_profile->set_site_profile("-");
        feed_profile->set_plsa_profile("-");
        CDEBUG_LOG("set_default_feedprofile succeed. total[%s] fid[%s] "
               "ideaid[%s] mtid[%s] cmatch[%s] rank[%s] cmatch_rank[%s] title[%s] word[%s] "
               "category[%s] tag[%s] site[%s] plsa[%s]",
               feed_profile->total_profile().c_str(),
               feed_profile->fid_profile().c_str(),
               feed_profile->ideaid_profile().c_str(),
               feed_profile->mtid_profile().c_str(),
               feed_profile->cmatch_profile().c_str(),
               feed_profile->rank_profile().c_str(),
               feed_profile->cmatch_rank_profile().c_str(),
               feed_profile->title_profile().c_str(),
               feed_profile->word_profile().c_str(),
               feed_profile->category_profile().c_str(),
               feed_profile->tag_profile().c_str(),
               feed_profile->site_profile().c_str(),
               feed_profile->plsa_profile().c_str()
               );
    } catch (...) {
        CWARNING_LOG("set_default_feedprofile failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_profile_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        b2log::FeedProfile* asplog_info = im_res_print.mutable_feedprofile();
        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.feedprofile is null");
            return -1;
        }

        FeedUserXboxCenterQueryCtx* bex_xbox_ctx =
            dynamic_cast<FeedUserXboxCenterQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, FeedUserXboxCenterModule));
        if (bex_xbox_ctx == NULL) {
            CWARNING_LOG("FeedUserXboxCenterQueryCtx is null");
            return -1;
        }
        {
            asplog_info->set_bes_total_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("total"), "-"));
            asplog_info->set_bes_cmatch_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("cmatch"), "-"));
            asplog_info->set_bes_mtid_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("mt"), "-"));
            asplog_info->set_bes_tu_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("tu"), "-"));
            asplog_info->set_bes_media_id_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("media_id"), "-"));
            asplog_info->set_bes_media_category_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("media_category"), "-"));
            asplog_info->set_bes_cn_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("cn"), "-"));

            if (g_switches_on(enable_bes_ideaid_and_title_profile_shitu)) {
                asplog_info->set_bes_ideaid_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("ideaid"), "-"));
                asplog_info->set_bes_title_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("title"), "-"));
                CDEBUG_LOG("set_bes_profile_asplog succeed. total[%s] "
                   "cmatch[%s] mtid[%s] tu[%s] media_id[%s] media_category[%s] cn[%s] ideaid[%s] title[%s]",
                   asplog_info->bes_total_profile().c_str(),
                   asplog_info->bes_cmatch_profile().c_str(),
                   asplog_info->bes_mtid_profile().c_str(),
                   asplog_info->bes_tu_profile().c_str(),
                   asplog_info->bes_media_id_profile().c_str(),
                   asplog_info->bes_media_category_profile().c_str(),
                   asplog_info->bes_cn_profile().c_str(),
                   asplog_info->bes_ideaid_profile().c_str(),
                   asplog_info->bes_title_profile().c_str()
                   );
            } else {
                CDEBUG_LOG("set_bes_profile_asplog succeed. total[%s] "
                   "cmatch[%s] mtid[%s] tu[%s] media_id[%s] media_category[%s] cn[%s]",
                   asplog_info->bes_total_profile().c_str(),
                   asplog_info->bes_cmatch_profile().c_str(),
                   asplog_info->bes_mtid_profile().c_str(),
                   asplog_info->bes_tu_profile().c_str(),
                   asplog_info->bes_media_id_profile().c_str(),
                   asplog_info->bes_media_category_profile().c_str(),
                   asplog_info->bes_cn_profile().c_str());
            }
        }
    } catch (...) {
        CWARNING_LOG("set_bes_profile_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_conv_clk_profile_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print){
 
    try {     
        b2log::FeedConvProfileOnemonth* profile_log_info =
            im_res_print.mutable_feed_conv_profile_onemonth();
        if (profile_log_info == NULL) {
            CWARNING_LOG("im_res_print.feed_conv_profile_onemonth is null");
            return -1;
        }
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;

        if (BES_CLK_CONV_MTID_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){
            profile_log_info->set_mtid_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_MTID_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_mtid_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_mtid_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_CMATCH_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){        
            profile_log_info->set_cmatch_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_CMATCH_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_cmatch_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_cmatch_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_IDEAID_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){
            profile_log_info->set_atid_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_IDEAID_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_atid_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_ideaid_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_CN_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                        
            profile_log_info->set_brand_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_CN_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_brand_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_cn_profile_day30_shitu:[-]");    
        }

        if (BES_CLK_CONV_TRANSTYPE_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){    
            profile_log_info->set_transtype_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_TRANSTYPE_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_transtype_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_transtype_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_TOTAL_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){            
            profile_log_info->set_mining_type_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_TOTAL_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_mining_type_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_total_profile_day30_shitu:[-]");  
        }

        if (BES_CLK_CONV_MEDIACATEGORY_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                    
            profile_log_info->set_wnettype_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_MEDIACATEGORY_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_wnettype_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_mediacategory_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_TITLE_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                            
            profile_log_info->set_title_term_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_TITLE_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_title_term_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_title_profile_day30_shitu:[-]");     
        }

        if (BES_CLK_CONV_USERID_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                  
            profile_log_info->set_userid_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_USERID_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_userid_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_userid_profile_day30_shitu:[-]");
        }
        
        if (BES_CLK_CONV_APPSID_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                          
            profile_log_info->set_unitid_cvt_profile_onemonth(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_APPSID_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_unitid_cvt_profile_onemonth("-");
            CDEBUG_LOG("set_bes_clk_conv_appsid_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_MEGTRADE_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                                  
            profile_log_info->set_bes_clk_conv_megtrade_profile_day30(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_MEGTRADE_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_bes_clk_conv_megtrade_profile_day30("-");
            CDEBUG_LOG("set_bes_clk_conv_megtrade_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_TU_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                                          
            profile_log_info->set_bes_clk_conv_tu_profile_day30(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_TU_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_bes_clk_conv_tu_profile_day30("-");
            CDEBUG_LOG("set_bes_clk_conv_tu_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_MEDIAID_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                                                  
            profile_log_info->set_bes_clk_conv_mediaid_profile_day30(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_MEDIAID_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_bes_clk_conv_mediaid_profile_day30("-");
            CDEBUG_LOG("set_bes_clk_conv_mediaid_profile_day30_shitu:[-]");
        }

        if (BES_CLK_CONV_SUBJECT_PROFILE_DAY30 < td.bes_clk_conv_profile_day30_results.size()){                                                                           profile_log_info->set_bes_clk_conv_subject_profile_day30(STR_DEFAULT(
                td.bes_clk_conv_profile_day30_results[BES_CLK_CONV_SUBJECT_PROFILE_DAY30].c_str(), "-"));
        }
        else {
            profile_log_info->set_bes_clk_conv_subject_profile_day30("-");
            CDEBUG_LOG("set_bes_clk_conv_subject_profile_day30_shitu:[-]");
        }

        CDEBUG_LOG("set_bes_conv_clk_profile_day30_asplog succeed. "
           "mtid[%s] cmatch[%s] ideaid[%s] cn[%s] transtype[%s] "
           "total[%s] mediacategory[%s] title[%s] userid[%s] appsid[%s] "
           "megtrade[%s] tu[%s] mediaid[%s] subject[%s]",
           profile_log_info->mtid_cvt_profile_onemonth().c_str(),
           profile_log_info->cmatch_cvt_profile_onemonth().c_str(),
           profile_log_info->atid_cvt_profile_onemonth().c_str(),
           profile_log_info->brand_cvt_profile_onemonth().c_str(),
           profile_log_info->transtype_cvt_profile_onemonth().c_str(),
           profile_log_info->mining_type_cvt_profile_onemonth().c_str(),
           profile_log_info->wnettype_cvt_profile_onemonth().c_str(),
           profile_log_info->title_term_cvt_profile_onemonth().c_str(),
           profile_log_info->userid_cvt_profile_onemonth().c_str(),
           profile_log_info->unitid_cvt_profile_onemonth().c_str(),
           profile_log_info->bes_clk_conv_megtrade_profile_day30().c_str(),
           profile_log_info->bes_clk_conv_tu_profile_day30().c_str(),
           profile_log_info->bes_clk_conv_mediaid_profile_day30().c_str(),
           profile_log_info->bes_clk_conv_subject_profile_day30().c_str());
    } catch (...){
        CWARNING_LOG("set_bes_conv_clk_profile_day30_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_shoubai_mt_profile_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    return 0;
}

int ResponseProcessModule::set_long_term_fea(
    im::remix::QueryContext* q_ctx, b2log::ImResField& im_res_print) {
    b2log::LongTermFea* long_term_fea = im_res_print.mutable_long_term_fea();
    if (long_term_fea == NULL) {
        CWARNING_LOG("long_term_fea is NULL");
        return -1;
    }
    UpinProcessQueryCtx* upin_ctx
        = dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (upin_ctx) {
        long_term_fea->set_long_term_fea_search(upin_ctx->get_long_term_fea_search().c_str());
        long_term_fea->set_long_term_fea_browse(upin_ctx->get_long_term_fea_browse().c_str());
        long_term_fea->set_long_term_fea_ad(upin_ctx->get_long_term_fea_ad().c_str());
        CDEBUG_LOG("ResponseProcessModule::set_long_term_fea_search=%s",
            upin_ctx->get_long_term_fea_search().c_str());
        CDEBUG_LOG("ResponseProcessModule::set_long_term_fea_browse=%s",
            upin_ctx->get_long_term_fea_browse().c_str());
        CDEBUG_LOG("ResponseProcessModule::set_long_term_fea_ad=%s",
            upin_ctx->get_long_term_fea_ad().c_str());
    }
    return 0;
}

int ResponseProcessModule::set_posterior_floats_to_asp(
    im::remix::QueryContext* q_ctx,
    advt_data_t& adv_data,
    b2log::ImAdResField& im_res_print) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return -1;
    }
    try {
        b2log::PosteriorInfo* posterior_info =
            im_res_print.mutable_posterior_info();

        if (posterior_info == NULL) {
            CWARNING_LOG("im_res_print.PosteriorInfo is null");
            return -1;
        }
        posterior_info->set_slot_miss_to_int(adv_data.slot_miss_to_int);
        posterior_info->set_xbox_miss_ratio(adv_data.xbox_miss_ratio);
        for (int i = 0; i < adv_data.slot_cvm_info_list.size(); ++i) {
            // i 从0-4 分别与观星中配置的5个slot顺序对应;
            switch (i)
            {
                case 0 :
                    posterior_info->set_slot1_show(adv_data.slot_cvm_info_list[i].show);
                    posterior_info->set_slot1_click(adv_data.slot_cvm_info_list[i].click);
                    break;
                case 1 :
                    posterior_info->set_slot2_show(adv_data.slot_cvm_info_list[i].show);
                    posterior_info->set_slot2_click(adv_data.slot_cvm_info_list[i].click);
                    break;
                case 2 :
                    posterior_info->set_slot3_show(adv_data.slot_cvm_info_list[i].show);
                    posterior_info->set_slot3_click(adv_data.slot_cvm_info_list[i].click);
                    break;
                case 3 :
                    posterior_info->set_slot4_show(adv_data.slot_cvm_info_list[i].show);
                    posterior_info->set_slot4_click(adv_data.slot_cvm_info_list[i].click);
                    break;
                case 4 :
                    posterior_info->set_slot5_show(adv_data.slot_cvm_info_list[i].show);
                    posterior_info->set_slot5_click(adv_data.slot_cvm_info_list[i].click);
                    break;
            }
        }
        CDEBUG_LOG("set posterior_floats to asplog success. " \
                         "slot_miss_to_int:[%d];xbox_miss_ratio:[%f];" \
                         "slot1_cvm:[%f:%f];slot2_cvm:[%f:%f];slot3_cvm:[%f:%f];" \
                         "slot4_cvm:[%f:%f];slot5_cvm:[%f:%f]", 
                         posterior_info->slot_miss_to_int(), posterior_info->xbox_miss_ratio(),
                         posterior_info->slot1_show(), posterior_info->slot1_click(), 
                         posterior_info->slot2_show(), posterior_info->slot2_click(), 
                         posterior_info->slot3_show(), posterior_info->slot3_click(), 
                         posterior_info->slot4_show(), posterior_info->slot4_click(), 
                         posterior_info->slot5_show(), posterior_info->slot5_click());
    } catch (...) {
        CWARNING_LOG("set posterior_floats to asplog failed");
        return -1;
    }
    return 0;
}


int ResponseProcessModule::set_xiutan_to_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    try {
        b2log::XiutanAppInfo* asplog_info =
            im_res_print.mutable_xiutan_app_info();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.XiutanAppInfo is null");
            return -1;
        }
        im_res_print.set_new_xiutan_app_name(STR_DEFAULT(TD(q_ctx).xiutan_app_name.c_str(), "-"));
        im_res_print.set_new_xiutan_app_trade(STR_DEFAULT(TD(q_ctx).xiutan_app_trade.c_str(), "-"));
        asplog_info->set_xiutan_app_name(STR_DEFAULT(TD(q_ctx).xiutan_app_name.c_str(), "-"));
        asplog_info->set_xiutan_app_trade(STR_DEFAULT(TD(q_ctx).xiutan_app_trade.c_str(), "-"));
        CDEBUG_LOG("set xiutan to asplog success: xiutan_app_name[%s], xiutan_app_trade[%s]", asplog_info->xiutan_app_name().c_str(), asplog_info->xiutan_app_trade().c_str());
    } catch (...) {
        CWARNING_LOG("set xiutan to asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_acg_credit_score_to_asplog(im::remix::QueryContext* q_ctx, 
    b2log::ImResField& im_res_print) {
    try {
        b2log::AcgCreditScore* acg_score_info = im_res_print.mutable_acg_credit_score();

        if (acg_score_info == NULL) {
            CWARNING_LOG("im_res_print.AcgCreditScore is null");
            return -1;
        }
        
        ThreadData& td = TD(q_ctx);

        acg_score_info->set_acg_person_credit(td.acg_person_credit);
        acg_score_info->set_acg_job_stable(td.acg_job_stable);
        acg_score_info->set_acg_high_consumer(td.acg_high_consumer);
        acg_score_info->set_acg_bx_score_13(td.acg_bx_score_13);
        acg_score_info->set_acg_bx_score_10(td.acg_bx_score_10);
        acg_score_info->set_acg_wx_model_694(td.acg_wx_model_694);
        acg_score_info->set_acg_newuser(td.acg_newuser);
        acg_score_info->set_acg_za_fraud(td.acg_za_fraud);
        acg_score_info->set_acg_jiexin_score(td.acg_jiexin_score);

        CDEBUG_LOG("im_res_print set acg_credit_score");

    } catch (...) {
        CDEBUG_LOG("set_acg_credit_score_to_asplog failed");
        return -1;
    }

    return 0;
}

int ResponseProcessModule::set_acg_v2_credit_score_to_asplog(im::remix::QueryContext* q_ctx, 
    b2log::ImResField& im_res_print) {
    try {
        b2log::AcgCreditScoreV2* acg_score_v2_info = im_res_print.mutable_acg_credit_score_v2();
        if (acg_score_v2_info == NULL) {
            CWARNING_LOG("im_res_print.AcgCreditScoreV2 is null");
            return -1;
        }
        
        UpinProcessQueryCtx* upin_ctx =
                dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        if (upin_ctx == NULL) {
            CWARNING_LOG("UpinProcessQueryCtx is null");
            return -1;
        }

        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

        acg_score_v2_info->set_acg_v2_baixin_r0(wise_dt_attr_info.acg_v2_baixin_r0);
        acg_score_v2_info->set_acg_v2_baixin_r1(wise_dt_attr_info.acg_v2_baixin_r1);
        acg_score_v2_info->set_acg_v2_an_fraudv1_r0(wise_dt_attr_info.acg_v2_an_fraudv1_r0);
        acg_score_v2_info->set_acg_v2_an_fraudv1_r1(wise_dt_attr_info.acg_v2_an_fraudv1_r1);
        acg_score_v2_info->set_acg_v2_an_fraudv2_r0(wise_dt_attr_info.acg_v2_an_fraudv2_r0);
        acg_score_v2_info->set_acg_v2_an_fraudv2_r1(wise_dt_attr_info.acg_v2_an_fraudv2_r1);
        acg_score_v2_info->set_acg_v2_an_fraudv2_r2(wise_dt_attr_info.acg_v2_an_fraudv2_r2);
        acg_score_v2_info->set_acg_v2_jiexin_score(wise_dt_attr_info.acg_v2_jiexin_score);
        acg_score_v2_info->set_acg_v2_paipaidai_score(wise_dt_attr_info.acg_v2_paipaidai_score);
        acg_score_v2_info->set_acg_v2_wx_score(wise_dt_attr_info.acg_v2_wx_score);
        acg_score_v2_info->set_acg_v2_za_score(wise_dt_attr_info.acg_v2_za_score);
        acg_score_v2_info->set_acg_v2_person_credit(wise_dt_attr_info.acg_v2_person_credit);
        acg_score_v2_info->set_acg_v2_high_consumer(wise_dt_attr_info.acg_v2_high_consumer);
        acg_score_v2_info->set_acg_v2_job_stable(wise_dt_attr_info.acg_v2_job_stable);
        acg_score_v2_info->set_acg_v2_za_fraud(wise_dt_attr_info.acg_v2_za_fraud);
        acg_score_v2_info->set_acg_v2_small_break(wise_dt_attr_info.acg_v2_small_break);
        acg_score_v2_info->set_acg_v2_after_mid_break(wise_dt_attr_info.acg_v2_after_mid_break);
        acg_score_v2_info->set_acg_v2_mid_break(wise_dt_attr_info.acg_v2_mid_break);

        CDEBUG_LOG("set_acg_credit_score_v2_to_asplog succeed.\n"
                    "acg_v2_baixin_r0[%f] acg_v2_baixin_r1[%f]\n"
                    "acg_v2_an_fraudv1_r0[%f] acg_v2_an_fraudv1_r1[%f]\n"
                    "acg_v2_an_fraudv2_r0[%f] acg_v2_an_fraudv2_r1[%f]\n"
                    "acg_v2_an_fraudv2_r2[%f] acg_v2_jiexin_score[%f]\n"
                    "acg_v2_paipaidai_score[%f] acg_v2_wx_score[%f]\n"
                    "acg_v2_za_score[%f] acg_v2_person_credit[%f]\n"
                    "acg_v2_high_consumer[%f] acg_v2_job_stable[%f]\n"
                    "acg_v2_za_fraud[%f] acg_v2_small_break[%f]\n"
                    "acg_v2_after_mid_break[%f] acg_v2_mid_break[%f]",
                    wise_dt_attr_info.acg_v2_baixin_r0,
                    wise_dt_attr_info.acg_v2_baixin_r1,
                    wise_dt_attr_info.acg_v2_an_fraudv1_r0,
                    wise_dt_attr_info.acg_v2_an_fraudv1_r1,
                    wise_dt_attr_info.acg_v2_an_fraudv2_r0,
                    wise_dt_attr_info.acg_v2_an_fraudv2_r1,
                    wise_dt_attr_info.acg_v2_an_fraudv2_r2,
                    wise_dt_attr_info.acg_v2_jiexin_score,
                    wise_dt_attr_info.acg_v2_paipaidai_score,
                    wise_dt_attr_info.acg_v2_wx_score,
                    wise_dt_attr_info.acg_v2_za_score,
                    wise_dt_attr_info.acg_v2_person_credit,
                    wise_dt_attr_info.acg_v2_high_consumer,
                    wise_dt_attr_info.acg_v2_job_stable,
                    wise_dt_attr_info.acg_v2_za_fraud,
                    wise_dt_attr_info.acg_v2_small_break,
                    wise_dt_attr_info.acg_v2_after_mid_break,
                    wise_dt_attr_info.acg_v2_mid_break);


        CDEBUG_LOG("im_res_print set acg_credit_score_v2");

    } catch (...) {
        CDEBUG_LOG("set_acg_v2_credit_score_to_asplog failed");
        return -1;
    }

    return 0;
}

int ResponseProcessModule::set_ue_filt_info(ThreadData& td, b2log::ImResField& im_res_print) {
    CDEBUG_LOG("print thread_data of ue_filt_info into im_res_print [%lu|%lu]",
            td.ue_filt_entity_list.size(), td.ue_filt_trade_list.size());
    for (uint32_t entity_key : td.ue_filt_entity_list) {
        im_res_print.add_ue_entity_filt_list(entity_key);
        CDEBUG_LOG("entity_key print [%u]", entity_key);
    }
    for (uint32_t trade_key : td.ue_filt_trade_list) {
        im_res_print.add_ue_trade_filt_list(trade_key);
        CDEBUG_LOG("trade_key print [%u]", trade_key);
    }
    return 0;    
}

int ResponseProcessModule::set_uid_emb_asplog(
        im::remix::QueryContext* q_ctx,
        b2log::ImResField& im_res_print) {
    b2log::FeedGeneralizationProfileOneweek* asplog_info =
        im_res_print.mutable_feed_generalization_profile_oneweek();
    if (asplog_info == NULL) {
        CWARNING_LOG("im_res_print.FeedConvProfileOnemonth is null");
        return -1;
    }

    if (q_ctx != NULL) {
        ThreadData& td = TD(q_ctx);

        if (g_switches_on(enable_uid_emb_update_asp_field)) {
            asplog_info->set_cmatch_show_clk_profile_oneweek(td.uid_embed);
            CDEBUG_LOG("set uid_embed[%s]. ",
                td.uid_embed.data());
        }

        CDEBUG_LOG("set uid_embed[%s]. ", td.uid_embed.data());
    }
    
    return 0;
}

int ResponseProcessModule::set_video_agg_session_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        b2log::VideoRealtimeSession* asplog_info =
            im_res_print.mutable_video_realtime_session();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.VideoRealtimeSession is null");
            return -1;
        }
        asplog_info->set_play_time_list(td.rt_play_time_list.c_str());
        asplog_info->set_play_ratio_list(td.rt_play_ratio_list.c_str());
        asplog_info->set_expose_tonow_list(td.rt_expose_tonow_list.c_str());
        asplog_info->set_time_tonow_list(td.rt_time_tonow_list.c_str());
        asplog_info->set_nums_tonow_list(td.rt_nums_tonow_list.c_str());
        asplog_info->set_full_stat_list(td.rt_full_stat_list.c_str());
        asplog_info->set_clk_userid_list(td.rt_clk_userid_list.c_str());
        CDEBUG_LOG("video_agg_session set asplog: time_tonow_list[%s],"
        "play_time_list[%s],play_ratio_list[%s],expose_tonow_list[%s],"
        "full_stat_list[%s],nums_tonow_list[%s],clk_userid_list[%s]", asplog_info->time_tonow_list().c_str(),
        asplog_info->play_time_list().c_str(), asplog_info->play_ratio_list().c_str(), asplog_info->expose_tonow_list().c_str(), 
        asplog_info->full_stat_list().c_str(), asplog_info->nums_tonow_list().c_str(), asplog_info->clk_userid_list().c_str());
        if (g_switches_on(enable_splay_profile)) {
            asplog_info->set_splay_mt_id_profile_8hour(td.splay_mt_id_profile_8hour.c_str());
            asplog_info->set_splay_total_profile_8hour(td.splay_total_profile_8hour.c_str());
            asplog_info->set_splay_trade2_profile_8hour(td.splay_trade2_profile_8hour.c_str());
            asplog_info->set_splay_bucket_nums(td.splay_bucket_nums.c_str());
            CDEBUG_LOG("video_agg_session set asplog: splay_mt_id_profile_8hour[%s],"
                "splay_total_profile_8hour[%s],splay_trade2_profile_8hour[%s],splay_bucket_nums[%s],", 
                asplog_info->splay_mt_id_profile_8hour().c_str(), 
                asplog_info->splay_total_profile_8hour().c_str(), 
                asplog_info->splay_trade2_profile_8hour().c_str(),
                asplog_info->splay_bucket_nums().c_str());
        }

    } catch (...) {
        CWARNING_LOG("set_video_agg_session_asplog failed");
        return -1;
    }

    return 0;
}

int ResponseProcessModule::set_bes_session_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        b2log::bes_session* asplog_info =
            im_res_print.mutable_bes_session();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.bes_session is null");
            return -1;
        }
        asplog_info->set_bes_cmatch_rank_timegap_clk_conv_profile_week(td.bes_cmatch_rank_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_transtype_timegap_clk_conv_profile_week(td.bes_transtype_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_mtid_timegap_clk_conv_profile_week(td.bes_mtid_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_ideaid_timegap_clk_conv_profile_week(td.bes_ideaid_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_unitid_timegap_clk_conv_profile_week(td.bes_unitid_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_planid_timegap_clk_conv_profile_week(td.bes_planid_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_userid_timegap_clk_conv_profile_week(td.bes_userid_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_brand_timegap_clk_conv_profile_week(td.bes_brand_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_subject_timegap_clk_conv_profile_week(td.bes_subject_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_megtrade_timegap_clk_conv_profile_week(td.bes_megtrade_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_tu_timegap_clk_conv_profile_week(td.bes_tu_timegap_clk_conv_profile_week.c_str());
        asplog_info->set_bes_deviceidpv_timegap_profile_week(td.bes_deviceidpv_timegap_clk_conv_profile_week.c_str()); 
        
        CDEBUG_LOG("bes_session set asplog: bes_cmatch_rank_timegap_clk_conv_profile_week[%s],bes_transtype_timegap_clk_conv_profile_week[%s],"
        "bes_ideaid_timegap_clk_conv_profile_week[%s],bes_ideaid_timegap_clk_conv_profile_week[%s],bes_unitid_timegap_clk_conv_profile_week[%s],"
        "bes_planid_timegap_clk_conv_profile_week[%s],bes_userid_timegap_clk_conv_profile_week[%s],set_bes_brand_timegap_clk_conv_profile_week[%s],"
        "bes_subject_timegap_clk_conv_profile_week[%s],bes_megtrade_timegap_clk_conv_profile_week[%s],bes_tu_timegap_clk_conv_profile_week[%s],"
        "bes_deviceidpv_timegap_profile_week[%s]", asplog_info->bes_cmatch_rank_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_transtype_timegap_clk_conv_profile_week().c_str(), asplog_info->bes_mtid_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_ideaid_timegap_clk_conv_profile_week().c_str(), asplog_info->bes_unitid_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_planid_timegap_clk_conv_profile_week().c_str(), asplog_info->bes_userid_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_brand_timegap_clk_conv_profile_week().c_str(), asplog_info->bes_subject_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_megtrade_timegap_clk_conv_profile_week().c_str(), asplog_info->bes_tu_timegap_clk_conv_profile_week().c_str(),
        asplog_info->bes_deviceidpv_timegap_profile_week().c_str());
    } catch (...) {
        CWARNING_LOG("set_bes_session_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_appstore_search_query_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try{
        bsl::string appstore_search_query_short;
        bsl::string appstore_search_query_long;

        for (int i = 0; i < td.appstore_search_query_list_short.size(); ++i){
            std::string& cur_query = td.appstore_search_query_list_short[i];
            if (appstore_search_query_short.size() == 0){
                appstore_search_query_short.appendf("%s", cur_query.c_str());
            } else {
                appstore_search_query_short.appendf("|%s", cur_query.c_str());
            }
        }

        for (int i = 0; i < td.appstore_search_query_list_long.size(); ++i){
            std::string& cur_query = td.appstore_search_query_list_long[i];
            if (appstore_search_query_long.size() == 0){
                appstore_search_query_long.appendf("%s", cur_query.c_str());
            } else {
                appstore_search_query_long.appendf("|%s", cur_query.c_str());
            }
        }

        const char* default_val = "-"; 
        if (appstore_search_query_long.size() == 0){
            appstore_search_query_long.appendf(default_val);
        }

        if (appstore_search_query_short.size() == 0){
            appstore_search_query_short.appendf(default_val);
        }

        im_res_print.set_bes_appstore_search_short(appstore_search_query_short.c_str());
        im_res_print.set_bes_appstore_search_long(appstore_search_query_long.c_str());
        CDEBUG_LOG("set_bes_appstore_search_short succeed: [%s]", appstore_search_query_short.c_str());
        CDEBUG_LOG("set_bes_appstore_search_long succeed: [%s]", appstore_search_query_long.c_str());
    
    } catch(...) {
        CWARNING_LOG("set_bes_appstore_search_query failed");
        return -1;
    }
    return 0;
}


int ResponseProcessModule::set_bes_deep_session_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        b2log::BesDeepSession* asplog_info =
            im_res_print.mutable_bes_deep_session();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.bes_deep_session is null");
            return -1;
        }
        asplog_info->set_bes_subject_deep_session(td.bes_subject_deep_session.c_str());
        asplog_info->set_bes_brand_deep_session(td.bes_brand_deep_session.c_str());
        asplog_info->set_bes_userid_deep_session(td.bes_userid_deep_session.c_str());
        asplog_info->set_bes_unitid_deep_session(td.bes_unitid_deep_session.c_str());
        asplog_info->set_bes_ideaid_deep_session(td.bes_ideaid_deep_session.c_str());
        asplog_info->set_bes_feed_ori_mtid_deep_session(td.bes_feed_ori_mtid_deep_session.c_str());
        asplog_info->set_bes_transtype_deep_session(td.bes_transtype_deep_session.c_str());
        asplog_info->set_bes_cmatch_deep_session(td.bes_cmatch_deep_session.c_str());
        asplog_info->set_bes_charge_name_deep_session(td.bes_charge_name_deep_session.c_str());
        asplog_info->set_bes_app_sid_deep_session(td.bes_app_sid_deep_session.c_str());
        asplog_info->set_bes_tu_deep_session(td.bes_tu_deep_session.c_str());
        asplog_info->set_bes_media_category_deep_session(td.bes_media_category_deep_session.c_str());
        asplog_info->set_bes_wnettype_deep_session(td.bes_wnettype_deep_session.c_str());
        asplog_info->set_bes_ad_app_id_deep_session(td.bes_ad_app_id_deep_session.c_str());
        
        CDEBUG_LOG("bes_deep_session set asplog: bes_subject_deep_session[%s],bes_brand_deep_session[%s],"
        "bes_userid_deep_session[%s],bes_unitid_deep_session[%s],bes_ideaid_deep_session[%s],"
        "bes_feed_ori_mtid_deep_session[%s],bes_transtype_deep_session[%s],bes_cmatch_deep_session[%s],"
        "bes_charge_name_deep_session[%s],bes_app_sid_deep_session[%s],bes_tu_deep_session[%s],"
        "bes_media_category_deep_session[%s],bes_wnettype_deep_session[%s],bes_ad_app_id_deep_session[%s]",
        asplog_info->bes_subject_deep_session().c_str(),
        asplog_info->bes_brand_deep_session().c_str(), asplog_info->bes_userid_deep_session().c_str(),
        asplog_info->bes_unitid_deep_session().c_str(), asplog_info->bes_ideaid_deep_session().c_str(),
        asplog_info->bes_feed_ori_mtid_deep_session().c_str(), asplog_info->bes_transtype_deep_session().c_str(),
        asplog_info->bes_cmatch_deep_session().c_str(), asplog_info->bes_charge_name_deep_session().c_str(),
        asplog_info->bes_app_sid_deep_session().c_str(), asplog_info->bes_tu_deep_session().c_str(),
        asplog_info->bes_media_category_deep_session().c_str(), asplog_info->bes_wnettype_deep_session().c_str(),
        asplog_info->bes_ad_app_id_deep_session().c_str());
    } catch (...) {
        CWARNING_LOG("set_bes_deep_session_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_eshow_click_session_48hour_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        b2log::Bes48HourEshowClickSession* asplog_info =
            im_res_print.mutable_bes_eshow_click_session_48hour();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.bes_eshow_click_48hour_session is null");
            return -1;
        }
        asplog_info->set_bes_cmatch_eshow_click_session_48hour(td.bes_cmatch_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_userid_eshow_click_session_48hour(td.bes_userid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_ideaid_eshow_click_session_48hour(td.bes_ideaid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_rank_eshow_click_session_48hour(td.bes_rank_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_query_eshow_click_session_48hour(td.bes_query_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_brand_eshow_click_session_48hour(td.bes_brand_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_planid_eshow_click_session_48hour(td.bes_planid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_unitid_eshow_click_session_48hour(td.bes_unitid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_appid_eshow_click_session_48hour(td.bes_appid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_app_sid_eshow_click_session_48hour(td.bes_app_sid_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_mt_id_eshow_click_session_48hour(td.bes_mt_id_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_deviceid_pv_eshow_click_session_48hour(td.bes_deviceid_pv_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_video_id_eshow_click_session_48hour(td.bes_video_id_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_subject_sign_eshow_click_session_48hour(td.bes_subject_sign_eshow_click_session_48hour.c_str());
        asplog_info->set_bes_app_trade2_eshow_click_session_48hour(td.bes_app_trade2_eshow_click_session_48hour.c_str());
        
        CDEBUG_LOG("bes_eshow_click_session set asplog: bes_cmatch_eshow_click_session_48hour[%s],bes_userid_eshow_click_session_48hour[%s],"
        "bes_ideaid_eshow_click_session_48hour[%s],bes_rank_eshow_click_session_48hour[%s],bes_query_eshow_click_session_48hour[%s],"
        "bes_brand_eshow_click_session_48hour[%s],bes_planid_eshow_click_session_48hour[%s],bes_unitid_eshow_click_session_48hour[%s],"
        "bes_appid_eshow_click_session_48hour[%s],bes_app_sid_eshow_click_session_48hour[%s],bes_mt_id_eshow_click_session_48hour[%s],"
        "bes_deviceid_pv_eshow_click_session_48hour[%s],bes_video_id_eshow_click_session_48hour[%s],bes_subject_sign_eshow_click_session_48hour[%s],"
        "bes_app_trade2_eshow_click_session_48hour[%s]",
        asplog_info->bes_cmatch_eshow_click_session_48hour().c_str(),
        asplog_info->bes_userid_eshow_click_session_48hour().c_str(), asplog_info->bes_ideaid_eshow_click_session_48hour().c_str(),
        asplog_info->bes_rank_eshow_click_session_48hour().c_str(), asplog_info->bes_query_eshow_click_session_48hour().c_str(),
        asplog_info->bes_brand_eshow_click_session_48hour().c_str(), asplog_info->bes_planid_eshow_click_session_48hour().c_str(),
        asplog_info->bes_unitid_eshow_click_session_48hour().c_str(), asplog_info->bes_appid_eshow_click_session_48hour().c_str(),
        asplog_info->bes_app_sid_eshow_click_session_48hour().c_str(), asplog_info->bes_mt_id_eshow_click_session_48hour().c_str(),
        asplog_info->bes_deviceid_pv_eshow_click_session_48hour().c_str(), asplog_info->bes_video_id_eshow_click_session_48hour().c_str(),
        asplog_info->bes_subject_sign_eshow_click_session_48hour().c_str(), asplog_info->bes_app_trade2_eshow_click_session_48hour().c_str());
    } catch (...) {
        CWARNING_LOG("set_bes_eshow_click_session_48hour_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_click_session_48hour_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        b2log::Bes48HourClickSession* asplog_info =
            im_res_print.mutable_bes_click_session_48hour();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.bes_click_session_48hour is null");
            return -1;
        }
        asplog_info->set_bes_cmatch_click_session_48hour(td.bes_cmatch_click_session_48hour.c_str());
        asplog_info->set_bes_userid_click_session_48hour(td.bes_userid_click_session_48hour.c_str());
        asplog_info->set_bes_ideaid_click_session_48hour(td.bes_ideaid_click_session_48hour.c_str());
        asplog_info->set_bes_unitid_click_session_48hour(td.bes_unitid_click_session_48hour.c_str());
        asplog_info->set_bes_appid_click_session_48hour(td.bes_appid_click_session_48hour.c_str());
        asplog_info->set_bes_app_sid_click_session_48hour(td.bes_app_sid_click_session_48hour.c_str());

        CDEBUG_LOG("bes_click_session set asplog: bes_cmatch_click_session_48hour[%s],bes_userid_click_session_48hour[%s],"
        "bes_ideaid_click_session_48hour[%s],bes_unitid_click_session_48hour[%s],bes_appid_click_session_48hour[%s],"
        "bes_app_sid_click_session_48hour[%s]",
        asplog_info->bes_cmatch_click_session_48hour().c_str(),
        asplog_info->bes_userid_click_session_48hour().c_str(), asplog_info->bes_ideaid_click_session_48hour().c_str(),
        asplog_info->bes_unitid_click_session_48hour().c_str(), asplog_info->bes_appid_click_session_48hour().c_str(),
        asplog_info->bes_app_sid_click_session_48hour().c_str());
    } catch (...) {
        CWARNING_LOG("set_bes_click_session_48hour_asplog failed");
        return -1;
    }
    return 0;
}
int ResponseProcessModule::set_bes_term_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    b2log::BesTerm* asplog_info =
        im_res_print.mutable_bes_term();

    if (asplog_info == NULL) {
        CWARNING_LOG("im_res_print.bes_term is null");
        return -1;
    }
    bsl::string bes_interests;
    bsl::string mtj_interests;
    mtj_interests.appendf("%s|%s|%s|%s|%s", td.clks_pattern_mtj.c_str(), 
            td.general_interest_2day_mtj.c_str(), td.general_interest_14day_mtj.c_str(), 
            td.main_interest_30day_mtj.c_str(), td.general_interest_30day_mtj.c_str());

    bes_interests.appendf("%s|%s|%s|%s|%s|%s|%s|%s|%s", td.clks_pattern_bes.c_str(), 
            td.main_interest_2day_bes.c_str(), td.general_interest_2day_bes.c_str(), 
            td.main_interest_7day_bes.c_str(), td.general_interest_7day_bes.c_str(), 
            td.main_interest_14day_bes.c_str(), td.general_interest_14day_bes.c_str(), 
            td.main_interest_30day_bes.c_str(), td.general_interest_30day_bes.c_str());

    asplog_info->set_bes_interests(bes_interests.c_str());
    asplog_info->set_mtj_interests(mtj_interests.c_str());
    
    CDEBUG_LOG("bes_term set asplog: bes_interests[%s],mtj_interests[%s]",
    asplog_info->bes_interests().c_str(), asplog_info->mtj_interests().c_str());
    return 0;
}

int ResponseProcessModule::set_bes_user_action_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }

        std::string bes_user_k_action_str;
        base::string_appendf(&bes_user_k_action_str, "%s", td.bes_user_k_action.k_appsid_visit_count().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_days_last_week().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_hours().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_hours_last_week().c_str());
        std::string tmp_res = "";
        for(size_t i = 0; i < td.bes_user_k_action.k_appsid_visit_hours_by_weekday_size(); ++i) {
            if (tmp_res == "") {
                base::string_appendf(&tmp_res, "%s", td.bes_user_k_action.k_appsid_visit_hours_by_weekday(i).c_str());
            } else {
                base::string_appendf(&tmp_res, "\001%s", td.bes_user_k_action.k_appsid_visit_hours_by_weekday(i).c_str());
            }
        }
        base::string_appendf(&bes_user_k_action_str, "||%s", tmp_res.c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_gap_first_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_appsid_visit_gap_last_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_novel_visit_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_novel_visit_hours().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_shop_visit_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_shop_visit_gap_last_days().c_str());
        base::string_appendf(&bes_user_k_action_str, "||%s", td.bes_user_k_action.k_shop_visit_top_freq_hour().c_str());

        gs_feed_session->set_gs_feed_pos_hist(bes_user_k_action_str);
        CDEBUG_LOG("bes_user_action set asplog: [%s]", gs_feed_session->gs_feed_pos_hist().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_user_action_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_pay_action_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }

        std::string bes_pay_action_str;
        base::string_appendf(&bes_pay_action_str, "%s", td.bes_user_k_action.watch_video_gap_first_day().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_video_gap_first_day().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_video_gap_last_day().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_video_gap_last_day().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_length_lw().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_length_lw().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_length_lm().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_length_lm().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_free_pay_days_lw().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_video_id_lm().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_video_id_lw().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_video_days_lw().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.watch_pay_video_days_lm().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.gs_pay_userid_fea().c_str());
        base::string_appendf(&bes_pay_action_str, "||%s", td.bes_user_k_action.gs_pay_trade2_fea().c_str());

        gs_feed_session->set_gs_feed_video_sub_cat_his(bes_pay_action_str);
        CDEBUG_LOG("bes_pay_action set asplog: [%s]", gs_feed_session->gs_feed_video_sub_cat_his().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_pay_action_asplog failed");
        return -1;
    }
    return 0;
}


int ResponseProcessModule::set_bes_k_entity_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_bes_k_entity_profile_log)){

        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }
        try{
            std::string bes_k_entity_profile;
            base::string_appendf(&bes_k_entity_profile, "%s", td.bes_k_entity.c_str());
            base::string_appendf(&bes_k_entity_profile, "||%s", td.bes_k_root_cate.c_str());
            base::string_appendf(&bes_k_entity_profile, "||%s", td.bes_k_leaf_cate.c_str());
            gs_session_extend->set_ps_target_url_list(bes_k_entity_profile.c_str());
            CDEBUG_LOG("bes_k_entity_profile set asplog: [%s]", bes_k_entity_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_bes_k_entity_profile_asplog failed");
            return -1;
        }
    }

    return 0;
}


int ResponseProcessModule::set_bes_address_level_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_dev_entity_clk_conv_1m_profile_address_log)){

        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }
        try{
            gs_session_extend->set_ps_title_list(td.bes_address_level.c_str());
            CDEBUG_LOG("bes_address_level set asplog: [%s]", td.bes_address_level.c_str());
        }catch(...){
            CWARNING_LOG("set_bes_address_level_asplog failed");
            return -1;
        }
    }

    return 0;
}


int ResponseProcessModule::set_dev_entity_clk_conv_1m_cate_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_dev_entity_clk_conv_1m_profile_address_log)){

        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }
        try{
            bsl::string dev_entity_clk_conv_1m_cate_profile;
            dev_entity_clk_conv_1m_cate_profile.appendf("%s||%s", td.dev_entity_clk_1m_cate_profile.c_str(), 
                                      td.dev_entity_cv_1m_cate_profile.c_str());
            gs_session_extend->set_ps_desc_list(dev_entity_clk_conv_1m_cate_profile.c_str());
            CDEBUG_LOG("dev_entity_clk_conv_1m_cate_profile set asplog: [%s]", dev_entity_clk_conv_1m_cate_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_dev_entity_clk_conv_1m_cate_profile_asplog failed");
            return -1;
        }
    }

    return 0;
}


int ResponseProcessModule::set_dev_entity_clk_conv_1m_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_dev_entity_clk_conv_1m_profile_address_log)){

        try{
            bsl::string dev_entity_clk_conv_1m_profile;
            dev_entity_clk_conv_1m_profile.appendf("%s||%s", td.dev_entity_clk_1m_profile.c_str(), 
                                      td.dev_entity_cv_1m_profile.c_str());
            im_res_print.set_lu_consume_info(dev_entity_clk_conv_1m_profile.c_str());
            CDEBUG_LOG("dev_entity_clk_conv_1m_profile set asplog: [%s]", dev_entity_clk_conv_1m_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_dev_entity_clk_conv_1m_profile_asplog failed");
            return -1;
        }
    }

    return 0;
}

int ResponseProcessModule::set_bes_wz_media_label_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_bes_wz_media_userid_label_log)){

        b2log::FeedRealtimeStatus* asplog_info =
            im_res_print.mutable_feed_realtime_status_xq();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.FeedRealtimeStatusXq is null");
            return -1;
        }    
        
        try{
            bsl::string wz_media_label_profile;
            wz_media_label_profile.appendf("%s||%s||%u", td._appsid_property.trade1.c_str(), 
                                      td._appsid_property.trade2.c_str(), td._appsid_property.if_wangzhuan);
            asplog_info->set_realtime_ideaid_status(wz_media_label_profile.c_str());
            CDEBUG_LOG("bes_wz_media_label set asplog: [%s]", wz_media_label_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_bes_wz_media_label_asplog failed");
            return -1;
        }
    }

    return 0;
}

int ResponseProcessModule::set_bes_newtrade_profile_v1_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_new_trade_profile_v1)){

        b2log::FeedRealtimeStatus* asplog_info =
            im_res_print.mutable_feed_realtime_status_xq();

        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.FeedRealtimeStatusXq is null");
            return -1;
        }    
        
        try{
            bsl::string newtrade_appsid_label_profile;
            newtrade_appsid_label_profile.appendf("%s||%s||%s||%s||%s", td.newtrade_appsid_matrix_profile.c_str(), td.newtrade_appsid_trade_1st_profile.c_str(), 
                td.newtrade_appsid_trade_2nd_profile.c_str(), td.newtrade_tu_crowd_tag_profile.c_str(), td.newtrade_tu_crowd_channel_profile.c_str());
            asplog_info->set_realtime_total_status(newtrade_appsid_label_profile.c_str());
            CDEBUG_LOG("newtrade_appsid_label_profile set asplog: [%s]", newtrade_appsid_label_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_newtrade_appsid_label_profile_asplog failed");
            return -1;
        }
    }

    return 0;
}

int ResponseProcessModule::set_bes_long_gs_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }
        std::string bes_long_gs_timegap_fea;
        base::string_appendf(&bes_long_gs_timegap_fea, "%s", td.bes_long_gs.clk_session_cmatch().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.clk_session_trade2().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.clk_session_entity().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.clk_session_brand().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.clk_session_cate2().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.clk_session_actor_seller().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_cmatch().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_trade2().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_entity().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_brand().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_cate2().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_actor_seller().c_str());
        base::string_appendf(&bes_long_gs_timegap_fea, "||%s", td.bes_long_gs.cv_session_cv_type().c_str());
        gs_feed_session->set_gs_feed_title_list(bes_long_gs_timegap_fea);
        CDEBUG_LOG("bes_long_gs set asplog: [%s]", gs_feed_session->gs_feed_title_list().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_long_gs_asplog failed");
        return -1;
    }
    return 0;
}


int ResponseProcessModule::set_bes_user_action_exp_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }
        std::string bes_user_acion_exp;
        base::string_appendf(&bes_user_acion_exp, "%s", td.bes_user_visit_action.appsid_visit_count().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.appsid_visit_days_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.appsid_visit_hours_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.appsid_top_freq_visit_hour().c_str());
        std::string tmp_res = "";
        for(size_t i = 0; i < td.bes_user_visit_action.appsid_visit_hours_by_weekday_size(); ++i) {
            if (tmp_res == "") {
                base::string_appendf(&tmp_res, "%s", td.bes_user_visit_action.appsid_visit_hours_by_weekday(i).c_str());
            } else {
                base::string_appendf(&tmp_res, "\001%s", td.bes_user_visit_action.appsid_visit_hours_by_weekday(i).c_str());
            }
        }
        base::string_appendf(&bes_user_acion_exp, "||%s", tmp_res.c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.appsid_visit_gap_first_days().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.appsid_visit_gap_last_days().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.novel_visit_days_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.novel_visit_hours_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.novel_visit_seq_last_week_by_time().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.novel_visit_hours_by_weekday().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.novel_visit_gap_first_days().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.video_visit_hours_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.online_earning_visit_hours_last_week().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.shop_visit_days().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.shop_visit_hours().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.shop_visit_hours_last_week().c_str());
        tmp_res = "";
        for(size_t i = 0; i < td.bes_user_visit_action.other_visit_hours_by_weekday_size(); ++i) {
            if (tmp_res == "") {
                base::string_appendf(&tmp_res, "%s", td.bes_user_visit_action.other_visit_hours_by_weekday(i).c_str());
            } else {
                base::string_appendf(&tmp_res, "\001%s", td.bes_user_visit_action.other_visit_hours_by_weekday(i).c_str());
            }
        }
        base::string_appendf(&bes_user_acion_exp, "||%s", tmp_res.c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.other_top_freq_visit_hour().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.other_visit_gap_first_days().c_str());
        base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.trade_visit_count().c_str());
        if(g_switches_on(add_user_action_asplog)) {
            base::string_appendf(&bes_user_acion_exp, "||%s", td.bes_user_visit_action.visit_list().c_str());
            CDEBUG_LOG("bes_user_visit_action add visit_list[%s]", td.bes_user_visit_action.visit_list().c_str());
        }
        gs_feed_session->set_gs_feed_site_his(bes_user_acion_exp);
        
        CDEBUG_LOG("bes_user_action_exp set asplog: [%s]", gs_feed_session->gs_feed_site_his().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_user_action_exp_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_cuidbook_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        std::string bes_cuidbook;
        base::string_appendf(&bes_cuidbook, "%s", td.bes_at_cuidbook_fea.pay_name().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.pay_category().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.pay_name_count().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.clk_name().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.clk_category().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.clk_name_count().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.active_name().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.active_category().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.active_name_count().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.query_name().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.query_name_category().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.query_name_count().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.game_applist_name_install_longdays().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.game_ry_fh_game_label_weight_longdays().c_str());
        base::string_appendf(&bes_cuidbook, "||%s", td.bes_at_cuidbook_fea.game_gdt_result_pay_label_months().c_str());

        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }
        gs_feed_session->set_gs_feed_att_his(bes_cuidbook);
        CDEBUG_LOG("bes_cuidbook set asplog: [%s]", gs_feed_session->gs_feed_att_his().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_cuidbook_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_history_query_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try{
        b2log::GSFeedLDA* gs_feed_lda = im_res_print.mutable_gs_feed_lda();
        if (gs_feed_lda == NULL) {
            CWARNING_LOG("gs_feed_lda is null");
            return -1;
        }
        std::string bes_history_query = "";
        base::string_appendf(&bes_history_query, "%s", td.bes_history_query_fea.history_query().c_str());
        base::string_appendf(&bes_history_query, "||%s", td.bes_history_query_fea.history_query_applist().c_str());
        gs_feed_lda->set_gs_feed_lda_ad(bes_history_query);
        CDEBUG_LOG("bes_history_query set asplog: [%s]", gs_feed_lda->gs_feed_lda_ad().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_history_query_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_bes_dxd_catelist_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        b2log::GSFeedLDA* gs_feed_lda = im_res_print.mutable_gs_feed_lda();
        if (gs_feed_lda == NULL) {
            CWARNING_LOG("gs_feed_lda is null");
            return -1;
        }
        gs_feed_lda->set_gs_feed_lda_as(td.bes_dxd_fea.dxd_catelist());
        CDEBUG_LOG("bes_dxd_catelist set asplog: [%s]", gs_feed_lda->gs_feed_lda_as().c_str());
    }catch(...) {
        CWARNING_LOG("set_bes_dxd_catelist_asplog failed");
        return -1;
    }
    return 0;
}





int ResponseProcessModule::set_bes_mobile_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    
    if (g_switches_on(enable_bes_mobile_profile_log)){
        
        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }

        try{
            std::string bes_mobile_profile;
            base::string_appendf(&bes_mobile_profile, "%s", td.dev_sale_price.c_str());
            base::string_appendf(&bes_mobile_profile, "||%s", td.dev_cur_price.c_str());
            base::string_appendf(&bes_mobile_profile, "||%s", td.dev_month_gap.c_str());
            
            gs_session_extend->set_ps_show_url_list(bes_mobile_profile.c_str());
            CDEBUG_LOG("bes_mobile_profile set asplog: [%s]", bes_mobile_profile.c_str());
        }catch(...){
            CWARNING_LOG("set_bes_mobile_profile_asplog failed");
            return -1;
        }
    }
    return 0;

}



int ResponseProcessModule::set_dev_entity_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        FeedUserXboxCenterQueryCtx* bex_xbox_ctx =
            dynamic_cast<FeedUserXboxCenterQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, FeedUserXboxCenterModule));
        if (bex_xbox_ctx == NULL) {
            CDEBUG_LOG("FeedUserXboxCenterQueryCtx is null");
            return -1;
        }
        if (g_switches_on(enable_bes_dev_entity_shop_log)) {
            im_res_print.set_dev_entity_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("dev_entity"), "-"));
        }
        CDEBUG_LOG("dev_entity_profile set asplog: [%s]", STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("dev_entity"), "-"));
    }catch(...) {
        CWARNING_LOG("set_dev_entity_profile_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_dev_entity_cate_profile_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        FeedUserXboxCenterQueryCtx* bex_xbox_ctx =
            dynamic_cast<FeedUserXboxCenterQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, FeedUserXboxCenterModule));
        if (bex_xbox_ctx == NULL) {
            CDEBUG_LOG("FeedUserXboxCenterQueryCtx is null");
            return -1;
        }
        if (g_switches_on(enable_bes_dev_entity_shop_log)) {
            im_res_print.set_dev_entity_cate_profile(STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("dev_entity_cate"), "-"));
        }
        CDEBUG_LOG("dev_entity_cate_profile set asplog: [%s]", STR_DEFAULT(bex_xbox_ctx->get_key_value_safe("dev_entity_cate"), "-"));
    }catch(...) {
        CWARNING_LOG("set_dev_entity_cate_profile_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_media_info_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    try{
        std::string bes_media_info;
        base::string_appendf(&bes_media_info, "%s", td.medium_category.c_str());
        base::string_appendf(&bes_media_info, "||%s", td.sub_medium_category.c_str());
        base::string_appendf(&bes_media_info, "||%s", td.is_earning_online.c_str());

        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CDEBUG_LOG( "gs_feed_session is null");
            return -1;
        }
        gs_feed_session->set_gs_feed_intents(bes_media_info);
        CDEBUG_LOG("bes_media_info set asplog: [%s]", gs_feed_session->gs_feed_intents().c_str());
    }catch(...) {
        CWARNING_LOG("set_media_info_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_media_idtype_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try{
        bsl::string media_idtype_feas;
        media_idtype_feas.appendf("%s||%s", td.media_idtype_info.c_str(), td.media_valid_idtype_info.c_str());
        im_res_print.set_wise_ppim_query_asn_for_youxuan(media_idtype_feas.c_str());
        CDEBUG_LOG("set_media_idtype_asplog succeed. media_idtype_feas[%s]", media_idtype_feas.c_str());
    } catch(...) {
        CWARNING_LOG("set_media_idtype_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_video_context_status_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    try {
        b2log::VideoContextStatus* asplog_info =
            im_res_print.mutable_video_context_status();
 
        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.VideoContextStatus is null");
            return -1;
        }
        asplog_info->set_nid_qibo(TD(q_ctx).aspreq_data.nid_qibo);
        asplog_info->set_progress_all_pos_list(TD(q_ctx).aspreq_data.progress_all_pos_list.c_str());
        asplog_info->set_progress_max_pos_list(TD(q_ctx).aspreq_data.progress_max_pos_list.c_str());
        asplog_info->set_play_ratio_all_pos_list(TD(q_ctx).aspreq_data.play_ratio_all_pos_list.c_str());
        asplog_info->set_play_ratio_max_pos_list(TD(q_ctx).aspreq_data.play_ratio_max_pos_list.c_str());
        asplog_info->set_liked_pos_list(TD(q_ctx).aspreq_data.liked_pos_list.c_str());
        asplog_info->set_finished_pos_dur_list(TD(q_ctx).aspreq_data.finished_pos_dur_list.c_str());
        asplog_info->set_replay_pos_dur_list(TD(q_ctx).aspreq_data.replay_pos_dur_list.c_str());
 
        CDEBUG_LOG("set_video_context_status_asplog succeed. nid_qibo[%d] progress_all_pos_list[%s] "
                   "progress_max_pos_list[%s] play_ratio_all_pos_list[%s] play_ratio_max_pos_list[%s] "
                   "liked_pos_list[%s] finished_pos_dur_list[%s] replay_pos_dur_list[%s]",
                   asplog_info->nid_qibo(),
                   asplog_info->progress_all_pos_list().c_str(),
                   asplog_info->progress_max_pos_list().c_str(),
                   asplog_info->play_ratio_all_pos_list().c_str(),
                   asplog_info->play_ratio_max_pos_list().c_str(),
                   asplog_info->liked_pos_list().c_str(),
                   asplog_info->finished_pos_dur_list().c_str(),
                   asplog_info->replay_pos_dur_list().c_str()
                  );
    } catch (...) {
        CWARNING_LOG("set_video_context_status_asplog failed");
        return -1;
    }
 
    return 0;
}

int ResponseProcessModule::set_interest_7_30_180_asplog(
    im::remix::QueryContext* q_ctx,
    b2log::ImResField& im_res_print) {
        ThreadData& td = TD(q_ctx);
        try{
            b2log::FeedUsInterestConvClick* asplog_info = im_res_print.mutable_feed_us_interest_conv_click();

            if (asplog_info == NULL) {
                CWARNING_LOG("im_res_print.FeedUsInterestConvClick is null");
                return -1;
            }

            asplog_info->set_us_interest_180days_conv(td.us_interest_180days_conv);
            asplog_info->set_us_interest_180days_clk(td.us_interest_180days_clk);
            asplog_info->set_us_interest_30days_conv(td.us_interest_30days_conv);
            asplog_info->set_us_interest_30days_clk(td.us_interest_30days_clk);
            asplog_info->set_us_interest_7days_conv(td.us_interest_7days_conv);
            asplog_info->set_us_interest_7days_clk(td.us_interest_7days_clk);

            CDEBUG_LOG("set_interest_7_30_180_asplog succeed us_interest_180days_conv:[%s] us_interest_180days_clk:[%s] us_interest_30days_conv:[%s] us_interest_30days_clk:[%s] us_interest_7days_conv:[%s] us_interest_7days_clk:[%s]",
                td.us_interest_180days_conv.c_str(), td.us_interest_180days_clk.c_str(),
                td.us_interest_30days_conv.c_str(), td.us_interest_30days_clk.c_str(),
                td.us_interest_7days_conv.c_str(), td.us_interest_7days_clk.c_str()
            );
        }catch(...) {
            CWARNING_LOG("set_interest_7_30_180_asplog failed");
            return -1;
        }
        return 0;
}

int ResponseProcessModule::set_wise_external_session_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        b2log::GlobalSessionDetailExtend* gs_session_extend
            = im_res_print.mutable_gs_session()->mutable_gs_session_extend();
        if (gs_session_extend == NULL) {
            CWARNING_LOG("im_res_print.gs_session.gs_session_extend is null");
            return -1;
        }
        gs_session_extend->set_external_title_list("-"); // to be deleted
    } catch (...) {
        CWARNING_LOG("set_wise_external_session_asplog failed");
        return -1;
    }
    return 0;
}

// 激励视频透传百度阅读小说或文章相关属性,2018-12-18,add by hengleike
int ResponseProcessModule::set_reward_video_baiduyuedu_fields_into_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {

        CDEBUG_LOG("set_reward_video_baiduyuedu_fields_into_asplog start");

    try {

        // 第一部分；获取变量与业务逻辑放行
        // 1.从请求中拿到srcid
        int src_id = TD(q_ctx).aspreq_data.src_id[0];

        // 2.从配置中拿到允许的srcid列表
        std::string allowed_srcids = PD()->global_params_conf->encourage_video_baiduyuedu_srcids();

        // 3. srcids在进入允许列表的时候
        if (is_src_in_config(allowed_srcids, src_id)) {

            CDEBUG_LOG("set_reward_video_baiduyuedu_fields_into_asplog is_src_in_config");

            // 第二部分：把取出来的字段打印到视图日志中
            b2log::RewardVideoYuedu* reward_video_yuedu = im_res_print.mutable_reward_video_yuedu();
            
            // 0.按照qa的cppcheck添加的判空规范
            if (reward_video_yuedu == NULL) {
                CWARNING_LOG( "RewardVideoYuedu is null");
                return -1;
            }
             
            // 1.reward_video_baiduyuedu_news_attention
            reward_video_yuedu->set_news_attention(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_attention,"-"));

            CDEBUG_LOG("set_reward_video_baiduyuedu_news_attention:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_attention);

            // 2.reward_video_baiduyuedu_news_category
            reward_video_yuedu->set_news_category(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_category,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_news_category:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_category);

            // 3.reward_video_baiduyuedu_news_sub_category
            reward_video_yuedu->set_news_sub_category(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_sub_category,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_news_sub_category:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_sub_category);

            // 4.reward_video_baiduyuedu_title 
            reward_video_yuedu->set_title(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_title,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_title:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_title);

            // 5.reward_video_baiduyuedu_nid
            reward_video_yuedu->set_nid(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_nid,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_nid:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_nid);

            // 6.reward_video_baiduyuedu_author_name
            reward_video_yuedu->set_author_name(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_name,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_author_name:[%s]", 
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_name);

            // 7.reward_video_baiduyuedu_author_id
            reward_video_yuedu->set_author_id(
                    STR_DEFAULT(TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_id,"-"));
            
            CDEBUG_LOG("set_reward_video_baiduyuedu_author_id:[%s]",
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_id);

            // 第三部分：打印日志与收尾工作      
            // 1.打印日志
            CDEBUG_LOG("im_ad_print set_reward_video_baiduyuedu_fields_into_asplog"
                       " news_attention[%s] news_category[%s] news_sub_category[%s]"
                       " title[%s] nid[%s] author_name[%s] author_id[%s]",
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_attention,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_category,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_news_sub_category,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_title,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_nid,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_name,
                    TD(q_ctx).aspreq_data.reward_video_baiduyuedu_author_id);
         } else {
            // 2.不在允许列表的时候打印日志,大部分不在列表中都是正常情况
            CDEBUG_LOG("set_reward_video_fields_into_asplog not allowed srcid: %d", src_id);
         }

        CDEBUG_LOG("set_reward_video_baiduyuedu_fields_into_asplog end");
    } catch (...) {
        CWARNING_LOG("set_reward_video_baiduyuedu_fields_into_asplog failed");
        return -1;
    }
    return 0;
} // set_reward_video_baiduyuedu_fields_into_asplog

int ResponseProcessModule::set_adv_not_true_view_filter(im::remix::QueryContext* q_ctx) {
    // 如果走了true view逻辑，则判断返回广告中是否有未真实曝光的广告返回
    CHECK_WARNING_RETURN(q_ctx);
    src_res_t& src_res = TD(q_ctx).src_adv_res;
    UserCenterProcessQueryCtx* usercenter_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    if (usercenter_ctx == NULL) {
        CWARNING_LOG("usercenter_ctx is null");
        return -1;
    } else {
        std::vector<feed::usercenter::Adv>& uc_adv_is_not_true_view_list = usercenter_ctx->get_uc_adv_is_not_true_view_list();
        CDEBUG_LOG("uc_adv_is_not_true_view_list size[%d]", uc_adv_is_not_true_view_list.size());
        if (uc_adv_is_not_true_view_list.size() > 0){
            for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
                src_adv_t& src_info = src_res.src_info[src_idx];
                adv_list_t& advlist = src_info.src_advlist;
                for (adv_list_t::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                    advt_data_t* adv = *iter;
                    if (adv == NULL) {
                        continue;
                    }
                    for (std::vector<feed::usercenter::Adv>::iterator it_not_true_view = uc_adv_is_not_true_view_list.begin();
                        it_not_true_view != uc_adv_is_not_true_view_list.end(); it_not_true_view++) {
                        // has_winfoid
                        if (adv->winfo_id != 0 && adv->winfo_id == it_not_true_view->winfoid()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_ideaid
                        if (adv->idea_id != 0 && adv->idea_id == it_not_true_view->ideaid()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_planid
                        if (adv->plan_id != 0 && adv->plan_id == it_not_true_view->planid()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_userid
                        if (adv->user_id != 0 && adv->user_id == it_not_true_view->userid()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_title_sign
                        if (adv->title_sign != 0 && adv->title_sign == it_not_true_view->title_sign()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_brand_sign
                        if (adv->brand_sign != 0 && adv->brand_sign == it_not_true_view->brand_sign()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                        // has_subject
                        if (adv->subject.size() > 0 && adv->subject == it_not_true_view->subject()){
                            adv->is_not_true_view_filter = true;
                            break;
                        }
                    }
                }
            }
        }else{
            return -1;
        }
    }
    return 0;
}

int ResponseProcessModule::set_feed_ums_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        UmsProcessQueryCtx* ums_ctx =
            dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
        if (ums_ctx == NULL) {
            CWARNING_LOG( "UmsProcessQueryCtx is null");
            return -1;
        }

        uint32_t fill_count = 0;
        bsl::string feed_attention_tmp;
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        // attention_short_attentions
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_short_attentions_list, feed_attention_tmp);
        im_res_print.set_feed_attention_short_attentions(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_attentions[%s] to asplog succeed",
                    im_res_print.feed_attention_short_attentions().c_str());
        ubmonitor::add_monitor_item(feed_attention_tmp.length(), "%s.%s.HHTAGSsrcid.%d", 
                "UmsProcessModule", ubmonitor::UMS_SHORT_ATTENTION_SIZE, td.aspreq_data.src_id[0]);
        // attention_short_attentions_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_short_attentions_list_new, feed_attention_tmp);
        im_res_print.set_feed_attention_short_attentions_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_attentions_new[%s] to asplog succeed",
                    im_res_print.feed_attention_short_attentions_new().c_str());
        // attention_short_attentions2
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_short_attentions2_list, feed_attention_tmp);
        im_res_print.set_feed_attention_short_dislike_attention(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_dislike_attention[%s] to asplog succeed",
                    im_res_print.feed_attention_short_dislike_attention().c_str());
        // attention_short_attentions2_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_short_attentions2_list_new, feed_attention_tmp);
        im_res_print.set_feed_attention_short_dislike_attention_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_dislike_attention_new[%s] to asplog succeed",
                    im_res_print.feed_attention_short_dislike_attention_new().c_str());
        // attention_statics
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_statics_click_show_list, feed_attention_tmp);
        im_res_print.set_feed_attention_statics(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_statics[%s] to asplog succeed",
                    im_res_print.feed_attention_statics().c_str());
        // attention_statics_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_statics_click_show_list_new, feed_attention_tmp);
        im_res_print.set_feed_attention_statics_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_statics_new[%s] to asplog succeed",
                    im_res_print.feed_attention_statics_new().c_str());
        //primary_category
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_primary_category_list, feed_attention_tmp);
        im_res_print.set_feed_primary_category(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_primary_category[%s] to asplog succeed",
                    im_res_print.feed_primary_category().c_str());
        // secondary_category
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_secondary_category_list, feed_attention_tmp);
        im_res_print.set_feed_secondary_category(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_secondary_category[%s] to asplog succeed",
                    im_res_print.feed_secondary_category().c_str());
        //primary_category_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_primary_category_list_new, feed_attention_tmp);
        im_res_print.set_feed_primary_category_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_primary_category_new[%s] to asplog succeed",
                    im_res_print.feed_primary_category_new().c_str());
        // secondary_category_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_secondary_category_list_new, feed_attention_tmp);
        im_res_print.set_feed_secondary_category_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_secondary_category_new[%s] to asplog succeed",
                   im_res_print.feed_secondary_category_new().c_str());
        //news_style_super
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_news_style_super_list, feed_attention_tmp);
        im_res_print.set_feed_news_style_super(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_news_style_super[%s] to asplog succeed",
                   im_res_print.feed_news_style_super().c_str());
        //news_style_super_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_news_style_super_list_new, feed_attention_tmp);
        im_res_print.set_feed_news_style_super_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_news_style_super_new[%s] to asplog succeed",
                   im_res_print.feed_news_style_super_new().c_str());
        // attention_dislike
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_dislike_list, feed_attention_tmp);
        im_res_print.set_feed_attention_dislike(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_dislike[%s] to asplog succeed",
                   im_res_print.feed_attention_dislike().c_str());
        //attention_video
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_video_list, feed_attention_tmp);
        im_res_print.set_feed_attention_video(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_video[%s] to asplog succeed",
                   im_res_print.feed_attention_video().c_str());
        ubmonitor::add_monitor_item(feed_attention_tmp.length(), "%s.%s.HHTAGSsrcid.%d", 
                "UmsProcessModule", ubmonitor::UMS_ATTENTION_VIDEO_SIZE, td.aspreq_data.src_id[0]);
        //attention_video2
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_video2_list, feed_attention_tmp);
        im_res_print.set_feed_attention_short_recent_click(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_recent_click[%s] to asplog succeed",
                   im_res_print.feed_attention_short_recent_click().c_str());
        // video_category
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_video_category_list, feed_attention_tmp);
        im_res_print.set_feed_video_category(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_video_category[%s] to asplog succeed",
                   im_res_print.feed_video_category().c_str());
        // video_sub_category
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_video_sub_category_list, feed_attention_tmp);
        im_res_print.set_feed_video_sub_category(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_video_sub_category[%s] to asplog succeed",
                   im_res_print.feed_video_sub_category().c_str());
        //attention_video_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_video_list_new, feed_attention_tmp);
        im_res_print.set_feed_attention_video_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_video_new[%s] to asplog succeed",
                   im_res_print.feed_attention_video_new().c_str());
        //attention_video2_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_attention_video2_list_new, feed_attention_tmp);
        im_res_print.set_feed_attention_short_recent_click_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_attention_short_recent_click_new[%s] to asplog succeed",
                   im_res_print.feed_attention_short_recent_click_new().c_str());
        // video_category_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_video_category_list_new, feed_attention_tmp);
        im_res_print.set_feed_video_category_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_video_category_new[%s] to asplog succeed",
                   im_res_print.feed_video_category_new().c_str());
        // video_sub_category_new
        feed_attention_tmp.clear();
        ums_items_to_string(ums_attr.ums_video_sub_category_list_new, feed_attention_tmp);
        im_res_print.set_feed_video_sub_category_new(feed_attention_tmp.c_str());
        CDEBUG_LOG("set feed_video_sub_category_new[%s] to asplog succeed",
                   im_res_print.feed_video_sub_category_new().c_str());
        static const uint32_t MAX_LEN = 32;
        char grade_str[MAX_LEN] = {0};
        int ret_value = 0;
        ret_value = snprintf(grade_str, MAX_LEN, "%u", td._ums_advanced_user);
        if (ret_value >= sizeof(grade_str) || ret_value < 0){
            CWARNING_LOG("user grade size is more than [%u]", sizeof(grade_str));
        } else {
            im_res_print.set_ums_user_grade(grade_str);
            CDEBUG_LOG("res ums user grade[%u]", td._ums_advanced_user);
        }
    } catch (...) {
        CWARNING_LOG("set_feed_attention_asplog failed");
        return -1;
    }

    try {
        UmsProcessQueryCtx* ums_ctx =
            dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
        if (ums_ctx == NULL) {
            CWARNING_LOG( "UmsProcessQueryCtx is null");
            return -1;
        }
       
        if (g_switches_on(ums_add_lite_taskuser_newuser)) {
            const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
            bsl::string fuwtype_active_string;
            fuwtype_active_string.clear();

            // 将极速版任务系统dau用户标识set到fuwtype字段
            fuwtype_active_string.appendf("#");
            fuwtype_active_string.appendf("%s", ums_attr.lite_taskuser_is_active_df.c_str());
                
            // 将极速版任务系统付费用户标识set到fuwtype字段
            if (g_switches_on(add_lite_taskuser_is_new)) {
                fuwtype_active_string.appendf("#");
                fuwtype_active_string.appendf("%s", std::to_string(ums_attr.lite_taskuser_is_new).c_str());
            }

            // 将付费调起用户标识set到fuwtype字段
            if (g_switches_on(enable_parse_is_external_invoke)) {
                fuwtype_active_string.appendf("#%s", TD(q_ctx).aspreq_data.is_external_invoke);
            }

            // 将个性化追打茧房 mapsize set到fuwtype字段
            if (g_switches_on(enable_ue_threshold_asplog)) {
                fuwtype_active_string.appendf("#%zu#%zu", TD(q_ctx).ue_entity_threshold_map.size(), TD(q_ctx).ue_trade_threshold_map.size());
            }

            // 将个好看新用户is_haokan_new_user set到fuwtype字段
            if (g_switches_on(enable_haokan_new_user_floor_strategy)) {
                fuwtype_active_string.appendf("#%u", TD(q_ctx).aspreq_data.is_haokan_new_user);
            }

            im_res_print.set_bdapp_fuwtype(fuwtype_active_string.c_str());
            CDEBUG_LOG("record ums bdapp_fuwtype and lite is_active_df[%s]", fuwtype_active_string.c_str()); 
        }
        im_res_print.set_bdapp_fau("");
    } catch (...) {
        CWARNING_LOG("set_ums_bdapp_asplog failed");
        return -1;
    }

    if (g_switches_on(asp_record_ums_feed_browsing_time)) {
        try {
            uint32_t clk_num_last_pv = 0;
            uint32_t browsing_time_last_pv = 0;
            static const uint32_t FEED_STAY_TIME_MAX_SIZE = 8;
            static const uint32_t MAX_CLK_NUM_LAST_PV = 99;
            static const uint32_t MAX_BROWSING_TIME_LAST_PV = 99999;
            char feed_clk_stay_time_str[FEED_STAY_TIME_MAX_SIZE + 1] = {'\0'};
            
            if (g_switches_on(asp_record_usa_browsing_time_v2)) {
                CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
                aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
                browsing_time_last_pv = (uint32_t)aspreq_data.usa_browsing_time_last_pv;

                try {
                    base::StringSplitter sp(aspreq_data.feed_upload_clk.c_str(), '#');        
                    while (sp) {
                        std::string clk_field1(sp.field(), sp.length());
                        if (clk_field1 == "1") {
                            ++clk_num_last_pv;
                        }
                        ++sp;
                    }
                } catch (...) {
                    CWARNING_LOG("split feed_upload_clk[%s] failed!", 
                            aspreq_data.feed_upload_clk.c_str());
                }
                CDEBUG_LOG("asp_log clk_num_last_pv[%u],usa_browsing_time_last_pv[%u]",
                        clk_num_last_pv, browsing_time_last_pv);
            }
            clk_num_last_pv = std::min(clk_num_last_pv, MAX_CLK_NUM_LAST_PV);
            browsing_time_last_pv = std::min(browsing_time_last_pv, MAX_BROWSING_TIME_LAST_PV);
            
            // 上次pv资讯浏览总时长#上次pv资讯点击数
            int ret = snprintf(feed_clk_stay_time_str, FEED_STAY_TIME_MAX_SIZE, "%u#%u", browsing_time_last_pv, clk_num_last_pv);
            if (ret >= 0 && ret <= FEED_STAY_TIME_MAX_SIZE) {
                im_res_print.set_feed_clk_stay_time(feed_clk_stay_time_str);
                CDEBUG_LOG("asp record feed_clk_stay_time[%s]", feed_clk_stay_time_str);
            } else {
                CWARNING_LOG("asp record snprintf error");
            }
        } catch (...) {
            CWARNING_LOG("asp set feed_clk_stay_time failed");
        }
    }

    return 0;
}

// 判断是否是视频mt_id
bool ResponseProcessModule::is_video_mtid(uint32_t mt_id) {
    
    std::set<uint32_t> video_mtid_set;
    video_mtid_set.insert(SB_ERECT_VIDEO_DOWNLOAD_STYLENO);
    video_mtid_set.insert(SB_ERECT_VIDEO_SYTLENO);
    video_mtid_set.insert(APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO);
    video_mtid_set.insert(SB_WAP_BIG_PIC_VIDEO_STYLENO);
    
    if (g_switches_on(enable_add_open_screen_video_mt)) {
        video_mtid_set.insert(BES_OPEN_SCREEN_VIDEO_LINK);
        video_mtid_set.insert(BES_OPEN_SCREEN_VIDEO_DOWNLOAD);
    } 

    if (video_mtid_set.find(mt_id) == video_mtid_set.end()) {
        CDEBUG_LOG("mtid[%u] not video_mt_id", mt_id);
        return false;
    }

    return true;
}

// 程序化创意基于竞胜能力的组合退场，组合物料胜出情况打印asp
int ResponseProcessModule::set_program_idea_stage1_compete_info(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    std::map<uint64_t, program_idea_compete_info_t>& program_idea_compete_quit_map = 
            TD(q_ctx).aspreq_data.program_idea_compete_quit_map;
    uint32_t prog_comb_truncate_num = 1;
    if (PD()->program_conf->has_program_params()) {
        const ProgramDesc& program_prams = PD()->program_conf->program_params();
        prog_comb_truncate_num = program_prams.program_idea_compete_quit_comb_num();
    }
    
    try {
        b2log::ProgStageOneCompeInfo* program_stage1_compete_info = 
                im_res_print.mutable_program_stage1_compete_info();
        std::map<uint64_t, program_idea_compete_info_t>::iterator 
                iter_item = program_idea_compete_quit_map.begin();
        uint32_t comb_idx = 0;
        bsl::string prog_pic_id_str;
        for (; iter_item != program_idea_compete_quit_map.end() && comb_idx < prog_comb_truncate_num;) {
            prog_pic_id_str.clear();
            program_idea_compete_info_t& prog_idea_comb_mat = iter_item->second;
            for (uint32_t i = 0; i < prog_idea_comb_mat.program_pic_id.size(); ++i) {
                if (i == 0) {
                    prog_pic_id_str.appendf("%lu", prog_idea_comb_mat.program_pic_id[i]);
                } else {
                    prog_pic_id_str.appendf(",%lu", prog_idea_comb_mat.program_pic_id[i]);
                }
                CDEBUG_LOG("add program pic id[%lu]", prog_idea_comb_mat.program_pic_id[i]);
            }
            
            int max_comb_len = 1024;
            char prog_comb_str[max_comb_len];
            if (is_video_mtid(prog_idea_comb_mat.mt_id)) {
                snprintf(prog_comb_str, max_comb_len, "%lu#%lu", prog_idea_comb_mat.program_title_id,
                        prog_idea_comb_mat.program_video_id);
            } else {
                snprintf(prog_comb_str, max_comb_len, "%lu#%s", prog_idea_comb_mat.program_title_id,
                        prog_pic_id_str.c_str());
            }

            uint32_t prog_comb_sign_tmp[2];
            creat_sign_fs64(prog_comb_str, strlen(prog_comb_str),
                    &prog_comb_sign_tmp[0], &prog_comb_sign_tmp[1]);
            uint64_t prog_comb_id = ((uint64_t)(prog_comb_sign_tmp[0]) << 32) | prog_comb_sign_tmp[1];
            std::string is_win = boost::lexical_cast<string>(prog_idea_comb_mat.is_win);

            program_stage1_compete_info->add_comb_id(prog_comb_id);
            program_stage1_compete_info->add_is_victory(is_win.c_str());
            CDEBUG_LOG("asp_log print ideaid[%lu],comb_id[%s],comb_id64[%lu],is_win[%s]",
                    prog_idea_comb_mat.idea_id, prog_comb_str, prog_comb_id, is_win.c_str());

            ++iter_item;
            ++comb_idx;
        }
        
    } catch (...) {
       CWARNING_LOG("program_stage1_compete_info asp_log print failed!");
    }
    
    return 0;
}

int ResponseProcessModule::ums_items_to_string(
        const vector<ums_common_item> & ums_common_item_list,
        bsl::string& asp_info_tmp) {
    try {
        uint32_t fill_count = 0;
        size_t size = ums_common_item_list.size();
        size = size > MAX_FEED_UMS_ITEM_NUM ? MAX_FEED_UMS_ITEM_NUM : size;
        for (size_t i = 0; i < size; i++) {
            if (ums_common_item_list[i].term[0] != '\0') {
                fill_count += strlen(ums_common_item_list[i].term);
                if (fill_count > MAX_FEED_UMS_TERM_LEN) {
                    break;
                }
                if (i == 0) {
                    asp_info_tmp.appendf("%s", ums_common_item_list[i].term);
                } else {
                    asp_info_tmp.appendf("%%02");
                    asp_info_tmp.appendf("%s", ums_common_item_list[i].term);
                }
            }
        }
        if (asp_info_tmp.empty()) {
            asp_info_tmp.appendf("-");
        }
    } catch (...) {
        CWARNING_LOG("array_items_to_string failed");
        return -1;
    }
    return 0;
}

im::remix::remix_ret_t ResponseProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

int ResponseProcessModule::set_odin_tieba_profile_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        b2log::FeedProfile* asplog_info = im_res_print.mutable_feedprofile();
        if (asplog_info == NULL) {
            CWARNING_LOG("im_res_print.feedprofile is null");
            return -1;
        }
        // to be deleted
        asplog_info->set_total_profile("-");
        asplog_info->set_fid_profile("-");
        asplog_info->set_ideaid_profile("-");
        asplog_info->set_mtid_profile("-");
        asplog_info->set_cmatch_profile("-");
        asplog_info->set_rank_profile("-");
        asplog_info->set_cmatch_rank_profile("-");
        asplog_info->set_title_profile("-");
        asplog_info->set_word_profile("-");
    } catch (...) {
        CWARNING_LOG("set_odin_tieba_profile_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_zhidao_info_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }
        union_title->set_forum_id(aspreq_data.tieba_info.forum_id);
        union_title->set_forum_name(aspreq_data.tieba_info.forum_name);
        union_title->set_forum_dir(aspreq_data.tieba_info.forum_dir);
        union_title->set_forum_second_dir(aspreq_data.tieba_info.forum_second_dir);
        union_title->set_thread_title(aspreq_data.tieba_info.thread_title);
        CDEBUG_LOG("set_zhidao_info_asplog succeed. forum_idi->tag[%s] forum_name->keyword[%s] "
                       "forum_dir->page_trade1[%s] forum_second_dir->page_trade2[%s] thread_title->pre_query[%s]",
               union_title->forum_id().c_str(),
               union_title->forum_name().c_str(),
               union_title->forum_dir().c_str(),
               union_title->forum_second_dir().c_str(),
               union_title->thread_title().c_str());
    } catch (...) {
            CWARNING_LOG("set_zhidao_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_raw_data_info_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }
        union_title->set_forum_name(aspreq_data.tieba_info.forum_name);
        union_title->set_forum_dir(aspreq_data.tieba_info.forum_dir);
        union_title->set_forum_second_dir(aspreq_data.tieba_info.forum_second_dir);
        CDEBUG_LOG("set_raw_data_info_asplog succeed. raw_data1[%s] raw_data2[%s] raw_data3[%s]",
               union_title->forum_dir().c_str(),
               union_title->forum_second_dir().c_str(),
               union_title->forum_name().c_str());
    } catch (...) {
            CWARNING_LOG("set_raw_data_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_ei_query_info_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }
        union_title->set_forum_dir(aspreq_data.tieba_info.forum_dir);
        union_title->set_forum_second_dir(aspreq_data.tieba_info.forum_second_dir);
        union_title->set_forum_name(aspreq_data.tieba_info.forum_name);
        CDEBUG_LOG("set_ei_query_info_asplog succeed. user_query:[%s] user_baidu_view:[%s] user_union_view:[%s]",
            union_title->forum_dir().c_str(),
            union_title->forum_second_dir().c_str(),
            union_title->forum_name().c_str());
    } catch (...) {
            CWARNING_LOG("set_ei_query_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_translate_info_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }
        std::string translate_field_analysis_srcids = PD()->global_params_conf->translate_field_analysis_srcids();
        if (is_src_in_config(translate_field_analysis_srcids, aspreq_data.src_id[0])) {
            union_title->set_forum_dir(aspreq_data.tieba_info.forum_dir);
            CDEBUG_LOG("set_translate_info_asplog succeed.forum_dir->translate_tag[%s]",union_title->forum_dir().c_str());
        }
    } catch (...) {
            CWARNING_LOG("set_translate_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_interest_tag_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }
        if (aspreq_data.is_video_aiqiyi) {
            union_title->set_forum_name(aspreq_data.tieba_info.forum_name);
            CDEBUG_LOG("set_interest_tag_asplog succeed.forum_name->interest_tag[%s]", union_title->forum_name().c_str());
            if (g_switches_on(enable_aiqiyi_video_tag)) {
                union_title->set_forum_dir(aspreq_data.tieba_info.forum_dir);
                CDEBUG_LOG("set_interest_tag_asplog succeed.forum_dir->video_tag[%s]", union_title->forum_dir().c_str());
            }
        }
    } catch (...) {
            CWARNING_LOG("set_interest_tag_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_gif_flag_asplog(
        im::remix::QueryContext* q_ctx,
        advt_data_t& adv_data,
        b2log::ImAdResField& im_res_print) {
    try {
        CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::NovelChapter *novel_chapter = im_res_print.mutable_novel_chapter();
        if (novel_chapter == NULL) {
            CWARNING_LOG("set_gif_flag_asplog is null");
            return -1;
        }
        if (aspreq_data.is_pc_raw_data_item) {
            novel_chapter->set_cno(std::to_string((adv_data.is_gif)).c_str());
            CDEBUG_LOG("set_gif_flag_asplog succeed.is_gif is[%s]", novel_chapter->cno().c_str());
        }
    } catch (...) {
        CWARNING_LOG("set_gif_flag_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::set_nov_chapter_info_asplog(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        b2log::ImAdResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::NovelChapter *novel_chapter = im_res_print.mutable_novel_chapter();
        if (novel_chapter == NULL) {
            CWARNING_LOG("novel_chapter is null");
            return -1;
        }
        if (aspreq_data.is_noval_profile) {
            novel_chapter->set_cno(aspreq_data.chapter_info.cno);
            novel_chapter->set_chapter_title(aspreq_data.chapter_info.chapter_title);
            novel_chapter->set_fontsize(aspreq_data.chapter_info.fontsize);
            novel_chapter->set_pagespeed(aspreq_data.chapter_info.pagespeed);
            if (g_switches_on(enable_parse_novel_info)) {
               novel_chapter->set_fontszie_level(aspreq_data.chapter_info.fontsize_level);
               novel_chapter->set_novel_readbg(aspreq_data.chapter_info.novel_readBg);
               novel_chapter->set_novel_brightlevel(aspreq_data.chapter_info.novel_brightLevel);
               novel_chapter->set_novel_linespace(aspreq_data.chapter_info.novel_lineSpace);
               novel_chapter->set_novel_flipstyle(aspreq_data.chapter_info.novel_flipStyle);
               CDEBUG_LOG("set_nov_info_asplog succeed.fontsize_level is[%d] readbg is[%s] bright_level is[%d] linespace is [%s] flipstyle is [%s]", novel_chapter->fontszie_level(), novel_chapter->novel_readbg().c_str(), novel_chapter->novel_brightlevel(), novel_chapter->novel_linespace().c_str(), novel_chapter->novel_flipstyle().c_str());
            }

            if (g_switches_on(add_novel_source_id_pv_again_to_asp)) {
                novel_chapter->set_novel_sourceid(aspreq_data.chapter_info.novel_sourceId);
                novel_chapter->set_pv_again(aspreq_data.chapter_info.pv_again); 
                CDEBUG_LOG("set_nov_info_asplog succeed. novel_sourceId is [%s], pv_again is [%u]", novel_chapter->novel_sourceid().c_str(), novel_chapter->pv_again());
            }
            
            if (g_switches_on(enable_add_novel_important_key_to_asp)) {
                novel_chapter->set_novel_duration(aspreq_data.chapter_info.novel_duration);
                novel_chapter->set_rfmtype(aspreq_data.chapter_info.rfmtype); 
                novel_chapter->set_new_chapter_id(aspreq_data.chapter_info.new_chapter_id); 
                CDEBUG_LOG("set_nov_info_asplog succeed. new_chapter_id is [%s], novel_duration is [%u], rfmtype is [%u]", 
                    novel_chapter->new_chapter_id().c_str(), novel_chapter->novel_duration(), novel_chapter->rfmtype());
            }
            
            if (g_switches_on(enable_add_novel_interval_to_asp)) {
                novel_chapter->set_novel_force_time_interval(adv_data.novel_force_time_interval);
                novel_chapter->set_novel_adv_page_interval(adv_data.novel_adv_page_interval); 
                novel_chapter->set_novel_adv_time_interval(adv_data.novel_adv_time_interval); 
                CDEBUG_LOG("set_nov_info_asplog succeed. novel_force_time_interval is [%u], novel_adv_page_interval is [%u], novel_adv_time_interval is [%u]", 
                    novel_chapter->novel_force_time_interval(), novel_chapter->novel_adv_page_interval(), novel_chapter->novel_adv_time_interval());
            }

            CDEBUG_LOG("set_nov_chapter_info_asplog succeed.cno is[%s] title is[%s] size is[%s] speed is[%s]", novel_chapter->cno().c_str(), novel_chapter->chapter_title().c_str(), novel_chapter->fontsize().c_str(), novel_chapter->pagespeed().c_str());
        }
    } catch (...) {
            CWARNING_LOG("set_nov_chapter_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_feed_xiangqing_info_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        b2log::UnionTitle *union_title = im_res_print.mutable_union_title();
        if (union_title == NULL) {
            CWARNING_LOG("union_title is null");
            return -1;
        }

        char thread_title[FEED_MAX_QUERY_LEN] = {'\0'};
        char forum_dir[FEED_MAX_QUERY_LEN] = {'\0'};
        char forum_second_dir[FEED_MAX_QUERY_LEN] = {'\0'};
        char forum_name[FEEDAS_NEWS_ATTENTION_LEN] = {'\0'};

        if (aspreq_data.content_title[0] != '\0') {
            snprintf(thread_title, sizeof(thread_title), "%s", aspreq_data.content_title);
            snprintf(forum_dir, sizeof(forum_dir), "%s", aspreq_data.news_category);
            snprintf(forum_second_dir, sizeof(forum_second_dir), "%s",
                    aspreq_data.news_sub_category);
            snprintf(forum_name, sizeof(forum_name), "%s", aspreq_data.news_attention);
        } else if (aspreq_data.video_title[0] != '\0') {
            snprintf(thread_title, sizeof(thread_title), "%s", aspreq_data.video_title);
            snprintf(forum_dir, sizeof(forum_dir), "%s", aspreq_data.video_first_level_trade);
            snprintf(forum_second_dir, sizeof(forum_second_dir), "%s",
                    aspreq_data.video_second_level_trade);
            if (g_switches_on(set_forum_name_video_tag)) {
                snprintf(forum_name, sizeof(forum_name), "%s", aspreq_data.video_tag);
                CDEBUG_LOG("set_forum_name_video_tag:[%s]", forum_name);
            }
        } else if (aspreq_data.bes_arti_title[0] != '\0') {
            //asplog设置bes_arti_id字段到forum_id
            if (g_switches_on(asplog_set_bes_arti_id)) {
                char forum_id[FEED_MAX_QUERY_LEN] = {'\0'};
                if (strlen(aspreq_data.bes_arti_id) == 0 || aspreq_data.bes_arti_id[0] == '\0') {
                    //bes_arti_id字段为空
                    CDEBUG_LOG("in set_feed_xiangqing_info_asplog (ResponseProcessModule) bes_arti_id is NULL");
                } else {
                    //bes_arti_id字段不为空
                    if (snprintf(forum_id, sizeof(forum_id), "%s", aspreq_data.bes_arti_id) < 0) {
                        //snprintf失败，不进行bes_arti_id赋值
                        CWARNING_LOG("snprintf bes_arti_id to forum_id error");
                    } else {
                        //snprintf成功，进行bes_arti_id赋值
                        union_title->set_forum_id(forum_id);
                        CDEBUG_LOG("in set_feed_xiangqing_info_asplog (ResponseProcessModule) "
                                         "set bes_arti_id to forum_id succeed. forum_id[%s]",
                                          union_title->forum_id().c_str());
                    }
                }
            }

            if (g_switches_on(asplog_set_bes_arti_author_id)) {
                snprintf(forum_second_dir, sizeof(forum_second_dir), "%s", aspreq_data.bes_arti_author_id);
            }

            snprintf(thread_title, sizeof(thread_title), "%s", aspreq_data.bes_arti_title);
            snprintf(forum_dir, sizeof(forum_dir), "%s", aspreq_data.bes_arti_category);
            snprintf(forum_name, sizeof(forum_name), "%s", aspreq_data.bes_arti_label);
        } else {
            CDEBUG_LOG("feed xiangqing info is empty");
            return -1;
        }

        union_title->set_thread_title(thread_title);
        union_title->set_forum_dir(forum_dir);
        union_title->set_forum_second_dir(forum_second_dir);
        union_title->set_forum_name(forum_name);

        CDEBUG_LOG("set_feed_xiangqing_info_asplog succeed. title[%s] first category[%s] "
                       "second category[%s] attention[%s]",
            union_title->thread_title().c_str(),
            union_title->forum_dir().c_str(),
            union_title->forum_second_dir().c_str(),
            union_title->forum_name().c_str());
    } catch (...) {
            CWARNING_LOG("set_feed_xiangqing_info_asplog failed");
            return -1;
    }
    return 0;
}

int ResponseProcessModule::set_user_other_attribute_to_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
                GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        if (upin_ctx == NULL) {
            CWARNING_LOG("UpinProcessQueryCtx is null");
            return -1;
        }
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
        bsl::string applist;
        for (uint32_t idx = 0; idx < wise_dt_attr_info.dt_applist.size() && idx < MAX_ASPLOG_USER_APP_NUM; idx++) {
            applist.appendf("%s,", wise_dt_attr_info.dt_applist[idx].app_name);
        }
        b2log::ErisedUserProfile* erised_user_profile = im_res_print.mutable_erised_user_profile();
        if (applist.empty()) {
            erised_user_profile->set_dt_applist("-");
        } else {
            erised_user_profile->set_dt_applist(applist.c_str());
        }
        erised_user_profile->set_dt_applist_new(STR_DEFAULT(wise_dt_attr_info.dt_applist_new.c_str(), "-"));
        CDEBUG_LOG("add_dt_applist_new_asplog succeed, dt_applist_new[%s]", 
                       erised_user_profile->dt_applist_new().c_str()); 
        for (int i = 0; i < wise_dt_attr_info.dt_applist_hfreq_vector.size(); i++) {
            erised_user_profile->add_dt_applist_hfreq(wise_dt_attr_info.dt_applist_hfreq_vector[i]);
            CDEBUG_LOG("add dt_applist_hfreq[%lu]", wise_dt_attr_info.dt_applist_hfreq_vector[i]);
        }
        for (int i = 0; i < wise_dt_attr_info.dt_applist_lfreq_vector.size() && i < MAX_APPLIST_LFREQ_NUM; i++) {
            erised_user_profile->add_dt_applist_lfreq(wise_dt_attr_info.dt_applist_lfreq_vector[i]);
            CDEBUG_LOG("add dt_applist_lfreq[%lu]", wise_dt_attr_info.dt_applist_lfreq_vector[i]);
        }
        CDEBUG_LOG("add_dt_applist_freq list succeed, hfreq_vector size[%u], lfreq_vector_size[%u]",
                wise_dt_attr_info.dt_applist_hfreq_vector.size(),
                wise_dt_attr_info.dt_applist_lfreq_vector.size());
        erised_user_profile->set_dt_constellation(static_cast<uint32_t>
                (wise_dt_attr_info.constellation_id));
        erised_user_profile->set_dt_stage(static_cast<uint32_t>(wise_dt_attr_info.stage_id));
        erised_user_profile->set_dt_asset(static_cast<uint32_t>(wise_dt_attr_info.asset_id));
        erised_user_profile->set_dt_trade(static_cast<uint32_t>(wise_dt_attr_info.trade_id));
        erised_user_profile->set_dt_educational_level(static_cast<uint32_t>
                (wise_dt_attr_info.educational_level_id));
        erised_user_profile->set_dt_job(static_cast<uint32_t>(wise_dt_attr_info.job_id));
        erised_user_profile->set_dt_income(static_cast<uint32_t>(wise_dt_attr_info.income_id));
        erised_user_profile->set_dt_consumption(static_cast<uint32_t>
                (wise_dt_attr_info.consumption_id));
        bsl::string dt_consum_intent;
        for (size_t idx = 0; idx < wise_dt_attr_info.dt_consum_intent_list.size(); ++idx) {
            if (idx == 0) {
                dt_consum_intent.appendf("%u", wise_dt_attr_info.dt_consum_intent_list[idx]);
            } else {
                dt_consum_intent.appendf(",%u", wise_dt_attr_info.dt_consum_intent_list[idx]);
            }
        }
        erised_user_profile->set_dt_consum_intent(dt_consum_intent.c_str());
        bsl::string dt_deviceinfo = wise_dt_attr_info.dt_deviceinfo.empty() ? "-" : wise_dt_attr_info.dt_deviceinfo;
        uint32_t dt_agepoint = static_cast<uint32_t>(wise_dt_attr_info.agepoint_id);
        if (g_switches_on(dt_agepoint_to_asplog)) {
            erised_user_profile->set_dt_agepoint(dt_agepoint);
        }
        CDEBUG_LOG("set_user_other_attribute_to_asplog succeed. dt_agepoint[%u] "
                "dt_constellation[%u] dt_stage[%u] dt_asset[%u] dt_trade[%u] "
                "dt_educational_level[%u] dt_job[%u] dt_income[%u] dt_consumption[%u] "
                "dt_deviceinfo[%s] dt_applist[%s] dt_consum_intent[%s]",
                erised_user_profile->dt_agepoint(), erised_user_profile->dt_constellation(),
                erised_user_profile->dt_stage(), erised_user_profile->dt_asset(),
                erised_user_profile->dt_trade(), erised_user_profile->dt_educational_level(),
                erised_user_profile->dt_job(), erised_user_profile->dt_income(),
                erised_user_profile->dt_consumption(), dt_deviceinfo.c_str(),
                erised_user_profile->dt_applist().c_str(), erised_user_profile->dt_consum_intent().c_str());

    }  catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    }catch (...) {
        CWARNING_LOG("set_user_other_attribute_to_asplog failed");
        return -1;
    }
    return 0;
}
int ResponseProcessModule::set_video_profile_info_to_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        UpinProcessQueryCtx* upin_ctx =
                dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        if (upin_ctx == NULL) {
            CWARNING_LOG("UpinProcessQueryCtx is null");
            return -1;
        }
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
        im_res_print.set_video_profile_weekday_clks(STR_DEFAULT(wise_dt_attr_info.video_profile_weekday_clks.c_str(), "-"));
        im_res_print.set_video_profile_daytime_clks(STR_DEFAULT(wise_dt_attr_info.video_profile_daytime_clks.c_str(), "-"));
        im_res_print.set_video_profile_gapday_clks(STR_DEFAULT(wise_dt_attr_info.video_profile_gapday_clks.c_str(), "-"));
        CDEBUG_LOG("set_video_profile_info_to_asplog succeed. video_profile_weekday_clks[%s] "
                   "video_profile_daytime_clks[%s] video_profile_gapday_clks[%s]",
                    im_res_print.video_profile_weekday_clks().c_str(),
                    im_res_print.video_profile_daytime_clks().c_str(),
                    im_res_print.video_profile_gapday_clks().c_str());
    } catch (...) {
        CWARNING_LOG("set_video_profile_info_to_asplog failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::need_simulation_pblog(
        im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, 0, "q_ctx is NULL");
    return TD(q_ctx).aspreq_data.need_simulation_info;
}

int ResponseProcessModule::record_simulation_pblog(
        im::remix::QueryContext *q_ctx) {
            
    if (!q_ctx) {
        return -1;
    }
    if (!need_simulation_pblog(q_ctx)) {
        return im::remix::REMIX_GO_ON;
    }
    ThreadData& td = TD(q_ctx);

    int remain_adv = 0;
    record_simulation_pblog_query(q_ctx);
    {
        baidu::feedas::SimulationPblog* simulation_pblog = TD(q_ctx).simulation_pblog;
        CHECK_STAT((simulation_pblog != NULL), -1, "simulation_pblog is null");
        adv_list_t* advlist = &(TD(q_ctx).simulation_advlist);
        std::set<uint64_t> com_idea_dedup_set;

        if (g_switches_on(enable_sort_multarget_score_loc)) {
            advlist->sort(multarget_cpm_compare);
            uint32_t i = 1;
            for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter, ++i) {
                advt_data_t* adv = *iter;
                adv->multarget_sort_loc = i;
                CDEBUG_LOG("ideaid[%lu] loc[%lu], multarget score loc", adv->idea_id, adv->multarget_sort_loc);
            }
        }

        if (g_switches_on(record_predictor_cache_to_simulation) && td.pcache_info.update_predictor_cache_redis) {
            CDEBUG_LOG("start record predictor_cache to simulation");
            if (record_predictor_cache_to_simulation(q_ctx, simulation_pblog) != 0) {
                CWARNING_LOG("record predictor_cache to simulation failed");
            }
        }

        if (g_switches_on(add_simulation_win_ad)) {
            src_res_t& src_res = TD(q_ctx).src_adv_res;
            for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
                src_adv_t& src_info = src_res.src_info[src_idx];
                adv_list_t& show_advlist = src_info.src_advlist;
                adv_list_t::iterator it = show_advlist.begin();
                for (; it != show_advlist.end(); ++it) {
                    com_idea_dedup_set.insert((*it)->com_idea_id);
                }
            }
        }

        for (adv_list_t::iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            if ((*iter) == NULL) {
                continue;
            }
            bool is_win_ad = false;
            if (g_switches_on(add_simulation_win_ad)) {
                if (com_idea_dedup_set.find((*iter)->com_idea_id) != com_idea_dedup_set.end()) {
                    is_win_ad = true;
                }
            }
            baidu::feedas::SimulationAdv* simulation_adv = simulation_pblog->add_simulation_adv();
            record_simulation_pblog_adv(q_ctx, simulation_adv, *iter, is_win_ad);
            if (g_switches_on(clear_simulation_on)){
                if ((*iter)->filter_id == 0 || (*iter)->filter_id == SRC_SHOW_ADV_NUM) {
                    remain_adv++;
                    simulation_pblog->add_remain_idea_list((*iter)->idea_id);
                }
            }
        }
        if (!g_switches_on(clear_simulation_on)){
            adv_list_t* multi_advlist = &(TD(q_ctx).multi_simulation_advlist);
            for (adv_list_t::iterator iter = multi_advlist->begin(); iter != multi_advlist->end(); ++iter) {
                bool is_win_ad = false;
                if (g_switches_on(add_simulation_win_ad)) {
                    if (com_idea_dedup_set.find((*iter)->com_idea_id) != com_idea_dedup_set.end()) {
                        is_win_ad = true;
                    }
                }

                baidu::feedas::SimulationAdv* simulation_adv = simulation_pblog->add_multi_simulation_adv();
                record_simulation_pblog_adv(q_ctx, simulation_adv, *iter, is_win_ad);
                if ((*iter)->filter_id == 0) {
                    remain_adv++;
                }
            }
        } else{
            KaiwuProcessQueryCtx* kaiwu_ctx =
                dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
            IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
            if (kaiwu_ctx && intent_ctx){
                const uap::utility::ei_transformer::mizong::UserLocations* user_locations;
                if (g_switches_on(add_new_intent) && td._is_req_intent) {
                    user_locations = &intent_ctx->_kaiwu_attr.kaiwu_user_locations;
                } else {
                    user_locations = &kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations;
                }
                if (user_locations->current_locations_size() > 0) {
                    uap::utility::ei_transformer::mizong::Location* location = simulation_pblog->mutable_cur_location();
                    if (location) {
                        location->CopyFrom(user_locations->current_locations(0));
                        CDEBUG_LOG("add location:%s", location->DebugString().c_str());
                    }
                }
            }
        }
    }
    TD(q_ctx).simulation_pblog->set_res_num(remain_adv);

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(TD(q_ctx).simulation_pblog) != 0) {
        CDEBUG_LOG("fail to record simulation log");
    } else {
        CDEBUG_LOG("success record simulation log");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_simulation", TD(q_ctx).simulation_pblog) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::need_auto_diagnose_pblog(
        im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, 0, "q_ctx is NULL");
    if (TD(q_ctx).aspreq_data.need_auto_diagnose_info) {
        ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
        CHECK_STAT(cur_ctx != NULL, 0, "cur_ctx is NULL");
    }
    return TD(q_ctx).aspreq_data.need_auto_diagnose_info;
}

int ResponseProcessModule::record_auto_diagnose_pblog(
        im::remix::QueryContext *q_ctx) {

    if (!q_ctx) {
        return -1;
    }
    if (need_auto_diagnose_pblog(q_ctx) != 1) {
        return im::remix::REMIX_GO_ON;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    baidu::feedas::auto_diagnose_log::AutoDiagnosePblog* auto_diagnose_pblog = td.auto_diagnose_pblog;
    CHECK_STAT((auto_diagnose_pblog != NULL), -1, "auto_diagnose_pblog is null");
    CHECK_STAT((aspreq_data.search_id != NULL), -1, "search_id is null");
    baidu::feedas::auto_diagnose_log::Common* common = auto_diagnose_pblog->mutable_common();
    
    common->set_product_name("feed");
    common->set_module_name("feedas");
    common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    common->set_timestamp(td.time_stamp * 1000);

    for (int i = 0; i < aspreq_data.src_num; ++i) {
        auto_diagnose_pblog->add_src_id(aspreq_data.src_id[i]);
        auto_diagnose_pblog->add_cmatch(aspreq_data.cmatch[i]);
        CDEBUG_LOG("auto_diagnose_pblog src_id[%u], cmatch[%u]",
                aspreq_data.src_id[i], aspreq_data.cmatch[i]);
    }

    std::map<uint64_t, uint32_t> unit2user_map;
    std::map<uint64_t, std::map<uint32_t, uint32_t> > unit_filter_map;
    std::map<uint64_t, uint32_t> unit_midbid_map;
    std::map<uint64_t, double > unit_mincpm_map;
    std::map<uint64_t, uint32_t> unit_ctrq_map;
    std::map<uint64_t, uint32_t> unit_roiq_map;
    std::map<uint64_t, uint32_t> unit_deeproiq_map;
    std::map<uint64_t, uint32_t> unit_eplayq_map;
    std::map<uint64_t, double>   unit_ue_loss_map;
    std::map<uint64_t, float>   unit_reach_adjust_coe_map;
    std::map<uint32_t, uint32_t> temp;

    adv_list_t* advlist = &(TD(q_ctx).auto_diagnose_advlist);

    for (adv_list_t::iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            continue;
        }
        if (g_switches_on(diagnose_pblog_fix)) {
            if (unit_filter_map.find(adv->unit_id) == unit_filter_map.end()) {
                unit2user_map[adv->unit_id] = adv->user_id;
                temp.clear();
                temp.insert(make_pair(adv->filter_id, 1));
                unit_filter_map.insert(make_pair(adv->unit_id, temp));
            } else if (unit_filter_map[adv->unit_id].find(adv->filter_id) == unit_filter_map[adv->unit_id].end()) {
                unit2user_map[adv->unit_id] = adv->user_id;
                unit_filter_map[adv->unit_id].insert(make_pair(adv->filter_id, 1));
                CDEBUG_LOG("diagnose pblog fix unit[%lu] fid[%u]", adv->unit_id, adv->filter_id);
            } else {
                ++unit_filter_map[adv->unit_id][adv->filter_id];
            }
        } else {
            if (unit_filter_map.find(adv->unit_id) == unit_filter_map.end() ||
                    unit_filter_map[adv->unit_id].find(adv->filter_id) == unit_filter_map[adv->unit_id].end()) {
                unit2user_map[adv->unit_id] = adv->user_id;
                temp.clear();
                temp.insert(make_pair(adv->filter_id, 1));
                unit_filter_map.insert(make_pair(adv->unit_id, temp));
            } else {
                ++unit_filter_map[adv->unit_id][adv->filter_id];
            }
        }
        
        if (adv->minbid > 0 && unit_midbid_map.find(adv->unit_id) == unit_midbid_map.end()) {
            unit_midbid_map[adv->unit_id] = adv->minbid;
        }
        
        if (adv->mincpm > EPSILON && unit_mincpm_map.find(adv->unit_id) == unit_mincpm_map.end()) {
            unit_mincpm_map[adv->unit_id] = adv->mincpm;
        }

        if (adv->ctrq > 0 && unit_ctrq_map.find(adv->unit_id) == unit_ctrq_map.end()) {
            unit_ctrq_map[adv->unit_id] = adv->ctrq;
        }

        if (adv->roiq > 0 && unit_roiq_map.find(adv->unit_id) == unit_roiq_map.end()) {
            unit_roiq_map[adv->unit_id] = adv->roiq;
        }
        
        if (adv->deeproiq > 0 && unit_deeproiq_map.find(adv->unit_id) == unit_deeproiq_map.end()) {
            unit_deeproiq_map[adv->unit_id] = adv->deeproiq;
        }

        if (adv->eplayq > 0 && unit_eplayq_map.find(adv->unit_id) == unit_eplayq_map.end()) {
            unit_eplayq_map[adv->unit_id] = adv->eplayq;
        }

        if (adv->ue_loss > EPSILON && unit_ue_loss_map.find(adv->unit_id) == unit_ue_loss_map.end()) {
            unit_ue_loss_map[adv->unit_id] = adv->ue_loss;
        }

        if (adv->reach_adjust_coe > EPSILON
                && unit_reach_adjust_coe_map.find(adv->unit_id) == unit_reach_adjust_coe_map.end()) {
            unit_reach_adjust_coe_map[adv->unit_id] = adv->reach_adjust_coe;
        }
        CDEBUG_LOG("auto diagnose info, unit_id[%lu], filter_id[%u], minbid[%u], " \
                "mincpm[%lf], ctrq[%u], roiq[%u], deeproiq[%u], eplayq[%u], " \
                "ue_loss[%lf], reach_adjust_coe[%f]", adv->unit_id, adv->filter_id,
                adv->minbid, adv->mincpm, adv->ctrq, adv->roiq, adv->deeproiq,
                adv->eplayq, adv->ue_loss, adv->reach_adjust_coe);

    }

    std::map<uint64_t, std::map<uint32_t, uint32_t> >::iterator mit = unit_filter_map.begin();
    for (; mit != unit_filter_map.end(); ++mit) {
        baidu::feedas::auto_diagnose_log::AutoDiagnoseAdv* auto_diagnose_adv =
            auto_diagnose_pblog->add_auto_diagnose_adv();
        if (NULL == auto_diagnose_adv) {
            CWARNING_LOG("auto_diagnose_adv_item is NULL");
            continue;
        }
        auto_diagnose_adv->set_unit_id(mit->first);
        auto_diagnose_adv->set_user_id(unit2user_map[mit->first]);

        if (unit_midbid_map.find(mit->first) != unit_midbid_map.end()) {
            auto_diagnose_adv->set_minbid(unit_midbid_map[mit->first]);
        } else {
            auto_diagnose_adv->set_minbid(0);
        }

        if (unit_mincpm_map.find(mit->first) != unit_mincpm_map.end()) {
            auto_diagnose_adv->set_mincpm(unit_mincpm_map[mit->first]);
        } else {
            auto_diagnose_adv->set_mincpm(0);
        }

        if (unit_ctrq_map.find(mit->first) != unit_ctrq_map.end()) {
            auto_diagnose_adv->set_ctrq(unit_ctrq_map[mit->first]);
        } else {
            auto_diagnose_adv->set_ctrq(0);
        }

        if (unit_roiq_map.find(mit->first) != unit_roiq_map.end()) {
            auto_diagnose_adv->set_roiq(unit_roiq_map[mit->first]);
        } else {
            auto_diagnose_adv->set_roiq(0);
        }

        if (unit_deeproiq_map.find(mit->first) != unit_deeproiq_map.end()) {
            auto_diagnose_adv->set_deeproiq(unit_deeproiq_map[mit->first]);
        } else {
            auto_diagnose_adv->set_deeproiq(0);
        }

        if (unit_eplayq_map.find(mit->first) != unit_eplayq_map.end()) {
            auto_diagnose_adv->set_eplayq(unit_eplayq_map[mit->first]);
        } else {
            auto_diagnose_adv->set_eplayq(0);
        }

        if (unit_ue_loss_map.find(mit->first) != unit_ue_loss_map.end()) {
            auto_diagnose_adv->set_ue_loss(unit_ue_loss_map[mit->first]);
        } else {
            auto_diagnose_adv->set_ue_loss(0);
        }

        if (unit_reach_adjust_coe_map.find(mit->first) != unit_reach_adjust_coe_map.end()) {
            auto_diagnose_adv->set_reach_adjust_coe(unit_reach_adjust_coe_map[mit->first]);
        } else {
            auto_diagnose_adv->set_reach_adjust_coe(0);
        }

        for (std::map<uint32_t, uint32_t>::iterator it = mit->second.begin(); it != mit->second.end(); ++it) {
            baidu::feedas::auto_diagnose_log::FilterInfo* filter_info = auto_diagnose_adv->add_filter_info();
            filter_info->set_filter_id(it->first);
            filter_info->set_filter_num(it->second);
            CDEBUG_LOG("filter info filter_id[%u], filter_num[%u]", it->first, it->second);
        }
        CDEBUG_LOG("auto_diagnose_adv filter_info_size[%u]", auto_diagnose_adv->filter_info_size());
    }
    CDEBUG_LOG("auto_diagnose_pblog:%s", TD(q_ctx).auto_diagnose_pblog->DebugString().c_str());

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(TD(q_ctx).auto_diagnose_pblog) != 0) {
        CDEBUG_LOG("fail to record auto diagnose log");
    } else {
        CDEBUG_LOG("success record auto_diagnose log");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_auto_diagnose", TD(q_ctx).auto_diagnose_pblog) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::record_bes_req_dump_pblog(
        im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    // common
    baidu::feedas::bes_req_dump_pblog::Common* mutable_common = td.bes_req_dump->mutable_common();
    mutable_common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    mutable_common->set_timestamp(td.time_stamp * 1000);

    // from
    td.bes_req_dump->set_from("AS");

    // search_id
    std::string dump_search_id = "";
    dump_search_id += aspreq_data.adx_request_id; // minos
    dump_search_id += "\t";
    dump_search_id += aspreq_data.search_id; // as
    td.bes_req_dump->set_search_id(dump_search_id.c_str());
    CDEBUG_LOG("bes_req_dump: %s", td.bes_req_dump->ShortDebugString().c_str());

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(td.bes_req_dump) != 0) {
        CDEBUG_LOG("fail to record bes req dump");
    } else {
        CDEBUG_LOG("success record bes req dump");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_req_dump", td.bes_req_dump) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::record_bes_near_line_pblog(
        im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* bes_near_line_ptr = td.bes_near_line_pblog;

    // common
    baidu::feedas::bes_near_line_pblog::Common* common = bes_near_line_ptr->mutable_common();
    common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    common->set_timestamp(td.time_stamp * 1000);

    // req info
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        bes_near_line_ptr->add_src_id(aspreq_data.src_id[i]);
        bes_near_line_ptr->add_cmatch(aspreq_data.cmatch[i]);
        CDEBUG_LOG("bes_near_line_pblog src_id[%u], cmatch[%u]",
                aspreq_data.src_id[i], aspreq_data.cmatch[i]);
    }
    bes_near_line_ptr->set_app_sid(aspreq_data.chargelog[0].app_sid);
    bes_near_line_ptr->set_tu(aspreq_data.chargelog[0].tu);

    //device id
    baidu::feedas::bes_near_line_pblog::ReqId* add_req_id_1 = bes_near_line_ptr->add_reqid();
    add_req_id_1->set_id_type(DUMP_DEVICE_ID);
    add_req_id_1->set_id_value(aspreq_data.device_id);

    baidu::feedas::bes_near_line_pblog::ReqId* add_req_id_2 = bes_near_line_ptr->add_reqid();
    add_req_id_2->set_id_type(DUMP_CUID);
    add_req_id_2->set_id_value(aspreq_data.mob_cuid);

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(td.bes_near_line_pblog) != 0) {
        CDEBUG_LOG("fail to record bes_near_line_pblog");
    } else {
        CDEBUG_LOG("success record bes_near_line_pblog");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_near_line_pblog", td.bes_near_line_pblog) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::record_as_sort_advlist_pblog(
        im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* as_sort_advlist_ptr = td.as_sort_advlist_pblog;

    // common
    baidu::feedas::bes_near_line_pblog::Common* common = as_sort_advlist_ptr->mutable_common();
    common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    common->set_timestamp(td.time_stamp * 1000);

    // req info
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        as_sort_advlist_ptr->add_src_id(aspreq_data.src_id[i]);
        as_sort_advlist_ptr->add_cmatch(aspreq_data.cmatch[i]);
        CDEBUG_LOG("as_sort_advlist_pblog src_id[%u], cmatch[%u]",
                aspreq_data.src_id[i], aspreq_data.cmatch[i]);
    }
    as_sort_advlist_ptr->set_app_sid(aspreq_data.chargelog[0].app_sid);
    as_sort_advlist_ptr->set_tu(aspreq_data.chargelog[0].tu);

    //device id
    baidu::feedas::bes_near_line_pblog::ReqId* add_req_id_1 = as_sort_advlist_ptr->add_reqid();
    add_req_id_1->set_id_type(DUMP_DEVICE_ID);
    add_req_id_1->set_id_value(aspreq_data.device_id);

    baidu::feedas::bes_near_line_pblog::ReqId* add_req_id_2 = as_sort_advlist_ptr->add_reqid();
    add_req_id_2->set_id_type(DUMP_CUID);
    add_req_id_2->set_id_value(aspreq_data.mob_cuid);

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(td.as_sort_advlist_pblog) != 0) {
        CDEBUG_LOG("fail to record as_sort_advlist_pblog");
    } else {
        CDEBUG_LOG("success record as_sort_advlist_pblog");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_sort_advlist_pblog", td.as_sort_advlist_pblog) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::record_simulation_pblog_query(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    baidu::feedas::SimulationPblog* simulation_pblog = td.simulation_pblog;
    CHECK_STAT((simulation_pblog != NULL), -1, "simulation_pblog is null");
    CHECK_STAT((aspreq_data.search_id != NULL), -1, "search_id is null");

    baidu::feedas::Common* common = simulation_pblog->mutable_common();
    common->set_product_name("fengchao");
    common->set_module_name("feedas");
    common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    common->set_timestamp(td.time_stamp * 1000);

    // src_id, cmatch, req_num
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        simulation_pblog->add_src_id(FLAGS_new_nl_platform ? (aspreq_data.src_id[i] * 10 + 1) : aspreq_data.src_id[i]);
        simulation_pblog->add_cmatch(FLAGS_new_nl_platform ? (aspreq_data.cmatch[i] * 10 + 1): aspreq_data.cmatch[i]);
        simulation_pblog->add_req_num(aspreq_data.req_num[i]);
    }

    // ovlexp_info
    if (td.ovlexp_info != NULL) {
        int expid_num = td.ovlexp_info->exp_ids_size();
        const char* expids[MAX_OVL_EXPID_NUM];
        for (int p = 0; p < expid_num && p < MAX_OVL_EXPID_NUM; ++p) {
            expids[p] = td.ovlexp_info->exp_ids(p);
        }
        qsort(expids, expid_num, sizeof(expids[0]), _strcmp);
        for (int i = 0; i < expid_num && i < MAX_OVL_EXPID_NUM; i++) {
            if (expids[i] != NULL) {
                simulation_pblog->add_ovlexp_id_list(STR_DEFAULT(expids[i], "-"));
            }
        }
    }

    // age_id, gender_id
    UpinProcessQueryCtx* upin_process_q_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (upin_process_q_ctx != NULL) {
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_process_q_ctx->get_wise_dt_attr_info();
        simulation_pblog->set_dt_age_id(td.new_age_v2_id > 0 ? td.new_age_v2_id : td.age_v2_id);
        simulation_pblog->set_dt_gender_id(wise_dt_attr_info.gender_id);
    }
    simulation_pblog->set_pid(aspreq_data.region_idx[0]);
    simulation_pblog->set_cid(aspreq_data.region_idx[1]);
    simulation_pblog->set_nettype(aspreq_data.nettype);
    simulation_pblog->set_os_id(aspreq_data.os_id);
    simulation_pblog->set_gid(td.gid);
    simulation_pblog->set_pre_pv_win_ratio(aspreq_data.pre_pv_win_ratio);
    simulation_pblog->set_truncate_num(td.truncate_num);
    simulation_pblog->set_refresh_count(aspreq_data.refresh_count);
    simulation_pblog->set_refresh_state(aspreq_data.refresh_state);
    if (g_switches_on(bes_smart_crowd_freq_control)) {
        for(std::unordered_map<uint32_t, uint32_t>::iterator iter = td.bes_freq_control_tag.begin(); iter != td.bes_freq_control_tag.end(); iter++){
            uint32_t tag = iter->first;
            uint32_t freq_type = iter->second;
            baidu::feedas::BesFreqControlTag* bes_freq_control = simulation_pblog->add_bes_freq_control_tag();
            if (bes_freq_control != NULL) {
                bes_freq_control->set_tag(tag);
                bes_freq_control->set_freq_type(freq_type);
                CDEBUG_LOG("bes_freq_control tag[%u] freq_type[%u]", tag, freq_type);
            }
        }
    }

    if (g_switches_on(simulation_cuid)) {
        if (aspreq_data.is_app_req && aspreq_data.mob_cuid[0] != 0) {
            simulation_pblog->set_cuid_info(aspreq_data.mob_cuid);
        } else {
            if (aspreq_data.baidu_id[0] != 0) {
                simulation_pblog->set_cuid_info(aspreq_data.baidu_id);
            }
        }
    }

    simulation_pblog->set_tu(aspreq_data.chargelog[0].tu);
    simulation_pblog->set_app_sid(aspreq_data.chargelog[0].app_sid);

    if (g_switches_on(bes_feedas_log_update_cache)) {
        simulation_pblog->set_cache_type(td.adv_cache_type);
        CDEBUG_LOG("cache_asynch_session_label(simulation): set cache_type[%u]", td.adv_cache_type);
    }
    if (g_switches_on(simulation_add_is_feed_async_ad)) {
        simulation_pblog->set_is_feed_async_ad(td.aspreq_data.is_feed_async_ad);
    }
    simulation_pblog->set_min_cpm(td.aspreq_data.min_cpm);
    CDEBUG_LOG("add_simulation_min_cpm(simulation): set min_cpm[%lu]", td.aspreq_data.min_cpm);
    if (g_switches_on(bes_feedas_log_update_simulation)) {
        simulation_pblog->set_device_id(td.aspreq_data.device_id);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set device_id[%s]", td.aspreq_data.device_id);
    }
    simulation_pblog->set_bes_deviceid_pv(td.bes_deviceid_pv);
    CDEBUG_LOG("bes_support_simu_log(simulation): set bes_deviceid_pv[%d]", td.bes_deviceid_pv);
    
    //媒体底价adcpm打点
    if (g_switches_on(bes_under_cpm_simu_log)) {
        double tmp_bes_under_cpm = 0.0;
        if (!td.bes_cpm_thr_list.empty()) {
            //前面已经排好序了，取list第一位
            tmp_bes_under_cpm = td.bes_cpm_thr_list[0];
        }
        simulation_pblog->set_bes_under_cpm(tmp_bes_under_cpm);
        CDEBUG_LOG("bes_simulation_log: set bes_under_cpm[%.1f]", tmp_bes_under_cpm);
    }

    // 补余标记
    if (g_switches_on(bes_boost_explore_switch_2)) {
        simulation_pblog->set_bes_pv_need_backfill_support(td._bes_pv_need_backfill_support);
        CDEBUG_LOG("add_bes_boost_log: bes_pv_need_backfill_support[%u]",
                td._bes_pv_need_backfill_support);
    }

    // 补余标记的补充
    if (g_switches_on(bes_backfill_flag_update)) {
        bsl::string bes_cpm_thr_list_str;
        bes_cpm_thr_list_str.clear();
        for (size_t i = 0; i < td.bes_cpm_thr_list.size(); ++i) {
            bes_cpm_thr_list_str.appendf("%.1f_", td.bes_cpm_thr_list[i]); 
        }
        simulation_pblog->set_bes_cpm_thr_list(bes_cpm_thr_list_str.c_str());
        simulation_pblog->set_bes_pv_backfill_truncate_num(td._bes_pv_backfill_truncate_num);
        simulation_pblog->set_bes_pv_backfill_adcpm_sum(td._bes_pv_backfill_adcpm_sum);
        CDEBUG_LOG("bes_backfill_flag_update: "
                "bes_cpm_thr_list[%s] bes_pv_backfill_truncate_num[%u] bes_pv_backfill_adcpm_sum[%llu]",
                bes_cpm_thr_list_str.c_str(), td._bes_pv_backfill_truncate_num, td._bes_pv_backfill_adcpm_sum);
    }

    // 设备ID是否为空打点
    if (g_switches_on(deviceid_null_filter_simu_log)) {
        simulation_pblog->set_deviceid_null(td._deviceid_null);
        CDEBUG_LOG("Device_null_simulation_log: device_null[%u]", td._deviceid_null);
    }

    // 下载链路追投打点
    if (g_switches_on(enable_persuit_log)) {
        simulation_pblog->set_is_use_persuit_comp(td._is_use_persuit_comp);
        CDEBUG_LOG("is_use_persuit_comp_simu: persuit_comp_level[%u]", td._is_use_persuit_comp);
    }

    // 七猫上的竞品信息打点
    if (g_switches_on(bes_qimao_comp_simu_log)) {
        simulation_pblog->set_comp_price(td.aspreq_data.comp_price);
        CDEBUG_LOG("qimao_competitor_price_simu: comp_price_simu[%u]", td.aspreq_data.comp_price);
    }

    // 竞败数据打点
    if (g_switches_on(bes_compet_boost_v2)) {
        simulation_pblog->set_compet_status(td._compet_status);
        simulation_pblog->set_compet_price(td._compet_price);
        simulation_pblog->set_compet_boost_v1(td._compet_boost_v1);
        simulation_pblog->set_compet_fc_ratio(td._compet_fc_ratio);
        CDEBUG_LOG("compet_simu_log: compet_status[%u], compet_price[%lu], "
                "compet_boost_v1[%u], compet_fc_ratio[%.2f]",
                td._compet_status, td._compet_price, td._compet_boost_v1, td._compet_fc_ratio);
    }
    
    if (g_switches_on(bes_compet_boost)) {
        simulation_pblog->set_compet_status(td._compet_status);
        simulation_pblog->set_compet_price(td._compet_price);
        CDEBUG_LOG("compet_simu_log: compet_status[%u], compet_price[%lu]",
                td._compet_status, td._compet_price);
    }

    if (g_switches_on(mt_comp_level_simu_log)) {
        simulation_pblog->set_pv_mt_comp_whitelist(td._pv_mt_comp_whitelist);
        simulation_pblog->set_pv_mt_comp_blacklist(td._pv_mt_comp_blacklist);
        simulation_pblog->set_bes_adcpm_flow_type(td.bes_adcpm_flow_type);
        CDEBUG_LOG("mt_comp_level_simu: pv_mt_comp_whitelist[%u], pv_mt_comp_blacklist[%u] "
                "bes_adcpm_flow_type[%u]", td._pv_mt_comp_whitelist, td._pv_mt_comp_blacklist,
                td.bes_adcpm_flow_type);
    }

    if (g_switches_on(increase_ratios_into_simu_log)) {
        bsl::string logstr;
        logstr.clear();
        for (std::vector<std::pair<std::string, float> >::iterator it = td.aspreq_data.increase_ratios.begin();
                    it != td.aspreq_data.increase_ratios.end(); it++) {
            logstr.appendf("%s#%.2f_", it->first.c_str(), it->second);
        }
        simulation_pblog->set_bes_shop_increase_ratios(logstr.c_str());
        CDEBUG_LOG("bes_shop_increase_ratios_simu: bes_shop_increase_ratios[%s]",
                logstr.c_str());
    }

    if (g_switches_on(mobads_comp_info_simu_log)) {
        std::string mobads_info_str = "#";
        if (td.aspreq_data.mobads_info_vec.empty()) {
            CDEBUG_LOG("mobads_info_vec is empty");
        } else {
            for (std::vector<std::string>::iterator it = aspreq_data.mobads_info_vec.begin();
                    it != aspreq_data.mobads_info_vec.end(); it++) {
                mobads_info_str += *it;
                mobads_info_str += "#";
            }
        }
        simulation_pblog->set_mobads_info_str(mobads_info_str.c_str());
        CDEBUG_LOG("mobads_info_str_simu add mobads_info_str[%s]", mobads_info_str.c_str());

        std::string comp_info_str = "#";
        if (td.aspreq_data.compet_info_vec.empty()) {
            CDEBUG_LOG("compet_info_vec is empty");
        } else  {
            for (std::vector<std::string>::iterator it = aspreq_data.compet_info_vec.begin();
                    it != aspreq_data.compet_info_vec.end(); it++) {
                comp_info_str += *it;
                comp_info_str += "#";
            }
        }
        simulation_pblog->set_comp_info_str(comp_info_str.c_str());
        CDEBUG_LOG("comp_info_str_simu add comp_info_str[%s]", comp_info_str.c_str());
    }


    if (g_switches_on(bes_mvp_top_support_simu_log)) {
        simulation_pblog->set_bes_pv_need_top_support(td._bes_pv_need_top_support);
        CDEBUG_LOG("bes_mvp_top_support_simu: bes_pv_need_top_support[%u]", td._bes_pv_need_top_support);
    }

    if (g_switches_on(bes_boost_tu_blacklist)) {
       simulation_pblog->set_bes_boost_black_support_type(td._bes_boost_black_support_type);
       CDEBUG_LOG("bes_boost_tu_blacklist: bes_boost_black_support_type[%u]",
               td._bes_boost_black_support_type);
    }

    if (g_switches_on(bes_mvp_update_v6)) {
        simulation_pblog->set_bes_flow_adcpm_type(td._bes_flow_adcpm_type);
        CDEBUG_LOG("bes_flow_adcpm_type: bes_flow_adcpm_type[%u]", td._bes_flow_adcpm_type);
    }

    if (g_switches_on(enable_low_bid_bsroiq_replace_asroiq)) {
        simulation_pblog->set_bes_pv_bsroiq_replace_asroiq(td._bes_pv_bsroiq_replace_asroiq);
        simulation_pblog->set_bes_adv_bsroiq_replace_asroiq(td._bes_adv_bsroiq_replace_asroiq);
        CDEBUG_LOG("bes_pv_bsroiq_replace_asroiq[%u] bes_adv_bsroiq_replace_asroiq[%u]", 
                td._bes_pv_bsroiq_replace_asroiq, td._bes_adv_bsroiq_replace_asroiq);
    }

    if (g_switches_on(bes_change_gfp)) {
       simulation_pblog->set_bes_flow_price_methon(td._bes_flow_price_methon);
       simulation_pblog->set_cpx_price_ratio(td._cpx_price_ratio);
       CDEBUG_LOG("bes_flow_price_methon[%u] cpx_price_ratio[%.2f]",
               td._bes_flow_price_methon, td._cpx_price_ratio); 
    }

    if (g_switches_on(add_bes_boost_log)) {
        simulation_pblog->set_bes_pv_need_strong_support(td._bes_pv_need_strong_support);
        simulation_pblog->set_bes_pv_need_cpm_support(td._bes_pv_need_cpm_support);
        simulation_pblog->set_bes_pv_support_sort(td._bes_pv_support_sort_target);
        CDEBUG_LOG("add_bes_boost_log: "
                "bes_pv_need_strong_support[%u] bes_pv_need_cpm_support[%u] bes_pv_support_sort[%u]", 
                td._bes_pv_need_strong_support, 
                td._bes_pv_need_cpm_support, 
                td._bes_pv_support_sort_target);
    }
    
    if (g_switches_on(bes_support_cpm_decay_new)) {
        simulation_pblog->set_bes_pv_need_under_cpm(td._bes_pv_need_under_cpm);
        CDEBUG_LOG("add_bes_boost_log: bes_pv_need_under_cpm[%u]", td._bes_pv_need_under_cpm);
    }

    if (g_switches_on(bes_support_v2)) {
        simulation_pblog->set_bes_pv_need_coldboost_support(td._bes_pv_need_coldboost_support);
        CDEBUG_LOG("bes_support_v2-simu: "
                "bes_pv_need_coldboost_support[%u]", td._bes_pv_need_coldboost_support);
    }

    if (g_switches_on(add_simulation_win_ad)) {
        simulation_pblog->set_channel_id(td.aspreq_data.channel_id);
        simulation_pblog->set_app_version(td.aspreq_data.app_version);
    }
    if (g_switches_on(bes_boost_explore_switch)) {
        simulation_pblog->set_bes_boost_pv_level(td._bes_boost_pv_level);
        CDEBUG_LOG("bes_boost_pv_level[%u] into simulation", td._bes_boost_pv_level);
    }

    if (g_switches_on(enable_looklike_crowds_simulation)) {
        bsl::string lookalike_crowds_ids;
        lookalike_crowds_ids.clear();
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
            if (intent_ctx) {
                uint32_t lookalike_crowds_ids_len = intent_ctx->_looklike_crowds.size();
                for (int i = 0; i < lookalike_crowds_ids_len; ++i) {
                    lookalike_crowds_ids.appendf("%u_", intent_ctx->_looklike_crowds[i].tag_id());
                }
            }
        }
        simulation_pblog->set_looklike_crowds(lookalike_crowds_ids.c_str());
        CDEBUG_LOG("looklike_crowds [%s] into simulation", lookalike_crowds_ids.c_str());
    }

    if (g_switches_on(enable_user_understand_signal_xbox)) {
        simulation_pblog->set_device_first_pv_interval_days(td._device_first_pv_interval_days);
        CDEBUG_LOG("set device_first_pv_interval_days[%d] into simulation", 
            simulation_pblog->device_first_pv_interval_days());
    }

    if (g_switches_on(enable_trochi_in_simu)) {
        simulation_pblog->set_trochi_index(td.aspreq_data.bes_stra.trochi_index);
        CDEBUG_LOG("simultaion trochi_index is [%u]", td.aspreq_data.bes_stra.trochi_index);
    }
    
    if (g_switches_on(enable_besl_in_simu)) {
        simulation_pblog->set_bes_level(td.aspreq_data.bes_stra.bes_level);
        CDEBUG_LOG("simultaion bes_level is [%u]", td.aspreq_data.bes_stra.bes_level);
    }

    simulation_pblog->set_cvt_crowd(td.cvt_crowd());
    CDEBUG_LOG("set cvt_crowd[%d] into simulation", td.cvt_crowd());
    
    NearlineOptions op;
    if (0 == op.load(TD(q_ctx))) {
        simulation_pblog->set_cache_lookalike_tag(op.similar_pop_tag());
    }

    if (g_switches_on(add_iad_ex_query_to_simu)) {
        // 713且query长度小于40（20个中文，覆盖99%的pv）的落simulation
        if (td.aspreq_data.cmatch[0] == PHONE_MANUFACTURER_CMATCH
                && strcmp(td.aspreq_data.befor_minning_original_query, "bes") != 0 
                && strlen(td.aspreq_data.befor_minning_original_query) <= SIMULATION_QUERY_MAX_SIZE) {
            simulation_pblog->set_befor_minning_original_query(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("simulation befor_minning_original_query: %s", simulation_pblog->befor_minning_original_query().c_str());
        }

        for (int i = 0; i < td.aspreq_data.iad_ex_list.size() && i < MAX_IAD_EX_SIMU_SIZE; ++i) {
            simulation_pblog->add_iad_ex(td.aspreq_data.iad_ex_list[i]);
            CDEBUG_LOG("simulation iad_ex[%d]: %llu", i, simulation_pblog->iad_ex(i));
        }
    }

    return 0;
}

int ResponseProcessModule::record_simulation_pblog_adv(
        im::remix::QueryContext *q_ctx,
        baidu::feedas::SimulationAdv* simulation_adv,
        advt_data_t* adv, bool is_win_ad) {
    CHECK_WARNING_RETURN(q_ctx != NULL && simulation_adv != NULL && adv != NULL);

    simulation_adv->set_user_id(adv->user_id);
    simulation_adv->set_plan_id(adv->plan_id);
    simulation_adv->set_unit_id(adv->unit_id);
    simulation_adv->set_winfo_id(adv->winfo_id);
    simulation_adv->set_idea_id(adv->idea_id);
    simulation_adv->set_word_id(adv->word_id);
    simulation_adv->set_bid(adv->bid());
    simulation_adv->set_minbid(adv->minbid);
    simulation_adv->set_ori_bid(adv->ori_bid);
    simulation_adv->set_bsq_value(adv->bsq_value);
    simulation_adv->set_ctrq(adv->ctrq);
    simulation_adv->set_orig_ctrq(adv->orig_ctrq);
    simulation_adv->set_pricesort_q(adv->pricesort_q);
    simulation_adv->set_price(adv->price());
    simulation_adv->set_vcg_reverse_price(0);
    simulation_adv->set_match_type(adv->match_type);
    simulation_adv->set_word_type(adv->word_type);
    simulation_adv->set_ad_flag(adv->ad_flag);
    simulation_adv->set_filter_id(adv->filter_id);
    simulation_adv->set_word(adv->word);
    simulation_adv->set_target_url(STR_DEFAULT(adv->target_url, "-"));
    simulation_adv->set_title(adv->title);
    simulation_adv->set_desc1(adv->desc1);
    simulation_adv->set_desc2(adv->desc2);

    /*投放类型,账户预算,账户消费,计划预算,计划消费,是否来自词典*/
    simulation_adv->set_delivery_status((uint32_t)adv->delivery_status);
    simulation_adv->set_user_feed_budget(adv->user_feed_budget);
    simulation_adv->set_user_total_consume(adv->user_total_consume);
    simulation_adv->set_plan_feed_budget(adv->plan_feed_budget);
    simulation_adv->set_plan_total_consume(adv->plan_total_consume);
    simulation_adv->set_pass_consume_ratio(adv->pass_consume_ratio);
    simulation_adv->set_all_day_consume_ratio(adv->all_day_consume_ratio);
    simulation_adv->set_coefficient_a(adv->coefficient_a);
    uint32_t is_accelerate_success = adv->is_accelerate_successful ? 1 : 0;
    simulation_adv->set_is_accelerate_successful(is_accelerate_success);
    simulation_adv->set_punish_price_ratio(0);


    simulation_adv->set_bid_ratio(adv->bid_ratio);
    simulation_adv->set_ctr_thr(adv->ctr_thr);
    simulation_adv->set_cpm_thr(adv->cpm_thr);

    simulation_adv->set_ctrq_decay_ratio(adv->ctrq_decay_ratio);

    simulation_adv->set_subject(adv->subject);
    simulation_adv->set_brand(adv->brand);

    simulation_adv->set_roiq(adv->roiq);
    simulation_adv->set_avg_roiq(adv->avg_roiq);
    simulation_adv->set_roiq_bid_ratio(adv->roiq_bid_ratio);
    simulation_adv->set_wconvq(adv->wconvq);
    simulation_adv->set_avg_wconvq(adv->avg_wconvq);
    simulation_adv->set_mt_id(adv->mt_id);
    simulation_adv->set_feed_ori_mt_id(adv->ori_mt_id);
    //ocpc_info_add
    simulation_adv->set_ocpc_bid_ratio(adv->ocpc_bid_ratio); 
    simulation_adv->set_reach_adjust_coe(adv->reach_adjust_coe); 
    simulation_adv->set_price_adjust_coe(adv->price_adjust_coe); 
    simulation_adv->set_ocpc_plus_strategy_type(adv->ocpc_plus_strategy_type); 
    simulation_adv->set_orig_roiq(adv->orig_roiq); 
    simulation_adv->set_is_ocpc_cancel_1stage(adv->is_ocpc_cancel_1stage); 
    simulation_adv->set_video_quality_score(adv->video_quality_score);
    
    if (g_switches_on(com_idea_id_simulation)){
        simulation_adv->set_com_idea_id(adv->com_idea_id);
        CDEBUG_LOG("simulation_adv com_ideaid[%lu] ",
                   adv->com_idea_id);
    }

    if (g_switches_on(simulation_add_bsroiq)) {
        simulation_adv->set_ctcvrq_value(adv->ctcvrq_value);
        simulation_adv->set_bsroiq(adv->bsroiq);
        simulation_adv->set_cpm_transfer(adv->cpm_transfer);
        CDEBUG_LOG("simulation add bsroiq[%u], ctcvrq[%u], " \
                   "cpm_transfer[%lu]",
                   adv->bsroiq,
                   adv->ctcvrq_value,
                   adv->cpm_transfer);
    }

    simulation_adv->set_clkq(adv->clkq);
    simulation_adv->set_orig_clkq(adv->orig_clkq);


    // ocpc
    simulation_adv->set_bid_type(adv->bid_type);
    simulation_adv->set_ocpc_bid(adv->ocpc_bid);
    simulation_adv->set_ocpc_level(adv->ocpc_level);

    simulation_adv->set_src_id(adv->src_id);

    simulation_adv->set_ocpc_click_mode(adv->ocpc_click_mode);

    // add newstyle mts
    std::vector<adrest_newstyle_info_t>::iterator it =
        adv->adrest_newstyle_list.begin();
    for (; it != adv->adrest_newstyle_list.end(); it++) {
        if (it->is_filtered == true) {
            continue;
        }
        simulation_adv->add_newstyle_mts(it->newstyle_id);
    }

    if (g_switches_on(mining_type_to_simulation_log)) {
        simulation_adv->set_mining_type(adv->mining_type);
    }

    simulation_adv->set_ocpm_level(adv->ocpm_level);

    simulation_adv->set_charge_mode(adv->charge_mode);

    if (g_switches_on(add_ubmq_to_als)) {
        simulation_adv->set_ubmq(adv->ori_ubmq);
        CDEBUG_LOG("simulation_adv set idea_id[%lu] ori_ubmq[%u]",
                adv->idea_id, adv->ori_ubmq);
    }
    if (g_switches_on(record_customercenter_info)) {
        simulation_adv->set_ocpc_feedback_type(adv->ocpc_feedback_type);
        simulation_adv->set_ori_reach_adjust_coe(adv->ori_reach_adjust_coe);
        simulation_adv->set_customer_center_reach_adjust_coe(adv->customer_center_reach_adjust_coe);
        simulation_adv->set_customer_center_cpa(adv->customer_center_cpa);
        simulation_adv->set_customer_center_ocpc_bid_avg(adv->customer_center_ocpc_bid_avg);
        simulation_adv->set_customer_center_convert_num(adv->customer_center_convert_num);
    }    

    if (g_switches_on(enable_asn_expand)) {
        simulation_adv->set_is_filtered_forward(adv->is_filtered_forward);
        CDEBUG_LOG("adv[%u] add adv->is_filtered_forward[%u]",
                    adv->idea_id, adv->is_filtered_forward);
    }

    if (g_switches_on(ctrq_flt_to_log)) {
        simulation_adv->set_feedctrq_for_flt(adv->ctrq_flt);
    }

    if (g_switches_on(cpm_pay_type)) {
        simulation_adv->set_pay_type(adv->pay_type);
    }

    if (g_switches_on(enable_sort_multarget_score_loc)) {
        simulation_adv->set_multarget_sort_loc(adv->multarget_sort_loc);
        CDEBUG_LOG("simulation adv[%lu] sort loc:[%lu]", adv->idea_id, adv->multarget_sort_loc);
    }

    if (g_switches_on(assistq_add_simulation_and_asp_log)) {
        if (g_switches_on(enable_split_assistq_request_and_apply)) {
            if (adv->need_apply_assistq_strategy) {
                for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                    baidu::feedas::AssistQ* assistq_log = simulation_adv->add_assist_q();
                    assistq_log->set_valid(adv->assistq_value[i].valid);
                    assistq_log->set_qvalue(adv->assistq_value[i].qvalue);
                    assistq_log->set_bid_ratio(adv->assistq_value[i].params.bid_ratio);
                    assistq_log->set_k(adv->assistq_value[i].params.k);
                    assistq_log->set_model_id(adv->assistq_value[i].model_id);
                    CDEBUG_LOG("adv[%lu] assistq_type[%u] set assistq_log[%s]",
                        adv->winfo_id, i, assistq_log->ShortDebugString().c_str());
                }
            }
        } else if (g_switches_on(assistq_add_model_id_to_simulation_and_asp_log)) {
            for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                baidu::feedas::AssistQ* assistq_log = simulation_adv->add_assist_q();
                assistq_log->set_valid(adv->assistq_value[i].valid);
                assistq_log->set_qvalue(adv->assistq_value[i].qvalue);
                assistq_log->set_bid_ratio(adv->assistq_value[i].params.bid_ratio);
                assistq_log->set_k(adv->assistq_value[i].params.k);
                assistq_log->set_model_id(adv->assistq_value[i].model_id);
                CDEBUG_LOG("adv[%lu] assistq_type[%u] set assistq_log[%s]",
                    adv->winfo_id, i, assistq_log->ShortDebugString().c_str());
            }
            // 追加antiq日志
            if (g_switches_on(enable_bes_antiq_seek)) {
                for (int i = 0; i < PD()->global_params_conf->antiq_num(); ++i) {
                    baidu::feedas::AssistQ* assistq_log = simulation_adv->add_assist_q();
                    assistq_log->set_valid(adv->antiq_value[i].valid);
                    assistq_log->set_qvalue(adv->antiq_value[i].qvalue);
                    assistq_log->set_bid_ratio(0.0);
                    assistq_log->set_k(0.0);
                    assistq_log->set_model_id(adv->antiq_value[i].model_id);
                    CDEBUG_LOG("adv[%lu] antiq_type[%u] set assistq_log[%s]",
                        adv->winfo_id, i, assistq_log->ShortDebugString().c_str());
                }
            }
            // 追加vvq日志
            if (g_switches_on(enable_bes_vvq_seek)) {
                for (int i = 0; i < PD()->global_params_conf->vvq_num(); ++i) {
                    baidu::feedas::AssistQ* assistq_log = simulation_adv->add_assist_q();
                    assistq_log->set_valid(adv->vvq_value[i].valid);
                    assistq_log->set_qvalue(adv->vvq_value[i].qvalue);
                    assistq_log->set_bid_ratio(0.0);
                    assistq_log->set_k(0.0);
                    assistq_log->set_model_id(adv->vvq_value[i].model_id);
                    CDEBUG_LOG("adv[%lu] vvq_type[%u] set assistq_log[%s]",
                        adv->winfo_id, i, assistq_log->ShortDebugString().c_str());
                }
            }
        } else {
            for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
                baidu::feedas::AssistQ* assistq_log = simulation_adv->add_assist_q();
                assistq_log->set_valid(adv->assistq_value[i].valid);
                assistq_log->set_qvalue(adv->assistq_value[i].qvalue);
                assistq_log->set_bid_ratio(adv->assistq_value[i].params.bid_ratio);
                assistq_log->set_k(adv->assistq_value[i].params.k);
                CDEBUG_LOG("adv[%lu] assistq_type[%u] set assistq_log[%s]",
                    adv->winfo_id, i, assistq_log->ShortDebugString().c_str());
            }
        }
    }

    if (g_switches_on(add_new_assistq_info_to_asplog)) {
        bsl::string logstr;
        logstr.clear();
        for (int i = 0; i < PD()->global_params_conf->assistq_num(); ++i) {
            logstr.appendf("%u_%u_%u_", adv->assistq_value[i].model_id, adv->assistq_value[i].qvalue,
                adv->assistq_predictor_type[i]);
        }
        CDEBUG_LOG("adv[%lu] set assistq simulation_log[%s]", adv->unit_id, logstr.c_str());
        simulation_adv->set_new_assistq_info(logstr.c_str());
        simulation_adv->set_need_apply_assistq_strategy(adv->need_apply_assistq_strategy);
    }

    simulation_adv->set_scvr(adv->scvr);
    simulation_adv->set_ori_scvr(adv->ori_scvr);
    
    simulation_adv->set_ad_channel(adv->ad_lib_src);

    
    if(g_switches_on(deviceid_null_filter_simu_log)) {
        simulation_adv->set_trans_type(adv->trans_type);
        CDEBUG_LOG("simu_log->adv user[%llu] get trans_type[%u].", adv->user_id, adv->trans_type);
    }

    if (g_switches_on(ocpc_deep_into_print_simu)) {
        simulation_adv->set_deeproiq(adv->deeproiq);
        simulation_adv->set_is_ocpc_deep(adv->is_ocpc_deep);
        simulation_adv->set_deep_ocpc_bid(adv->deep_ocpc_bid);
        simulation_adv->set_deep_trans_type(adv->deep_trans_type);
        simulation_adv->set_shallow_bid(adv->shallow_bid);
        simulation_adv->set_deep_bid(adv->deep_bid);
        if (g_switches_on(bes_deeptrans_update_simulation)) {
            simulation_adv->set_ocpc_deep_ad_coef(adv->ocpc_deep_ad_coef);
            simulation_adv->set_ocpc_deep_bid_weight(adv->ocpc_deep_bid_weight);
        }
    }
    if (g_switches_on(enable_bes_assistq_simulation)) {
        simulation_adv->set_bes_assistq(adv->bes_assistq);
        simulation_adv->set_bes_assistq_k_val(adv->bes_assistq_k_val);
        CDEBUG_LOG("bes_assistq [%u] bes_assistq_k_val [%f] into simulation", adv->bes_assistq, adv->bes_assistq_k_val);
    }
    if (!g_switches_on(clear_simulation_on)){
        simulation_adv->set_is_authentic_q(adv->is_authentic_q);
        simulation_adv->set_rank(adv->rank);
        simulation_adv->set_is_hit_delivery_plan_exp_dict(0);
        simulation_adv->set_cyc_today(adv->cyc_today);
        simulation_adv->set_is_filter_by_bc(0);
        simulation_adv->set_oc_ori_chrg_speed(adv->oc_ori_chrg_speed);
        simulation_adv->set_oc_chrg_speed(adv->oc_chrg_speed);
        simulation_adv->set_blacklist_status(adv->blacklist_status);
        simulation_adv->set_roi_status(adv->roi_status);
        simulation_adv->set_transfer_ratio(adv->transfer_ratio);
        simulation_adv->set_cpm_ue_thresh(adv->cpm_ue_thresh);
        simulation_adv->set_wctr(adv->wctr);
        simulation_adv->set_roiq_thrd(adv->roiq_thrd);
        simulation_adv->set_wconvq_thrd(0);
        //add vitual mt
        if (FLAGS_process_virtual_mt && g_switches_on(process_virtual_mt)) {
            for (uint32_t i = 0; i < adv->virtual_mt_ids.size(); i++) {
                simulation_adv->add_virtual_mt_ids(adv->virtual_mt_ids[i]);
            }
        }
        if (g_switches_on(simulation_add_bsroiq)) {
            simulation_adv->set_matchtype_priority(adv->matchtype_priority);
        }
        simulation_adv->set_max_roiq(adv->max_roiq); 
        simulation_adv->set_wclkq(adv->wclkq);
        simulation_adv->set_clkq_sort_t(adv->clkq_sort_t);
        simulation_adv->set_pricesort_clkq(adv->pricesort_clkq);
        simulation_adv->set_cookie_brand_ctrq_ratio(adv->cookie_brand_ctrq_ratio);
        simulation_adv->set_ecpc_mode(0); // to be deleted
        if (g_switches_on(enable_cuid_tag_and_user_source)) {
            simulation_adv->set_tag_usersource_cpc_discount_ratio(
                    adv->tag_usersource_cpc_discount_ratio);
            simulation_adv->set_tag_usersource_ocpc_discount_ratio(
                    adv->tag_usersource_ocpc_discount_ratio);
            simulation_adv->set_tag_usersource_discount_type(
                    adv->tag_usersource_discount_type);
        }
    }
    if (g_switches_on(enable_dislikeq_to_ue_loss)) {
        simulation_adv->set_cpm_ue_thresh(adv->cpm_ue_thresh);
        simulation_adv->set_wctr(adv->wctr);
        simulation_adv->set_wclkq(adv->wclkq);
        simulation_adv->set_pricesort_clkq(adv->pricesort_clkq);
        simulation_adv->set_ue_loss(adv->ue_loss);
        simulation_adv->set_wdislikeq(adv->wdislikeq);
        simulation_adv->set_pricesort_dislikeq(adv->pricesort_dislikeq);
        simulation_adv->set_dislikeq_sort_t(adv->dislikeq_sort_t);
    }
    if (g_switches_on(cold_boot_pv_tag_into_simulation)) {
        simulation_adv->set_cold_boot_tag(TD(q_ctx)._cold_boot_info.cold_boot_tag());
        CDEBUG_LOG("add cold_boot_tag[%u] to to simulation log", TD(q_ctx)._cold_boot_info.cold_boot_tag());
    }
    if (g_switches_on(add_rrate_to_log)) {
        CDEBUG_LOG("add rrate[%f] to simulation log", adv->rrate);
        simulation_adv->set_rrate(adv->rrate);
    }
    simulation_adv->set_ad_cpm(adv->ad_cpm);
    simulation_adv->set_word_branch(adv->word_branch);
    if (g_switches_on(log_based_cpm)) {
        simulation_adv->set_dislikeq(adv->dislikeq);
        simulation_adv->set_churn_ratio(TD(q_ctx).cuid_churn_ratio);
        simulation_adv->set_actionq_based_mincpm(0.0); // to be deleted.
    }
    if (g_switches_on(eplayq_simulation_log)) {
        simulation_adv->set_eplayq(adv->eplayq);
        simulation_adv->set_eplayq_loss_cpm_delta(adv->eplayq_loss_cpm_delta);
        CDEBUG_LOG("add eplayq[%u], eplayq_loss_cpm_delta[%f] info to simulation log",
                        adv->eplayq, adv->eplayq_loss_cpm_delta);
    }
    if (g_switches_on(set_new_adv_flag_into_simu_log)) {
        simulation_adv->set_new_adv_flag(adv->new_adv_flag);
        CDEBUG_LOG("idea_id[%lu] add new_adv_flag[%u] info to simulation log",
                        adv->idea_id, adv->new_adv_flag);
    }
    
    simulation_adv->set_is_bes_cold_boot(adv->is_bes_cold_boot);
    CDEBUG_LOG("idea_id[%lu] set adv is_cold_boot[%u] to simu log", 
            adv->idea_id, adv->is_bes_cold_boot);

    // bes simu-排序扶持系数、计费打折系数、报价系数
    simulation_adv->set_adv_sort_ratio(adv->adv_sort_ratio);
    CDEBUG_LOG("idea_id[%lu] set adv adv_sort_ratio[%f] to simu log",
            adv->idea_id, adv->adv_sort_ratio);

    simulation_adv->set_adv_price_ratio(adv->adv_price_ratio);
    CDEBUG_LOG("idea_id[%lu] set adv adv_price_ratio[%f] to simu log",
            adv->idea_id, adv->adv_price_ratio);

    simulation_adv->set_ad_cpm_ratio(adv->ad_cpm_ratio());
    CDEBUG_LOG("idea_id[%lu] set adv ad_cpm_ratio[%f] to simu log",
            adv->idea_id, adv->ad_cpm_ratio());

    simulation_adv->set_bes_support_top1_ratio(adv->bes_support_top1_ratio);
    CDEBUG_LOG("idea_id[%lu] set adv bes_support_top1_ratio[%f] to simu log",
            adv->idea_id, adv->bes_support_top1_ratio);
    
    if (g_switches_on(ideaid_created_time_simulation_log)) {
        simulation_adv->set_ideaid_created_time(adv->ideaid_created_time);
    }
    if (g_switches_on(unitid_created_time_simulation_log)) {
        simulation_adv->set_unitid_created_time(adv->unitid_created_time);
    }
    if(!g_switches_on(add_bes_boost_log)) {
        simulation_adv->set_boost_id(adv->boost_info.boost_id);
        simulation_adv->set_boost_type(adv->boost_info.boost_type);
        simulation_adv->set_boost_target_budget(adv->boost_info.boost_target_budget);
        simulation_adv->set_boost_budget_cost(adv->boost_info.boost_budget_cost);
        simulation_adv->set_is_boost_budget(adv->boost_info.is_boost_budget);
        simulation_adv->set_boost_exit_status(adv->boost_exit_status);
        simulation_adv->set_is_boost_adv(adv->boost_info.is_boost_adv);
        simulation_adv->set_boost_spend_budget(adv->new_boost_spend_budget);
        simulation_adv->set_boost_target_effect(adv->boost_target_effect);
        simulation_adv->set_boost_cpm_delta(adv->boost_cpm_delta);
        simulation_adv->set_trade2_meg(adv->trade2_meg);
    }

    if (g_switches_on(add_simulation_win_ad)) {
        simulation_adv->set_is_win_ad(is_win_ad);
        simulation_adv->set_entity_id(adv->entity_id);
        CDEBUG_LOG("simulation adv[%lu] is in show advlist:[%u]", adv->idea_id, is_win_ad);
    }

    // add_bes_boost_log, 复用手百日志字段
    if (g_switches_on(add_bes_boost_log)) {
        simulation_adv->set_is_need_strong_support(adv->is_need_strong_support);
        simulation_adv->set_is_need_cpm_support(adv->is_need_cpm_support);

        simulation_adv->set_boost_id(adv->bes_boost_info.bes_boost_id);
        if (g_switches_on(bes_support_v2)) {
            if (g_switches_on(bes_boost_explore_switch_2)) {
                simulation_adv->set_boost_type(adv->bes_boost_info.bes_boost_type);
                CDEBUG_LOG("bes_boost_explore_switch_2-add simu, simu_log->adv[%lu], boost_id[%lu] boost_type[%u]",
                        adv->idea_id, adv->bes_boost_info.bes_boost_id, adv->bes_boost_info.bes_boost_type);
            } else {
                simulation_adv->set_boost_type(adv->bes_support_type_new);
                CDEBUG_LOG("bes_support_v2-add simu, simu_log->adv[%lu], boost_id[%lu] boost_type[%u]",
                        adv->idea_id, adv->bes_boost_info.bes_boost_id, adv->bes_support_type_new);
            }
        } else {
            simulation_adv->set_boost_type(adv->bes_support_type);
        }
        simulation_adv->set_boost_target_budget(adv->bes_boost_info.bes_boost_target_budget);
        simulation_adv->set_boost_budget_cost(adv->bes_boost_info.bes_boost_spend_budget);
        simulation_adv->set_boost_cpm_delta((double)adv->bes_cpm_delta);
        simulation_adv->set_boost_spend_budget(adv->bes_boost_info.bes_boost_cpm_spend);
        simulation_adv->set_boost_exit_status(adv->bes_boost_info.bes_boost_exit_status);
        simulation_adv->set_is_boost_adv(adv->bes_boost_info.is_bes_boost_adv);
        CDEBUG_LOG("simu_log->adv[%lu], boost_id[%lu] boost_type[%u] "
                "boost_target_budget[%lu] boost_budget_cost[%lu] "
                "boost_cpm_delta[%.1f] bes_boost_cpm_spend[%d] "
                "boost_exit_status[%u] is_boost_adv[%u]",
                adv->idea_id, adv->bes_boost_info.bes_boost_id, adv->bes_support_type,
                adv->bes_boost_info.bes_boost_target_budget, adv->bes_boost_info.bes_boost_spend_budget,
                (double)adv->bes_cpm_delta, adv->bes_boost_info.bes_boost_cpm_spend, 
                adv->bes_boost_info.bes_boost_exit_status, adv->bes_boost_info.is_bes_boost_adv);
    }
    
    if (g_switches_on(bes_bs_assistq_xbox)) {
        simulation_adv->set_bes_boost_sort_target(adv->bes_boost_info.bes_boost_sort_target);
        simulation_adv->set_bes_boost_bs_cpm_ratio(adv->bes_boost_info.bes_boost_bs_cpm_ratio);
        simulation_adv->set_bes_boost_as_cpm_ratio(adv->bes_boost_info.bes_boost_as_cpm_ratio);
        simulation_adv->set_bes_bs_assistq_qvalue(adv->bs_assistq_qvalue);
        CDEBUG_LOG("simu_log->adv[%lu], boost_sort_target[%u] boost_bs_cpm_ratio[%f] "
                "boost_as_cpm_ratio[%f] bs_assistq_qvalue[%u]", adv->idea_id,
                adv->bes_boost_info.bes_boost_sort_target,
                adv->bes_boost_info.bes_boost_bs_cpm_ratio,
                adv->bes_boost_info.bes_boost_as_cpm_ratio,
                adv->bs_assistq_qvalue);
    }

    if (g_switches_on(bes_boost_explore_switch)) {
        simulation_adv->set_bes_boost_bid_ratio(adv->bes_boost_info.bes_boost_bid_ratio);
        simulation_adv->set_bes_boost_before_bid(adv->bes_boost_info.bes_boost_before_bid);
        simulation_adv->set_bes_boost_after_bid(adv->bes_boost_info.bes_boost_after_bid);
        simulation_adv->set_bes_boost_cpm_delta(adv->bes_boost_info.bes_boost_cpm_delta);
        CDEBUG_LOG("simu_log->adv[%lu], bes_boost_bid_ratio[%.2f] bes_boost_before_bid[%u] "
                "bes_boost_after_bid[%u] bes_boost_cpm_delta[%u]", adv->idea_id,
                adv->bes_boost_info.bes_boost_bid_ratio, adv->bes_boost_info.bes_boost_before_bid,
                adv->bes_boost_info.bes_boost_after_bid, adv->bes_boost_info.bes_boost_cpm_delta);
    }
    if (g_switches_on(bes_boost_explore_switch_2)) {
         simulation_adv->set_bes_boost_eshow(adv->bes_boost_info.bes_boost_eshow);
         simulation_adv->set_bes_boost_click(adv->bes_boost_info.bes_boost_click);
         simulation_adv->set_bes_boost_select_qvalue(adv->bes_boost_info.bes_boost_select_qvalue);
         simulation_adv->set_bes_boost_select_qtype(adv->bes_boost_info.bes_boost_select_qtype);
         simulation_adv->set_bes_boost_deeproiq_thr(adv->bes_boost_info.deeproiq_thr);
         simulation_adv->set_bes_boost_assistq_thr(adv->bes_boost_info.assistq_thr);
         simulation_adv->set_bes_boost_roiq_thr(adv->bes_boost_info.roiq_thr);
         simulation_adv->set_bes_boost_ctrq_thr(adv->bes_boost_info.ctrq_thr);
         simulation_adv->set_bes_boost_bid_delta(adv->bes_boost_info.bes_boost_bid_delta);
         simulation_adv->set_bes_boost_before_price(adv->bes_boost_info.bes_boost_before_price);
         simulation_adv->set_bes_boost_after_price(adv->bes_boost_info.bes_boost_after_price);
         CDEBUG_LOG("simu_log->adv[%lu], bes_boost_eshow[%llu] bes_boost_click[%llu], "
                 "bes_boost_select_qvalue[%u] bes_boost_select_qtype[%u], "
                 "bes_boost_deeproiq_thr[%u] bes_boost_assistq_thr[%u] "
                 "bes_boost_roiq_thr[%u] bes_boost_ctrq_thr[%u], "
                 "bes_boost_bid_delta[%u] bes_boost_before_price[%u] bes_boost_after_price[%u]",
                 adv->idea_id, adv->bes_boost_info.bes_boost_eshow, adv->bes_boost_info.bes_boost_click,
                 adv->bes_boost_info.bes_boost_select_qvalue, adv->bes_boost_info.bes_boost_select_qtype,
                 adv->bes_boost_info.deeproiq_thr, adv->bes_boost_info.assistq_thr,
                 adv->bes_boost_info.roiq_thr, adv->bes_boost_info.ctrq_thr, 
                 adv->bes_boost_info.bes_boost_bid_delta, adv->bes_boost_info.bes_boost_before_price,
                adv->bes_boost_info.bes_boost_after_price); 
    }

    if (g_switches_on(bes_boost_explore_switch_2_fix)) {
        simulation_adv->set_bes_boost_fillback_bid_delta(adv->bes_boost_info.bes_boost_fillback_bid_delta);
        simulation_adv->set_bes_boost_fillback_cpm_delta(adv->bes_boost_info.bes_boost_fillback_cpm_delta);
        CDEBUG_LOG("simu_log->adv[%lu], bes_boost_fillback_bid_delta[%u] bes_boost_fillback_cpm_delta[%llu]", 
                adv->idea_id, adv->bes_boost_info.bes_boost_fillback_bid_delta,
                adv->bes_boost_info.bes_boost_fillback_cpm_delta);
    }

    if (g_switches_on(bes_mvp_update)) {
        simulation_adv->set_bes_support_fillback_rank(adv->bes_support_fillback_rank);
        simulation_adv->set_bes_mvp_budget(adv->bes_mvp_budget);
        simulation_adv->set_bes_mvp_price(adv->bes_mvp_price);
        CDEBUG_LOG("simu_log->adv[%lu], bes_support_fillback_rank[%u] bes_mvp_budget[%llu] bes_mvp_price[%u]",
                adv->idea_id, adv->bes_support_fillback_rank, adv->bes_mvp_budget, adv->bes_mvp_price);
    }

    if (g_switches_on(bes_mvp_update_v5)) {
        simulation_adv->set_bes_near_under_cpm(adv->bes_near_under_cpm);
        CDEBUG_LOG("simu_log->adv[%llu], bes_near_under_cpm[%llu]", adv->idea_id, adv->bes_near_under_cpm);
    }

    if (g_switches_on(bes_mvp_update_v6)) {
        simulation_adv->set_bes_mvp_price_ratio(adv->bes_mvp_price_ratio);
        simulation_adv->set_user_bank(adv->user_bank);
        CDEBUG_LOG("simu_log->adv[%llu], bes_mvp_price_ratio[%.2f] user_bank[%d]", 
                adv->idea_id, adv->bes_mvp_price_ratio, adv->user_bank);
    }

    if (g_switches_on(bes_mvp_update_v7)) {

        simulation_adv->set_tu_bank(adv->tu_bank);
        simulation_adv->set_bes_mvp_save(adv->bes_mvp_save_flag);
        simulation_adv->set_bes_mvp_under_ratio(adv->bes_mvp_under_ratio);
        simulation_adv->set_bes_mvp_push_ratio(adv->bes_mvp_push_ratio);
        simulation_adv->set_bes_mvp_save_ratio(adv->bes_mvp_save_ratio);
        simulation_adv->set_bes_mvp_tu_ratio(adv->bes_mvp_tu_ratio);
        simulation_adv->set_mvp_backfill_select_qvalue(adv->bes_boost_info.mvp_backfill_select_qvalue);
        simulation_adv->set_mvp_backfill_select_qtype(adv->bes_boost_info.mvp_backfill_select_qtype);
        simulation_adv->set_mvp_filled_select_qvalue(adv->bes_boost_info.mvp_filled_select_qvalue);
        simulation_adv->set_mvp_filled_select_qtype(adv->bes_boost_info.mvp_filled_select_qtype);

        CDEBUG_LOG("simu_log->adv[%llu], bes_near_under_cpm[%llu], "
                "bes_mvp_cost[%d] bes_mvp_save[%d], "
                "bes_mvp_under_ratio[%.2f] bes_mvp_push_ratio[%.2f] bes_mvp_save_ratio[%.2f], "
                "bes_mvp_price_ratio[%.2f] user_bank[%d], "
                "bes_mvp_tu_ratio[%.2f] tu_bank[%lld], "
                "mvp_backfill_select_qvalue[%u] mvp_backfill_select_qtype[%u], "
                "mvp_filled_select_qvalue[%u] mvp_filled_select_qtype[%u]",  
                adv->idea_id, adv->bes_near_under_cpm, adv->is_bes_mvp, adv->bes_mvp_save_flag,
                adv->bes_mvp_under_ratio, adv->bes_mvp_push_ratio, adv->bes_mvp_save_ratio,
                adv->bes_mvp_price_ratio, adv->user_bank, 
                adv->bes_mvp_tu_ratio, adv->tu_bank,
                adv->bes_boost_info.mvp_backfill_select_qvalue, 
                adv->bes_boost_info.mvp_backfill_select_qtype,
                adv->bes_boost_info.mvp_filled_select_qvalue, 
                adv->bes_boost_info.mvp_filled_select_qtype);

        bsl::string bes_boost_cpm_delta_list = "";
        for (const auto &cpm_delta : adv->bes_boost_info.bes_boost_cpm_delta_vector) {
            bes_boost_cpm_delta_list.appendf("%llu_", cpm_delta);
        }
        simulation_adv->set_bes_boost_cpm_delta_list(bes_boost_cpm_delta_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_cpm_delta_list[%s]", 
                adv->idea_id, bes_boost_cpm_delta_list.c_str());

        bsl::string bes_boost_cpm_ratio_list = "";
        for (const auto &cpm_ratio : adv->bes_boost_info.bes_boost_cpm_ratio_vector) {
            bes_boost_cpm_ratio_list.appendf("%.2f_", cpm_ratio);
        }
        simulation_adv->set_bes_boost_cpm_ratio_list(bes_boost_cpm_ratio_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_cpm_delta_list[%s]", 
                adv->idea_id, bes_boost_cpm_ratio_list.c_str());

        bsl::string bes_boost_bid_delta_list = "";
        for (const auto &bid_delta : adv->bes_boost_info.bes_boost_bid_delta_vector) {
            bes_boost_bid_delta_list.appendf("%u_", bid_delta);
        }
        simulation_adv->set_bes_boost_bid_delta_list(bes_boost_bid_delta_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_bid_delta_list[%s]", 
                adv->idea_id, bes_boost_bid_delta_list.c_str());

        bsl::string bes_boost_bid_ratio_list = "";
        for (const auto &bid_ratio : adv->bes_boost_info.bes_boost_bid_ratio_vector) {
            bes_boost_bid_ratio_list.appendf("%.2f_", bid_ratio);
        }
        simulation_adv->set_bes_boost_bid_ratio_list(bes_boost_bid_ratio_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_bid_delta_list[%s]", 
                adv->idea_id, bes_boost_bid_ratio_list.c_str());

        bsl::string bes_boost_price_ratio_list = "";
        for (const auto &price_ratio : adv->bes_boost_info.bes_boost_price_ratio_vector) {
            bes_boost_price_ratio_list.appendf("%.2f_", price_ratio);
        }
        simulation_adv->set_bes_boost_price_ratio_list(bes_boost_price_ratio_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_price_ratio_list[%s]", 
                adv->idea_id, bes_boost_price_ratio_list.c_str());

        bsl::string bes_boost_adcpm_ratio_list = "";
        for (const auto &adcpm_ratio : adv->bes_boost_info.bes_boost_adcpm_ratio_vector) {
            bes_boost_adcpm_ratio_list.appendf("%.2f_", adcpm_ratio);
        }
        simulation_adv->set_bes_boost_adcpm_ratio_list(bes_boost_adcpm_ratio_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], bes_boost_price_ratio_list[%s]", 
                adv->idea_id, bes_boost_adcpm_ratio_list.c_str());
    }

     if (g_switches_on(bes_mvp_update_v8)) {
         
         simulation_adv->set_bes_mvp_cost_flag(adv->bes_mvp_cost_flag);
         simulation_adv->set_bes_mvp_bid_delta_limit_ratio(adv->bes_mvp_bid_delta_limit_ratio);
         simulation_adv->set_bes_mvp_bid_delta_limit(adv->bes_mvp_bid_delta_limit);
         simulation_adv->set_bes_mvp_fillback_bid_delta_limit(adv->bes_mvp_fillback_bid_delta_limit);
         simulation_adv->set_bes_near_push_cpm(adv->bes_near_push_cpm);
         simulation_adv->set_bes_mvp_save_flag(adv->bes_mvp_save_flag);
         simulation_adv->set_bes_mvp_save_ratio1(adv->bes_mvp_save_ratio1);
         simulation_adv->set_bes_mvp_save_ratio2(adv->bes_mvp_save_ratio2);

        CDEBUG_LOG("simu_log->adv[%llu], bes_mvp_cost_flag[%d], bes_mvp_bid_delta_limit_ratio[%.2f] "
                "bes_mvp_bid_delta_limit[%u] bes_mvp_fillback_bid_delta_limit[%d], "
                "bes_near_push_cpm[%llu] bes_mvp_save_flag[%d] "
                "bes_mvp_save_ratio1[%.2f] bes_mvp_save_ratio2[%.2f]", adv->idea_id, adv->bes_mvp_cost_flag,
                adv->bes_mvp_bid_delta_limit_ratio, adv->bes_mvp_bid_delta_limit, 
                adv->bes_mvp_fillback_bid_delta_limit, adv->bes_near_push_cpm, adv->bes_mvp_save_flag,
                adv->bes_mvp_save_ratio1, adv->bes_mvp_save_ratio2);
     }

    if (g_switches_on(bes_unify_rank_simulog)) {
        simulation_adv->set_multarget_score(adv->multarget_score);
        simulation_adv->set_unify_rank_type(adv->bes_unify_rank.unify_rank_type);
        CDEBUG_LOG("simu_log->adv[%llu], multarget_score[%.2f] unify_rank_type[%u]", 
                adv->idea_id, adv->multarget_score, adv->bes_unify_rank.unify_rank_type);

        bsl::string multarget_score_list = "";
        for (const auto &multarget_score : adv->bes_unify_rank.multarget_score_vector) {
            multarget_score_list.appendf("%.2f_", multarget_score);
        }
        simulation_adv->set_multarget_score_list(multarget_score_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], multarget_score_list[%s]", 
                adv->idea_id, multarget_score_list.c_str());

        bsl::string rank_q_value_list = "";
        for (const auto &rank_q_value : adv->bes_unify_rank.rank_q_value_vector) {
            rank_q_value_list.appendf("%lu_", rank_q_value);
        }
        simulation_adv->set_rank_q_value_list(rank_q_value_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], rank_q_value_list[%s]", 
                adv->idea_id, rank_q_value_list.c_str());

        bsl::string rank_base_ratio_list = "";
        for (const auto &rank_base_ratio : adv->bes_unify_rank.rank_base_ratio_vector) {
            rank_base_ratio_list.appendf("%.2f_", rank_base_ratio);
        }
        simulation_adv->set_rank_base_ratio_list(rank_base_ratio_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], rank_base_ratio_list[%s]", 
                adv->idea_id, rank_base_ratio_list.c_str());

        bsl::string rank_w_cpm_list = "";
        for (const auto &rank_w_cpm : adv->bes_unify_rank.rank_w_cpm_vector) {
            rank_w_cpm_list.appendf("%.2f_", rank_w_cpm);
        }
        simulation_adv->set_rank_w_cpm_list(rank_w_cpm_list.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], rank_w_cpm_list[%s]", 
                adv->idea_id, rank_w_cpm_list.c_str());
    }

    if (g_switches_on(bes_unify_rank_simulog_update)) {
        simulation_adv->set_before_multarget_score(adv->bes_unify_rank.before_multarget_score);
        simulation_adv->set_bes_scene_ratio(adv->bes_unify_rank.bes_scene_ratio);
        CDEBUG_LOG("simu_log->adv[%llu], before_multarget_score[%.2f] bes_scene_ratio[%.2f]", 
                adv->idea_id, adv->bes_unify_rank.before_multarget_score, 
                adv->bes_unify_rank.bes_scene_ratio);
    }

    if (g_switches_on(bes_suppress_score_simulog)) {
        simulation_adv->set_suppress_ratio(adv->bes_unify_rank.suppress_ratio);
        simulation_adv->set_suppress_cpm(adv->bes_unify_rank.suppress_cpm);
        CDEBUG_LOG("simu_log->adv[%llu], suppress_ratio[%.2f] suppress_cpm[%.2f]", 
                adv->idea_id, adv->bes_unify_rank.suppress_ratio, 
                adv->bes_unify_rank.suppress_cpm);
    }

    if (g_switches_on(add_cache_trunc_info_into_simu)) {
        simulation_adv->set_cache_trunc_info_str(adv->cache_trunc_info_str.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], cache_trunc_info_str[%s]", 
                adv->idea_id, adv->cache_trunc_info_str.c_str());
    }

    if (g_switches_on(bes_compet_boost)) {
        simulation_adv->set_compet_info_simu(adv->compet_info_simu.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], compet_info_simu[%s]",
                adv->idea_id, adv->compet_info_simu.c_str());
    }

    // adx分桶报价策略打点
    if (g_switches_on(bes_adx_strategy_control_v3)) {
        simulation_adv->set_adx_adcpm_info(adv->adx_adcpm_info.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], adx_adcpm_info[%s]",
                adv->idea_id, adv->adx_adcpm_info.c_str());
    }

    // 下载链路追投打点
    if (g_switches_on(enable_persuit_log)) {
        simulation_adv->set_persuit_comp_level(adv->persuit_comp_level);
        CDEBUG_LOG("simu_log->adv[%llu], persuit_comp_level_simu[%u]",
                adv->idea_id, adv->persuit_comp_level);
    }

    if (g_switches_on(bes_mvp_top_support_simu_log)) {
        simulation_adv->set_boost_top_ad_cpm(adv->boost_top_ad_cpm);
        simulation_adv->set_boost_top_ad_cpm_ratio(adv->boost_top_ad_cpm_ratio);
        simulation_adv->set_bes_boost_extra_cpm_delta(adv->bes_boost_info.bes_boost_extra_cpm_delta);
        simulation_adv->set_ad_cpm_top_thr_ratio(adv->bes_boost_info.ad_cpm_top_thr_ratio);
        CDEBUG_LOG("simu_log->adv[%llu], boost_top_ad_cpm[%llu] boost_top_ad_cpm_ratio[%.2f] "
                "bes_boost_extra_cpm_delta[%llu] ad_cpm_top_thr_ratio[%.2f]", 
                adv->idea_id, adv->boost_top_ad_cpm, adv->boost_top_ad_cpm_ratio,
                adv->bes_boost_info.bes_boost_extra_cpm_delta, 
                adv->bes_boost_info.ad_cpm_top_thr_ratio);
    }

    if (g_switches_on(mt_comp_level_simu_log)) {
        simulation_adv->set_reach_adjust_coe_boost(adv->reach_adjust_coe_boost);
        simulation_adv->set_mt_comp_level(adv->mt_comp_level);
        CDEBUG_LOG("simu_log->adv[%llu], reach_adjust_coe_boost[%.2f] mt_comp_level[%u]",
                adv->idea_id, adv->reach_adjust_coe_boost, adv->mt_comp_level);
    }

    if (g_switches_on(bes_effective_interaction_simu_log)) {
        simulation_adv->set_bes_effective_interaction(adv->bes_effective_interaction);
        CDEBUG_LOG("simu_log->adv[%llu], bes_effective_interaction[%u]",
                adv->idea_id, adv->bes_effective_interaction);
    }
    if (g_switches_on(effective_interaction_append_simu_log)) {
        simulation_adv->set_mock_cvrq(adv->mock_cvrq);
        bsl::string effective_q_whitelist = "";
        effective_q_whitelist.appendf("%u_%u", adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq);
        simulation_adv->set_bes_effective_q_whitelist(effective_q_whitelist.c_str());
        CDEBUG_LOG("simu_log->adv[%llu], mock_cvrq[%u], effective_q_whitelist[%s]",
                adv->idea_id, adv->mock_cvrq, effective_q_whitelist.c_str());
    }

    if (g_switches_on(bes_feedas_log_update_cache)) {
        simulation_adv->set_is_cache(adv->is_cache);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set is_cache[%d]", adv->is_cache);
    }
    if (g_switches_on(bes_feedas_log_update_simulation)) {
        simulation_adv->set_ad_type(adv->ad_type);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set ad_type[%d]", adv->ad_type);
        simulation_adv->set_is_rta(adv->is_rta);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set is_rta[%d]", adv->is_rta);
    }

    if (g_switches_on(bes_feedas_log_update_rta)) {
        simulation_adv->set_bes_cold_boot_cpm_decay(adv->bes_cold_boot_cpm_decay);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set bes_cold_boot_cpm_decay[%lu]",
            adv->bes_cold_boot_cpm_decay);
        simulation_adv->set_is_bes_cold_boot_rank_first(adv->is_bes_cold_boot_rank_first);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set is_bes_cold_boot_rank_first[%d]",
            adv->is_bes_cold_boot_rank_first);
    }
    if (g_switches_on(enable_rta_obid_value)) {
        simulation_adv->set_ori_ocpc_bid(adv->ori_ocpc_bid);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set ori_ocpc_bid[%lu]", adv->ori_ocpc_bid);
        simulation_adv->set_rta_bid_type(adv->rta_bid_type);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set rta_bid_type[%lu]", adv->rta_bid_type);
    }
    if (g_switches_on(support_rta_cpc_bid)) {
        simulation_adv->set_rta_ori_bid(adv->rta_origin_bid);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set rta_origin_bid[%lu]", adv->rta_origin_bid);
        simulation_adv->set_rta_bid_rise(adv->rta_bid_rise);
        CDEBUG_LOG("bes_feedas_log_update(simulation): set rta_bid_rise[%.3f]", adv->rta_bid_rise);
    }
    if (g_switches_on(url_wildcard_rta_convs_control)) {
        simulation_adv->set_rta_convs_control(adv->rta_convs_control);
        CDEBUG_LOG("simulation set rta_convs_control[%d]", adv->rta_convs_control);
    }
    if (g_switches_on(url_wildcard_add_rta_cache_qid)) {
        simulation_adv->set_rta_cache_qid(adv->rta_cache_qid);
        CDEBUG_LOG("simulation set rta_cache_qid[%llu]", adv->rta_cache_qid);
    }
    if (g_switches_on(enable_rta_exp_id)) {
        simulation_adv->set_rta_expid(adv->rta_expid);
        CDEBUG_LOG("simulation set rta_expid[%u]", adv->rta_expid);
    }
    simulation_adv->set_query_trigger(adv->intent_info.query_trigger);
    CDEBUG_LOG("print query_trigger[%s] to simulation log", simulation_adv->query_trigger().c_str());

    // remark adv
    simulation_adv->set_is_remarket_adv(adv->is_remarket_adv);
    CDEBUG_LOG("idea_id[%lu] set is_remarket_adv[%u] to simu log",
            adv->idea_id, adv->is_remarket_adv);

    simulation_adv->set_bes_remarket_adv(adv->bes_remarket_adv);
    CDEBUG_LOG("idea_id[%lu] set bes_remarket_adv[%u] to simu log",
            adv->idea_id, adv->bes_remarket_adv);
    
    if (g_switches_on(bes_coldboot_ads_quit)) {
        simulation_adv->set_unit_day_clicks(adv->unit_day_clicks);
        CDEBUG_LOG("idea_id[%lu] set unit_day_clicks[%lu] to simu log",
                adv->idea_id, adv->unit_day_clicks);
        simulation_adv->set_unit_day_convs(adv->unit_day_convs);
        CDEBUG_LOG("idea_id[%lu] set unit_day_convs[%lu] to simu log",
                adv->idea_id, adv->unit_day_convs);
        simulation_adv->set_unit_day_cold_boot_cpm_decay(adv->unit_day_cold_boot_cpm_decay);
        CDEBUG_LOG("idea_id[%lu] set unit_day_cold_boot_cpm_decay[%lu] to simu log",
                adv->idea_id, adv->unit_day_cold_boot_cpm_decay);
    }

    simulation_adv->set_bid_delta(adv->buy_sell_bid_delta);

    simulation_adv->set_is_bes_rank_first(adv->is_bes_rank_first);
    simulation_adv->set_is_bes_cold_boot_rank_first(adv->is_bes_cold_boot_rank_first);
    simulation_adv->set_bes_cold_boot_cpm_decay(adv->bes_cold_boot_cpm_decay);
    simulation_adv->set_coldboot_ori_bid(adv->coldboot_ori_bid);
    simulation_adv->set_coldboot_ori_price(adv->coldboot_ori_price);
    simulation_adv->set_coldboot_ori_ctrq(adv->coldboot_ori_ctrq);
    simulation_adv->set_coldboot_ori_multarget_pricesort_score(adv->coldboot_ori_multarget_pricesort_score);
    simulation_adv->set_coldboot_ori_pricesort_q(adv->coldboot_ori_pricesort_q);
    simulation_adv->set_coldboot_ori_gsp_score(adv->coldboot_ori_gsp_score);
    simulation_adv->set_coldboot_ori_ad_cpm(adv->coldboot_ori_ad_cpm);
    CDEBUG_LOG("adv[%lu] set is_bes_rank_first[%d], is_bes_cold_boot_rank_first[%d], "
            "bes_cold_boot_cpm_decay[%lu], ori_bid[%u], ori_price[%u], ori_ctrq[%u], "
            "ori_multarget_pricesort_score[%0.2f], ori_pricesort_q[%lu], ori_gsp_score[%0.2f], "
            "ori_ad_cpm[%lu]", adv->unit_id, adv->is_bes_rank_first, 
            adv->is_bes_cold_boot_rank_first, adv->bes_cold_boot_cpm_decay,
            adv->coldboot_ori_bid, adv->coldboot_ori_price, adv->coldboot_ori_ctrq,
            adv->coldboot_ori_multarget_pricesort_score, adv->coldboot_ori_pricesort_q,
            adv->coldboot_ori_gsp_score, adv->coldboot_ori_ad_cpm);
            
    simulation_adv->set_is_bes_cpmdelta_support(adv->is_bes_cpmdelta_support);
    simulation_adv->set_is_bes_strong_support(adv->is_bes_strong_support);
    simulation_adv->set_is_bes_weak_support(adv->is_bes_weak_support);
    simulation_adv->set_bes_cpm_delta(adv->bes_cpm_delta);
    simulation_adv->set_cur_conv_ratio(adv->cur_conv_ratio);
    simulation_adv->set_bes_cpmdelta_support_ratio(adv->bes_cpmdelta_support_ratio);
    CDEBUG_LOG("adv[%lu] set is_bes_cpmdelta_support[%d], is_bes_strong_support[%d], "
            "is_bes_weak_support[%d], bes_cpm_delta[%llu], "
            "cur_conv_ratio[%0.2f], bes_cpmdelta_support_ratio[%0.2f]", 
            adv->unit_id, adv->is_bes_cpmdelta_support, 
            adv->is_bes_strong_support, adv->is_bes_weak_support,
            adv->bes_cpm_delta, adv->cur_conv_ratio, adv->bes_cpmdelta_support_ratio);

    simulation_adv->set_is_need_cpm_support(adv->is_need_cpm_support);
    simulation_adv->set_bes_support_type(adv->bes_support_type);
    simulation_adv->set_is_bes_cpmdelta_support_rank_first(adv->is_bes_cpmdelta_support_rank_first);
    simulation_adv->set_is_bes_support_rank_first(adv->is_bes_support_rank_first);
    CDEBUG_LOG("adv[%lu] set is_need_cpm_support[%d], bes_support_type[%d], "
            "is_bes_cpmdelta_support_rank_first[%d], is_bes_support_rank_first[%d]", 
            adv->unit_id, adv->is_need_cpm_support, 
            adv->bes_support_type, adv->is_bes_cpmdelta_support_rank_first,
            adv->is_bes_support_rank_first);

    if (g_switches_on(bes_support_v2)) {
        // 拆分扶持通道的标记
        simulation_adv->set_is_need_strong_support(adv->is_need_strong_support);
        simulation_adv->set_is_need_cpm_support(adv->is_need_cpm_support);
        simulation_adv->set_bes_support_type(adv->bes_support_type_new);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "is_need_strong_support[%u] is_need_cpm_support[%u] bes_support_type[%u]",
                adv->idea_id, adv->is_need_strong_support, adv->is_need_cpm_support, adv->bes_support_type_new);
        
        // 强扶持/弱扶持标记字段
        simulation_adv->set_is_bes_rank_first(adv->is_bes_rank_first);
        simulation_adv->set_is_bes_support_select(adv->is_bes_support_select);
        simulation_adv->set_is_bes_support_rank_first(adv->is_bes_support_rank_first);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "is_bes_rank_first[%u] is_bes_support_select[%u] is_bes_support_rank_first[%d]",
                adv->idea_id, adv->is_bes_rank_first, adv->is_bes_support_select, adv->is_bes_support_rank_first);
        
        // 扶持后用于排查得到字段(不限于冷启动扶持)
        simulation_adv->set_coldboot_ori_bid(adv->coldboot_ori_bid);
        simulation_adv->set_coldboot_ori_price(adv->coldboot_ori_price);
        simulation_adv->set_coldboot_ori_ctrq(adv->coldboot_ori_ctrq);
        simulation_adv->set_coldboot_ori_multarget_pricesort_score(adv->coldboot_ori_multarget_pricesort_score);
        simulation_adv->set_coldboot_ori_pricesort_q(adv->coldboot_ori_pricesort_q);
        simulation_adv->set_coldboot_ori_gsp_score(adv->coldboot_ori_gsp_score);
        simulation_adv->set_coldboot_ori_ad_cpm(adv->coldboot_ori_ad_cpm);
        simulation_adv->set_coldboot_ori_adcpm_ratio(adv->coldboot_ori_adcpm_ratio);
        simulation_adv->set_coldboot_ori_price_ratio(adv->coldboot_ori_price_ratio);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "coldboot_ori_bid[%u] coldboot_ori_price[%u] coldboot_ori_ctrq[%u] "
                "coldboot_ori_multarget_pricesort_score[%.2f] coldboot_ori_pricesort_q[%llu]"
                "coldboot_ori_gsp_score[%.2f] coldboot_ori_ad_cpm[%llu] "
                "coldboot_ori_adcpm_ratio[%.2f] coldboot_ori_price_ratio[%.2f]",
                adv->idea_id, adv->coldboot_ori_bid, adv->coldboot_ori_price, adv->coldboot_ori_ctrq, 
                adv->coldboot_ori_multarget_pricesort_score, adv->coldboot_ori_pricesort_q, 
                adv->coldboot_ori_gsp_score, adv->coldboot_ori_ad_cpm, 
                adv->coldboot_ori_adcpm_ratio, adv->coldboot_ori_price_ratio);

        // 排序相关
        simulation_adv->set_multarget_pricesort_score(adv->multarget_pricesort_score);
        simulation_adv->set_bes_support_cpm_a(adv->bes_support_cpm_a);
        simulation_adv->set_bes_support_cpm_b(adv->bes_support_cpm_b);
        simulation_adv->set_bes_cpm_delta(adv->bes_cpm_delta);
        simulation_adv->set_bes_support_sort_cpm(adv->bes_support_sort_cpm);
        simulation_adv->set_bes_support_under_cpm(adv->bes_support_under_cpm);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "multarget_pricesort_score[%.2f] bes_support_cpm_a[%.2f] bes_support_cpm_b[%llu]"
                "bes_cpm_delta[%llu] bes_support_sort_cpm[%.2f] bes_support_under_cpm[%.2f]",
                adv->idea_id, adv->multarget_pricesort_score, adv->bes_support_cpm_a, adv->bes_support_cpm_b,
                adv->bes_cpm_delta, adv->bes_support_sort_cpm, adv->bes_support_under_cpm);
        
        // 计费相关
        simulation_adv->set_bes_support_price_ratio(adv->bes_support_price_ratio);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], bes_support_price_ratio[%.2f]",
                adv->idea_id, adv->bes_support_price_ratio);

        
        // 报价相关
        simulation_adv->set_bes_support_top1_ratio1(adv->bes_support_top1_ratio1);
        simulation_adv->set_bes_support_top1_ratio2(adv->bes_support_top1_ratio2);
        simulation_adv->set_bes_support_adcpm_ratio(adv->bes_support_adcpm_ratio);
        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "bes_support_top1_ratio1[%.2f] bes_support_top1_ratio2[%.2f] bes_support_adcpm_ratio[%.2f]",
                adv->idea_id, 
                adv->bes_support_top1_ratio1, adv->bes_support_top1_ratio2, adv->bes_support_adcpm_ratio);
        
        // 扶持损失
        simulation_adv->set_bes_cold_boot_cpm_decay(adv->bes_cold_boot_cpm_decay);
        simulation_adv->set_bes_support_cpm_decay(adv->bes_support_cpm_decay);

        CDEBUG_LOG("bes_support_v2-add simu, adv[%lu], "
                "bes_cold_boot_cpm_decay[%llu] bes_support_cpm_decay[%llu]",
                adv->idea_id, adv->bes_cold_boot_cpm_decay, adv->bes_support_cpm_decay);
    }

    if (g_switches_on(add_simu_bes_support_modify)) {
        simulation_adv->set_bes_support_top1_ratio3(adv->bes_support_top1_ratio3);
        simulation_adv->set_is_bes_under_cpm_adv(adv->is_bes_under_cpm_adv);
        CDEBUG_LOG("bes_support_modify_add simu, adv[%lu], "
                "bes_support_top1_ratio3[%.2f] is_bes_under_cpm_adv[%d]",
                adv->idea_id, adv->bes_support_top1_ratio3, adv->is_bes_under_cpm_adv);
    }

    if (g_switches_on(enable_adjust_bid_ratio_match_scene)) {
        simulation_adv->set_bes_match_scene_before_bid(adv->bes_match_scene_before_bid);
        simulation_adv->set_bes_match_scene_bid_ratio(adv->bes_match_scene_bid_ratio);
        CDEBUG_LOG("simu->adv[%lu], bes_match_scene_before_bid[%u] bes_match_scene_bid_ratio[%.2f]",
                adv->idea_id, adv->bes_match_scene_before_bid, adv->bes_match_scene_bid_ratio);
    }

    if (g_switches_on(enable_low_bid_bsroiq_replace_asroiq)) {
        simulation_adv->set_is_low_bid_bsroiq_replace_asroiq(adv->is_low_bid_bsroiq_replace_asroiq);
        simulation_adv->set_is_low_bid_bsroiq_replace_asroiq(adv->bes_low_roiq_bid);
        simulation_adv->set_is_low_bid_bsroiq_replace_asroiq(adv->bes_low_bid_threshold);
        simulation_adv->set_is_low_bid_bsroiq_replace_asroiq(adv->bes_low_bid_upper_bound);
        simulation_adv->set_is_low_bid_bsroiq_replace_asroiq(adv->bes_low_bid_ratio);
        CDEBUG_LOG("low_bid_bsroiq_replace_asroiq_simu, adv[%lu], "
                "is_low_bid_bsroiq_replace_asroiq[%d] bes_low_roiq_bid[%u] bes_low_bid_threshold[%u]"
                "bes_low_bid_upper_bound[%u] bes_low_bid_ratio[%.1f]",
                adv->idea_id, adv->is_low_bid_bsroiq_replace_asroiq, adv->bes_low_roiq_bid,
                adv->bes_low_bid_threshold, adv->bes_low_bid_upper_bound, adv->bes_low_bid_ratio);
    }

    if (g_switches_on(enable_bes_cache_diversity)) {
        simulation_adv->set_is_cache_rank_first(adv->is_cache_rank_first);
        simulation_adv->set_is_cache_select_first(adv->is_cache_select_first);
        CDEBUG_LOG("bes_cache_diversity simu, adv[%lu], "
                "is_cache_rank_first[%d] is_cache_select_first[%d]",
                adv->idea_id, adv->is_cache_rank_first, adv->is_cache_select_first);
    }

    if (g_switches_on(enable_profit_promotion_simu)) {
        simulation_adv->set_is_profit_rank_first(adv->is_profit_rank_first);
        simulation_adv->set_is_profit_select_first(adv->is_profit_select_first);
        CDEBUG_LOG("bes_profit_promotion simu, adv[%lu], "
                "is_profit_rank_first[%d] is_profit_select_first[%d]",
                adv->idea_id, adv->is_profit_rank_first, adv->is_profit_select_first);
    }

    if (g_switches_on(enable_bes_mvp_budget)) {
        simulation_adv->set_bes_mvp(adv->is_bes_mvp);
        CDEBUG_LOG("bes_mvp_budget simu, adv[%lu], bes_mvp[%d]",
                adv->idea_id, adv->is_bes_mvp);
    }

    if (g_switches_on(print_bid_before_trunc_into_asp)) {
        simulation_adv->set_bid_before_trunc(adv->bid_before_trunc);
        CDEBUG_LOG("bid_before_trunc simu, adv[%lu], bid_before_trunc[%u]",
                adv->idea_id, adv->bid_before_trunc);
    }


    if (g_switches_on(enable_add_cold_hot_adv_info_simulation)) {
        simulation_adv->set_cold_hot_adv_type(adv->cold_hot_adv_type);
        CDEBUG_LOG("unitid[%lu] set cold_hot_adv_type[%u] to simu log", 
                adv->unit_id, adv->cold_hot_adv_type);
    }

    if (g_switches_on(enable_add_bes_unifide_sortq_simulation)) {
        simulation_adv->set_cold_hot_adv_sortq(adv->cold_hot_adv_sortq);
        CDEBUG_LOG("unitid[%lu] set cold_hot_adv_sortq[%.2f] to simu log", 
                adv->unit_id, adv->cold_hot_adv_sortq);
    }


    if (g_switches_on(bes_remark_adcpm_update_v1)) {
        simulation_adv->set_adcpm_type(adv->adcpm_type);
        CDEBUG_LOG("unitid[%lu] set adcpm_type[%u] to simu log",
                adv->unit_id, adv->adcpm_type);
    }

    if (g_switches_on(print_k12flq_to_simulation)) {
        simulation_adv->set_k12flq(adv->k12flq);
        CDEBUG_LOG("unitid[%lu] set k12flq[%u] to simu log", adv->unit_id, adv->k12flq);
    }

    if (g_switches_on(print_assistq_to_simulation)) {
        simulation_adv->set_assistq(adv->assistq);
        simulation_adv->set_assistq_bid_ratio(adv->assistq_bid_ratio);
        CDEBUG_LOG("unitid[%lu] set assistq[%u] assistq_bid_ratio[%f] to simu log", 
            adv->unit_id, adv->assistq, adv->assistq_bid_ratio);
    }

    if(g_switches_on(bes_assistq_count)) {
        simulation_adv->set_gsp_score(adv->gsp_score);
        simulation_adv->set_gsp_score_without_assist(adv->gsp_score_without_assist);
        CDEBUG_LOG("adv[%lu] into simulation", adv->unit_id);
    }

    if(g_switches_on(enable_one_click_lift_simu) && adv->is_enter_one_click_lift) {
        try {
            bsl::ResourcePool* p_rp = REQ_RP(q_ctx);
            bsl::var::Dict& lift_json_dict = p_rp->create<bsl::var::Dict>();
            lift_json_dict["is_ent"] = p_rp->create<bsl::var::Int32>(adv->is_enter_one_click_lift ? 1 : 0);
            lift_json_dict["is_con"] = p_rp->create<bsl::var::Int32>(adv->is_one_click_lift_consume ? 1 : 0);

            lift_json_dict["ref_r"] = p_rp->create<bsl::var::Double>(adv->one_click_lift_reference_ratio);
            lift_json_dict["con_r"] = p_rp->create<bsl::var::Double>(adv->one_click_lift_consume_ratio);
            lift_json_dict["pid_r"] = p_rp->create<bsl::var::Double>(adv->one_click_lift_pid_ratio);
            lift_json_dict["per_r"] = p_rp->create<bsl::var::Double>(adv->one_click_lift_personalized_ratio);
            lift_json_dict["lift_r"] = p_rp->create<bsl::var::Double>(adv->one_click_lift_ratio);

            lift_json_dict["budget"] = p_rp->create<bsl::var::Int32>(adv->lift_budget);
            lift_json_dict["start"] = p_rp->create<bsl::var::Int64>(adv->lift_start_time);
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK);
            js.serialize(lift_json_dict, *p_buf);
            std::string lift_info_s(p_buf->c_str());
            simulation_adv->set_one_click_lift(lift_info_s);
            CDEBUG_LOG("one_click_lift simulation[%s]", lift_info_s.c_str());
        }catch (const bsl::Exception &cre) {
            CWARNING_LOG("one_click_lift simulation bsl except msg:%s", cre.what());
            CWARNING_LOG("one_click_lift simulation bsl except stack:%s", cre.stack());
        } catch (const std::exception &cre) {
            CWARNING_LOG("one_click_lift simulation std except msg:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("one_click_lift simulation other except");
        }
    }

    if((g_switches_on(enable_one_click_inherit) || g_switches_on(enable_one_click_inherit_only_q)) 
        && g_switches_on(enable_one_click_inherit_simu) && adv->unit_ids_inherited_from.size() > 0) {

        std::string units;
        units.reserve(21 * adv->unit_ids_inherited_from.size());
        if (!adv->unit_ids_inherited_from.empty()) {
            units = std::to_string(adv->unit_ids_inherited_from[0]);
            for (size_t i = 1; i < adv->unit_ids_inherited_from.size(); ++i) {
                units += ",";
                units += std::to_string(adv->unit_ids_inherited_from[i]);
            }
        }
        try {
            bsl::ResourcePool* p_rp = REQ_RP(q_ctx);
            bsl::var::Dict& inherit_json_dict = p_rp->create<bsl::var::Dict>();
            inherit_json_dict["i_status"] = p_rp->create<bsl::var::Int32>(adv->inherit_status);
            inherit_json_dict["i_state"] = p_rp->create<bsl::var::Int32>(adv->inheritor_state);
            inherit_json_dict["p_units"] = p_rp->create<bsl::var::String>(units.c_str());
            inherit_json_dict["p_unit"] = p_rp->create<bsl::var::Int64>(adv->final_unit_id_inherited_from);
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK);
            js.serialize(inherit_json_dict, *p_buf);
            std::string lift_info_s(p_buf->c_str());
            simulation_adv->set_one_click_inherit(lift_info_s);
            CDEBUG_LOG("one_click_inherit simulation[%s]", lift_info_s.c_str());
        }catch (const bsl::Exception &cre) {
            CWARNING_LOG("one_click_inherit simulation bsl except msg:%s", cre.what());
            CWARNING_LOG("one_click_inherit simulation bsl except stack:%s", cre.stack());
        } catch (const std::exception &cre) {
            CWARNING_LOG("one_click_inherit simulation std except msg:%s", cre.what());
        } catch (...) {
            CWARNING_LOG("one_click_inherit simulation other except");
        }
    }

    if (g_switches_on(enable_prog_idea_support_simu)) {
        simulation_adv->set_prog_support_ratio(adv->prog_support_ratio);
        CDEBUG_LOG("adv[%lu] userid[%lu] unitid[%lu] set prog_support_ratio[%f] into simulation",
            adv->idea_id, adv->user_id, adv->unit_id, adv->prog_support_ratio);
    }

    if (g_switches_on(enable_collaborate_recall_repeat_type)) {
        simulation_adv->set_collaborate_recall_repeat_type(adv->collaborate_recall_repeat_type);
        CDEBUG_LOG("adv[%lu] user_id[%lu] collaborate_recall_repeat_type[%u] into simulation", 
            adv->idea_id, adv->user_id, adv->collaborate_recall_repeat_type);
    }

    if (g_switches_on(enable_qcache_into_simulation)) {
        simulation_adv->set_cache_adv_type(adv->cache_adv_type);
        CDEBUG_LOG("simulation: adv idea_id[%lu] set cache_adv_type[%u]", 
                adv->idea_id, adv->cache_adv_type);
        simulation_adv->set_cache_predictor_qdiff(adv->cache_predictor_qdiff.c_str());
        CDEBUG_LOG("simulation: set cache_predictor_qdiff[%lu]", adv->idea_id);
    }

    if (g_switches_on(use_deeproiq_for_filter)) {
        simulation_adv->set_remain_deeproiq(adv->remain_deeproiq);
        simulation_adv->set_orig_deeproiq(adv->ori_deeproiq);
    }
    
    if (g_switches_on(bes_shows_efi_deviceid_limit)) {
        simulation_adv->set_allow_shows_interaction(adv->allow_shows_interaction);
        simulation_adv->set_bes_effective_q_tag(adv->bes_effective_q_tag);
        
        CDEBUG_LOG("simulation: adv idea_id[%lu] set allow_shows_interaction[%u] "
                "bes_effective_q_tag[%d]", adv->idea_id,
                adv->allow_shows_interaction, adv->bes_effective_q_tag);
    }

    return 0;
}

// 电商商家监控
int ResponseProcessModule::record_ecom_monitor_log(
        im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("record_ecom_monitor_log start");
    
    for (int i = 0; i < ECOM_MONITOR_TYPE_COUNT; ++i) {
        CDEBUG_LOG("record_ecom_monitor_log monitor type[%u]", i);
        // 过滤原因打点
        for (auto j = ecom_filterid_name_map.begin(); 
            j != ecom_filterid_name_map.end() && j->first < ADV_FILTER_COUNT; ++j) {
            uint32_t filter_id = j->first;
            CDEBUG_LOG("record_ecom_monitor_log filter_id[%u] filter_num[%u]", 
                filter_id, td.ecom_adv_filter_monitor[i][filter_id]);
            if (td.ecom_adv_filter_monitor[i][filter_id] < 1) {
                continue;
            }
            std::string filter_name = ecom_filterid_name_map[filter_id];
            ubmonitor::monitor_record_general_value(q_ctx, td.ecom_adv_filter_monitor[i][filter_id], 
                filter_name.c_str(), ECOM_MONITOR_TYPE_NAME[i]); 
            CDEBUG_LOG("record_ecom_monitor_log monitor_type[%u] set filter_name[%s] filter_num[%u]", 
                    i, filter_name.c_str(), td.ecom_adv_filter_monitor[i][filter_id]);
        }

        // Q值打点
        const auto& sub_ecom_q_monitor = td.ecom_q_value_monitor[i];
        CDEBUG_LOG("record_ecom_monitor_log sub_ecom_q_monitor size[%u]", sub_ecom_q_monitor.size());
        for (auto it = sub_ecom_q_monitor.begin(); it != sub_ecom_q_monitor.end(); ++it) {
            const std::vector<uint32_t>& qlist = it->second;
            if (qlist.size() < 1) {
                continue;
            }
            uint64_t sum_q_value = 0;
            for (int i = 1; i < qlist.size(); ++i) {
                sum_q_value += qlist[i];
            }
            double avg_q_value = qlist.size() == 1? 0 : static_cast<double>(sum_q_value)/(qlist.size()-1);
            ubmonitor::monitor_record_general_value(q_ctx, qlist[0], (it->first + "_req_size").c_str(), ECOM_MONITOR_TYPE_NAME[i]); 
            ubmonitor::monitor_record_general_value(q_ctx, qlist.size()-1, (it->first + "_resp_size").c_str(), ECOM_MONITOR_TYPE_NAME[i]); 
            ubmonitor::monitor_record_general_value(q_ctx, avg_q_value, (it->first + "_avg").c_str(), ECOM_MONITOR_TYPE_NAME[i]); 
            CDEBUG_LOG("record_ecom_monitor_log monitor_type[%u] set qname[%s] reqsize[%u] resize[%u] avg[%0.5f]", 
                    i, it->first.c_str(), qlist[0], qlist.size()-1, avg_q_value);
        }
    }
    return 0;
}

int ResponseProcessModule::record_feedas_mri_funnel_log(
        im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    //tag_id = 1, 通用pv级策略指标监控
    im::mri::Tracer pv_strategy_tracer;
    //activate参考http://icode.baidu.com/repos/baidu/im-mri/trace/blob/master:src/tracer.h
    pv_strategy_tracer.activate(q_ctx, set_pv_strategy_key);
    CDEBUG_LOG("record_feedas_mri_funnel_log activate pv_strategy_tracer");
    //filed参考http://icode.baidu.com/repos/baidu/im-mri/interface/blob/master:src/field.h
    //tracer.trace(xxx_checkpoint, im::mri::BID, adv.original_bid);
    //tracer.trace(xxx_checkpoint, im::mri::BID, sum_bid, advlist.advs.size());
    /*
    if (td.general_value_monitor.find("k_field_len") != td.general_value_monitor.end()
            && td.general_value_monitor["k_field_len"].size() > 0) {
        pv_strategy_tracer.trace(k_field_len, im::mri::IDEA_Q, td.general_value_monitor["k_field_len"][0]);
        CDEBUG_LOG("record_feedas_mri_funnel_log k_field_len trace[%f]", td.general_value_monitor["k_field_len"][0]);
    }
    */
    tbb::concurrent_map<std::string, std::vector<float> >::iterator it;
    for (it = td.general_value_monitor.begin(); it != td.general_value_monitor.end(); ++it) {
        std::vector<float>& general_value_list = it->second;
        if (general_value_list.size() == 0) {
            continue;
        }
        double tmp_sum = 0;
        for (int i = 0; i < general_value_list.size(); ++i) {
            tmp_sum += general_value_list[i];
        }
        std::string checkpoint_name = it->first;
        if (td.general_value_monitor_name_map.find(it->first) != td.general_value_monitor_name_map.end()) {
            checkpoint_name = td.general_value_monitor_name_map[it->first] + "__" + it->first;
        }
        const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_name(checkpoint_name);
        CDEBUG_LOG("[MRI] try to trace cp_name[%s] avg_value[%lf]", 
                checkpoint_name.c_str(), tmp_sum / general_value_list.size());
        if (cp != NULL) {
            pv_strategy_tracer.trace(*cp, im::mri::PV_STRATEGY, tmp_sum / general_value_list.size());
            CDEBUG_LOG("record_feedas_mri_funnel_log set name[%s] avg_value[%lf]", 
                    checkpoint_name.c_str(), tmp_sum / general_value_list.size());
        } else {
            //CWARNING_LOG("checkpoint[%s] not defined!", checkpoint_name.c_str());
        }
    }

    //tag_id = 2, 过滤原因指标监控
    //feed的过滤信息
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        uint32_t cur_src_id = src_info.src_id;
        for (int i = 0; i < td.src_feed_filter_info_vector[src_idx].size(); ++i) {
            std::map<uint32_t, uint32_t>::iterator it; 
            for (it = td.src_feed_filter_info_vector[src_idx][i].begin(); it != td.src_feed_filter_info_vector[src_idx][i].end(); ++it) {
                im::mri::Tracer src_matchtype_filter_tracer;
                tracer_pv_key cur_key;
                cur_key.src_id = cur_src_id;
                cur_key.match_type = it->first;
                cur_key.advlist_type = 1;//feed
                src_matchtype_filter_tracer.activate(&cur_key, set_src_matchtype_filter_tracer_key);
                const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_id(1000+i);//固定从1000开始是过滤策略
                CDEBUG_LOG("[MRI] try to trace cp_id[%u] value[%u]", 1000+i, it->second);
                if (cp != NULL) {
                    uint64_t trace_value = it->second;
                    src_matchtype_filter_tracer.trace(*cp, im::mri::ADV_COUNT, trace_value);
                    CDEBUG_LOG("[MRI] success trace cp_id[%u] value[%u]", 1000+i, it->second);
                }
            }
        }
        //闪投过滤信息
        for (int i = 0; i < td.src_pa_filter_info_vector[src_idx].size(); ++i) {
            std::map<uint32_t, uint32_t>::iterator it; 
            for (it = td.src_pa_filter_info_vector[src_idx][i].begin(); it != td.src_pa_filter_info_vector[src_idx][i].end(); ++it) {
                im::mri::Tracer src_matchtype_filter_tracer;
                tracer_pv_key cur_key;
                cur_key.src_id = cur_src_id;
                cur_key.match_type = it->first;
                cur_key.advlist_type = 2;//闪投
                src_matchtype_filter_tracer.activate(&cur_key, set_src_matchtype_filter_tracer_key);
                const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_id(1000+i);//固定从1000开始是过滤策略
                CDEBUG_LOG("[MRI] try to trace cp_id[%u] value[%u]", 1000+i, it->second);
                if (cp != NULL) {
                    uint64_t trace_value = it->second;
                    src_matchtype_filter_tracer.trace(*cp, im::mri::ADV_COUNT, trace_value);
                    CDEBUG_LOG("[MRI] success trace cp_id[%u] value[%u]", 1000+i, it->second);
                }
            }
        }
    }
         
    //tag_id = 3, q值监控
    im::mri::Tracer q_tracer;
    q_tracer.activate(q_ctx, set_q_tracer_key);
    CDEBUG_LOG("record_feedas_mri_funnel_log activate q_tracer");
    std::map<std::string, std::vector<uint32_t> >::iterator q_monitor_it;
    for (q_monitor_it = td.q_value_monitor.begin(); q_monitor_it != td.q_value_monitor.end(); ++q_monitor_it) {
        std::vector<uint32_t>& qlist = q_monitor_it->second;
        if (qlist.size() < 1) {
            continue;
        }
        const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_name("MRI_" + q_monitor_it->first);
        CDEBUG_LOG("[MRI] try to trace q cp_name[%s]", q_monitor_it->first.c_str());
        if (cp != NULL) {
            q_tracer.trace(*cp, im::mri::Q_REQUEST_NUM, qlist[0]);
            q_tracer.trace(*cp, im::mri::Q_RESPONSE_NUM, qlist.size()-1);
            uint64_t sum_q_value = 0;
            for (int i = 1; i < qlist.size(); ++i) {
                sum_q_value += qlist[i];
            }
            q_tracer.trace(*cp, im::mri::Q_SUM_VALUE, sum_q_value);
            CDEBUG_LOG("record_feedas_mri_funnel_log set qname[%s] reqsize[%u] resize[%u] sum[%lu]", 
                    q_monitor_it->first.c_str(), qlist[0], qlist.size()-1, sum_q_value);
        } else {
            CWARNING_LOG("checkpoint[%s] not defined!", q_monitor_it->first.c_str());
        }
    }
    
    //4.第四部分，固有的pv级指标监控，覆盖率等，一次pv携带的基础用户信息
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(upin_ctx != NULL, -1, "upin_ctx is NULL");
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    UmsProcessQueryCtx* ums_ctx =dynamic_cast<UmsProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    CHECK_STAT(ums_ctx != NULL, -1, "uc_ctx is NULL");
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (kaiwu_ctx == NULL || intent_ctx == NULL) {
        CFATAL_LOG("kaiwu ctx or intent_ctx is null");
        return -1;
    }
    ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req process ctx is null");
        return -1;
    }
    RedisProcessQueryCtx* redis_ctx = dynamic_cast<RedisProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, RedisProcessModule));
    CHECK_STAT(redis_ctx != NULL, -1, "redis_ctx is NULL");

    UnionidProcessQueryCtx* unionid_ctx = dynamic_cast<UnionidProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UnionidProcessModule));
    FeedRtaReadModQueryCtx* frta_read_ctx = dynamic_cast<FeedRtaReadModQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, FeedRtaReadModule));
    if (g_switches_on(feed_rta_add_mri_fix_prob_send)) {
        CHECK_STAT(unionid_ctx != NULL, -1, "unionid_ctx is NULL");
        CHECK_STAT(frta_read_ctx != NULL, -1, "frta_read_ctx is NULL");
    }
    
    uint32_t coverage_ratio_of_pid = (aspreq_data.region_idx[0] == -1) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_pid, im::mri::COVERAGE_RATIO, coverage_ratio_of_pid);
    uint32_t coverage_ratio_of_cid = (aspreq_data.region_idx[1] == -1) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_cid, im::mri::COVERAGE_RATIO, coverage_ratio_of_pid);
    uint32_t coverage_ratio_of_intent_did = (td.intent_did == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_intent_did, im::mri::COVERAGE_RATIO, coverage_ratio_of_intent_did);
    uint32_t coverage_ratio_of_age = (td.new_age_v2_id == 0 && td.age_v2_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_age, im::mri::COVERAGE_RATIO, coverage_ratio_of_age);
    uint32_t coverage_ratio_of_gender = (wise_dt_attr_info.gender_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_gender, im::mri::COVERAGE_RATIO, coverage_ratio_of_gender);
    uint32_t coverage_ratio_of_os = (aspreq_data.os_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_os, im::mri::COVERAGE_RATIO, coverage_ratio_of_os);
    uint32_t coverage_ratio_of_edu = (intent_ctx->_kaiwu_education == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_edu, im::mri::COVERAGE_RATIO, coverage_ratio_of_edu);
    uint32_t coverage_ratio_of_cuid = (aspreq_data.mob_cuid[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_cuid, im::mri::COVERAGE_RATIO, coverage_ratio_of_cuid);
    uint32_t coverage_ratio_of_baidu_id = (aspreq_data.baidu_id[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_baidu_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_baidu_id);
    uint32_t coverage_ratio_of_marriage = (wise_dt_attr_info.marriage_id == UINT64_MAX || wise_dt_attr_info.marriage_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_marriage, im::mri::COVERAGE_RATIO, coverage_ratio_of_marriage);
    uint32_t coverage_ratio_of_life_stage = (wise_dt_attr_info.stage_id == UINT64_MAX || wise_dt_attr_info.stage_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_life_stage, im::mri::COVERAGE_RATIO, coverage_ratio_of_life_stage);
    uint32_t coverage_ratio_of_ipv6 = (aspreq_data.user_ipv6_str[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_ipv6, im::mri::COVERAGE_RATIO, coverage_ratio_of_ipv6);
    uint32_t coverage_ratio_of_ipv4 = (td.aspreq_data.user_ip == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_ipv4, im::mri::COVERAGE_RATIO, coverage_ratio_of_ipv4);
    uint32_t coverage_ratio_of_device_id = (aspreq_data.device_id[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_device_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_device_id);
    uint32_t coverage_ratio_of_nettype = (aspreq_data.nettype == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_nettype, im::mri::COVERAGE_RATIO, coverage_ratio_of_nettype); 
    uint32_t coverage_ratio_of_passport_user_id = (aspreq_data.passport_user_id == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_passport_user_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_passport_user_id);
    uint32_t coverage_ratio_of_app_version = (aspreq_data.app_version[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_app_version, im::mri::COVERAGE_RATIO, coverage_ratio_of_app_version);
    uint32_t coverage_ratio_of_app_name = (aspreq_data.app_pkg_name[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_app_name, im::mri::COVERAGE_RATIO, coverage_ratio_of_app_name);
    uint32_t coverage_ratio_of_sdk_version = (aspreq_data.android_version[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_sdk_version, im::mri::COVERAGE_RATIO, coverage_ratio_of_sdk_version);
    uint32_t coverage_ratio_of_android_id = (aspreq_data.android_id[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_android_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_android_id);
    uint32_t coverage_ratio_of_mac_md5 = (aspreq_data.mac_md5[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_mac_md5, im::mri::COVERAGE_RATIO, coverage_ratio_of_mac_md5);
    uint32_t coverage_ratio_of_oaid = (aspreq_data.oaid[0] == 0) ? 0 : 1;
    pv_strategy_tracer.trace(bicr_oaid, im::mri::COVERAGE_RATIO, coverage_ratio_of_oaid);
    if (g_switches_on(feed_rta_add_mri_fix_prob_send)) {
        uint32_t coverage_ratio_of_frta_write_send = (unionid_ctx->get_feed_rta_req_user_size() == 0) ? 0 : 1;
        pv_strategy_tracer.trace(bicr_frta_write_send, im::mri::COVERAGE_RATIO, 
            coverage_ratio_of_frta_write_send);
        pv_strategy_tracer.trace(bisf_write_send, im::mri::SIZE_OF_INFO, 
            unionid_ctx->get_feed_rta_req_user_size());
        CDEBUG_LOG("mri log trace pv_strategy_tracer coverage_ratio_of_frta_write_send[%lu], " \
            "basic_info__size_of_frta_write_send[%lu]", 
            coverage_ratio_of_frta_write_send, unionid_ctx->get_feed_rta_req_user_size());
        uint32_t coverage_ratio_of_frta_read_send = (frta_read_ctx->get_feed_rta_req_user_size() == 0) ? 0 : 1;
        pv_strategy_tracer.trace(bicr_frta_read_send, im::mri::COVERAGE_RATIO, 
            coverage_ratio_of_frta_read_send);
        pv_strategy_tracer.trace(bisf_read_send, im::mri::SIZE_OF_INFO, 
            frta_read_ctx->get_feed_rta_req_user_size());
        CDEBUG_LOG("mri log trace pv_strategy_tracer coverage_ratio_of_frta_read_send[%lu], " \
            "basic_info__size_of_frta_read_send[%lu]", 
            coverage_ratio_of_frta_read_send, frta_read_ctx->get_feed_rta_req_user_size());
        uint32_t coverage_ratio_of_frta_read_recv = (frta_read_ctx->get_feed_rta_res_size() == 0) ? 0 : 1;
        pv_strategy_tracer.trace(bicr_frta_read_recv, im::mri::COVERAGE_RATIO, 
            coverage_ratio_of_frta_read_recv);
        pv_strategy_tracer.trace(bisf_read_recv, im::mri::SIZE_OF_INFO, 
            frta_read_ctx->get_feed_rta_res_size());
        CDEBUG_LOG("mri log trace pv_strategy_tracer coverage_ratio_of_frta_read_recv[%lu], " \
            "basic_info__size_of_frta_read_recv[%lu]",  
            coverage_ratio_of_frta_read_recv, frta_read_ctx->get_feed_rta_res_size());
    }
    if (g_switches_on(bd265_add_record)) {
        uint32_t coverage_ratio_of_video_device_score = (td.bd265_video_device_score > 0) ? 1 : 0;
        pv_strategy_tracer.trace(bicr_video_device_score, im::mri::COVERAGE_RATIO,
                coverage_ratio_of_video_device_score);
        uint32_t coverage_ratio_of_video_play_score = (td.bd265_video_play_score > 0) ? 1 : 0;
        pv_strategy_tracer.trace(bicr_video_play_score, im::mri::COVERAGE_RATIO,
                coverage_ratio_of_video_play_score);
    }
    
    pv_strategy_tracer.trace(fcs_winfo_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_winfo_dedup_set().size());
    pv_strategy_tracer.trace(fcs_user_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_user_dedup_set().size());
    pv_strategy_tracer.trace(fcs_query_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_query_dedup_set().size());    
    pv_strategy_tracer.trace(fcs_ideaid_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_ideaid_dedup_set().size());
    pv_strategy_tracer.trace(fcs_planid_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_planid_dedup_set().size());
    pv_strategy_tracer.trace(fcs_subject_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_subject_dedup_set().size());
    pv_strategy_tracer.trace(fcs_csid_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_csid_dedup_set().size());
    pv_strategy_tracer.trace(fcs_video_sign_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_video_sign_dedup_set().size());
    pv_strategy_tracer.trace(fcs_match_type1_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_match_type1_dedup_set().size());
    pv_strategy_tracer.trace(fcs_triggered_query_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_triggered_query_dedup_set().size());
    pv_strategy_tracer.trace(fcs_title_sign_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_title_sign_dedup_set().size());
    pv_strategy_tracer.trace(fcs_brand_sign_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_brand_sign_dedup_set().size());
    pv_strategy_tracer.trace(fcs_trade2_dedup_set, im::mri::SIZE_OF_INFO, uc_ctx->get_upin_trade2_dedup_set().size());
        
    pv_strategy_tracer.trace(bisa_info, im::mri::SIZE_OF_INFO, intent_ctx->_app_infos.size());    
    pv_strategy_tracer.trace(bise_query_list, im::mri::SIZE_OF_INFO, intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size());
    pv_strategy_tracer.trace(bisw_query_list, im::mri::SIZE_OF_INFO, intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size());
    
    pv_strategy_tracer.trace(ums_attention_short_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_attention_short_attentions_list.size());
    pv_strategy_tracer.trace(ums_attention_statics_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_attention_statics_click_show_list.size());
    pv_strategy_tracer.trace(ums_primary_category_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_primary_category_list.size());    
    pv_strategy_tracer.trace(ums_secondary_category_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_secondary_category_list.size());
    pv_strategy_tracer.trace(ums_news_style_super_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_news_style_super_list.size());
    pv_strategy_tracer.trace(ums_attention_dislike_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_attention_dislike_list.size());
    pv_strategy_tracer.trace(ums_attention_video_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_attention_video_list.size());
    pv_strategy_tracer.trace(ums_video_category_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_video_category_list.size());
    pv_strategy_tracer.trace(ums_video_sub_category_list, im::mri::SIZE_OF_INFO, ums_ctx->_ums_attr.ums_video_sub_category_list.size());
    CDEBUG_LOG("finish mri log trace");
    return 0;
}

int ResponseProcessModule::record_feedas_mri_funnel_log_new(
        im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return -1;
    }

    if (!im::mri::is_trace(im::mri::FieldGroup::BUSINESS) || TD(q_ctx).mri_need_trace == 0) {
        return -1;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    src_res_t& src_res = td.src_adv_res;

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& advlist = src_info.src_advlist;
        if (g_switches_on(trace_mri_with_tag_id)) {
            for (auto it = advlist.begin(); it != advlist.end(); ++it) {
                td.mri_adv_monitor.add_item(q_ctx, &MRI_END_NUM, tag_id_type::ADV_FILTER, *it);
            }
        }
        if (g_switches_on(enable_bid_mri)) {
            for (auto it = advlist.begin(); it != advlist.end(); ++it) {
                td.mri_adv_monitor.add_item(q_ctx, &MRI_BID_END_NUM, tag_id_type::ADV_FILTER, *it, true);
            }
        }

        if (g_switches_on(trace_like_performance)) {
            im::mri::trace_latency_duration(MRI_END_NUM, advlist.size() * 1000);
        }
    }

    // 1.广告信息和过滤信息
    td.mri_adv_monitor.trace(q_ctx);

    // 2. q值监控
    im::mri::Tracer q_tracer;
    q_tracer.activate(q_ctx, set_adv_q_key);
    CDEBUG_LOG("record_feedas_mri_funnel_log activate q_tracer");
    std::map<std::string, std::vector<uint32_t> >::iterator q_monitor_it;
    for (q_monitor_it = td.q_value_monitor.begin(); q_monitor_it != td.q_value_monitor.end(); ++q_monitor_it) {
        std::vector<uint32_t>& qlist = q_monitor_it->second;
        if (qlist.size() < 1) {
            continue;
        }
        const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_name("MRI_" + q_monitor_it->first);
        CDEBUG_LOG("[MRI] try to trace q cp_name[%s]", q_monitor_it->first.c_str());
        if (cp != NULL) {
            if (qlist[0] == 0) {
                continue;
            }
            q_tracer.trace(*cp, im::mri::Q_REQUEST_NUM, qlist[0]);
            q_tracer.trace(*cp, im::mri::Q_RESPONSE_NUM, qlist.size()-1);
            uint64_t sum_q_value = 0;
            for (int i = 1; i < qlist.size(); ++i) {
                sum_q_value += qlist[i];
            }
            q_tracer.trace(*cp, im::mri::Q_SUM_VALUE, sum_q_value);
            CDEBUG_LOG("record_feedas_mri_funnel_log set qname[%s] reqsize[%u] resize[%u] sum[%lu]", 
                    q_monitor_it->first.c_str(), qlist[0], qlist.size()-1, sum_q_value);
        } else {
            CWARNING_LOG("checkpoint[%s] not defined!", q_monitor_it->first.c_str());
        }
    }
    // 3.特征覆盖率
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent_ctx is null");
        return -1;
    }

    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (upin_ctx == NULL) {
        CFATAL_LOG("upin_ctx is null");
        return -1;
    }

    ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req process ctx is null");
        return -1;
    }
    im::mri::Tracer feature_tracer;
    feature_tracer.activate(q_ctx, set_adv_feature_key);
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

    uint32_t coverage_ratio_of_pid = (aspreq_data.region_idx[0] == -1) ? 0 : 1;
    feature_tracer.trace(bicr_pid, im::mri::COVERAGE_RATIO, coverage_ratio_of_pid);
    uint32_t coverage_ratio_of_cid = (aspreq_data.region_idx[1] == -1) ? 0 : 1;
    feature_tracer.trace(bicr_cid, im::mri::COVERAGE_RATIO, coverage_ratio_of_cid);
    uint32_t coverage_ratio_of_intent_did = (td.intent_did == 0) ? 0 : 1;
    feature_tracer.trace(bicr_intent_did, im::mri::COVERAGE_RATIO, coverage_ratio_of_intent_did);
    uint32_t coverage_ratio_of_age = (td.new_age_v2_id == 0 && td.age_v2_id == 0) ? 0 : 1;
    feature_tracer.trace(bicr_age, im::mri::COVERAGE_RATIO, coverage_ratio_of_age);
    uint32_t coverage_ratio_of_os = (aspreq_data.os_id == 0) ? 0 : 1;
    feature_tracer.trace(bicr_os, im::mri::COVERAGE_RATIO, coverage_ratio_of_os);
    uint32_t coverage_ratio_of_gender = (td.gender_id == 0) ? 0 : 1;
    feature_tracer.trace(bicr_gender, im::mri::COVERAGE_RATIO, coverage_ratio_of_gender);
    uint32_t coverage_ratio_of_edu = (intent_ctx->_kaiwu_education == 0) ? 0 : 1;
    feature_tracer.trace(bicr_edu, im::mri::COVERAGE_RATIO, coverage_ratio_of_edu);
    uint32_t coverage_ratio_of_cuid = (aspreq_data.mob_cuid[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_cuid, im::mri::COVERAGE_RATIO, coverage_ratio_of_cuid);
    uint32_t coverage_ratio_of_baidu_id = (aspreq_data.baidu_id[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_baidu_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_baidu_id);
    uint32_t coverage_ratio_of_life_stage = (wise_dt_attr_info.stage_id == UINT64_MAX || wise_dt_attr_info.stage_id == 0) ? 0 : 1;
    feature_tracer.trace(bicr_life_stage, im::mri::COVERAGE_RATIO, coverage_ratio_of_life_stage);
    uint32_t coverage_ratio_of_ipv6 = (aspreq_data.user_ipv6_str[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_ipv6, im::mri::COVERAGE_RATIO, coverage_ratio_of_ipv6);
    uint32_t coverage_ratio_of_ipv4 = (td.aspreq_data.user_ip == 0) ? 0 : 1;
    feature_tracer.trace(bicr_ipv4, im::mri::COVERAGE_RATIO, coverage_ratio_of_ipv4);
    uint32_t coverage_ratio_of_device_id = (aspreq_data.device_id[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_device_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_device_id);
    uint32_t coverage_ratio_of_nettype = (aspreq_data.nettype == 0) ? 0 : 1;
    feature_tracer.trace(bicr_nettype, im::mri::COVERAGE_RATIO, coverage_ratio_of_nettype); 
    uint32_t coverage_ratio_of_passport_user_id = (aspreq_data.passport_user_id == 0) ? 0 : 1;
    feature_tracer.trace(bicr_passport_user_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_passport_user_id);
    uint32_t coverage_ratio_of_app_version = (aspreq_data.app_version[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_app_version, im::mri::COVERAGE_RATIO, coverage_ratio_of_app_version);
    uint32_t coverage_ratio_of_app_name = (aspreq_data.app_pkg_name[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_app_name, im::mri::COVERAGE_RATIO, coverage_ratio_of_app_name);
    uint32_t coverage_ratio_of_sdk_version = (aspreq_data.android_version[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_sdk_version, im::mri::COVERAGE_RATIO, coverage_ratio_of_sdk_version);
    uint32_t coverage_ratio_of_android_id = (aspreq_data.android_id[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_android_id, im::mri::COVERAGE_RATIO, coverage_ratio_of_android_id);
    uint32_t coverage_ratio_of_mac_md5 = (aspreq_data.mac_md5[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_mac_md5, im::mri::COVERAGE_RATIO, coverage_ratio_of_mac_md5);
    uint32_t coverage_ratio_of_oaid = (aspreq_data.oaid[0] == 0) ? 0 : 1;
    feature_tracer.trace(bicr_oaid, im::mri::COVERAGE_RATIO, coverage_ratio_of_oaid);
    if (g_switches_on(bd265_add_record)) {
        uint32_t coverage_ratio_of_video_device_score = (td.bd265_video_device_score > 0) ? 1 : 0;
        feature_tracer.trace(bicr_video_device_score, im::mri::COVERAGE_RATIO,
                coverage_ratio_of_video_device_score);
        uint32_t coverage_ratio_of_video_play_score = (td.bd265_video_play_score > 0) ? 1 : 0;
        feature_tracer.trace(bicr_video_play_score, im::mri::COVERAGE_RATIO,
                coverage_ratio_of_video_play_score);
    }

    // 4.值分布
    if (g_switches_on(trace_asp_mri_with_tag_id)) {
        im::mri::Tracer distribution_tracer;
        distribution_tracer.activate(q_ctx, set_adv_distribution_key);
        // 流量机房分布
        uint32_t coverage_ratio_of_bj_isp = (strncmp(PD()->self_platform(), "bj", 2) == 0) ? 1 : 0;
        distribution_tracer.trace(bicr_bj_isp, im::mri::COVERAGE_RATIO, coverage_ratio_of_bj_isp);
        uint32_t coverage_ratio_of_nj_isp = (strncmp(PD()->self_platform(), "nj", 2) == 0) ? 1 : 0;
        distribution_tracer.trace(bicr_nj_isp, im::mri::COVERAGE_RATIO, coverage_ratio_of_nj_isp);
        uint32_t coverage_ratio_of_gz_isp = (strncmp(PD()->self_platform(), "gz", 2) == 0) ? 1 : 0;
        distribution_tracer.trace(bicr_gz_isp, im::mri::COVERAGE_RATIO, coverage_ratio_of_gz_isp);
        uint32_t coverage_ratio_of_hba_isp = (strncmp(PD()->self_platform(), "hba", 2) == 0) ? 1 : 0;
        distribution_tracer.trace(bicr_hba_isp, im::mri::COVERAGE_RATIO, coverage_ratio_of_hba_isp);

        // bes_level分布
        uint32_t bes_level = TD(q_ctx).aspreq_data.bes_stra.bes_level;
        for (int i = 1; i < 7; ++i) {
            std::string name = "bicr_beslevel_" + std::to_string(i);
            const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_name(name);
            uint32_t coverage_ratio = (i == bes_level) ? 1 : 0;
            distribution_tracer.trace(*cp, im::mri::COVERAGE_RATIO, coverage_ratio);
        }
        uint32_t coverage_ratio_of_beslevel_98 = (98 == bes_level) ? 1 : 0;
        distribution_tracer.trace(bicr_beslevel_98, im::mri::COVERAGE_RATIO, coverage_ratio_of_beslevel_98);
        uint32_t coverage_ratio_of_beslevel_99 = (99 == bes_level) ? 1 : 0;
        distribution_tracer.trace(bicr_beslevel_99, im::mri::COVERAGE_RATIO, coverage_ratio_of_beslevel_99);

        // 5.均值
        im::mri::Tracer value_tracer;
        value_tracer.activate(q_ctx, set_adv_value_key);
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; src_idx++) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& advlist = src_info.src_advlist;
            for (auto iter = advlist.begin(); iter != advlist.end(); ++iter) {
                value_tracer.trace(bia_bid_value, im::mri::BID, (*iter)->bid);
            }
        }
    }
    
    CDEBUG_LOG("finish new mri log trace");
    return 0;
}

int ResponseProcessModule::record_feedas_funnel_info(
        im::remix::QueryContext *q_ctx) {
    if (!q_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    baidu::feedasfunnel::FeedasFunnelInfo* feedas_funnel_info = td.feedas_funnel_info;
    CHECK_STAT((feedas_funnel_info != NULL), -1, "feedas_funnel_info is null");
    CHECK_STAT((aspreq_data.search_id != NULL), -1, "search_id is null");
    
    //基础日志信息，使用约定的框架，不可随意改动
    baidu::feedasfunnel::Common* common = feedas_funnel_info->mutable_common();
    CHECK_STAT((common != NULL), -1, "common is null");
    common->set_product_name("feed");
    common->set_module_name("feedas");
    common->set_logid(STR_DEFAULT(aspreq_data.search_id, "-"));
    common->set_timestamp(td.time_stamp * 1000);
    
    //=========================================下方开始as漏斗日志======================================
    //分src的漏斗信息
    record_feedas_funnel_src_info(q_ctx);

    //一次pv携带的基础用户信息
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(upin_ctx != NULL, -1, "upin_ctx is NULL");
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    UmsProcessQueryCtx* ums_ctx =dynamic_cast<UmsProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    CHECK_STAT(ums_ctx != NULL, -1, "uc_ctx is NULL");
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (kaiwu_ctx == NULL || intent_ctx == NULL) {
        CFATAL_LOG("kaiwu ctx or intent_ctx is null");
        return -1;
    }
    ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req process ctx is null");
        return -1;
    }
    RedisProcessQueryCtx* redis_ctx = dynamic_cast<RedisProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, RedisProcessModule));
    CHECK_STAT(redis_ctx != NULL, -1, "redis_ctx is NULL");

    feedas_funnel_info->set_pid(aspreq_data.region_idx[0]);
    feedas_funnel_info->set_cid(aspreq_data.region_idx[1]);
    if (g_switches_on(add_did)) {
        feedas_funnel_info->set_did(td.intent_did);
    }
    if (td.new_age_v2_id != 0) {
        feedas_funnel_info->set_age(td.new_age_v2_id);
    } else {
        feedas_funnel_info->set_age(td.age_v2_id);
    }
    feedas_funnel_info->set_gender(wise_dt_attr_info.gender_id);
    feedas_funnel_info->set_os(aspreq_data.os_id);
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx->_kaiwu_education != 0) {
            feedas_funnel_info->set_edu((uint32_t) intent_ctx->_kaiwu_education);
        }
        feedas_funnel_info->set_app_info_size(intent_ctx->_app_infos.size());
    } else {
        if (kaiwu_ctx->_kaiwu_education != 0) {
            feedas_funnel_info->set_edu((uint32_t) kaiwu_ctx->_kaiwu_education);
        }
        feedas_funnel_info->set_app_info_size(kaiwu_ctx->_app_infos.size());
    }
    feedas_funnel_info->set_cuid(aspreq_data.mob_cuid);
    CDEBUG_LOG("feedas_funnel_info set cuid[%s]", aspreq_data.mob_cuid);
    if (aspreq_data.baidu_id[0] != 0) {
        feedas_funnel_info->set_baiduid(aspreq_data.baidu_id);
    }
    feedas_funnel_info->set_marrage(wise_dt_attr_info.marriage_id);
    feedas_funnel_info->set_life_stage(wise_dt_attr_info.stage_id);
    if (td.aspreq_data.user_ip == 0) {
        feedas_funnel_info->set_ipv6(aspreq_data.user_ipv6_str);
    }
    feedas_funnel_info->set_deviceid(aspreq_data.device_id);
    feedas_funnel_info->set_eid(td.ovlexp_id_list);
    CDEBUG_LOG("feedas_funnel_info set eid[%s]", td.ovlexp_id_list);
    feedas_funnel_info->set_nettype(aspreq_data.nettype);
    feedas_funnel_info->set_passport_id(aspreq_data.passport_user_id);
    feedas_funnel_info->set_use_user_locations(td.use_user_locations);
    feedas_funnel_info->set_use_article_category_id(td.use_article_category_id);
    feedas_funnel_info->set_app_version(aspreq_data.app_version);
    feedas_funnel_info->set_operator_type(aspreq_data.operator_type);
    feedas_funnel_info->set_cate1(aspreq_data.tieba_info.forum_dir);
    feedas_funnel_info->set_cate2(aspreq_data.tieba_info.forum_second_dir);
    feedas_funnel_info->set_mt_filter_list_new_size(aspreq_data.mt_filter_list_new.size());
    feedas_funnel_info->set_mt_whitelist_size(aspreq_data.mt_whitelist.size());
    feedas_funnel_info->set_mt_whitelist_new_size(aspreq_data.mt_whitelist_new.size());
    feedas_funnel_info->set_feeduserq_size(td.feeduserq_size);
    feedas_funnel_info->set_user_dislike_userid_flt_set_size(0); // to be deleted.
    feedas_funnel_info->set_user_dislike_userid_dedup_set_size(req_q_ctx->get_user_dislike_userid_dedup_set().size());
    feedas_funnel_info->set_user_dislike_idea_dedup_set_size(req_q_ctx->get_user_dislike_idea_dedup_set().size());
    feedas_funnel_info->set_user_dislike_trade2_dedup_size(0); // to be deleted.
    feedas_funnel_info->set_user_dislike_brand_dedup_size(0); // to be deleted.
    feedas_funnel_info->set_dislike_high_level_trade_size(req_q_ctx->get_user_dislike_high_trade_table().size());
    feedas_funnel_info->set_refresh_count(aspreq_data.refresh_count);
    feedas_funnel_info->set_video_time_length(aspreq_data.video_time_length);
    feedas_funnel_info->set_max_video_duration(aspreq_data.max_video_duration);
    feedas_funnel_info->set_video_file_size(aspreq_data.video_file_size);
    feedas_funnel_info->set_app_name(aspreq_data.app_pkg_name);
    feedas_funnel_info->set_ip(aspreq_data.user_ip);
    feedas_funnel_info->set_sdk_version(aspreq_data.android_version);
    feedas_funnel_info->set_android_id(aspreq_data.android_id);
    feedas_funnel_info->set_mobile_model(aspreq_data.mobile_model);
    feedas_funnel_info->set_feedannq_res_size(td.feedannq_res_size);
    feedas_funnel_info->set_roiuserq_res_size(td.roiuserq_res_size);
    feedas_funnel_info->set_relq_res_size(td._relq_res_list.size());
    feedas_funnel_info->set_deepintentq_res_size(0); // to be deleted
    feedas_funnel_info->set_tu(aspreq_data.chargelog[0].tu);
    feedas_funnel_info->set_app_sid(aspreq_data.chargelog[0].app_sid);
    feedas_funnel_info->set_has_media_info(td.has_media_info);
    feedas_funnel_info->set_attention_info_size(td.attention_info_size);
    feedas_funnel_info->set_encourage_video_pkg_size(0); // to be deleted
    
    if (g_switches_on(enable_parse_user_device_mac)) {
        feedas_funnel_info->set_mac_md5(aspreq_data.mac_md5);
    }
    
    // 安卓设备的oaid
    if (g_switches_on(url_wildcard_oaid)) {
        feedas_funnel_info->set_oaid(aspreq_data.oaid);
    }

    //q值监控
    std::map<std::string, std::vector<uint32_t> >::iterator it;
    for (it = td.q_value_monitor.begin(); it != td.q_value_monitor.end(); ++it) {
        baidu::feedasfunnel::QValueMonitor* q_value_monitor = feedas_funnel_info->add_q_value_monitor(); 
        if (NULL == q_value_monitor) {
            return -1;        
        } 
        q_value_monitor->set_q_name(it->first.c_str());
        std::vector<uint32_t>& qlist = it->second;
        if (qlist.size() < 1) {
            return -1;
        }
        q_value_monitor->set_requst_num(qlist[0]);
        q_value_monitor->set_result_num(qlist.size()-1);
        if (qlist.size() <= 1) {
            q_value_monitor->set_avg_value(0);
            continue;
        }
        uint32_t tmp_sum = 0;
        for (int i = 1; i < qlist.size(); ++i) {
            tmp_sum += qlist[i];
        }
        q_value_monitor->set_avg_value(tmp_sum * 1.0 / (qlist.size() - 1));
    }

    if (g_switches_on(funnel_bid_type_update)) {
        std::map<std::string, std::vector<std::vector<uint32_t> > >::iterator it;
        for (it = td.q_value_bidtype_monitor.begin(); it != td.q_value_bidtype_monitor.end(); ++it) {
            std::vector<std::vector<uint32_t> >& bidtype_q_value_vec = it->second;
            for (int bidtype_q_value_idx = 0; bidtype_q_value_idx < bidtype_q_value_vec.size(); bidtype_q_value_idx++) {
                if (bidtype_q_value_vec[bidtype_q_value_idx][0] > 0) {
                    baidu::feedasfunnel::QValueMonitor* q_value_monitor = feedas_funnel_info->add_q_value_monitor_update(); 
                    if (NULL == q_value_monitor) {
                        return -1;        
                    } 
                    q_value_monitor->set_q_name(it->first.c_str());
                    std::vector<uint32_t>& qlist = bidtype_q_value_vec[bidtype_q_value_idx];
                    if (qlist.size() < 1) {
                        return -1;
                    }
                    q_value_monitor->set_requst_num(qlist[0]);
                    q_value_monitor->set_result_num(qlist.size() - 1);
                    q_value_monitor->set_bid_type(bidtype_q_value_idx); // set bid_type
                    if (qlist.size() <= 1) {
                        q_value_monitor->set_avg_value(0);
                        continue;
                    }
                    uint32_t tmp_sum = 0;
                    for (int i = 1; i < qlist.size(); ++i) {
                        tmp_sum += qlist[i];
                    }
                    q_value_monitor->set_avg_value(tmp_sum * 1.0 / (qlist.size() - 1));
                    CDEBUG_LOG("q_value_monitor_update set requst_num %u, result_num %u, bid_type %d",
                            qlist[0], qlist.size() - 1, bidtype_q_value_idx);
                }
            }
        }
    }

    if (g_switches_on(feedas_funnel_general_value)) {
        tbb::concurrent_map<std::string, std::vector<float> >::iterator it;
        for (it = td.general_value_monitor.begin(); it != td.general_value_monitor.end(); ++it) {
            baidu::feedasfunnel::GeneralValueMonitor* general_value_monitor = feedas_funnel_info->add_general_value_monitor();
            if (NULL == general_value_monitor) {
                return -1;
            }
            std::vector<float>& general_value_list = it->second;
            if (general_value_list.size() < 1) {
                return -1;
            }
            float tmp_sum = 0;
            for (int i = 0; i < general_value_list.size(); ++i) {
                tmp_sum += general_value_list[i];
            }
            general_value_monitor->set_small_name(it->first.c_str());
            if (td.general_value_monitor_name_map.find(it->first) != td.general_value_monitor_name_map.end()) {
                general_value_monitor->set_big_name(td.general_value_monitor_name_map[it->first].c_str());
            }
            general_value_monitor->set_avg_value(tmp_sum / general_value_list.size());
            CDEBUG_LOG("general_value_monitor set small_name[%s] value[%f]", it->first.c_str(), tmp_sum / general_value_list.size());
        }
    }

    //把bes_level加上
    feedas_funnel_info->set_bes_level(td.aspreq_data.bes_stra.bes_level);
    if (TD(q_ctx).is_uc_freq_succ) {
        //uc的信息
        feedas_funnel_info->set_upin_winfo_dedup_set_size(uc_ctx->get_upin_winfo_dedup_set().size());
        feedas_funnel_info->set_upin_user_dedup_set_size(uc_ctx->get_upin_user_dedup_set().size());
        feedas_funnel_info->set_upin_query_dedup_set_size(uc_ctx->get_upin_query_dedup_set().size());
        feedas_funnel_info->set_upin_ideaid_dedup_set_size(uc_ctx->get_upin_ideaid_dedup_set().size());
        feedas_funnel_info->set_upin_planid_dedup_set_size(uc_ctx->get_upin_planid_dedup_set().size());
        feedas_funnel_info->set_upin_subject_dedup_set_size(uc_ctx->get_upin_subject_dedup_set().size());
        feedas_funnel_info->set_upin_csid_dedup_set_size(uc_ctx->get_upin_csid_dedup_set().size());
        feedas_funnel_info->set_upin_video_sign_dedup_set_size(uc_ctx->get_upin_video_sign_dedup_set().size());
        feedas_funnel_info->set_upin_match_type1_dedup_set_size(uc_ctx->get_upin_match_type1_dedup_set().size());
        feedas_funnel_info->set_upin_triggered_query_dedup_set_size(uc_ctx->get_upin_triggered_query_dedup_set().size());
        feedas_funnel_info->set_upin_title_sign_dedup_set_size(uc_ctx->get_upin_title_sign_dedup_set().size());
        feedas_funnel_info->set_upin_brand_sign_dedup_set_size(uc_ctx->get_upin_brand_sign_dedup_set().size());
        feedas_funnel_info->set_upin_trade2_dedup_set_size(uc_ctx->get_upin_trade2_dedup_set().size());
    } else {
        //upin的信息
        feedas_funnel_info->set_upin_winfo_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_user_dedup_set_size(upin_ctx->get_upin_user_dedup_set().size());
        feedas_funnel_info->set_upin_query_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_ideaid_dedup_set_size(upin_ctx->get_upin_ideaid_dedup_set().size());
        feedas_funnel_info->set_upin_planid_dedup_set_size(upin_ctx->get_upin_planid_dedup_set().size());
        feedas_funnel_info->set_upin_subject_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_csid_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_video_sign_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_match_type1_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_triggered_query_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_title_sign_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_brand_sign_dedup_set_size(0); // to be deleted
        feedas_funnel_info->set_upin_trade2_dedup_set_size(upin_ctx->get_upin_trade2_dedup_set().size());
    }
    CDEBUG_LOG("feedas_funnel add bes_level and upin session");

    //新增一些用户画像平台监控
    feedas_funnel_info->set_is_uas_valid(td.is_uas_valid);
    feedas_funnel_info->set_is_ums_valid(0); // to be deleted
    feedas_funnel_info->set_is_kaiwu_valid(td.is_kaiwu_valid);
    feedas_funnel_info->set_is_upin_valid(0); // to be deleted
    feedas_funnel_info->set_is_use_uas(td.is_use_uas);

    //请求proxy用的信息
    feedas_funnel_info->set_interests_size(td.ori_interest_num);
    feedas_funnel_info->set_query_list_size(td.query_list.size());
    feedas_funnel_info->set_package_list_size(td.package_list.size());
    feedas_funnel_info->set_search_keyword_list_size(td.search_keyword_list.size());
    feedas_funnel_info->set_intent_keyword_list_size(td.intent_keyword_list.size());
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        feedas_funnel_info->set_lt_intent_crowds_size(intent_ctx->_kaiwu_attr.lt_intent_crowds_vector.size());
        feedas_funnel_info->set_looklike_crowds_size(intent_ctx->_looklike_crowds.size());
    } else {
        feedas_funnel_info->set_lt_intent_crowds_size(kaiwu_ctx->_kaiwu_attr.lt_intent_crowds_vector.size());
        feedas_funnel_info->set_looklike_crowds_size(kaiwu_ctx->_looklike_crowds.size());
    }
    feedas_funnel_info->set_ori_querys_size(td.ori_querys_size);
    feedas_funnel_info->set_ori_titles_size(td.ori_titles_size);
    feedas_funnel_info->set_ad_titles_size(td.ad_titles_size);
    feedas_funnel_info->set_news_titles_size(td.news_titles_size);

    //加search_id便于离线资源紧张时二次采样
    feedas_funnel_info->set_search_id(td.aspreq_data.qid_64);
    //新增ums 和 kaiwu中的特征信息日志打点
    if (g_switches_on(feedas_funnel_ums_and_kaiwu_info)) {
        // kaiwu信息
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            feedas_funnel_info->set_kaiwu_ei_query_list_size(intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size());
            
            CDEBUG_LOG("feedas_funnel_info set kaiwu_ei_query_list_size[%d]",
                                intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size());
            feedas_funnel_info->set_kaiwu_30day_wise_query_list_size(intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size());
            CDEBUG_LOG("feedas_funnel_info set kaiwu_30day_wise_query_list_size[%d]",
                                intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size());
        } else {
            feedas_funnel_info->set_kaiwu_ei_query_list_size(kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size());
            
            CDEBUG_LOG("feedas_funnel_info set kaiwu_ei_query_list_size[%d]",
                                    kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size());
            feedas_funnel_info->set_kaiwu_30day_wise_query_list_size(kaiwu_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size());
            CDEBUG_LOG("feedas_funnel_info set kaiwu_30day_wise_query_list_size[%d]",
                                    kaiwu_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size());
        }
        // ums 信息
        feedas_funnel_info->set_ums_attention_short_list_size(ums_ctx->_ums_attr.ums_attention_short_attentions_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_attention_short_list_size[%d]",
                                ums_ctx->_ums_attr.ums_attention_short_attentions_list.size());

        feedas_funnel_info->set_ums_attention_statics_list_size(ums_ctx->_ums_attr.ums_attention_statics_click_show_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_attention_statics_list_size[%d]",
                                ums_ctx->_ums_attr.ums_attention_statics_click_show_list.size());

        feedas_funnel_info->set_ums_primary_category_list_size(ums_ctx->_ums_attr.ums_primary_category_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_primary_category_list_size[%d]",
                                ums_ctx->_ums_attr.ums_primary_category_list.size());

        feedas_funnel_info->set_ums_secondary_category_list_size(ums_ctx->_ums_attr.ums_secondary_category_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_secondary_category_list_size[%d]",
                                ums_ctx->_ums_attr.ums_secondary_category_list.size());

        feedas_funnel_info->set_ums_news_style_super_list_size(ums_ctx->_ums_attr.ums_news_style_super_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_news_style_super_list_size[%d]",
                                ums_ctx->_ums_attr.ums_news_style_super_list.size());

        feedas_funnel_info->set_ums_attention_dislike_list_size(ums_ctx->_ums_attr.ums_attention_dislike_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_attention_dislike_list_size[%d]",
                                ums_ctx->_ums_attr.ums_attention_dislike_list.size());

        feedas_funnel_info->set_ums_attention_video_list_size(ums_ctx->_ums_attr.ums_attention_video_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_attention_video_list_size[%d]",
                                ums_ctx->_ums_attr.ums_attention_video_list.size());

        feedas_funnel_info->set_ums_video_category_list_size(ums_ctx->_ums_attr.ums_video_category_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_video_category_list_size[%d]",
                                ums_ctx->_ums_attr.ums_video_category_list.size());

        feedas_funnel_info->set_ums_video_sub_category_list_size(ums_ctx->_ums_attr.ums_video_sub_category_list.size());
        CDEBUG_LOG("feedas_funnel_info set ums_video_sub_category_list_size[%d]",
                                ums_ctx->_ums_attr.ums_video_sub_category_list.size());

        CDEBUG_LOG("feedas_funnel add ums and kaiwu session");
    }

    if (g_switches_on(uc_funnel)) {
        feedas_funnel_info->set_intent_list_size(wise_dt_attr_info.dt_intent_vector.size());
        feedas_funnel_info->set_interest_list_size(wise_dt_attr_info.dt_interest_vector.size());
        CDEBUG_LOG("feedasfunnel add intent_list_size[%d] and interest_list_size[%d]",
            wise_dt_attr_info.dt_intent_vector.size(), wise_dt_attr_info.dt_interest_vector.size());
    }

    feedas_funnel_info->set_uas_consum_intent_size(wise_dt_attr_info.dt_consum_intent_list.size());
    feedas_funnel_info->set_metainfo_id_size(req_q_ctx->get_metainfo_id_vec().size());
    feedas_funnel_info->set_no_metainfo_id_size(redis_ctx->get_no_metainfo_id_vec().size());
    feedas_funnel_info->set_upin_tag(0); // to be deleted
    CDEBUG_LOG("feedasfunnel add consum_intent_size[%d]", feedas_funnel_info->uas_consum_intent_size());
    //===============================请在上方添加漏斗打点内容==========================
    CDEBUG_LOG("feedas_funnel_info:%s", td.feedas_funnel_info->DebugString().c_str());
#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_write(td.feedas_funnel_info) != 0) {
        CWARNING_LOG("fail to record simulation log");
    } else {
        CDEBUG_LOG("success record simulation log");
    }
#else
    if (FLAGS_enable_dispatcher_pblog && bes::proxy::global_b2logger() != NULL
                && bes::proxy::global_b2log_dispatcher() != NULL) {
        if (bes::proxy::global_b2log_dispatcher()->add_b2log_task(
                    bes::proxy::global_b2logger(), "as_funnel", td.feedas_funnel_info) < 0) {
            CWARNING_LOG("fail to record b2log");
        }
    }
#endif
    return 0;
}

int ResponseProcessModule::record_feedas_funnel_src_info(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    baidu::feedasfunnel::FeedasFunnelInfo* feedas_funnel_info = td.feedas_funnel_info;
    CHECK_STAT((feedas_funnel_info != NULL), -1, "feedas_funnel_info is null");    
    
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        baidu::feedasfunnel::FeedasFunnelSrcInfo* feedas_funnel_src_info = feedas_funnel_info->add_feedas_funnel_src_info();
        if (feedas_funnel_src_info == NULL) {
            return -1;
        }
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        if (g_switches_on(simns_nl_tag)) {
            feedas_funnel_src_info->set_src_id(src_info.src_id * SIMNS_FACTOR);
            feedas_funnel_src_info->set_cmatch(src_info.cmatch * SIMNS_FACTOR);
            CDEBUG_LOG("set simns funnel src:%d", src_info.src_id);
        } else {
            feedas_funnel_src_info->set_src_id(src_info.src_id);
            feedas_funnel_src_info->set_cmatch(src_info.cmatch);
        }
        feedas_funnel_src_info->set_res_num(show_advlist.size());
        
        int list_size = show_advlist.size();
        if (list_size > 0) {
            //打点各个q的均值
            uint64_t ctrq_sum = 0;
            uint64_t clkq_sum = 0;
            uint64_t imageq_sum = 0;
            uint64_t interestq_sum = 0;
            uint64_t roiq_sum = 0;
            for (adv_list_t::iterator it = show_advlist.begin(); it != show_advlist.end(); ++it) {
                advt_data_t *adv_data = *it;
                if (!adv_data) {
                    return -1;
                }
                ctrq_sum += adv_data->ctrq;
                clkq_sum += adv_data->clkq;
                imageq_sum += adv_data->imageq;
                roiq_sum += adv_data->roiq;
            }
            feedas_funnel_src_info->set_ctrq(ctrq_sum/list_size);
            feedas_funnel_src_info->set_clkq(clkq_sum/list_size);
            feedas_funnel_src_info->set_imageq(imageq_sum/list_size);
            feedas_funnel_src_info->set_interestq(interestq_sum/list_size);
            feedas_funnel_src_info->set_roiq(roiq_sum/list_size);
        }
        
        for (adv_list_t::iterator it = show_advlist.begin(); it != show_advlist.end(); ++it) {
            advt_data_t *adv_data = *it;
            if (!adv_data) {
                return -1;
            }
            uint32_t match_type = adv_data->match_type;
            uint32_t bid_type = adv_data->bid_type;
            if (g_switches_on(funnel_bid_type_update)) {
                if (bid_type >= ADV_BID_TYPE_COUNT) {
                    CWARNING_LOG("bid_type %u is bigger than ADV_BID_TYPE_COUNT %d", bid_type, ADV_BID_TYPE_COUNT);
                    continue;
                }
            }
            int ad_type = adv_data->ad_type;
            if (g_switches_on(funnel_store)) {
                if (is_feed_ad_type(ad_type)) {
                    if (td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = 1;
                    } else {
                        td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] += 1;
                    }
                    if (g_switches_on(funnel_bid_type_update)) {
                        if (td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                            std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                        } else {
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                        }
                    }
                } else if (is_pa_ad_type(ad_type)) {
                    if (td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = 1;
                    } else {
                        td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] += 1;
                    }
                    if (g_switches_on(funnel_bid_type_update)) {
                        if (td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                            std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                        } else {
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                        }
                    }
                } else if (is_store_ad_type(ad_type)) {
                    if (td.src_store_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                        td.src_store_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                        td.src_store_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                        td.src_store_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                    } else {
                        td.src_store_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                    }
                } else if (is_estore_ad_type(ad_type)) {
                    if (td.src_onlinestore_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                        td.src_onlinestore_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                        td.src_onlinestore_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                        td.src_onlinestore_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                    } else {
                        td.src_onlinestore_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                    }
                } else if (is_gd_ad_type(ad_type)) {
                    td.src_gd_filter_info[src_idx][TRUE_ADV_REAMIN_NUM] += 1;
                }
            } else {
                if (is_feed_ad_type(ad_type)) {
                    if (td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = 1;
                    } else {
                        td.src_feed_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] += 1;
                    }
                    if (g_switches_on(funnel_bid_type_update)) {
                        if (td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                            std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                        } else {
                            td.src_feed_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                        }
                    }
                } else if (is_pa_ad_type(ad_type)) {
                    if (td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                        td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = 1;
                    } else {
                        td.src_pa_filter_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] += 1;
                    }
                    if (g_switches_on(funnel_bid_type_update)) {
                        if (td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].find(match_type) ==
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM].end()) {
                            std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type] = bidtype_vec;
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] = 1;
                        } else {
                            td.src_pa_filter_bidtype_info_vector[src_idx][TRUE_ADV_REAMIN_NUM][match_type][bid_type] += 1;
                        }
                    }
                } else if (is_gd_ad_type(ad_type)) {
                    td.src_gd_filter_info[src_idx][TRUE_ADV_REAMIN_NUM] += 1;
                }
            }
            CDEBUG_LOG("fix_program_funnel add TRUE_ADV_REAMIN_NUM match_type=[%u] ad_type=[%d]", match_type, ad_type);
        }
        //feed的过滤信息
        for (int i = 0; i < td.src_feed_filter_info_vector[src_idx].size(); ++i) {
            baidu::feedasfunnel::FilterReasonInfo* feed_filter_info = feedas_funnel_src_info->add_feed_filter_info();
            CHECK_STAT((feed_filter_info != NULL), -1, "feed_filter_info is null");
            std::map<uint32_t, uint32_t>::iterator it; 
            for (it = td.src_feed_filter_info_vector[src_idx][i].begin(); it != td.src_feed_filter_info_vector[src_idx][i].end(); ++it) {
                baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = feed_filter_info->add_matchtype_filter_info();
                CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                matchtype_filter_info->set_match_type(it->first);
                matchtype_filter_info->set_number(it->second);
            }
            if (g_switches_on(funnel_bid_type_update)) {
                baidu::feedasfunnel::FilterReasonInfo* feed_filter_bidtype_info = feedas_funnel_src_info->add_feed_filter_update_info();
                CHECK_STAT((feed_filter_bidtype_info != NULL), -1, "feed_filter_bidtype_info is null");
                std::map<uint32_t, std::vector<uint32_t> >::iterator filter_bidtype_it;
                for (filter_bidtype_it = td.src_feed_filter_bidtype_info_vector[src_idx][i].begin();
                        filter_bidtype_it != td.src_feed_filter_bidtype_info_vector[src_idx][i].end(); ++filter_bidtype_it) {
                    std::vector<uint32_t>& bidtype_vec = filter_bidtype_it->second;
                    for (int bidtype_vec_idx = 0; bidtype_vec_idx < bidtype_vec.size(); bidtype_vec_idx++) {
                        if (bidtype_vec[bidtype_vec_idx] > 0) {
                            baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = feed_filter_bidtype_info->add_matchtype_filter_info(); 
                            CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                            matchtype_filter_info->set_match_type(filter_bidtype_it->first);
                            matchtype_filter_info->set_number(bidtype_vec[bidtype_vec_idx]);
                            matchtype_filter_info->set_bid_type(bidtype_vec_idx);
                            CDEBUG_LOG("feed matchtype_filter_info set filter_id %d, match_type %u, number %u, bid_type %u",
                                    i, filter_bidtype_it->first, bidtype_vec[bidtype_vec_idx], bidtype_vec_idx);
                        }
                    }
                }
            }
        }
        //pa闪投的过滤信息
        for (int i = 0; i < td.src_pa_filter_info_vector[src_idx].size(); ++i) {
            baidu::feedasfunnel::FilterReasonInfo* pa_filter_info = feedas_funnel_src_info->add_pa_filter_info();
            CHECK_STAT((pa_filter_info != NULL), -1, "pa_filter_info is null");
            std::map<uint32_t, uint32_t>::iterator it; 
            for (it = td.src_pa_filter_info_vector[src_idx][i].begin(); it != td.src_pa_filter_info_vector[src_idx][i].end(); ++it) {
                baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = pa_filter_info->add_matchtype_filter_info();
                CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                matchtype_filter_info->set_match_type(it->first);
                matchtype_filter_info->set_number(it->second);
            }
            if (g_switches_on(funnel_bid_type_update)) {
                baidu::feedasfunnel::FilterReasonInfo* pa_filter_bidtype_info = feedas_funnel_src_info->add_pa_filter_update_info();
                CHECK_STAT((pa_filter_bidtype_info != NULL), -1, "pa_filter_bidtype_info is null");
                std::map<uint32_t, std::vector<uint32_t> >::iterator filter_bidtype_it;
                for (filter_bidtype_it = td.src_pa_filter_bidtype_info_vector[src_idx][i].begin();
                        filter_bidtype_it != td.src_pa_filter_bidtype_info_vector[src_idx][i].end(); ++filter_bidtype_it) {
                    std::vector<uint32_t>& bidtype_vec = filter_bidtype_it->second;
                    for (int bidtype_vec_idx = 0; bidtype_vec_idx < bidtype_vec.size(); bidtype_vec_idx++) {
                        if (bidtype_vec[bidtype_vec_idx] > 0) {
                            baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = pa_filter_bidtype_info->add_matchtype_filter_info(); 
                            CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                            matchtype_filter_info->set_match_type(filter_bidtype_it->first);
                            matchtype_filter_info->set_number(bidtype_vec[bidtype_vec_idx]);
                            matchtype_filter_info->set_bid_type(bidtype_vec_idx);
                            CDEBUG_LOG("pa matchtype_filter_info set filter_id %d, match_type %u, number %u, bid_type %u",
                                    i, filter_bidtype_it->first, bidtype_vec[bidtype_vec_idx], bidtype_vec_idx);
                        }
                    }
                }
            }
        }

        if (g_switches_on(funnel_store)) {
            // pa store filter info
            for (int i = 0; i < td.src_store_filter_bidtype_info_vector[src_idx].size(); ++i) {
                baidu::feedasfunnel::FilterReasonInfo* store_filter_bidtype_info = feedas_funnel_src_info->add_store_filter_update_info();
                CHECK_STAT((store_filter_bidtype_info != NULL), -1, "store_filter_bidtype_info is null");
                std::map<uint32_t, std::vector<uint32_t> >::iterator filter_bidtype_it;
                for (filter_bidtype_it = td.src_store_filter_bidtype_info_vector[src_idx][i].begin();
                        filter_bidtype_it != td.src_store_filter_bidtype_info_vector[src_idx][i].end(); ++filter_bidtype_it) {
                    std::vector<uint32_t>& bidtype_vec = filter_bidtype_it->second;
                    for (int bidtype_vec_idx = 0; bidtype_vec_idx < bidtype_vec.size(); bidtype_vec_idx++) {
                        if (bidtype_vec[bidtype_vec_idx] > 0) {
                            baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = store_filter_bidtype_info->add_matchtype_filter_info(); 
                            CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                            matchtype_filter_info->set_match_type(filter_bidtype_it->first);
                            matchtype_filter_info->set_number(bidtype_vec[bidtype_vec_idx]);
                            matchtype_filter_info->set_bid_type(bidtype_vec_idx);
                            CDEBUG_LOG("store matchtype_filter_info set filter_id %d, match_type %u, number %u, bid_type %u",
                                    i, filter_bidtype_it->first, bidtype_vec[bidtype_vec_idx], bidtype_vec_idx);
                        }
                    }
                }
            }
            // pa online store filter info
            for (int i = 0; i < td.src_onlinestore_filter_bidtype_info_vector[src_idx].size(); ++i) {
                baidu::feedasfunnel::FilterReasonInfo* onlinestore_filter_bidtype_info = feedas_funnel_src_info->add_onlinestore_filter_update_info();
                CHECK_STAT((onlinestore_filter_bidtype_info != NULL), -1, "onlinestore_filter_bidtype_info is null");
                std::map<uint32_t, std::vector<uint32_t> >::iterator filter_bidtype_it;
                for (filter_bidtype_it = td.src_onlinestore_filter_bidtype_info_vector[src_idx][i].begin();
                        filter_bidtype_it != td.src_onlinestore_filter_bidtype_info_vector[src_idx][i].end(); ++filter_bidtype_it) {
                    std::vector<uint32_t>& bidtype_vec = filter_bidtype_it->second;
                    for (int bidtype_vec_idx = 0; bidtype_vec_idx < bidtype_vec.size(); bidtype_vec_idx++) {
                        if (bidtype_vec[bidtype_vec_idx] > 0) {
                            baidu::feedasfunnel::MatchtypeFilterInfo* matchtype_filter_info = onlinestore_filter_bidtype_info->add_matchtype_filter_info(); 
                            CHECK_STAT((matchtype_filter_info != NULL), -1, "matchtype_filter_info is null");
                            matchtype_filter_info->set_match_type(filter_bidtype_it->first);
                            matchtype_filter_info->set_number(bidtype_vec[bidtype_vec_idx]);
                            matchtype_filter_info->set_bid_type(bidtype_vec_idx);
                            CDEBUG_LOG("onlinestore matchtype_filter_info set filter_id %d, match_type %u, number %u, bid_type %u",
                                    i, filter_bidtype_it->first, bidtype_vec[bidtype_vec_idx], bidtype_vec_idx);
                        }
                    }
                }
            }
        }
        
        //gd的过滤信息
        for (int i = 0; i < td.src_gd_filter_info[src_idx].size(); ++i) {
            feedas_funnel_src_info->add_gd_filter_info(td.src_gd_filter_info[src_idx][i]);
        }
    }
    return 0;
}

int ResponseProcessModule::set_default_feedsession(
        b2log::ImResField& im_res_print) {
    try {
        b2log::GSFeedSession* gs_feed_session = im_res_print.mutable_gs_feed_session();
        if (gs_feed_session == NULL) {
            CWARNING_LOG( "gs_feed_session is null");
            return -1;
        }
        gs_feed_session->set_gs_feed_session_seq("-");
        gs_feed_session->set_gs_feed_time_list("-");
        gs_feed_session->set_gs_feed_title_list("-");
        gs_feed_session->set_gs_feed_multi_preq("-");
        gs_feed_session->set_gs_feed_cat_his("-");
        gs_feed_session->set_gs_feed_sub_cat_his("-");
        gs_feed_session->set_gs_feed_video_cat_his("-");
        gs_feed_session->set_gs_feed_video_sub_cat_his("-");
        gs_feed_session->set_gs_feed_site_his("-");
        gs_feed_session->set_gs_feed_pos_hist("-");

        gs_feed_session->set_gs_feed_video_title_list("-");
        gs_feed_session->set_gs_feed_video_cat_his("-");
        gs_feed_session->set_gs_feed_video_sub_cat_his("-");
        CDEBUG_LOG("set_default_feedsession, with [gs_feed_video_title_list],"
                "[gs_feed_video_cat_his], and [gs_feed_video_sub_cat_his] valued with '-'");

        gs_feed_session->set_gs_feed_att_his("-");
        gs_feed_session->set_gs_feed_intents("-");

        b2log::GSFeedLDA* gs_feed_lda = im_res_print.mutable_gs_feed_lda();
        if (gs_feed_lda == NULL) {
            CWARNING_LOG("gs_feed_lda is null");
            return -1;
        }

        gs_feed_lda->set_gs_feed_lda_ad("-");
        gs_feed_lda->set_gs_feed_lda_as("-");

        CDEBUG_LOG("set_default_feedsession succeed. gs_feed_session_seq[%s] gs_feed_time_list[%s] "
                "gs_feed_title_list[%s] gs_feed_multi_preq[%s] gs_feed_cat_his[%s] gs_feed_sub_cat_his[%s] "
                "gs_feed_video_cat_his[%s] gs_feed_video_sub_cat_his[%s] gs_feed_site_his[%s] gs_feed_pos_hist[%s] "
                "gs_feed_att_his[%s] gs_feed_intents[%s] gs_feed_lda_ad[%s] gs_feed_lda_as[%s]",
        gs_feed_session->gs_feed_session_seq().c_str(),
        gs_feed_session->gs_feed_time_list().c_str(),
        gs_feed_session->gs_feed_title_list().c_str(),
        gs_feed_session->gs_feed_multi_preq().c_str(),
        gs_feed_session->gs_feed_cat_his().c_str(),
        gs_feed_session->gs_feed_sub_cat_his().c_str(),
        gs_feed_session->gs_feed_video_cat_his().c_str(),
        gs_feed_session->gs_feed_video_sub_cat_his().c_str(),
        gs_feed_session->gs_feed_site_his().c_str(),
        gs_feed_session->gs_feed_pos_hist().c_str(),
        gs_feed_session->gs_feed_att_his().c_str(),
        gs_feed_session->gs_feed_intents().c_str(),
        gs_feed_lda->gs_feed_lda_ad().c_str(),
        gs_feed_lda->gs_feed_lda_as().c_str()
        );
    } catch (...) {
        CWARNING_LOG("set_default_feedsession failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::cache_info_dedup(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);

    size_t cache_info_size = td.cache_info.size();
    if (cache_info_size < 2) {
        CDEBUG_LOG("skip cache info dedup");
        return 0;
    }
    CacheItem& last_item = td.cache_info[cache_info_size - 1];

    std::set<uint64_t> ideaid_set;
    for (std::list<uint64_t>::iterator it = last_item.ideaid_list.begin();
            it != last_item.ideaid_list.end();) {
        uint64_t idea_id = *it;
        if (ideaid_set.find(idea_id) != ideaid_set.end()) {
            it = last_item.ideaid_list.erase(it);
            CDEBUG_LOG("erase current duplicate idea_id[%lu]", idea_id);
        } else {
            ideaid_set.insert(idea_id);
            ++it;
            CDEBUG_LOG("dedup ideaid_set add[%lu]", idea_id);
        }
    }

    std::set<uint64_t> unitid_set;
    for (std::list<uint64_t>::iterator it = last_item.unitid_list.begin();
            it != last_item.unitid_list.end();) {
        uint64_t unit_id = *it;
        if (unitid_set.find(unit_id) != unitid_set.end()) {
            it = last_item.unitid_list.erase(it);
            CDEBUG_LOG("erase current duplicate unit_id[%lu]", unit_id);
        } else {
            unitid_set.insert(unit_id);
            ++it;
            CDEBUG_LOG("dedup unitid_set add[%lu]", unit_id);
        }
    }

    for (size_t i = 0; i < cache_info_size - 1; ++i) {
        CacheItem& cur_item = td.cache_info[i];

        //idea_id dedup
        std::list<uint64_t>::iterator idea_it = cur_item.ideaid_list.begin();
        while (idea_it != cur_item.ideaid_list.end()) {
            uint64_t idea_id = *idea_it;
            if (ideaid_set.find(idea_id) != ideaid_set.end()) {
                idea_it = cur_item.ideaid_list.erase(idea_it);
                CDEBUG_LOG("erase duplicate idea_id[%lu]", idea_id);
            } else {
                ++idea_it;
                CDEBUG_LOG("cache remain idea_id[%lu]", idea_id);
            }
        }

        //unit_id dedup
        std::list<uint64_t>::iterator unit_it = cur_item.unitid_list.begin();
        while (unit_it != cur_item.unitid_list.end()) {
            uint64_t unit_id = *unit_it;
            if (unitid_set.find(unit_id) != unitid_set.end()) {
                unit_it = cur_item.unitid_list.erase(unit_it);
                CDEBUG_LOG("erase duplicate unit_id[%lu]", unit_id);
            } else {
                ++unit_it;
                CDEBUG_LOG("cache remain unit_id[%lu]", unit_id);
            }
        }
    }

    for (std::vector<CacheItem>::iterator it = td.cache_info.begin();
            it != td.cache_info.end();) {
        if (g_switches_on(update_cache_info_fix)) {
            CDEBUG_LOG("ideaid_list and unitid_list empty, clear cache_item");
            if (it->ideaid_list.empty() && it->unitid_list.empty()) {
                it = td.cache_info.erase(it);
                CDEBUG_LOG("erase cache item, timestamp[%lu]", it->timestamp);
            } else {
                ++it;
            }
                continue;
        }

        if (it->ideaid_list.empty() || it->unitid_list.empty()) {
            it = td.cache_info.erase(it);
            CDEBUG_LOG("erase cache item, timestamp[%lu]", it->timestamp);
        } else {
            ++it;
        }
    }

    return 0;
}

int ResponseProcessModule::cache_info_truncate(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);

    uint32_t adv_truncate_num = REDIS_ADV_TRUNCATE_NUM;
    if (PD()->redis_conf->has_adv_truncate_num()) {
        adv_truncate_num = PD()->redis_conf->adv_truncate_num();
        CDEBUG_LOG("redis adv_truncate_num[%u]", adv_truncate_num);
    }

    size_t total_adv_num = 0;
    size_t total_unit_num = 0;
    for (size_t i = 0; i < td.cache_info.size(); ++i) {
        CacheItem& cache_item = td.cache_info[i];
        total_adv_num += cache_item.ideaid_list.size();
        if (g_switches_on(cache_unit_truncate)) {
            total_unit_num += cache_item.unitid_list.size();
        }
    }
    CDEBUG_LOG("total cache adv_num[%u]", total_adv_num);
    CDEBUG_LOG("total cache unit num[%u]", total_unit_num);

    int unit_truncate_num = total_adv_num - adv_truncate_num;

    if (g_switches_on(cache_unit_truncate_fix)) {
        unit_truncate_num = total_unit_num - adv_truncate_num;
        CDEBUG_LOG("eureka cache unit truncate num is %d", unit_truncate_num);
    }
    if (g_switches_on(cache_unit_truncate)) {
        CDEBUG_LOG("cache unit truncate_num[%d]", unit_truncate_num);
        if (unit_truncate_num > 0) {
            for (std::vector<CacheItem>::iterator it = td.cache_info.begin();
                 it != td.cache_info.end();) {
                if (unit_truncate_num <= 0) {
                    CDEBUG_LOG("finish cache info unit truncate[%d]", unit_truncate_num);
                    break;
                }
                CacheItem& cache_item = *it;
                if (cache_item.ideaid_list.size() <= unit_truncate_num) {
                    CDEBUG_LOG("truncate early cache item unit with size[%u]",
                               cache_item.unitid_list.size());
                    unit_truncate_num -= cache_item.unitid_list.size();
                    if (cache_item.ideaid_list.size() == 0) {
                        it = td.cache_info.erase(it);
                    } else {
                        cache_item.unitid_list.clear();
                        ++it;
                    }
                } else {
                    for (std::list<uint64_t>::iterator unit_it = cache_item.unitid_list.begin();
                         unit_it != cache_item.unitid_list.end();) {
                        if (unit_truncate_num <= 0) {
                            CDEBUG_LOG("finish cache item unit truncate[%d]", unit_truncate_num);
                            break;
                        }
                        CDEBUG_LOG("truncate cache unit_id[%lu]", *unit_it);
                        --unit_truncate_num;
                        unit_it = cache_item.unitid_list.erase(unit_it);
                    }
                    break;
                }
            }
        }
    }

    int truncate_num = total_adv_num - adv_truncate_num;
    CDEBUG_LOG("cache adv truncate_num[%d]", truncate_num);

    if (g_switches_on(eureka_cache_update_add_notice)) {
        CDEBUG_LOG("cache info size is %d", td.cache_info.size());
        if (td.cache_info.size() > 0) {
            td.eureka_cache_cur_pv_unit_size = td.cache_info[td.cache_info.size() - 1].unitid_list.size();
            td.eureka_cache_cur_pv_idea_size = td.cache_info[td.cache_info.size() - 1].ideaid_list.size();
        }
        td.eureka_cache_unit_size = unit_truncate_num > 0 ? adv_truncate_num : total_unit_num;
        td.eureka_cache_idea_size = truncate_num > 0 ? adv_truncate_num : total_adv_num;
        CDEBUG_LOG("eureka cache info %d, %d, %d, %d",
                   td.eureka_cache_cur_pv_unit_size,
                   td.eureka_cache_cur_pv_idea_size,
                   td.eureka_cache_unit_size,
                   td.eureka_cache_idea_size);
    }
    if (truncate_num <= 0) {
        CDEBUG_LOG("no need redis adv truncate");
        return 0;
    }

    for (std::vector<CacheItem>::iterator it = td.cache_info.begin();
            it != td.cache_info.end(); ) {
        if (truncate_num <= 0) {
            CDEBUG_LOG("finish cache info truncate[%d]", truncate_num);
            break;
        }

        CacheItem& cache_item = *it;
        if (cache_item.ideaid_list.size() <= truncate_num) {
            CDEBUG_LOG("truncate early cache item with size[%u]",
                    cache_item.ideaid_list.size());
            truncate_num -= cache_item.ideaid_list.size();
            if (g_switches_on(cache_unit_truncate)) {
                cache_item.ideaid_list.clear();
                if (cache_item.unitid_list.size() == 0) {
                    it = td.cache_info.erase(it);
                } else {
                    ++it;
                }
                CDEBUG_LOG("Do not clear unit_list");
            } else {
                it = td.cache_info.erase(it);
            }
        } else {
            //删掉当前缓存项中asq排序后靠前的idea_id(按照cpm从高到低排序)
            for (std::list<uint64_t>::iterator idea_it = cache_item.ideaid_list.begin();
                    idea_it != cache_item.ideaid_list.end(); ) {
                if (truncate_num <= 0) {
                    CDEBUG_LOG("finish cache item truncate[%d]", truncate_num);
                    break;
                }
                CDEBUG_LOG("truncate cache idea_id[%lu]", *idea_it);
                --truncate_num;
                idea_it = cache_item.ideaid_list.erase(idea_it);
            }
            break;
        }
    }

    return 0;
}

int ResponseProcessModule::dedup_filter_cache_info(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    uint32_t cache_type = td.cache_type;
    CDEBUG_LOG("dedup_filter_cache_info cache_type[%d]", cache_type);
    td.filter_write_len = td.filter_cache_write.size();
    CDEBUG_LOG("filter_cache before merge td.filter_write_len[%d]", td.filter_write_len);
    for (auto& item : td.filter_cache_read) {
        if (cache_type == CACHE_FLT_UNIT) {
            CDEBUG_LOG("cur_unit_set find unitid[%d]", item.unit_id);
            if (td.cur_unit_set.find(item.unit_id) == td.cur_unit_set.end()) {
                td.filter_cache_write.emplace_back(item);
                td.cur_unit_set.insert(item.unit_id);
            } else {
                td.filter_dedup_len++;
            }
        } else {
            if (td.cur_idea_set.find(item.idea_id) == td.cur_idea_set.end()) {
                CDEBUG_LOG("cur_unit_set find ideaid[%d]", item.idea_id);
                td.filter_cache_write.emplace_back(item);
                td.cur_idea_set.insert(item.idea_id);
            } else {
                td.filter_dedup_len++;
            }
        }
    }
    td.filter_merge_len = td.filter_cache_write.size();
    CDEBUG_LOG("filter_cache after merge td.filter_write_len[%d]", td.filter_write_len);
    return 0;
}

int ResponseProcessModule::dedup_qcache_info(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("dedup_qcache_info qcache_read size[%d]", td.qcache_read.size());

    td.qcache_write_len =  td.qcache_write.size();
    CDEBUG_LOG("qcache before merge td.qcache_write_len[%d]", td.qcache_write_len);

    for (auto& item : td.qcache_read) {
        CDEBUG_LOG("cur_idea_set find idea_id[%d]", item.idea_id);
        if (td.cur_qcache_idea_set.find(item.idea_id) == td.cur_qcache_idea_set.end()) {
            td.qcache_write.emplace_back(item);
            td.cur_qcache_idea_set.insert(item.idea_id);
        } else {
            td.qcache_dedup_len++;
        }
    }
    td.qcache_merge_len = td.qcache_write.size();
    CDEBUG_LOG("qcache after merge td.qcache_merge_len[%d]", td.qcache_merge_len);
    return 0;
}

int ResponseProcessModule::merge_cache_info(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("filter_merge_len[%d], td.qcache_merge_len[%d]", td.filter_merge_len, td.qcache_merge_len);
    
    uint32_t src_id = td.aspreq_data.src_id[0];
    if (td.src_info == NULL) {
        CWARNING_LOG("src_id[%d] not in src_info_conf", src_id);
        return -1;
    }

    uint32_t write_filter_cache_limit = 
        td.src_info->src_params().has_write_filter_cache_limit() ? 
        td.src_info->src_params().write_filter_cache_limit() : 0;
    uint32_t write_qcache_limit = 
        td.src_info->src_params().has_write_qcache_limit() ? 
        td.src_info->src_params().write_qcache_limit() : 0;
    CDEBUG_LOG("write_filter_cache_limit[%d], write_qcache_limit[%d]", write_filter_cache_limit, write_qcache_limit);

    int cache_type = td.cache_type;
    CDEBUG_LOG("merge_cache_info cache_type[%d]", cache_type);

    redis::QRedisInfo redis_info;
    for (auto& item : td.filter_cache_write) {
        if (td.filnal_filter_write_len > write_filter_cache_limit) {
            break;
        }
        redis::QRedisItem* redis_item = redis_info.add_filter_redis_item();
        redis_item->set_timestamp(item.timestamp);
        if (cache_type == CACHE_FLT_UNIT) {
            redis_item->set_unit_id(item.unit_id);
        } if (cache_type == CACHE_FLT_IDEA) {
            if (g_switches_on(enable_cache_flt_idea_add_unit)) {
                redis_item->set_unit_id(item.unit_id);
            }
            redis_item->set_idea_id(item.idea_id);
        }
        if (g_switches_on(fc_cache_q)) {
            if (g_switches_on(use_cache_ctrq)) {
                redis_item->set_orig_ctrq(item.orig_ctrq);
            }
            redis_item->set_deeproiq(item.deeproiq);
            redis_item->set_orig_roiq(item.orig_roiq);
            if (g_switches_on(use_cache_eplayq)) {
                redis_item->set_eplayq(item.eplayq);
            }
        }
        CDEBUG_LOG("filter_cache_write timestamp[%ld], idea_id[%ld]",
                item.timestamp, item.idea_id);

        td.filnal_filter_write_len++;
    }

    for (auto& item : td.qcache_write) {
        if (td.filnal_qcache_write_len > write_qcache_limit) {
            break;
        }
        redis::QRedisItem* redis_item = redis_info.add_qcache_redis_item();
        redis_item->set_timestamp(item.timestamp);
        redis_item->set_unit_id(item.unit_id);
        redis_item->set_idea_id(item.idea_id);
        if (g_switches_on(use_cache_ctrq)) {
            redis_item->set_orig_ctrq(item.orig_ctrq);
        }
        redis_item->set_deeproiq(item.deeproiq);
        redis_item->set_orig_roiq(item.orig_roiq);
        if (g_switches_on(use_cache_eplayq)) {
            redis_item->set_eplayq(item.eplayq);
        }
        CDEBUG_LOG("qcache_write timestamp[%ld], idea_id[%ld]",
                item.timestamp, item.idea_id);
        td.filnal_qcache_write_len++;
    }
    
    CDEBUG_LOG("td.filnal_filter_write_len[%d], td.filnal_qcache_write_len[%d]", 
            td.filnal_filter_write_len, td.filnal_qcache_write_len);

    std::string serialize_data;
    if (!redis_info.SerializeToString(&serialize_data)) {
        CWARNING_LOG("fail to serialize redis info[%s] to string",
                redis_info.ShortDebugString().c_str());
        return -1;
    }

    //将序列化后的数据写入redis
    CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
    CHECK_STAT_FATAL(cache_redis_client_manager != NULL,
            im::remix::REMIX_ERROR, "fail to get cache_redis_client_manager");
    NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(NL_REDIS_CLIENT);
    CHECK_STAT_FATAL(p_redis_client != NULL, -1,
            "fail to get redis client instance");
    bsl::string redis_key;
    if (g_switches_on(cache_support_cmatch)) {
        redis_key.appendf("qc_%d_%s", src_id, td.aspreq_data.mob_cuid);
    } else {
        redis_key.appendf("qc_%s", td.aspreq_data.mob_cuid);
    }
    CDEBUG_LOG("write redis key[%s] value[%s]",
                redis_key.c_str(), redis_info.ShortDebugString().c_str());

    uint32_t key_ttl = 
        PD()->redis_conf->has_cache_ttl() ? PD()->redis_conf->cache_ttl() : 0;
    if (g_switches_on(use_qcache_key_ttl)) {
        key_ttl = 
        td.src_info->src_params().has_qcache_key_ttl() ? 
        td.src_info->src_params().qcache_key_ttl() : key_ttl;
    }
    CDEBUG_LOG("set redis key[%s] ttl[%u]", redis_key.c_str(), key_ttl);
    if (!p_redis_client->setex(redis_key, serialize_data, key_ttl)) {
        CWARNING_LOG("fail to write redis, key[%s] value[%s]",
                redis_key.c_str(), redis_info.ShortDebugString().c_str());
        return -1;
    }

    return 0;
}

int ResponseProcessModule::filter_q_cache_info_update(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    if (dedup_filter_cache_info(q_ctx) < 0) {
        CWARNING_LOG("dedup_filter_cache_info failed");
    }
    if (dedup_qcache_info(q_ctx) < 0) {
        CWARNING_LOG("dedup_qcache_info failed");
    }
    if (merge_cache_info(q_ctx) < 0) {
        CWARNING_LOG("merge_cache_info failed");
        return -1;
    }
    return 0;
}

int ResponseProcessModule::cache_info_update(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(cur_ctx != NULL);

    try {
        if (!g_switches_on(cache_info_split)) {
            if (g_switches_on(cache_info)) {
                dedup_filter_cache_info(q_ctx);
                dedup_qcache_info(q_ctx);
                merge_cache_info(q_ctx);
            }
        }
        
        if (!g_switches_on(close_refresh_cache)) {
            //本次pv保存的广告和redis中的历史广告进行去重、截断
            cache_info_dedup(q_ctx);
            cache_info_truncate(q_ctx);
            
            uint32_t use_cache_id_type = PD()->global_params_conf->use_cache_id_type();
            //序列化
            redis::RedisInfo redis_info;
            cur_ctx->_cache_idea_num = 0;
            cur_ctx->_cache_unit_num = 0;
            for (uint32_t i = 0; i < td.cache_info.size(); ++i) {
                CacheItem& cache_item = td.cache_info[i];
                redis::RedisItem* redis_item = redis_info.add_redis_item();
                if (!redis_item) {
                    CFATAL_LOG("redis_item is NULL");
                    return -1;
                }

                redis_item->set_timestamp(cache_item.timestamp);

                if (g_switches_on(cache_only_use_unit_or_idea)) {
                    if (USE_IDEAID == use_cache_id_type) {
                        for (std::list<uint64_t>::iterator it = cache_item.ideaid_list.begin();
                                it != cache_item.ideaid_list.end(); ++it) {
                            redis_item->add_idea_id(*it);
                            cur_ctx->_cache_idea_num++;
                            CDEBUG_LOG("add idea_id[%lu]", *it);
                        }
                        CDEBUG_LOG("eureka cache use ideaid, id_type[%u]", use_cache_id_type);
                    } else if (USE_UNITID == use_cache_id_type) {
                        for (std::list<uint64_t>::iterator it = cache_item.unitid_list.begin();
                                it != cache_item.unitid_list.end(); ++it) {
                            redis_item->add_unit_id(*it);
                            cur_ctx->_cache_unit_num++;
                            CDEBUG_LOG("add unit_id[%lu]", *it);
                        }
                        CDEBUG_LOG("eureka cache use unitid, id_type[%u]", use_cache_id_type);
                    }
                } else {
                    for (std::list<uint64_t>::iterator it = cache_item.ideaid_list.begin();
                            it != cache_item.ideaid_list.end(); ++it) {
                        redis_item->add_idea_id(*it);
                        cur_ctx->_cache_idea_num++;
                        CDEBUG_LOG("add idea_id[%lu]", *it);
                    }
                    for (std::list<uint64_t>::iterator it = cache_item.unitid_list.begin();
                            it != cache_item.unitid_list.end(); ++it) {
                        redis_item->add_unit_id(*it);
                        cur_ctx->_cache_unit_num++;
                        CDEBUG_LOG("add unit_id[%lu]", *it);
                    }
                }
            }

            std::string serialize_data;
            if (!redis_info.SerializeToString(&serialize_data)) {
                CWARNING_LOG("fail to serialize redis info[%s] to string",
                        redis_info.ShortDebugString().c_str());
                return -1;
            }

            //将序列化后的数据写入redis
            CacheRedisClient* p_redis_client = CacheRedisClient::instance();
            CHECK_STAT_FATAL(p_redis_client != NULL, -1,
                    "fail to get redis client instance");
            bsl::string redis_key;
            redis_key.appendf("%s", td.aspreq_data.mob_cuid);
            CDEBUG_LOG("write redis key[%s] value[%s]",
                        redis_key.c_str(), redis_info.ShortDebugString().c_str());

            uint32_t key_ttl = REDIS_KEY_TTL;
            if (g_switches_on(fix_ums_redsi_ttl)) {
                if (PD()->redis_conf->has_brush_schedule_key_ttl()) {
                    key_ttl = PD()->redis_conf->brush_schedule_key_ttl();
                    CDEBUG_LOG("set redis key[%s] ttl[%u]", redis_key.c_str(), key_ttl);
                }
            } else {
                if (PD()->redis_conf->has_key_ttl()) {
                    key_ttl = PD()->redis_conf->key_ttl();
                    CDEBUG_LOG("set redis key[%s] ttl[%u]", redis_key.c_str(), key_ttl);
                }
            }

            if (!p_redis_client->setex(redis_key, serialize_data, key_ttl)) {
                CWARNING_LOG("fail to write redis, key[%s] value[%s]",
                        redis_key.c_str(), redis_info.ShortDebugString().c_str());
                return -1;
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    return 0;
}

int ResponseProcessModule::cache_info_update_metainfo(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    RedisProcessQueryCtx* redis_ctx =
            dynamic_cast<RedisProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, RedisProcessModule));
    CHECK_WARNING_RETURN(redis_ctx != NULL);
    const std::vector<bsl::string> no_metainfo_id_vec = redis_ctx->get_no_metainfo_id_vec();
    CDEBUG_LOG("no_metainfo_id_vec size[%u]", no_metainfo_id_vec.size());
    if (no_metainfo_id_vec.size() < 1) {
        return 0;
    }
    yacl::YaclConfPtr<RedisConf>& redis_conf = PD()->redis_conf;
    baidu::rpc::Channel channel;
    baidu::rpc::ChannelOptions options;
    options.protocol = baidu::rpc::PROTOCOL_NSHEAD;
    options.timeout_ms = redis_conf->metainfo_timeout_ms();
    options.max_retry = 0;
    if (channel.Init(redis_conf->metainfo_bns().c_str(),
                redis_conf->metainfo_load_balancer_name().c_str(), &options) != 0) {
        CWARNING_LOG("Init channel failed bns[%s]", redis_conf->metainfo_bns().c_str());
        return -1;
    }
    baidu::rpc::NsheadMessage request;
    baidu::rpc::NsheadMessage response;
    //request json {"source":0,"cmd":0,"type":0,"column":["contentcms_intervene_data","nativeadsInfo","news_category","news_sub_category","news_attention","title","mthid","site_name","gd_brand_info","news_category_v1","news_category_v2","news_sub_category_v1","news_sub_category_v2","political_level","is_shantou"],"data":[{"nid":"9139183015434738020"}]}
    bsl::string request_json;
    request_json.appendf("{\"source\":0,\"cmd\":0,\"type\":0,\"column\":"\
            "[\"contentcms_intervene_data\",\"nativeadsInfo\",\"news_category\",\"news_sub_category\","\
            "\"news_attention\",\"title\",\"mthid\",\"site_name\",\"gd_brand_info\",\"news_category_v1\","\
            "\"news_category_v2\",\"news_sub_category_v1\",\"news_sub_category_v2\",\"political_level\","\
            "\"is_shantou\"],\"data\":");
    request_json.appendf("[{\"nid\":\"%s\"}", no_metainfo_id_vec[0].c_str());
    for (size_t i = 1; i < no_metainfo_id_vec.size(); ++i) {
        request_json.appendf(",{\"nid\":\"%s\"}", no_metainfo_id_vec[i].c_str());
    }
    request_json.appendf("]}");
    request.body.append(request_json.c_str());
    //request.head.provider[0] = '\0';
    //request.head.log_id = 0;
    baidu::rpc::Controller cntl;
    // 请求资讯服务获取资讯数据，再写入redis
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        channel.CallMethod(NULL, &cntl, &request, &response, NULL/*done*/);
    }
    CDEBUG_LOG("metainfo request[%s]", request.body.to_string().c_str());
    if (cntl.Failed()) {
        CDEBUG_LOG("metainfo response failed");
        return -1;
    }
    const std::string& res_str = response.body.to_string();
    CDEBUG_LOG("metainfo response[%s]", res_str.c_str());
    try {
        char decode_str[METAINFO_JSON_SIZE] = {0};
        if (ul_utf8_to_gbk(decode_str, sizeof(decode_str), res_str.c_str()) < 0) {
            CWARNING_LOG("metainfo response[%s] ul_utf8_to_gbk fail", res_str.c_str());
            return -1;
        }
        rapidjson::Document res_json;
        res_json.Parse<0>(decode_str);
        if (res_json.HasParseError() || !res_json.IsObject() || !res_json.HasMember("data") || !res_json["data"].IsArray()) {
            CDEBUG_LOG("metainfo response parse null");
            return -1;
        }
    
        CacheRedisClient* p_redis_client = CacheRedisClient::instance();
        CHECK_STAT_FATAL(p_redis_client != NULL, -1,
                "fail to get redis client instance");
        const uint32_t max_tag_elements = 3;
        uint32_t key_ttl = redis_conf->metainfo_ttl();
        std::vector<bsl::string> redis_key_list;
        std::vector<bsl::string> redis_val_list;
        bsl::string redis_key;
        bsl::string redis_val;
        bsl::string tag;
        for (size_t i = 0; i < res_json["data"].Size(); ++i) {
            const rapidjson::Value& item_json = res_json["data"][i]; 
            if (!item_json.IsObject() || !item_json.HasMember("nid") || !item_json["nid"].IsString()) {
                continue;
            }
            redis_key.clear();
            redis_val.clear();
            tag.clear();
            redis_key.appendf("meta_info_%s", item_json["nid"].GetString());
            // 封装redis value json
            if (item_json.HasMember("news_category_v2") && item_json["news_category_v2"].IsString()) {
                if (item_json.HasMember("news_attention") && item_json["news_attention"].IsObject()) {
                    uint32_t tag_num = 0;
                    for (rapidjson::Value::ConstMemberIterator it = item_json["news_attention"].MemberBegin();
                            it != item_json["news_attention"].MemberEnd() && it->name.IsString(); ++it) {
                        if (0 < tag_num) {
                            tag.appendf(",%s", it->name.GetString());
                        } else {
                            tag.appendf("%s", it->name.GetString());
                        }
                        ++tag_num;
                        if (tag_num >= max_tag_elements) {
                            break;
                        }
                    }
                }
                redis_val.appendf("{\"src\":\"%s\"", (item_json.HasMember("site_name") &&
                            item_json["site_name"].IsString()) ? item_json["site_name"].GetString() : "");
                redis_val.appendf(",\"author\":\"%s\"", (item_json.HasMember("mthid") &&
                            item_json["mthid"].IsString()) ? item_json["mthid"].GetString() : "");
                redis_val.appendf(",\"category\":\"%s\"", (item_json.HasMember("news_category_v2") &&
                            item_json["news_category_v2"].IsString()) ? item_json["news_category_v2"].GetString() : "");
                redis_val.appendf(",\"sub_category\":\"%s\"", (item_json.HasMember("news_sub_category_v2") &&
                            item_json["news_sub_category_v2"].IsString()) ? item_json["news_sub_category_v2"].GetString() : "");
                redis_val.appendf("}");
            } else {
                if (item_json.HasMember("manual_tags") && item_json["manual_tags"].IsString()) {
                    std::vector<std::string> elements;
                    string_split(elements, item_json["manual_tags"].GetString(), ' ');
                    for (size_t j = 0; j < max_tag_elements && j < elements.size(); ++j) {
                        if (0 < j) {
                            tag.appendf(",%s",elements[j].c_str());
                        } else {
                            tag.appendf("%s",elements[j].c_str());
                        }
                    }
                }
                redis_val.appendf("{\"src\":\"%s\"", (item_json.HasMember("uploader") &&
                            item_json["uploader"].IsString()) ? item_json["uploader"].GetString() : "");
                redis_val.appendf(",\"author\":\"%s\"", (item_json.HasMember("mthid") &&
                            item_json["mthid"].IsString()) ? item_json["mthid"].GetString() : "");
                redis_val.appendf(",\"category\":\"%s\"", (item_json.HasMember("new_cate_v2") &&
                            item_json["new_cate_v2"].IsString()) ? item_json["new_cate_v2"].GetString() : "");
                redis_val.appendf(",\"sub_category\":\"%s\"", (item_json.HasMember("new_sub_cate_v2") &&
                            item_json["new_sub_cate_v2"].IsString()) ? item_json["new_sub_cate_v2"].GetString() : "");
                redis_val.appendf("}");
            }
            redis_key_list.push_back(redis_key);
            redis_val_list.push_back(redis_val);
            CDEBUG_LOG("metainfo push to redis key[%s] value[%s]", redis_key.c_str(), redis_val.c_str());
        }
        // 写入redis
        if (!p_redis_client->msetex(redis_key_list, redis_val_list, key_ttl)) {
            CWARNING_LOG("redis msetex fail");
            return -1;
        }
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("cache_info_update_metainfo fail");
        return -1;
    } catch (...) {
        CWARNING_LOG("cache_info_update_metainfo fail for sth except happened");
        return -1;
    }
    return 0;
}

// 在写simulation日志时,需要从redis读来的qid全部恢复为qname
static void recover_qname_from_qid(redis::PredictorCacheAdvItem* adv_item) {
    for (uint32_t q_idx = 0; q_idx < adv_item->result_qualities_size(); ++q_idx) {
        auto quality = adv_item->mutable_result_qualities(q_idx);
        if (!quality) {
            CFATAL_LOG("quality is null");
            return;
        }
        CDEBUG_LOG("try to recover qid [%s]", quality->q_name().c_str());
        auto q_id_to_q_name = PD()->q_name_mappings->get_q_id_to_q_name_by_key(quality->q_name());
        if (q_id_to_q_name) {
            const std::string& q_name= q_id_to_q_name->q_name();
            quality->set_q_name(q_name);
            CDEBUG_LOG("recover qname[%s] from qid[%s]",
                    q_id_to_q_name->q_name().c_str(), q_id_to_q_name->q_id().c_str());
        }
    }
    return;
}

static int generate_p_cache_to_simulation_model_level(uint64_t delta_time,
        redis::PredictorCacheModelItem* model_item_from_predictor,
        redis::PredictorCacheModelItem* model_item_from_cache,
        PCacheWriteMap* write_model_map,
        PCacheReadMap* read_model_map) {
    CDEBUG_LOG("start to generate_p_cache_to_simulation_model_level, model_name[%s]",
            model_item_from_predictor->model_name().c_str());
    if (!write_model_map) {
        CDEBUG_LOG("write_model_map is null");
        return -1;
    }
    for (auto adv_iter: *write_model_map) {
        uint64_t com_idea_id = adv_iter.first;
        if (read_model_map->find(com_idea_id) != read_model_map->end()) {
            auto adv_item = model_item_from_predictor->add_adv_items();
            if (!adv_item) {
                CFATAL_LOG("adv_item is null");
                return -1;
            }
            adv_item->set_com_idea_id(adv_iter.first);
            adv_item->mutable_result_qualities()->CopyFrom(*adv_iter.second);

            adv_item = model_item_from_cache->add_adv_items();
            if (!adv_item) {
                CFATAL_LOG("adv_item is null");
                return -1;
            }
            adv_item->CopyFrom(*(*read_model_map)[com_idea_id]);
            adv_item->set_timestamp_delay(adv_item->timestamp_delay() + delta_time);
            recover_qname_from_qid(adv_item);
        }
    }
    return 0;
}

int ResponseProcessModule::record_predictor_cache_to_simulation(
        im::remix::QueryContext *q_ctx,
        baidu::feedas::SimulationPblog* simulation_pblog) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    if (td.pcache_info.qdiff_mode_model_set.empty()) {
        CDEBUG_LOG("No model in qdiff mode, skip record predictor cache to simulation log");
        return 0;
    }

    uint64_t now_time = get_us_time() / US_TRANS_SECONDS;
    uint64_t delta_time = now_time - td.pcache_info.predictor_cache_redis_item.last_update_timestamp_sec();
    auto result_from_predictor = simulation_pblog->mutable_result_from_predictor();
    auto result_from_cache = simulation_pblog->mutable_result_from_cache();
    result_from_predictor->set_last_update_timestamp_sec(now_time);
    result_from_cache->set_last_update_timestamp_sec(now_time);
    auto& write_map = td.pcache_info.predictor_cache_write_map;
    auto& read_map = td.pcache_info.predictor_cache_read_map;

    auto write_phase_iter = write_map.begin();
    for (; write_phase_iter != write_map.end(); ++write_phase_iter) {
        const std::string& phase_name = write_phase_iter->first;
        std::map<std::string, PCacheWriteMap*>* write_phase_map = &write_phase_iter->second;
        if (write_phase_map->empty() || read_map.find(phase_name) == read_map.end() ||
                read_map[phase_name].empty()) {
            continue;
        }
        std::map<std::string, PCacheReadMap>* read_phase_map = &read_map[phase_name];

        bool has_add_phase_item = false;
        redis::PredictorCachePhaseItem* phase_item_from_predictor = nullptr;
        redis::PredictorCachePhaseItem* phase_item_from_cache = nullptr;

        auto write_model_iter = write_phase_map->begin();
        for (; write_model_iter != write_phase_map->end(); ++write_model_iter) {
            const std::string& model_name = write_model_iter->first;
            // 模型不处于qdiff模式, 跳过
            if (td.pcache_info.qdiff_mode_model_set.find(std::make_pair(phase_name, model_name)) ==
                    td.pcache_info.qdiff_mode_model_set.end()) {
                continue;
            }

            PCacheWriteMap* write_model_map = write_model_iter->second;
            // 跳过 map不存在, map为空等情况
            if (!write_model_map || write_model_map->empty() ||
                    read_phase_map->find(model_name) == read_phase_map->end() ||
                    (*read_phase_map)[model_name].empty()) {
                continue;
            }
            PCacheReadMap* read_model_map = &(*read_phase_map)[model_name];
            if (!has_add_phase_item) {
                phase_item_from_predictor = result_from_predictor->add_phase_items();
                phase_item_from_cache = result_from_cache->add_phase_items();
                if (!phase_item_from_predictor || !phase_item_from_cache) {
                    CWARNING_LOG("add phase_item failed, phase %s", phase_name.c_str());
                    return -1;
                }
                phase_item_from_predictor->set_phase_name(phase_name);
                phase_item_from_cache->set_phase_name(phase_name);
                has_add_phase_item = true;
            }

            redis::PredictorCacheModelItem* model_item_from_predictor = phase_item_from_predictor->add_model_items();
            redis::PredictorCacheModelItem* model_item_from_cache = phase_item_from_cache->add_model_items();
            if (!model_item_from_predictor || !model_item_from_cache) {
                return -1;
            }
            model_item_from_predictor->set_model_name(model_name);
            model_item_from_cache->set_model_name(model_name);

            if (generate_p_cache_to_simulation_model_level(delta_time, model_item_from_predictor,
                    model_item_from_cache, write_model_map, read_model_map) != 0) {
                CWARNING_LOG("generate_p_cache_to_simulation_model_level");
                return -1;
            }
        }
    }

    CDEBUG_LOG("simulation pb, result_from_cache: %s", result_from_cache->ShortDebugString().c_str());
    CDEBUG_LOG("simulation pb, result_from_predictor: %s", result_from_predictor->ShortDebugString().c_str());
    return 0;
}

// 存入p_cache时, 需要将q_name替换为q_id. 兜底: 如果文件未配置, 则用原来的.
static void replace_qname_to_qid(redis::PredictorCacheAdvItem* adv_item) {
    for (uint32_t q_idx = 0; q_idx < adv_item->result_qualities_size(); ++q_idx) {
        auto quality = adv_item->mutable_result_qualities(q_idx);
        if (!quality) {
            CFATAL_LOG("quality is null");
            return;
        }
        CDEBUG_LOG("try to replace qname [%s]", quality->q_name().c_str());
        auto q_name_to_q_id = PD()->q_name_mappings->get_q_name_to_q_id_by_key(quality->q_name());
        if (q_name_to_q_id) {
            const std::string& q_id = q_name_to_q_id->q_id();
            quality->set_q_name(q_id);
            CDEBUG_LOG("replace qname[%s] to qid[%s]",
                    q_name_to_q_id->q_name().c_str(), q_name_to_q_id->q_id().c_str());
        }
    }
    return;
}

static int generate_p_cache_model_level(int max_adv_len, uint64_t delta_time,
        redis::PredictorCacheModelItem* model_item,
        PCacheWriteMap* write_model_map,
        PCacheReadMap* read_model_map) {
    CDEBUG_LOG("start to generate p_cache model_level, model_name[%s], max_adv_len[%d]",
            model_item->model_name().c_str(), max_adv_len);
    // 先添加观星结果
    std::set<uint64_t> saved_com_idea_id_set;
    if (write_model_map) {
        for (auto adv_iter: *write_model_map) {
            if (model_item->adv_items_size() + 1 > max_adv_len) {
                return 0;
            }
            auto adv_item = model_item->add_adv_items();
            if (!adv_item) {
                CFATAL_LOG("adv_item is null");
                return -1;
            }
            adv_item->set_com_idea_id(adv_iter.first);
            adv_item->mutable_result_qualities()->Swap(adv_iter.second);
            replace_qname_to_qid(adv_item);
            saved_com_idea_id_set.insert(adv_iter.first);
        }
    } else {
        CDEBUG_LOG("write_model_map is null");
    }
    // 再添加cache结果
    if (!read_model_map || read_model_map->empty()) {
        CDEBUG_LOG("read_model_map is null or size = 0, model_name[%s]", model_item->model_name().c_str());
        return 0;
    }
    if (g_switches_on(sort_pcache_adv_list_by_ttl)) {
        // 使用优先队列排序先排序
        CDEBUG_LOG("start sort for adv_list model_name[%s]", model_item->model_name().c_str());
        // pair<ttl, com_idea_id>
        std::priority_queue<std::pair<uint64_t, uint64_t>, std::vector<std::pair<uint64_t, uint64_t>>,
                std::greater<std::pair<uint64_t, uint64_t>>> adv_priority_queue;
        for (auto adv_iter: *read_model_map) {
            if (saved_com_idea_id_set.find(adv_iter.first) != saved_com_idea_id_set.end()) {
                continue;
            }
            if (!adv_iter.second) {
                CFATAL_LOG("adv_iter.second is null");
                return -1;
            }
            adv_priority_queue.push(std::make_pair(adv_iter.second->timestamp_delay(), adv_iter.first));
            CDEBUG_LOG("push to priority_queue, ttl[%lu], com_idea_id[%lu]",
                    adv_iter.second->timestamp_delay(), adv_iter.first);
        }
        CDEBUG_LOG("add cache adv item to pb, model_name[%s]", model_item->model_name().c_str());
        while(!adv_priority_queue.empty()) {
            if (model_item->adv_items_size() + 1 > max_adv_len) {
                return 0;
            }
            auto adv_item = model_item->add_adv_items();
            if (!adv_item) {
                CFATAL_LOG("adv_item is null");
                return -1;
            }
            uint64_t com_idea_id = adv_priority_queue.top().second;
            adv_item->Swap((*read_model_map)[com_idea_id]);
            adv_item->set_timestamp_delay(delta_time + adv_item->timestamp_delay());
            adv_priority_queue.pop();
        }
    } else {
        CDEBUG_LOG("directly add cache adv item to pb, model_name[%s]", model_item->model_name().c_str());
        for (auto adv_iter: *read_model_map) {
            if (saved_com_idea_id_set.find(adv_iter.first) != saved_com_idea_id_set.end()) {
                continue;
            }
            if (model_item->adv_items_size() + 1 > max_adv_len) {
                break;
            }
            auto adv_item = model_item->add_adv_items();
            if (!adv_item) {
                CFATAL_LOG("adv_item is null");
                return -1;
            }
            adv_item->Swap(adv_iter.second);
        }
    }
    return 0;
}

int ResponseProcessModule::generate_p_cache_pb(im::remix::QueryContext* q_ctx,
        redis::PredictorCacheRedisItem* redis_item) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("start to generate_p_cache_pb");
    uint64_t now_time = get_us_time() / US_TRANS_SECONDS;
    redis_item->set_last_update_timestamp_sec(now_time);
    uint64_t delta_time = now_time - td.pcache_info.predictor_cache_redis_item.last_update_timestamp_sec();
    int max_adv_len = td.src_info->predictor_cache_write_adv_limit();
    auto& write_map = td.pcache_info.predictor_cache_write_map;
    auto& read_map = td.pcache_info.predictor_cache_read_map;

    int total_cache_adv_num = 0;
    auto write_phase_iter = write_map.begin();
    for (; write_phase_iter != write_map.end(); ++write_phase_iter) {
        const std::string& phase_name = write_phase_iter->first;
        std::map<std::string, PCacheWriteMap*>* write_phase_map = &write_phase_iter->second;
        if (write_phase_map->empty()) {
            // 这个正常情况不会空, 因为只有phase有内容才会继续添加phase的map
            continue;
        }

        redis::PredictorCachePhaseItem* phase_item = redis_item->add_phase_items();
        if (!phase_item) {
            CWARNING_LOG("phase_item is null, phase %s", phase_name.c_str());
            return -1;
        }
        phase_item->set_phase_name(phase_name);

        auto write_model_iter = write_phase_map->begin();
        for (; write_model_iter != write_phase_map->end(); ++write_model_iter) {
            const std::string& model_name = write_model_iter->first;
            PCacheWriteMap* write_model_map = write_model_iter->second;
            if (!write_model_map || write_model_map->empty()) {
                // 这个正常情况不会空, 因为只有model有内容才会继续添加model的map
                continue;
            }

            redis::PredictorCacheModelItem* model_item = phase_item->add_model_items();
            if (!model_item) {
                return -1;
            }
            model_item->set_model_name(model_name);
            int ret_val = -1;
            if (read_map.find(phase_name) != read_map.end() &&
                    read_map[phase_name].find(model_name) != read_map[phase_name].end()) {
                ret_val = generate_p_cache_model_level(max_adv_len, delta_time, model_item,
                        write_model_map, &read_map[phase_name][model_name]);
                total_cache_adv_num += model_item->adv_items_size();
            } else {
                ret_val = generate_p_cache_model_level(max_adv_len, delta_time, model_item,
                        write_model_map, nullptr);
                total_cache_adv_num += model_item->adv_items_size();
            }
            if (ret_val != 0) {
                CWARNING_LOG("generate_p_cache_model_level failed");
                return -1;
            }
        }
    }

    auto read_phase_iter = read_map.begin();
    for (; read_phase_iter != read_map.end(); ++read_phase_iter) {
        const std::string& phase_name = read_phase_iter->first;
        std::map<std::string, PCacheReadMap>* read_phase_map = &read_phase_iter->second;
        if (read_phase_map->empty()) {
            // 这个正常情况不会空, 因为只有phase有内容才会继续添加phase的map
            continue;
        }
        // 找到phase_item这一项
        redis::PredictorCachePhaseItem* phase_item = nullptr;
        for (int i = 0; i < redis_item->phase_items_size(); ++i) {
            if (redis_item->phase_items(i).phase_name() == phase_name) {
                phase_item = redis_item->mutable_phase_items(i);
                break;
            }
        }
        if (!phase_item) {
            phase_item = redis_item->add_phase_items();
        }
        if (!phase_item) {
            CWARNING_LOG("phase_item is null, phase %s", phase_name.c_str());
            return -1;
        }
        phase_item->set_phase_name(phase_name);

        auto read_model_iter = read_phase_map->begin();
        for (; read_model_iter != read_phase_map->end(); ++read_model_iter) {
            const std::string& model_name = read_model_iter->first;
            PCacheReadMap* read_model_map = &read_model_iter->second;
            if (read_model_map->empty()) {
                // 这个正常情况不会空, 因为只有model有内容才会继续添加model的map
                continue;
            }
            // 判断在写writemap阶段是否已经处理过该model
            if (write_map.find(phase_name) != write_map.end() &&
                    write_map[phase_name].find(model_name) != write_map[phase_name].end()) {
                continue;
            }

            redis::PredictorCacheModelItem* model_item = phase_item->add_model_items();
            if (!model_item) {
                return -1;
            }
            model_item->set_model_name(model_name);
            if (generate_p_cache_model_level(max_adv_len, delta_time, model_item,
                    nullptr, read_model_map) != 0) {
                CWARNING_LOG("generate_p_cache_model_level failed");
                return -1;
            }
            total_cache_adv_num += model_item->adv_items_size();
        }
    }
    td.pcache_info.predictor_cache_total_adv_num = total_cache_adv_num;
    return 0;
}

int ResponseProcessModule::write_back_to_predictor_cache_redis(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("write_back_to_predictor_cache_redis");

    uint32_t src_id = td.aspreq_data.src_id[0];
    if (td.src_info == NULL) {
        CWARNING_LOG("src_id[%d] not in src_info_conf", src_id);
        return -1;
    }

    // 先判断redis client是否正常
    CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
    CHECK_STAT_FATAL(cache_redis_client_manager != NULL,
            im::remix::REMIX_ERROR, "fail to get cache_redis_client_manager");
    const std::string& redis_client_name =
            td.src_info->predictor_cache_redis_client_name();
    if (redis_client_name == "") {
        CFATAL_LOG("predictor cache redis_client_name is none");
        return -1;
    }
    NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(redis_client_name);
    CHECK_STAT_FATAL(p_redis_client != NULL, -1,
            "fail to get redis client instance");

    // 生成val
    redis::PredictorCacheRedisItem redis_item;
    if (generate_p_cache_pb(q_ctx, &redis_item) != 0) {
        CWARNING_LOG("fail to generate predictor cache pb");
        return -1;
    }

    std::string serialize_data;
    if (!redis_item.SerializeToString(&serialize_data)) {
        CWARNING_LOG("fail to serialize predictor cache to redis item[%p] to string", &redis_item);
        return -1;
    }

    // 生成key
    bsl::string redis_key;
    redis_key.appendf("pc_%d_%s", src_id, td.aspreq_data.mob_cuid);
    CDEBUG_LOG("write predictor cache to redis, key[%s] value[%s]",
                redis_key.c_str(), redis_item.ShortDebugString().c_str());

    uint32_t key_ttl =
            td.src_info->predictor_cache_redis_key_ttl_sec();

    // 本次缓存广告数为0, 不再写回redis
    if (td.pcache_info.predictor_cache_total_adv_num == 0) {
        CDEBUG_LOG("predictor_cache total_adv_num is 0, skip write back to redis, key[%s]", redis_key.c_str());
        return 0;
    }
    //写入redis
    base::IOBuf tmp_request_buf;
    base::IOBufAsZeroCopyOutputStream request_wrapper(&tmp_request_buf);
    if (redis_item.SerializeToZeroCopyStream(&request_wrapper) == false) {
        CWARNING_LOG("fail serialize, redis_key[%s]", redis_key.c_str());
        return -1;
    }
    baidu::rpc::policy::GzipCompressOptions opt;
    opt.format = google::protobuf::io::GzipOutputStream::ZLIB;
    base::IOBuf zlib_buf;
    if (!baidu::rpc::policy::GzipCompress(tmp_request_buf, &zlib_buf, &opt)) {
        CWARNING_LOG("fail compress, redis_key[%s]", redis_key.c_str());
        return -1;
    }
    std::string zlib_compress_res = zlib_buf.to_string();
    CDEBUG_LOG("set predictor cache redis key[%s], val_len[%d] ttl[%u]",
            redis_key.c_str(), zlib_compress_res.size(), key_ttl);
    if (!p_redis_client->setex(redis_key, zlib_compress_res, key_ttl)) {
        CWARNING_LOG("fail to write to predictor cache redis, key[%s] ", redis_key.c_str());
        return -1;
    }
    td.pcache_info.predictor_cache_len = zlib_compress_res.size();
    return 0;
}

int ResponseProcessModule::clear_predictor_cache_useless_message_field(im::remix::QueryContext *q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("start to clear_predictor_cache_useless_message_field");
    auto phase_iter = td.pcache_info.predictor_cache_write_map.begin();
    for (; phase_iter != td.pcache_info.predictor_cache_write_map.end(); ++phase_iter) {
        auto model_iter = phase_iter->second.begin();
        for (; model_iter != phase_iter->second.end(); ++model_iter) {
            if (!model_iter->second) {
                CFATAL_LOG("model_iter->second is null");
                return -1;
            }
            auto adv_iter = model_iter->second->begin();
            for (; adv_iter != model_iter->second->end(); ++adv_iter) {
                if (!adv_iter->second) {
                    continue;
                }
                for (int i = 0; i < adv_iter->second->size(); ++i) {
                    auto quality = adv_iter->second->Mutable(i);
                    if (!quality) {
                        continue;
                    }
                    quality->mutable_slot_cvm_info()->Clear();
                    quality->clear_slot_miss_to_int();
                    quality->clear_xbox_miss_ratio();
                }
            }
        }
    }
    return 0;
}

bool ResponseProcessModule::is_refresh_state_in_config(std::string refresh_state_list, std::string refresh_state) {
    CDEBUG_LOG("is_refresh_state_in_config : %s, refresh_state[%d]", refresh_state_list.c_str(), refresh_state);
    if (refresh_state_list.empty()) {
        CDEBUG_LOG("in param refresh_state_list is empty");
        return false;
    }
    try {
        const char* the_string_to_split = refresh_state_list.c_str();
        std::vector<std::string> refresh_state_vector;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            std::string refresh_state_split(s.field(), s.length());
            refresh_state_vector.push_back(refresh_state_split);
        }
        for (size_t i=0; i < refresh_state_vector.size(); ++i) {
            CDEBUG_LOG("index[%d], element[%s]", (int)i, refresh_state_vector[i].c_str());
            std::string config_refresh_state = refresh_state_vector[i];
            if (config_refresh_state == refresh_state) {
                CDEBUG_LOG("config_refresh_state[%s], refresh_state[%s], true", 
                        config_refresh_state.c_str(), refresh_state.c_str());
                return true;
            } else {
                CDEBUG_LOG("config_refresh_state[%s], refresh_state[%s], not equal", 
                        config_refresh_state.c_str(), refresh_state.c_str());
            }
        }
    } catch (...) {
        CWARNING_LOG("is_refresh_state_in_config failed!");
        return false;
    }
    return false;
}

char ZC_BJH_ARTICLE_TIMELINESS_DICT[] = "zc_bjh_article_timeliness_dict";
bool ResponseProcessModule::is_nid_time_valid(bsl::string article_nid) {
    CDEBUG_LOG("check is_nid_time_valid : %s", article_nid.c_str());
    const feed::feedas::new_dict::z::ZcBjhArticleTimelinessDict::V* zc_bjh_article_timeliness_ptr = NULL;
    if ((zc_bjh_article_timeliness_ptr = ZcBjhArticleTimelinessDict::seek(article_nid.c_str())) != NULL) {
        CDEBUG_LOG("article_nid in dict");
        uint64_t public_time = zc_bjh_article_timeliness_ptr->public_time();
        uint64_t timeliness = zc_bjh_article_timeliness_ptr->timeliness();
        time_t now = time(0);
        if (now >= public_time && (now - public_time) <= timeliness) {
            CDEBUG_LOG("nid [%s] is valid on time, now time is [%lu], public time is [%lu], timeliness is [%lu]", article_nid.c_str(), now, public_time, timeliness);
            return true;
        }
    }
    return false;
}

int ResponseProcessModule::get_zc_adv_nid(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    //1.从请求中拿到srcid
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    //2.从配置中拿到允许的srcid列表
    std::string zhongcao_srcids = PD()->global_params_conf->zhongcao_srcids();
    //3.srcids进入允许列表并且refresh_state存在的时候
    if (is_src_in_config(zhongcao_srcids, src_id) && aspreq_data.refresh_state[0] != '-') {
        ResponseProcessQueryCtx *cur_ctx = get_self_context(q_ctx);
        CDEBUG_LOG("zc_adv_nid valid src config and zc_adv_nid refresh_stateis not empty!");
        bool get_one_adv_nid_flag = false;
        std::string refresh_state_temp = td.aspreq_data.refresh_state;
        std::string refresh_state_white_list = PD()->global_params_conf->zc_refresh_state_white_list();
        std::string refresh_state_black_list = PD()->global_params_conf->zc_refresh_state_black_list();
        uint32_t adv_position_step_temp = PD()->global_params_conf->zhongcao_adv_position_step();
        //判断是否展现种草文
        bool zc_match_flag = false; //广告是否展现种草文的标志值
        if (adv_data.rank != 1) { //不是第一位的广告，可以展现种草文
            zc_match_flag = true;
        } else { //对于第一位广告的情况
            if (is_refresh_state_in_config(refresh_state_white_list, refresh_state_temp)) {
                zc_match_flag = true; //只有"上滑刷新"状态可以出第一位广告的种草文
            } else {
                zc_match_flag = false;
            }
        }
        if (zc_match_flag) {
            CDEBUG_LOG("zc_adv_nid valid refresh_state!");
            cur_ctx->zhongcao_ad_cnt++;
            uint64_t unit_id = adv_data.unit_id;
            const feed::feedas::new_dict::z::AdUnitidToArticleInfoDict::V* ad_unitid_to_article_info_ptr = NULL;
            //判断unit_id在词表中是否存在
            if ((ad_unitid_to_article_info_ptr = AdUnitidToArticleInfoDict::seek(unit_id)) != NULL) {
                CDEBUG_LOG("zc_adv_nid valid unit_id found");
                cur_ctx->zhongcao_unitid_in_cnt++;
                if (ad_unitid_to_article_info_ptr->article_nid_size() == ad_unitid_to_article_info_ptr->article_sign_size()) {
                    CDEBUG_LOG("zc_adv_nid valid unit_id found and valid dict data!");
                    //同一个请求中广告匹配的种草文去重
                    for (uint32_t article_nid_i = 0; \
                            article_nid_i < (uint32_t)ad_unitid_to_article_info_ptr->article_nid_size(); article_nid_i++) {
                        bsl::string article_nid = ad_unitid_to_article_info_ptr->article_nid(article_nid_i).c_str();
                        bsl::string article_sign = ad_unitid_to_article_info_ptr->article_sign(article_nid_i).c_str();
                        if (cur_ctx->selected_nid.find(article_nid) == cur_ctx->selected_nid.end() && is_nid_time_valid(article_nid)) {
                            CDEBUG_LOG("zc_adv_nid valid article_nid found!");
                            cur_ctx->zhongcao_nid_valid_cnt++;
                            cur_ctx->selected_nid.insert(article_nid);
                            get_one_adv_nid_flag = true;
                            cur_ctx->zc_adv_nid.push_back(article_nid);
                            cur_ctx->zc_adv_article_sign.push_back(article_sign);
                            CDEBUG_LOG("get ad_extra_info article_nid[%s], set ad_extra_info article_sign[%s]", \
                                    article_nid.c_str(), article_sign.c_str());
                            break;
                        }
                    }
                }
            }
            if (!get_one_adv_nid_flag) {
                bsl::string temp_article_nid = "";
                bsl::string temp_article_sign = "";
                cur_ctx->zc_adv_nid.push_back(temp_article_nid);
                cur_ctx->zc_adv_article_sign.push_back(temp_article_sign);
                CDEBUG_LOG("set article_nid and article_sign NULL");
            }
        } else {
            bsl::string temp_article_nid = "-";
            bsl::string temp_article_sign = "-";
            cur_ctx->zc_adv_nid.push_back(temp_article_nid);
            cur_ctx->zc_adv_article_sign.push_back(temp_article_sign);
            CDEBUG_LOG("first rank refresh_state is not valid and can not push caowen article");
        }
    }
    return 0;
}

int ResponseProcessModule::set_new_interests_to_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        bsl::string interest_info_tmp;
        uint32_t interest_id_max_num = PD()->global_params_conf->interest_id_max_num();
        uint32_t ad_entity_max_num = PD()->global_params_conf->ad_entity_max_num();
        uint32_t query_entity_max_num = PD()->global_params_conf->query_entity_max_num();
        uint32_t zhuida_entity_max_num = PD()->global_params_conf->zhuida_entity_max_num();
        std::vector<interest_t> query2interest_vec = td._interest_list;
        std::sort(query2interest_vec.begin(), query2interest_vec.end(), interest_sort_by_id);
        uint32_t interest_cnt = 0;
        bsl::string interest_info;
        for (uint32_t idx = 0; idx < query2interest_vec.size(); idx++) {
            uint64_t interest_id = query2interest_vec[idx].id;
            uint32 source = query2interest_vec[idx].source;
            CDEBUG_LOG("check interet_id[%lu] source[%u]", interest_id, source);
            if (interest_id >= 1000000) {
                break;
            }
            if (g_switches_on(enable_filter_interest_source) && source != 6) {
                continue;
            }
            if (interest_cnt < interest_id_max_num) {
                interest_cnt += 1;
                if (interest_cnt == 1) {
                    interest_info.appendf("%lu", interest_id);
                } else {
                    interest_info.appendf("|%lu", interest_id);
                }
                CDEBUG_LOG("query2interest_2 interet_id[%lu] source[%u]", interest_id, source);
            }
        } //for
        if (interest_info.empty()) {
            interest_info = "-";
        }
        CDEBUG_LOG("add new_interest_list[%s]", interest_info.c_str());

        bsl::string ad_entity_info = add_entity(td.user_intention_ad_list, ad_entity_max_num, false);
        CDEBUG_LOG("add ad_entity_list[%s]", ad_entity_info.c_str());
        
        bsl::string query_entity_info = add_entity(td.user_intention_query_list, query_entity_max_num, false);
        CDEBUG_LOG("add query_entity_list[%s]", query_entity_info.c_str());
        
        bsl::string zhuida_entity_info = add_entity(td.user_intention_short_zhuida_list, zhuida_entity_max_num, true);
        CDEBUG_LOG("add zhuida_entity_list[%s]", zhuida_entity_info.c_str());
        
        interest_info_tmp.appendf("%s", interest_info.c_str());
        interest_info_tmp.appendf("@%s", ad_entity_info.c_str());
        interest_info_tmp.appendf("@%s", query_entity_info.c_str());
        interest_info_tmp.appendf("@%s", zhuida_entity_info.c_str());

        im_res_print.set_dt_fc_interests_id(interest_info_tmp.c_str());
        CDEBUG_LOG("print interest and entity to asp log. dt_fc_interests_id:[%s]", interest_info_tmp.c_str());
        // multi source interest debugpf log
        if (FLAGS_debugpf && q_ctx->is_need_debugpf_info()){
           D_BRIEF("/user_profile/dt_fc_interest", "%s", interest_info_tmp.c_str());
        }
        CDEBUG_LOG("set_interests_to_asplog succeed. dt_fc_interests_id:[%s], length[%d]",
                im_res_print.dt_fc_interests_id().c_str(), im_res_print.dt_fc_interests_id().size()
               );
    } catch (...) {
        CWARNING_LOG("set_interests_to_asplog failed");
        return -1;
    }
    return 0;
}

bsl::string ResponseProcessModule::add_entity(const std::vector<UserIntentionItem>& entity_list, uint32_t entity_max_num, bool with_eshow) {
    uint32_t entity_cnt = 0;
    bsl::string entity_info;
    for (const auto& user_intention_item: entity_list) {
        if (entity_cnt < entity_max_num) {
            entity_cnt += 1;
            bsl::string entity = user_intention_item.entity.c_str();
            if (with_eshow) {
                entity.appendf(":%u", user_intention_item.click_timestamp); // 当前entity_list[i]缺少uint32的eshow字段，临时存储在click_timetsamp中，未来更新会换掉
            }
            CDEBUG_LOG("add %u entity[%s]", entity_cnt, entity.c_str());
            if (entity_cnt == 1) {
                entity_info.appendf("%s", entity.c_str());
            } else {
                entity_info.appendf("|%s", entity.c_str());
            }
        }
    } //for
    if (entity_info.empty()) {
        entity_info = "-";
    }
    return entity_info;
}

int ResponseProcessModule::set_new_interests_num_to_asplog(
        im::remix::QueryContext *q_ctx,
        b2log::ImResField& im_res_print) {
    try {
        ThreadData& td = TD(q_ctx);
        std::vector<interest_t> query2interest_vec = td._interest_list;
        uint32_t interest_cnt = 0;
        for (uint32_t idx = 0; idx < query2interest_vec.size(); idx++) {
            uint64_t interest_id = query2interest_vec[idx].id;
            if (interest_id >= 1000000) {
                continue;
            }
            interest_cnt += 1;
        } //for
        CDEBUG_LOG("new_interest_num[%d]", interest_cnt);
        im_res_print.set_interestv2_num(interest_cnt);
        CDEBUG_LOG("print new interest num to asp log. interestv2_num:[%d]", interest_cnt);
    } catch (...) {
        CWARNING_LOG("set_new_interests_num_to_asplog failed");
        return -1;
    }
    return 0;
}

void ResponseProcessModule::record_candidate_index_notice_log(im::remix::QueryContext *q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("trans_suc=%u trans_fail=%u after_filter=%u ", 
            td.trans_success_ad_num, td.trans_fail_ad_num, td.after_filter_ad_num);
    notice_log.appendf("candidate_bid=(");
    for (size_t i = 0; i < td.candidate_bid.size(); ++i) {
        notice_log.appendf("%u,", td.candidate_bid[i]);
    }
    notice_log.appendf(") candidate_obid=(");
    for (size_t i = 0; i < td.candidate_obid.size(); ++i) {
        notice_log.appendf("%u,", td.candidate_obid[i]);
    }
    notice_log.appendf(") candidate_adjust_coe=(");
    for (size_t i = 0; i < td.candidate_reach_adjust_coe.size(); ++i) {
        notice_log.appendf("%.2f,", td.candidate_reach_adjust_coe[i]);
    }
    notice_log.appendf(") candidate_cpm=(");
    for (size_t i = 0; i < td.candidate_cpm.size(); ++i) {
        notice_log.appendf("%.0f,", td.candidate_cpm[i]);
    }
    notice_log.appendf(") candidate_price=(");
    for (size_t i = 0; i < td.candidate_price.size(); ++i) {
        notice_log.appendf("%u,", td.candidate_price[i]);
    }
    notice_log.appendf(") ");
}

// ref: feedas-5868 icafe
bool ResponseProcessModule::check_agile_feed_back_flag(im::remix::QueryContext *q_ctx, const advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null not execute this func");
        return true;
    }
    ThreadData& td = TD(q_ctx);
    bool agile_flag = true;
    CDEBUG_LOG("check agile return flag");
    if (g_switches_on(enable_agile_card_control_v2)) {
        agile_flag = td.agile_card_response_flag;
        CDEBUG_LOG("check agile return flag by [history screen mt_id]");
        std::string refresh_state_white_list = PD()->global_params_conf->zc_refresh_state_white_list();
        bool refresh_state_match = is_refresh_state_in_config(refresh_state_white_list, td.aspreq_data.refresh_state);
        CDEBUG_LOG("agile card test info adv_data rank refresh_flag mt_id: [%u] [%u] [%u]", 
                adv_data.rank, refresh_state_match, adv_data.mt_id);
        if (adv_data.rank == 1 && !refresh_state_match) {
            CDEBUG_LOG("adv_data rank and refresh_state prohibit agile feedback");
            return false;
        }
        for (auto it = adv_data.adrest_newstyle_list.begin(); it != adv_data.adrest_newstyle_list.end(); it++) {
            if (it->is_filtered == true) {
                continue;
            }
            if (it->newstyle_id == LIKES_SHARES_STYLENO) {
                CDEBUG_LOG("adv_data newstyle_id prohibit agile feedback");
                return false;
            }
        }
        if (adv_data.mt_id == LIKES_SHARES_STYLENO) {
            CDEBUG_LOG("adv_data mt_id prohibit agile feedback");
            return false;
        }
    }
    return agile_flag;
}

void ResponseProcessModule::set_agile_bitmap(im::remix::QueryContext *q_ctx, 
        const advt_data_t& adv_data, 
        b2log::ImAdResField& im_ad_print, 
        const uint32_t& agile_card_num_limit,
        const float& agile_card_random_prob) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null not execute this func");
        return;
    }
    ResponseProcessQueryCtx* cur_ctx = get_self_context(q_ctx);
    if (!cur_ctx) {
        CFATAL_LOG("cur_ctx is null");
        return;
    }
    ThreadData& td = TD(q_ctx);
    if (check_agile_feed_back_flag(q_ctx, adv_data)) {
        cur_ctx->_agile_feedback_bitmap = 0;
        // use xbox
        if (g_switches_on(use_xbox_check_agile)) {
            if (g_switches_on(enable_agile_card_control_v2) && td.agile_card_num_limit >= agile_card_num_limit) {
                CDEBUG_LOG("agile card number [%u] exceed limit[%u]",
                        td.agile_card_num_limit, agile_card_num_limit);
            } else {
                std::vector<std::string> agile_feedback_control_keys = {
                    std::to_string(AFCT_UNITID) + '_' + std::to_string(adv_data.unit_id),
                    std::to_string(AFCT_USERID) + '_' + std::to_string(adv_data.user_id),
                    std::to_string(AFCT_MEG_TRADE1) + '_' + std::to_string(adv_data.trade1_meg),
                    std::to_string(AFCT_BRAND_SIGN) + '_' + std::to_string(adv_data.brand_sign),
                    std::to_string(AFCT_ENTITY_SIGN) + '_' + std::to_string(adv_data.feed_ad_entity_sign),
                    std::to_string(AFCT_PLANID) + '_' + std::to_string(adv_data.plan_id),
                    std::to_string(AFCT_IDEAID) + '_' + std::to_string(adv_data.idea_id),
                };

                for (const auto& key: agile_feedback_control_keys) {
                    if (td.agile_control_typeid2bitmap.count(key)) {
                        ++td.agile_card_num_limit;
                        cur_ctx->_agile_feedback_bitmap = td.agile_control_typeid2bitmap[key];
                        CDEBUG_LOG("agile_feedback_bitmap[%u] was found for idea_id[%lu] by key[%s]",
                                cur_ctx->_agile_feedback_bitmap, adv_data.idea_id, key.c_str());
                        break;
                    }
                }
            }
        }
        // use random
        if (g_switches_on(enable_random_agile_card) && td.agile_card_num_limit < agile_card_num_limit) {
            float prob = static_cast<float>(std::rand()) / RAND_MAX;
            uint32_t bitmap = 1 + (std::rand() % 2);
            if (FLAGS_bda_test){
                prob = 0.1;
                bitmap = 1;
            }
            CDEBUG_LOG("random_agile_card conf prob bitmap [%.2f|%.2f|%u]", agile_card_random_prob, prob, bitmap);
            if (prob < agile_card_random_prob) {
                cur_ctx->_agile_feedback_bitmap = bitmap;
                ++td.agile_card_num_limit;
            }
        }
        // set result
        im_ad_print.set_agile_feedback_bitmap(cur_ctx->_agile_feedback_bitmap);
        CDEBUG_LOG("im_ad_print set agile_feedback_bitmap[%u] for idea_id[%lu]",
                cur_ctx->_agile_feedback_bitmap, adv_data.idea_id);
    }
}

bsl::string ResponseProcessModule::get_global_bid_ratios_formatted(const feed::GlobalBidAdjustment::BidRatio& bid_ratio) {
	bsl::string global_bid_ratios_formatted;
	global_bid_ratios_formatted.appendf("%.2f#%.2f",
		bid_ratio.global_bid_ratio(),
		bid_ratio.boost_exploring_ocpc_bid_ratio());
	return global_bid_ratios_formatted;
}

extern char TU_MAPPING_LEVEL_NEW_DICT[];
bool ResponseProcessModule::set_redis_write_keys(ThreadData &td, std::vector<double>& ratios) {
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t priority = PD()->redis_conf->key_priority();

    TuMappingLevelNew res;
    const char* tu_tmp = td.aspreq_data.chargelog[0].tu;
    string group_tu;
    string group_ratio;
    bool has_device = (aspreq_data.device_id[0] != '\0'
            || (g_switches_on(supply_device_id) && td.device_id_cache[0] != '\0'));
    if (!has_device) {
        CDEBUG_LOG("lack of device_id");
        return false;
    }
    const char* device_id_cache = aspreq_data.device_id;
    if (aspreq_data.device_id[0] == '\0'
            || (g_switches_on(check_device_id) && td.invalid_deviceid)) {
        device_id_cache = td.device_id_cache;
    }

    if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_LEVEL_NEW_DICT>(tu_tmp, &res)) { 
        CDEBUG_LOG("cache tu[%s] all tu in same group[%s]",
                tu_tmp, res.group_tu().c_str()); 
        group_tu = res.group_tu();
        group_ratio = res.group_ratio();
    } else {
        return false;
    }
    if (group_tu.size() == 0) {
        CWARNING_LOG("empty tu in %s group", tu_tmp);
        return false;
    }

    std::vector<std::string> tu_list;
    parse_string_into_string_vector(group_tu, tu_list);
    parse_string_into_double_vector(group_ratio, ratios);
    auto& tu_cpm_list = td._ls_cache_info.tu_cpm_list;
    tu_cpm_list.clear();
    const feed::feedas::new_dict::z::BesTuToMinCpmDict::V* bes_tu_to_min_cpm_dict_ptr = NULL;
    for (size_t i = 0; i < tu_list.size(); ++i) {
        bsl::string tu_write;
        tu_write.appendf("%s_%s", tu_tmp, tu_list[i].c_str());
        if ((bes_tu_to_min_cpm_dict_ptr = BesTuToMinCpmDict::seek(tu_list[i].c_str())) != NULL) {
            tu_cpm_list.emplace_back(std::make_pair(tu_write, bes_tu_to_min_cpm_dict_ptr->min_cpm()));
            CDEBUG_LOG("bes_tu_to_min_cpm_dict->min_cpm[%lu]", aspreq_data.min_cpm);
        } else {
            tu_cpm_list.emplace_back(std::make_pair(tu_write, 0));
            CDEBUG_LOG("bes_tu_to_min_cpm_dict loss min cpm info for tu[%s]", tu_list[i].c_str());
        }
    }

    return true;
}

void ResponseProcessModule::set_redis_key_ttl(im::remix::QueryContext *q_ctx, uint32& key_ttl) {
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData& td = TD(q_ctx);
    ls_cache_info& cache_info = td._ls_cache_info;
    adv_list_t& advlist = cache_info.cache_adv_list;
    if (cache_info.cache_priority == BES_CACHE_PRIORITY) {
        const feed::feedas::new_dict::z::TuKeyTtlList::V* result_ptr = NULL;
        if (g_switches_on(use_tu_ttl_dict)
                && (result_ptr = TuKeyTtlList::seek(td.aspreq_data.chargelog[0].tu)) != NULL) {
            if (g_switches_on(cache_empty_adv_list) && td.cache_empty_by_epvq != 0 && advlist.size() == 0) {
                key_ttl = result_ptr->empty_ttl();
                CDEBUG_LOG("set empty cache key ttl:%u", key_ttl);
            } else {
                key_ttl = result_ptr->key_ttl();
                CDEBUG_LOG("set key ttl:%u", key_ttl);
            }
        } else if (g_switches_on(cache_empty_adv_list) && td.cache_empty_by_epvq != 0 && advlist.size() == 0) {
            key_ttl = get_empty_ttl_by_src(q_ctx);
            CDEBUG_LOG("set empty cache key ttl:%u", key_ttl);
        } else if (g_switches_on(add_redis_src_info)) {
            key_ttl = get_redis_ttl_by_src(q_ctx);
            CDEBUG_LOG("set key ttl:%u", key_ttl);
        } else {  
            key_ttl = PD()->redis_conf->bes_cache_key_ttl();
        }
        if (g_switches_on(add_epvq_ratio)) {
            double key_ttl_epvq_ratio = PD()->global_params_conf->key_ttl_epvq_ratio();
            key_ttl = key_ttl * key_ttl_epvq_ratio;
            CDEBUG_LOG("key_ttl for this epvq_level is %u", key_ttl);
        }
    } else {
        key_ttl = PD()->redis_conf->ls_key_ttl();
    }
    return 0;
}

int ResponseProcessModule::nl_write_advs_to_redis_post(QueryContext* q_ctx, uint64_t need_str_type) {
    
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    ThreadData &td = TD(q_ctx);

    if (g_switches_on(nl_post_processing)) {
        if (td.trochi_index_conf == NULL) {
            return 0;
        }
        if (0 == td.trochi_index_conf->need_pv_com_cache()) {
            CDEBUG_LOG("[nl_cache_post] cur trochi not need pv com cache:%u", td.trochi_index_conf->index());
            return 0;
        } else {
            td.has_write_pv_com_cache = true;
        }
    }

    ls_nl_cache_info& nl_cache_info = td._ls_nl_cache_info;
    ls_cache_info& cache_info = td._ls_cache_info;

    adv_list_t* advlist = &(nl_cache_info.nl_cache_adv_list);

    CHECK_STAT((advlist != NULL), -1, "cache advlist is NULL");

    CDEBUG_LOG("[nl_cache_post] nl_write_advs_to_redis_post advlist size:%u", advlist->size());

    if (g_switches_on(nl_post_processing_dedup)) {
        cache_adv_dedup_proc_v2(advlist);
        CDEBUG_LOG("[nl_cache_post] cache_adv_dedup_proc_v2");
    }

    CHECK_STAT((td._write_handler != NULL), -1, "[nl_cache_post] write_advs_2_redis, td._write_handler is null");

    auto& nl_conf = bes::nearline::StraManager<bes::nearline::NLHandler<NearlineRedisWriter>>::instance().get_nl_stra_conf();
    auto stra_conf_size = nl_conf->stra_confs_size();
    CHECK_STAT((stra_conf_size != 0), -1, "[nl_cache_post] write_advs_2_redis, nl_conf stra_confs_size is 0");

    NearlineRedisWriter fl(q_ctx, advlist);
    std::unique_ptr<NearlineOptions> op(new NearlineOptions);
    int has_tag = op->load(td);
    fl.reserve();
    fl.process_nearline_advitems();
    std::vector<bool> write_succeed_symbols;
    write_succeed_symbols.resize(stra_conf_size);
    for(auto stra_idx = 0; stra_idx < stra_conf_size; ++stra_idx) {
        auto& stra_conf = nl_conf->stra_confs(stra_idx);
        uint32_t stra_type = stra_conf.stra_type();
        uint64_t f = 1;
        if (((f << stra_type) & need_str_type) == 0) {
            CDEBUG_LOG("[nl_cache_post] do not need exe cur sta_type:%u", stra_type);
            continue;
        }
        
        if (stra_conf.stra_type() == bes::nearline::STRA_SIMILAR_POPULATION && has_tag < 0) {
            continue;
        }

        int ret = td._write_handler->nl_flow_admit_single_stra(stra_idx, fl);
        if (ret != 0) {
        } else {
            if (td._write_handler->nl_write_nearline_device_result_single_stra(stra_idx, fl, op.get()) < 0) {
                CWARNING_LOG("[nl_cache_post] write_handler.nl_write_nearline_device_result_single_stra failed, stra_idx:[%u], stra_type:[%u]",
                             stra_idx, stra_conf.stra_type());
            } else {
                write_succeed_symbols[stra_idx] = true;
                CDEBUG_LOG("[nl_cache_post] nl_write_nearline_device_result_single_stra succ:%u", fl.get_write_redis_adv_size());
                td.nl_write_2_redis_count = fl.get_write_redis_adv_size();
            }
        }
    }
    
    for(auto stra_idx = 0; stra_idx < stra_conf_size; ++stra_idx) {
        if (write_succeed_symbols[stra_idx]) {
            {
                im::gst::QueryEnvCaptureGuard g;
                td._write_handler->join(stra_idx);
            }

            if (td._write_handler->is_failed(stra_idx) || td._write_handler->is_nil(stra_idx)) {
                CWARNING_LOG("[nl_cache_post] join failed");
            }
        }
    }
    fl.clear();
    CDEBUG_LOG("[nl_cache_post] write nl redis adv count:%u", td.nl_write_2_redis_count);

    return 0;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
