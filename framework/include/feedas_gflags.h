/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file feeas_gflags.h
 * @author lixingdong(com@baidu.com)
 * @date 2016/12/11 11:40:05
 * @brief
 *
 **/

#ifndef APP_ECOM_FEED_FEEDAS_GFLAGS_H
#define APP_ECOM_FEED_FEEDAS_GFLAGS_H
#include <gflags/gflags.h>
/** �����? gflags ������ **/
/**
 *
 *  DECLARE_bool(<name>);
 *  DECLARE_int32(<name>);
 *  DECLARE_int64(<name>);
 *  DECLARE_uint64(<name>);
 *  DECLARE_string(<name>);
 *  DECLARE_double(<name>);
 *
**/

DECLARE_bool(set_bda_nodiff_dtime);

DECLARE_bool(enable_pa_mixer);
DECLARE_bool(adjust_ctrq_cmatch);
DECLARE_bool(adjust_ctrq_multi_preq);
DECLARE_bool(warning_clear);
DECLARE_bool(enable_litesearch_redis);
DECLARE_bool(enable_redis_new);
DECLARE_bool(use_adrest);
DECLARE_bool(enable_feed_user_xbox_center);
DECLARE_bool(multiquery_interface_update);
DECLARE_bool(fix_multi_product_bug);
DECLARE_bool(intentq_white_dict);
DECLARE_bool(feedproxy_exp_platform_on);
DECLARE_string(feedproxy_exp_platform);

DECLARE_bool(feedcs_request_multiquery);

// qa use, NOT open in prod
DECLARE_bool(bda_close_exp);
DECLARE_bool(bda_test);
DECLARE_bool(qa_feature_diff_test);
DECLARE_bool(qa_distinguish_predictor_playback);
DECLARE_bool(qa_redis_key_seperate);
DECLARE_bool(qa_full_cov);
DECLARE_bool(qa_fete_trace);

// defined in baidu/im-mri/trace
DECLARE_bool(open_gst_trace);
DECLARE_bool(copy_gst_data);

// [maoxiaoxiao01]
// 2017-05-20
DECLARE_bool(simulator);
DECLARE_int32(simulator_log_level);
DECLARE_bool(nl_open_redis);
DECLARE_bool(nl_add_monitor);
DECLARE_bool(intent_exp_platform_on);
DECLARE_string(intent_exp_platform);
DECLARE_int32(phase_count);
DECLARE_int32(simulator_output_type);
DECLARE_int32(qf_count);
//DECLARE_int32(nl_open_bvar);
DECLARE_int32(bt_count);
DECLARE_int32(af_count);
DECLARE_int32(at_count);
// [doujunli]
// 2017-07-04
// shoubai_shipin_union
DECLARE_bool(shoubai_shipin_union);

DECLARE_bool(enc_fix);

// [huhong01]
// 2017-09-16
// intent to pamixer
DECLARE_bool(enable_pa_intent);
// 2018-06-11
DECLARE_bool(enable_pa_search_keyword);

// [fanhongxing]
// 2017-09-19
// deep intentq
DECLARE_bool(deep_intentq);

//[yangziqiang]
DECLARE_bool(enable_feedbs);
DECLARE_bool(enable_kaiwu);

// [fanhongxing]
DECLARE_bool(intent_level);

// [zhouhao07]
// 2017-11-17
// feed ann search
DECLARE_bool(ann_search);

//[batubatu]
DECLARE_bool(enable_pic_3to1_cmatch_info);
DECLARE_bool(enable_programmatic_creative);
DECLARE_bool(enable_ord_program);

//[wangxuebin]
//2020-07-22
//feedpositionq feature
DECLARE_bool(add_positionq_ue_model);

//[tianyuan09]
DECLARE_bool(add_positionq_eshow_model);

//[huangbo06]
//2017-12-06
//video feature
DECLARE_bool(enable_video_feature);

//[liaojian]
DECLARE_bool(adrest_xbox);

//[hezhonghua]
//2018-04-08
//haokan interest feature
DECLARE_bool(enable_haokan_interest_feature);

DECLARE_bool(yacl_merge_ovlexp);

//[chensitong03]
// 2018-01-08
//intent_get_pvr
DECLARE_bool(add_intent_logic);

DECLARE_bool(intent_xq);

//[wuyang03]
// 2018-01-29
//wordseg lib
DECLARE_bool(wordseg_lib);

DECLARE_bool(enable_ssp_protection);

//[renxiaohu]
// 2018-03-15
// gbdt_roiq_model
DECLARE_bool(enable_gbdt_roiq_model);

//[makaiqiang]
//2019-03-08
//gbdt_trueviewq_model
DECLARE_bool(enable_gbdt_trueviewq_model);

//[yangye03]
// 2019-01-22
// gbdt_scvrq_mode
DECLARE_bool(enable_gbdt_scvrq);

//[sunkang02]
//2018-04009
//add use_user_embedding
DECLARE_bool(use_user_embedding);

//[hewu]
//2018-04-20
//add feedas_isp
DECLARE_bool(feedas_isp);

//[fengxin05]
//2018-05-11
//add ctrq for bes flow
DECLARE_bool(enable_feedbesq);

//[makaiqiang]
//2018-05-28
//xbox_freq_control
DECLARE_bool(xbox_freq_control);

//[makaiqiang]
//2019-05-16
//xbox_async_next_req
DECLARE_bool(xbox_async_next_req);

//[mashengjie01]
//2019-06-16
//user_preference_trade2_freq_control
DECLARE_bool(user_preference_trade2_freq_control);

//[liucheng07]
//2018-09-06
DECLARE_bool(xbox_brand_freq_control);

//[huangshihui]
//2018-05-15
//add roiq for feed bes flow
DECLARE_bool(feedbes_roiq);

//[gaojingwei]
//20180606
// open feedproxy module
DECLARE_bool(enable_feedproxy);

//[hewu]
//2018-06-02
//add feedas instance info
DECLARE_bool(feedas_instance_info);

//[zhaohang01]
//2018-05-31
//add virtual mt to 16518 auto play  for ctr log
DECLARE_bool(process_virtual_mt);

//[hewu]
//2018-06-23
DECLARE_bool(fengsui_func_time);

//[chenfei11]
//2018-07-03
DECLARE_bool(enable_titleq);

//[shixinlei01]
//2018-10-24
DECLARE_bool(enable_imageuserq);
DECLARE_bool(enable_rewardvideoq);
DECLARE_bool(enable_gxyfeedtbappq);

//[wangpan06]
//2018-07-18
//add enable_feed_interest_feature
DECLARE_bool(enable_feed_interest_feature);

//[leiyahui]
//2018-07-10
//add enable_mt_strategy_conf
DECLARE_bool(enable_mt_strategy_conf);

//[chenfei11]
//2018-07-10
//add enable_title_normalize
DECLARE_bool(enable_title_normalize);

//[batubatu]
//2018-09-28
//add proq
DECLARE_bool(enable_proq_fea);

//[hewu]
//2018-10-18
//program creative idea
DECLARE_bool(program_idea);
DECLARE_bool(enable_mt_size_info);

//[xiejun02]
//2018-10-29
//feedbes_xbox_module
DECLARE_bool(use_feedbes_xbox);

//[jianghaohao]
//2018-09-28
// add enable_geed
DECLARE_bool(enable_geed);

// [taozhipeng]
// 2018-10-22
// add session embedding related development
DECLARE_bool(use_session_embedding);
DECLARE_bool(use_asq_user_model);

// [menjunyi]
// 2018-11-21
// usercenter
DECLARE_bool(enable_customercenter);
DECLARE_bool(enable_xboxcenter);
DECLARE_bool(enable_intentservice);
DECLARE_bool(protobuf_clear);
DECLARE_bool(enable_cputime_trace);
DECLARE_bool(close_executor_init_clear);

//[hewu]
//2018-11-15
//redis cache
DECLARE_bool(enable_redis);

//[liuqi19]
//2019-4-9
//flow level frame
DECLARE_bool(flow_level_frame_v1);

//[zhengyandan]
//2018-12-25
//feedasq add idsg
DECLARE_bool(parse_gs_feed_idsg);
DECLARE_bool(enable_imageuserqx);
DECLARE_bool(enable_mtq_mvq_asyn);
DECLARE_bool(enable_bs_deeproiq);

//[fengxin05]
//2018-12-21
//add asq for ns flow
DECLARE_bool(enable_feednsq);

//[zhangshijing01]
//2018-02-25
//add enable_newstyle_mt_info_conf
DECLARE_bool(enable_smallapp_judge);
DECLARE_bool(enable_newstyle_mt_info_conf);
DECLARE_bool(feedas_mri_log);
DECLARE_bool(new_feedas_mri_log);
DECLARE_bool(nl_mri_src);

//[fuweiwei02]
//2018-12-14
//adplus_reserved
DECLARE_bool(enable_deepcfq);
//2019-02-15
//videoannq
DECLARE_bool(enable_videoannq);
//2019-10-12
//item2item
DECLARE_bool(enable_item2item);

//[zhouwang02]
//2019-03-04
//enable_feed_online_interest_feature 
DECLARE_bool(enable_feed_online_interest_feature);

//[liyueyang]
//2019-03-20
//enable_xbox_user_model_attention
DECLARE_bool(enable_xbox_user_model_attention);

// [xueguoqing01]
// 2019-02-05
// enable_long_term_fea
DECLARE_bool(enable_long_term_fea);


// [liqinglong]
// 2019-03-22
// enable idc redis write
DECLARE_bool(enable_idc_redis);

// [guohongsha]
// 2019-04-04

// [chenfei11]
// 2019-06-16
// parse_app_deeplink_for_model
DECLARE_bool(parse_app_deeplink_for_model);

// [lixingdong]
// 2019-08-02
DECLARE_int32(base_budget_id); // 8001 大盘组
DECLARE_int32(exp_budget_id); // 8002 大盘组
DECLARE_int32(dz_budget_id); // 8003 大盘组

// [hanyuxuan01]
// 2021-03-29
DECLARE_bool(budget_autobid);

// [liuqi19]
// 2019-07-05
// enable_litegoldengate
DECLARE_bool(enable_litegoldengate);

// [xuxueyi]
// 2019-10-22
DECLARE_bool(opt_redis);
DECLARE_bool(use_hour_redis_ttls);

// [liyujia01]
// 2019-08-09
// enable_haokan_cuid_tag_feature
DECLARE_bool(enable_xbox_haokan_cuid_tag);

//[shaomingrui01]
//2019-08-22
DECLARE_bool(enable_feednnnsq);

//[wangdongdong06]
//2019-09-11
DECLARE_bool(enable_predictor_gst);

// [zhongxiaocheng]
// 2020-06-30
DECLARE_bool(enable_pa_pre_process);
DECLARE_bool(enable_pa_bdrp);
DECLARE_bool(enable_pa_predictor);
DECLARE_bool(enable_pa_jd_updater);
DECLARE_bool(move_pa_bdrp_to_upin_phase);

// [zhouhaiyu]
DECLARE_bool(enable_gst_brpc_switches);
DECLARE_bool(enable_inject_headers);
DECLARE_bool(enable_predictor_cache);
DECLARE_bool(enable_redis_manager_conf);

// [liuqi19]
// 2020-9-14
// fugue-lite
DECLARE_bool(fugue_lite_hang_check);
DECLARE_int32(fugue_lite_hang_check_signal);

// [huanghaixin01]
// 2020-09-16
DECLARE_bool(enable_pa_parse_feature);
DECLARE_bool(redis_write_read_split);
// 2020-09-04
// pa store refactor
DECLARE_bool(enable_pastore_refactor);

DECLARE_bool(get_union_id);

// [keshuai]
DECLARE_bool(yacl_set_condition);
DECLARE_bool(yacl_set_condition_flow);
DECLARE_bool(add_predictor_asssitq_model);
DECLARE_bool(is_besas);
DECLARE_bool(terminal_listener);
DECLARE_int32(terminal_listener_sleep);
DECLARE_bool(besas_trochi_framework);

//[mengwenlin]
DECLARE_int32(pa_max_bdrp_cluster_num);
DECLARE_bool(enable_pa_bdrp_split);
DECLARE_bool(enable_exrt_pass_extra_info);
DECLARE_bool(pa_exrt_trans_oaid);

//[liuqi19]
DECLARE_bool(advpool_to_objectpool);

//[zhangxuepei]
//2020-10-25
//transtype control adv filter
DECLARE_bool(enable_feedroiq_transtype_control);

DECLARE_int32(bs_matchtype_count);
//[songxiaoming]
DECLARE_bool(enable_redis_cluster);

//[huminyan01]
DECLARE_bool(enable_request_pat);
DECLARE_bool(enable_pdsuserq_client);
DECLARE_bool(enable_cache_pa);
DECLARE_bool(enable_cache_multi_product);
DECLARE_bool(enable_cache_pa_common);

// [zhengjingwei]
// 2021-09-12
// play conv control
DECLARE_bool(borrow_query_context_in_pool);
DECLARE_bool(enable_new_strategy_framework);
DECLARE_int32(query_context_num_in_pool);
DECLARE_string(lite_intent_service_name);

// [zengweihang]
DECLARE_bool(enable_feedpat_multiplatform);
DECLARE_string(feedpat_exp_name);
DECLARE_bool(enable_feedpat_gst_checker);
// [yangzhangjing]
// 2021-10-25 import rta new yacl conf
DECLARE_bool(enable_rta_exp_id);
DECLARE_bool(use_baidu_rpc);

// [wangyabin01]
DECLARE_bool(enable_one_click_lift);

// [mengxianggen]
DECLARE_int32(huawei_kw_max_length);

// [guodong08]
DECLARE_bool(fix_assistq_for_pcache);
DECLARE_bool(use_request_dispatcher);
DECLARE_bool(open_online_warning_log);

DECLARE_bool(enable_besproxy_nanoservice);

DECLARE_bool(yacl_set_hour_condition);
DECLARE_int32(predictor_schema_length_cutoff);

DECLARE_int32(predictor_schema_max_num);

// [zhangzhanbo]
DECLARE_bool(enable_intent_session_framework);

// [zhangying45]
DECLARE_int32(simulation_sample_max_num);
DECLARE_bool(enable_use_gpu_predictor);
DECLARE_bool(enable_use_a30_gpu_predictor);

DECLARE_bool(enable_use_quote_conf);
DECLARE_bool(enable_rta_idea_bid);
DECLARE_bool(req_read_request_idl_before);
DECLARE_bool(enable_pb3_arena);
DECLARE_bool(yacl_set_condition_appsid);
// baisichen
DECLARE_bool(enable_flow_header);
DECLARE_bool(enable_pb3_arena);
DECLARE_bool(enable_pb3_arena_predictor);
DECLARE_bool(nl_post_processing);
DECLARE_bool(eyeserver_req);

// mutianjie
DECLARE_bool(enable_sonar_trace);

// lilongfei02
DECLARE_bool(enable_force_attribution);

// xujiaheng
DECLARE_bool(buy_sell_interact_with_redis);
DECLARE_bool(enable_whole_log);
DECLARE_bool(enable_realtime_redis);

// panzeshi
DECLARE_bool(besas_enable_smart_flow);
DECLARE_bool(predictor_schema_parallel);
DECLARE_bool(besas_smart_flow_add_node);

// zhiyicheng
DECLARE_bool(enable_besas_flow_control);
DECLARE_string(besas_platform);
DECLARE_string(besas_isp);
DECLARE_bool(rta_new_gst);
DECLARE_int32(deep_clean_adv_interval);
DECLARE_bool(besas_enable_main_sf);

// yubeibei
DECLARE_bool(new_nl_platform);
DECLARE_bool(load_nl_stra_conf);
DECLARE_bool(enforce_elastic_timeout);

DECLARE_bool(enable_antiService);
#endif  //APP_ECOM_FEED_FEEDAS_GFLAGS_H
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */

