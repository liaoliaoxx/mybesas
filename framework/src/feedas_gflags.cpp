/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file feedas_gflags.cpp
 * @author lixingdong(com@baidu.com)
 * @date 2016/12/11 11:46:07
 * @brief
 *
 **/
#include "feedas_gflags.h"
/** �����? gflags �Ķ��� **/
/*
 *
 *  DEFINE_bool(<name>, <default_value>, <description>);
 *  DEFINE_int32(<name>, <default_value>, <description>);
 *  DEFINE_int64(<name>, <default_value>, <description>);
 *  DEFINE_uint64(<name>, <default_value>, <description>);
 *  DEFINE_string(<name>, <default_value>, <description>);
 *  DEFINE_double(<name>, <default_value>, <description>);
 *
 **/

DEFINE_bool(intent_exp_platform_on, false, "intent_exp_platform_on");
DEFINE_string(intent_exp_platform, "n", "intent_exp_platform");
DEFINE_bool(set_bda_nodiff_dtime, false, "set_bda_nodiff_dtime");
DEFINE_bool(enable_pa_mixer, false, "enable feedas to send request to pa-mixer");
DEFINE_bool(adjust_ctrq_multi_preq, false, "adjust_ctrq_multi_preq");
DEFINE_bool(enable_feed_user_xbox_center, false, "enable feed_user_xbox_center");
DEFINE_bool(enable_redis_new, false, "new redis switch");
DEFINE_bool(warning_clear, false, "warning clear");
DEFINE_bool(use_adrest, false, "use_adrest");
DEFINE_bool(tieba_forum_trade_dict, false, "tieba_forum_trade_dict");
DEFINE_bool(multiquery_interface_update, false, "multiquery_interface_update");
DEFINE_bool(fix_multi_product_bug, false, "fix_multi_product_bug");
DEFINE_bool(feedcs_request_multiquery, false, "feedcs request multiquery");
DEFINE_bool(simulator, false, "simulator");
DEFINE_bool(nl_open_redis, false, "open redis");
DEFINE_string(feedproxy_exp_platform, "n", "feed2feedproxy exp_platform");
DEFINE_bool(feedproxy_exp_platform_on, false, "feed2feedproxy exp_platform");
DEFINE_int32(simulator_log_level, 4, "simulator_log_level");
DEFINE_int32(simulator_output_type, 1, "simulator_output_type");
DEFINE_int32(qf_count, 10, "qf_count");
DEFINE_int32(phase_count, 15, "phase count");
DEFINE_int32(bt_count, 13, "bt_count");
DEFINE_int32(af_count, 32, "af_count");
DEFINE_int32(at_count, 9, "at_count");

// qa use, NOT open in prod
DEFINE_bool(bda_close_exp, false, "bda_close_exp");
DEFINE_bool(bda_test, false, "bda_test");
DEFINE_bool(qa_distinguish_predictor_playback, false, "qa_distinguish_predictor_playback");
DEFINE_bool(qa_redis_key_seperate, false, "qa_redis_key_seperate");
DEFINE_bool(qa_full_cov, false, "qa_full_cov");
DEFINE_bool(qa_fete_trace, false, "qa_fete_trace");

DEFINE_bool(intentq_white_dict, false, "intentq white dict mapping");
DEFINE_bool(nl_add_monitor, false, "add monitor");

DEFINE_bool(enc_fix, false, "enc fix");
DEFINE_bool(opt_redis, false, "opt redis");
DEFINE_bool(shoubai_shipin_union, false, "shoubai_shipin_union");

DEFINE_bool(enable_pa_intent, false, "send intent package and intent keywords to pamxier");
DEFINE_bool(enable_pa_search_keyword, false, "send search keyword to pamxier");

DEFINE_bool(deep_intentq, false, "deep intentq");

DEFINE_bool(intent_level, false, "enable_intent_level");

DEFINE_bool(use_hour_redis_ttls, false, "use_hour_redis_ttls");

DEFINE_bool(enable_pic_3to1_cmatch_info, false, "enable_pic_3to1_cmatch_info");

DEFINE_bool(enable_programmatic_creative, false, "enable_programmatic_creative");

DEFINE_bool(enable_ord_program, false, "enable_ord_program");

DEFINE_bool(enable_proq_fea, false, "enable_proq_fea");

DEFINE_bool(add_positionq_ue_model, false, "add_positionq_ue_model");

DEFINE_bool(add_positionq_eshow_model, false, "add_positionq_eshow_model");

DEFINE_bool(enable_feedbs, false, "enable_feedbs");
DEFINE_bool(enable_kaiwu, false, "enable_kaiwu");
DEFINE_bool(ann_search, false, "ann_search");

DEFINE_bool(enable_video_feature, false, "enable_video_feature");
DEFINE_bool(enable_haokan_interest_feature, false, "enable_haokan_interest_feature");

DEFINE_bool(add_intent_logic, false, "intent_get_pvr");

DEFINE_bool(intent_xq, true, "intent trade q");

DEFINE_bool(wordseg_lib, false, "wordseg lib");

DEFINE_bool(enable_ssp_protection, false, "enable ssp protection");

DEFINE_bool(enable_gbdt_roiq_model, false, "enable_gbdt_roiq_model");

DEFINE_bool(enable_gbdt_scvrq, false, "enable_gbdt_scvrq_model");

DEFINE_bool(enable_gbdt_trueviewq_model, false, "enable_gbdt_trueviewq_model");

DEFINE_bool(use_user_embedding, false, "use_user_embedding");

DEFINE_bool(feedas_isp, false, "feedas isp");

DEFINE_bool(enable_feedbesq, false, "enable_feedbesq");

DEFINE_bool(xbox_freq_control, false, "xbox_freq_control");
DEFINE_bool(xbox_async_next_req, false, "xbox_async_next_req");
DEFINE_bool(xbox_brand_freq_control, false, "xbox_brand_freq_control");

DEFINE_bool(user_preference_trade2_freq_control, false, "user_preference_trade2_freq_control");

DEFINE_bool(feedbes_roiq, false, "add roiq for feed bes flow");

DEFINE_bool(enable_feedproxy, false, "open feedproxy module");

DEFINE_bool(feedas_instance_info, false, "feedas instance info");

DEFINE_bool(process_virtual_mt, false, "process_virtual_mt");

DEFINE_bool(fengsui_func_time, false, "fengsui_func_time");

DEFINE_bool(enable_imageuserq, false, "enable_imageuserq");

DEFINE_bool(enable_imageuserqx, false, "enable_imageuserqx");

DEFINE_bool(enable_mtq_mvq_asyn, false, "enable_mtq_mvq_asyn");

DEFINE_bool(enable_rewardvideoq, false, "enable_rewardvideoq");

DEFINE_bool(enable_gxyfeedtbappq, false, "enable_gxyfeedtbappq");

DEFINE_bool(enable_mt_strategy_conf, false, "enable_mt_strategy_conf");

DEFINE_bool(enable_newstyle_mt_info_conf, false, "enable_newstyle_mt_info_conf");

DEFINE_bool(enable_title_normalize, false, "enable_title_normalize");

DEFINE_bool(enable_feed_interest_feature, false, "enable_feed_interest_feature");
DEFINE_bool(enable_feed_online_interest_feature, false, "enable_feed_online_interest_feature");

DEFINE_bool(enable_xbox_user_model_attention, false, "enable_xbox_user_model_attention");

DEFINE_bool(use_session_embedding, false, "use session embedding");

DEFINE_bool(program_idea, false, "program_idea");

DEFINE_bool(enable_mt_size_info, false, "enable_mt_size_info");

DEFINE_bool(use_feedbes_xbox, false, "use_feedbes_xbox");

DEFINE_bool(enable_customercenter, false, "enable_customercenter");
DEFINE_bool(enable_smallapp_judge, false, "enable_smallapp_judge");
DEFINE_bool(enable_xboxcenter, false, "enable_xboxcenter");
DEFINE_bool(enable_intentservice, false, "enable_intentservice");
DEFINE_bool(protobuf_clear, false, "protobuf_clear");
DEFINE_bool(enable_cputime_trace, false, "enable_cputime_trace");
DEFINE_bool(close_executor_init_clear, false, "close_executor_init_clear");

DEFINE_bool(enable_litegoldengate, false, "enable_litegoldengate");

DEFINE_bool(adrest_xbox, false, "adrest_xbox");

DEFINE_bool(enable_redis, false, "enable_redis");

DEFINE_bool(flow_level_frame_v1, false, "flow_level_frame_v1");

DEFINE_bool(parse_gs_feed_idsg, false, "parse_gs_feed_idsg");
DEFINE_bool(feedas_mri_log, false, "feedas_mri_log");
DEFINE_bool(new_feedas_mri_log, false, "new_feedas_mri_log");
DEFINE_bool(enable_feednsq, false, "enable_feednsq");
DEFINE_bool(enable_feednnnsq,false, "enable_feednnnsq");
DEFINE_bool(enable_deepcfq, false, "enable_deepcfq");
DEFINE_bool(enable_videoannq, false, "enable_videoannq");

DEFINE_bool(enable_long_term_fea, false, "enable_long_term_fea");
DEFINE_bool(enable_idc_redis, false, "enable_idc_redis");

DEFINE_bool(enable_litesearch_redis, false, "enable_litesearch_redis");

DEFINE_bool(nl_mri_src, false, "nl_mri_src");

DEFINE_bool(parse_app_deeplink_for_model, false, "parse_app_deeplink_for_model");
DEFINE_bool(use_asq_user_model, false, "use asq user-model");

DEFINE_bool(enable_bs_deeproiq, false, "bs deeproiq");


DEFINE_int32(base_budget_id, 8001, "base_budget_id");
DEFINE_int32(exp_budget_id, 8002, "exp_budget_id");
DEFINE_int32(dz_budget_id, 8003, "dz_budget_id");

DEFINE_int32(pa_max_bdrp_cluster_num, 1, "pa_max_bdrp_cluster_num");
DEFINE_bool(enable_pa_bdrp_split, false, "enable_pa_bdrp_split");
DEFINE_bool(enable_exrt_pass_extra_info, false, "enable_exrt_pass_extra_info");
DEFINE_bool(pa_exrt_trans_oaid, false, "pa_exrt_trans_oaid");

DEFINE_bool(enable_xbox_haokan_cuid_tag, false, "enable_haokan_cuid_tag_feature");
DEFINE_bool(enable_predictor_gst, true, "enable_predictor_gst");

DEFINE_bool(enable_item2item, true, "enable_item2item");

DEFINE_bool(enable_pa_pre_process, false, "enable_pa_pre_process");
DEFINE_bool(enable_pa_bdrp, false, "enable_pa_bdrp");
DEFINE_bool(enable_pa_predictor, false, "enable_pa_predictor");
DEFINE_bool(enable_pa_jd_updater, false, "enable_pa_jd_updater");
DEFINE_bool(move_pa_bdrp_to_upin_phase, false, "move_pa_bdrp_to_upin_phase");

DEFINE_bool(enable_pastore_refactor, false, "enable pastore refactor");
// 线上打开，不进行数据竞争锁的检查
DEFINE_bool(fugue_lite_hang_check, false, "enable fugue lite builtin executor hang checker");

DEFINE_bool(get_union_id, false, "get_union_id");
DEFINE_bool(redis_write_read_split, false, "redis_write_read_split");

DEFINE_bool(enable_feedroiq_transtype_control, false, "feedas enable transtype control adv cmatch range");

// zhouhaiyu
DEFINE_bool(enable_gst_brpc_switches, false, "enable_gst_brpc_switches");
DEFINE_bool(enable_inject_headers, false, "enable_inject_headers");
DEFINE_bool(enable_predictor_cache, false, "enable_predictor_cache");
DEFINE_bool(enable_redis_manager_conf, false, "enable_redis_manager_conf");

// baisichen
DEFINE_bool(enable_flow_header, false, "enable_flow_header");
DEFINE_bool(nl_post_processing, false, "nl_post_processing");
DEFINE_bool(eyeserver_req, false, "eyeserver_req");

static bool validate_fugue_lite_hang_check_signal(const char*, int val) {
    //  0 : disable signal, log only
    // 10 : send signal SIGUSR1
    // 12 : send signal SIGUSR2
    return (val == 0) || (val == 10) || (val == 12);
}

DEFINE_int32(fugue_lite_hang_check_signal, 0, "fugue lite builtin hang checker signal id, 0: disable signal; 10:SIGUSR1; 12:SIGUSR2");

const int __attribute__((unused)) register_fugue_lite_hang_check_signal = 
            ::google::RegisterFlagValidator(&FLAGS_fugue_lite_hang_check_signal, validate_fugue_lite_hang_check_signal);

DEFINE_bool(enable_pa_parse_feature, false, "enable pa parse feature");

// keshuai
DEFINE_bool(yacl_set_condition_flow, false, "yacl set flow condition");
DEFINE_bool(add_predictor_asssitq_model, false, "assistq framework");
DEFINE_bool(is_besas, false, "mri module_id split");
DEFINE_bool(terminal_listener, false, "terminal listener");
DEFINE_int32(terminal_listener_sleep, 5, "terminal listener sleep");
DEFINE_bool(besas_trochi_framework, false, "besas_trochi_framework");


DEFINE_int32(bs_matchtype_count, 20, "bs_matchtype_count");
DEFINE_int32(nshead_service_bthread_timeout_us, 100000, "nshead_service_bthread_timeout_us");
DEFINE_bool(enable_nshead_service_bthread_timeout, false, "enable_nshead_service_bthread_timeout");
// songxiaoming
DEFINE_bool(enable_redis_cluster, false, "enable redis cluster");

// wangyabin01
DEFINE_bool(enable_one_click_lift, false, "enable redis for one click lift");

// huminyan01
DEFINE_bool(enable_request_pat, false, "enable request pat");
DEFINE_bool(enable_pdsuserq_client, false, "enable pdsuserq client");
DEFINE_bool(enable_cache_multi_product, false, "enable cache multi product");
DEFINE_bool(enable_cache_pa, false, "enable pa session cache");
DEFINE_bool(enable_cache_pa_common, false, "enable cache common bs");

// yangweicheng
DEFINE_int32(query_context_num_in_pool, 0, "query_context_num_in_pool");
DEFINE_bool(borrow_query_context_in_pool, false, "borrow_query_context_in_pool");
DEFINE_bool(enable_new_strategy_framework, false, "enable_new_strategy_framework");
DEFINE_string(lite_intent_service_name, "IntentService", "lite intent service name");

DEFINE_bool(use_baidu_rpc, false, "use baidu rpc");

// mengxianggen
DEFINE_int32(huawei_kw_max_length, 4096, "huawei_kw_max_length");

//zengweihang
DEFINE_bool(enable_feedpat_multiplatform, false, "enable_feedpat_multiplatform");
DEFINE_string(feedpat_exp_name, "FeedpatServiceExp", "feedpat_exp_service_name ");
DEFINE_bool(enable_feedpat_gst_checker, false, "enable_feedpat_gst_checker");
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */

// yangzhangjing
DEFINE_bool(enable_rta_exp_id, false, "enable_rta_exp_id");

// guodong08
DEFINE_bool(fix_assistq_for_pcache, false, "fix pcache bug with assistq");

DEFINE_bool(use_request_dispatcher, false, "use_request_dispatcher");
DEFINE_bool(open_online_warning_log, false, "open_online_warning_log");

DEFINE_bool(yacl_set_hour_condition, false, "yacl_set_hour_condition");

DEFINE_int32(predictor_schema_length_cutoff, 512, "predictor_schema_length_cutoff");

DEFINE_int32(predictor_schema_max_num, 90, "max num limit for predictor schema.");

// zhangzhanbo
DEFINE_bool(enable_intent_session_framework, false, "enable_intent_session_framework");

// zhangying45
DEFINE_int32(simulation_sample_max_num, 10000, "simulation_sample_max_num");
DEFINE_int32(modify_xbox_mempool_block_size, 0, "modify_xbox_mempool_block_size");

DEFINE_bool(enable_use_quote_conf, false, "enable_use_quote_conf");
DEFINE_bool(req_read_request_idl_before, false, "req_read_request_idl_before");

DEFINE_bool(enable_use_gpu_predictor, false, "enable_use_gpu_predictor");
DEFINE_bool(enable_use_a30_gpu_predictor, false, "enable_use_a30_gpu_predictor");
DEFINE_bool(enable_rta_idea_bid, false, "enable_rta_idea_bid");

// mutianjie
DEFINE_bool(enable_sonar_trace, false, "enable_sonar_trace");
DEFINE_bool(enable_pb3_arena_predictor, false, "enable_pb3_arena_predictor");

// xujiaheng
DEFINE_bool(buy_sell_interact_with_redis, false, "buy_sell_interact_with_redis");
DEFINE_bool(enable_whole_log, false, "enable_whole_log");
DEFINE_bool(enable_realtime_redis, false, "enable_realtime_redis");

// panzeshi
DEFINE_bool(besas_enable_smart_flow, false, "besas_enable_smart_flow");
DEFINE_bool(predictor_schema_parallel, false, "predictor_schema_parallel");
DEFINE_bool(besas_smart_flow_add_node, false, "besas_smart_flow_add_node");
// lilongfei02
DEFINE_bool(enable_force_attribution, false, "enable_force_attribution");

//zhiyicheng
DEFINE_bool(enable_besas_flow_control, false, "enable_besas_flow_control");
DEFINE_string(besas_platform, "beshq", "besas_platform");
DEFINE_string(besas_isp, "gzbhq", "besas_isp");
DEFINE_bool(rta_new_gst, false, "rtaserver new gst");
DEFINE_bool(besas_enable_main_sf, false, "all besas use sf");

//yubeibei
DEFINE_bool(new_nl_platform, false, "new nl platform");
DEFINE_bool(load_nl_stra_conf, false, "load nl stra conf");
DEFINE_bool(enforce_elastic_timeout, false, "enfore open elastic timeout");

//wuzeqi
DEFINE_bool(enable_antiService, false, "enable_antiService");

