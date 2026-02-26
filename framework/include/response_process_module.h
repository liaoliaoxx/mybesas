/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 

/**
 * @file include/response_process_module.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/04 21:26:02
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_RESPONSE_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_RESPONSE_PROCESS_MODULE_H
#include "remix_pub.h"
#include "im_protocol.h"
//#include "asp-interface/asp_if.idl.h"
#include "feedas-proto/asp_if.idl.h"
#include "ums_process_module.h"
#include "usercenter_interface.pb.h"
#include "redis_info.pb.h"
#include "im_res_pblog.pb.h"
#include <set>
namespace feed {
namespace feedas {

class ResponseProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit) {
        return 0;
    }
};

class ResponseProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
//===== 数据成员定义区域 ====
    //itp-writer for asp_res_idl which is stored in TD
    itp::res_writer_t<feedas_feed::asp_res_t>* asp_res_writer;
    float ad_cpm_coefficient;
    uint32_t _cur_occasion;
    uint32_t _cache_idea_num;
    uint32_t _cache_unit_num;
    std::set<bsl::string> selected_nid;
    std::vector<bsl::string> zc_adv_nid;
    std::vector<bsl::string> zc_adv_article_sign;
    uint32_t zhongcao_ad_cnt;
    uint32_t zhongcao_unitid_in_cnt;
    uint32_t zhongcao_nid_valid_cnt;
    uint32_t _agile_feedback_bitmap; // 用于判断该条广告展示哪些敏捷卡选项，每一个bit代表一种选项，置1表示展示
    std::vector<uint32_t> _write_res_num;

public:
    virtual int init_context() {
        CTRACE_LOG("response process query ctx init context");
        
        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::ModBaseQueryContext::clear();
        ad_cpm_coefficient = 0.0f;
        _cur_occasion = 0;
        _cache_idea_num = 0;
        _cache_unit_num = 0;
        selected_nid.clear();
        zc_adv_nid.clear();
        zc_adv_article_sign.clear();
        zhongcao_ad_cnt = 0;
        zhongcao_unitid_in_cnt = 0;
        zhongcao_nid_valid_cnt = 0;
        _agile_feedback_bitmap = 0;
        _write_res_num.clear();
        return 0;
    }
    // 填充本module的notice日志
    void record_notice_log(im::remix::QueryContext* qctx);
    // 生成所有module的执行时间
    void record_all_modules_time(im::remix::QueryContext* qctx);
    // 生成有网络交互的网络时间
    void record_all_netwait_time(im::remix::QueryContext* qctx);
    // 填充本module的监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
    void add_model_monitor(bsl::string& notice_log, ThreadData& td);

    int get_filter_info(im::remix::QueryContext *q_ctx, bsl::string& filter_info);
    int get_csr_matrix(im::remix::QueryContext *q_ctx, bsl::string& filter_info);
    int get_filter_notice(im::remix::QueryContext *q_ctx, bsl::string& filter_info);

    // 判断是否为top appid
    int judge_top_appsid(const std::string& appsid);
};

class ResponseProcessModule : public im::remix::FilterModule { 

public:
    bsl::string add_entity(const std::vector<UserIntentionItem>& entity_list, uint32_t entity_max_num, bool with_eshow);
private:
// =========== 自定义函数区域 =============
    // 设置asplog请求级别
    im::remix::remix_ret_t set_query_asp_log(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    im::remix::remix_ret_t set_transfer_predictor_fea_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_default_feedprofile(b2log::ImResField& im_res_print);
    int set_shoubai_mt_profile_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_video_agg_session_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_video_context_status_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_profile_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_conv_clk_profile_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_feed_ums_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int ums_items_to_string(const vector<ums_common_item> & ums_common_item_list,
        bsl::string& asp_info_tmp);
    int cache_adv_dedup_proc_v2(adv_list_t* advlist);
    int set_default_feedsession(b2log::ImResField& im_res_print);

    int set_bes_k_entity_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_dev_entity_clk_conv_1m_cate_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_dev_entity_clk_conv_1m_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_address_level_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_wz_media_label_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_newtrade_profile_v1_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_long_term_fea(
        im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int get_redis_ttl_by_src(im::remix::QueryContext *q_ctx);
    int get_empty_ttl_by_src(im::remix::QueryContext *q_ctx);
    int set_interest_7_30_180_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_media_idtype_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_session_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_deep_session_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_term_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_cuidbook_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_history_query_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_dxd_catelist_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_user_action_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_user_action_exp_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_pay_action_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_long_gs_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_dev_entity_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_dev_entity_cate_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_media_info_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_mobile_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_phone_loc_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    // set bes_appstore_search_query_long bes_appstore_search_short
    int set_bes_appstore_search_query_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_bes_eshow_click_session_48hour_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_bes_click_session_48hour_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    //填充mixer_total
    int set_asplog_mixer_total(im::remix::QueryContext * q_ctx, 
            b2log::ImResField& im_res_print);
    // 设置general_res
    int pack_general_res(im::remix::QueryContext *q_ctx, feedas_feed::asp_res_t*);

    // 打包请求级别asp_res
    im::remix::remix_ret_t pack_asp_res_query_level(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    // 打包广告级别asp_res
    im::remix::remix_ret_t pack_asp_res_adv_level(im::remix::QueryContext *q_ctx);
    // 打包src级别asp_res
    int pack_asp_res_src(
        im::remix::QueryContext *q_ctx, feedas_feed::asp_src_res_t* src_res_idl, src_adv_t& src_info);
    // 单条广告asp_res
    int pack_asp_res_adv(im::remix::QueryContext *q_ctx, 
            advt_data_t& adv_data, feedas_feed::asp_ad_res_t& ad_res_idl, int src_id, int adv_index);
    int pack_ad_control(im::remix::QueryContext *q_ctx, 
            feedas_feed::_asp_ad_res_control_t* ad_control);
    int pack_ad_show(im::remix::QueryContext *q_ctx, 
            advt_data_t& adv_data, feedas_feed::_asp_ad_res_show_t* ad_show);
    int pack_ad_logprint(im::remix::QueryContext *q_ctx, 
            advt_data_t& adv_data, feedas_feed::_asp_ad_res_log_print_t* ad_logprint);
    int pack_ad_res_field(im::remix::QueryContext *q_ctx, 
            advt_data_t& adv_data, b2log::ImAdResField& im_ad_print);

    int pack_realtime_asp_res_pb(im::remix::QueryContext *q_ctx);

    // 给天路打包返回的广告基础信息
    int pack_feedas_adv_base_pb(im::remix::QueryContext *q_ctx, 
            const advt_data_t& adv_data, feedas_feed::asp_ad_res_t& ad_res_idl);
    // 给天路打包返回的广告扩展信息
    int pack_feedas_adv_ext_pb(im::remix::QueryContext *q_ctx,
            const advt_data_t& adv_data, feedas_feed::asp_ad_res_t& ad_res_idl, 
            int src_id, int adv_index);

    int pack_asp_res_idl(im::remix::QueryContext *q_ctx);
    int write_notice_log(im::remix::QueryContext *q_ctx);
    void write_index_log(im::remix::QueryContext *q_ctx);
    std::string get_func_time_log(im::remix::QueryContext *q_ctx);
    std::map<std::string, uint32_t> ini_translate();
    uint32_t get_func_time_index_id(std::map<std::string, uint32_t>& translate, 
            std::string& index_name);
    void write_strategy_log(im::remix::QueryContext *q_ctx);
    void write_price_index_log(im::remix::QueryContext *q_ctx);
    void write_system_index_log(im::remix::QueryContext *q_ctx);

    // 打印所有module的notice日志
    void record_all_notice_log(im::remix::QueryContext *q_ctx);
    // 添加所有module的监控项
    void record_all_monitor_item(im::remix::QueryContext *q_ctx);
    //把缓存的广告写入redis
    int rm_redis_bad_key(
            im::remix::QueryContext *q_ctx);
    int cache_advs_to_redis(
            im::remix::QueryContext *q_ctx);
    int cache_complement_advs(
            im::remix::QueryContext *q_ctx);
    int cache_nores_advs_to_redis(
            im::remix::QueryContext *q_ctx);
    int autobid_set_redis(
            im::remix::QueryContext *q_ctx);
    int autobid_set_bidcharge_redis(
            im::remix::QueryContext *q_ctx);

    // one click lift
    int one_click_lift_update_redis(
            im::remix::QueryContext *q_ctx);

    int tiptop_info_to_pb_string(std::string& res_pb_str, im::remix::QueryContext *q_ctx);
    int need_simulation_pblog(
            im::remix::QueryContext *q_ctx);

    int record_simulation_pblog(
            im::remix::QueryContext *q_ctx);

    int record_simulation_pblog_query(
            im::remix::QueryContext *q_ctx);

    int record_simulation_pblog_adv(
            im::remix::QueryContext *q_ctx,
            baidu::feedas::SimulationAdv* simulation_adv,
            advt_data_t* adv, bool is_win_ad);

    int record_predictor_cache_to_simulation(
            im::remix::QueryContext *q_ctx,
            baidu::feedas::SimulationPblog* simulation_pblog);

    int need_auto_diagnose_pblog(
            im::remix::QueryContext *q_ctx);

    int record_auto_diagnose_pblog(
            im::remix::QueryContext *q_ctx);

    int record_bes_req_dump_pblog(
            im::remix::QueryContext *q_ctx);
    
    int record_bes_near_line_pblog(
            im::remix::QueryContext *q_ctx);

    int record_as_sort_advlist_pblog(
            im::remix::QueryContext *q_ctx);

    int record_ecom_monitor_log(
            im::remix::QueryContext *q_ctx);

    int record_feedas_mri_funnel_log(
            im::remix::QueryContext *q_ctx);
    
    int record_feedas_mri_funnel_log_new(
            im::remix::QueryContext* q_ctx);

    int record_feedas_funnel_info(
            im::remix::QueryContext *q_ctx);

    int record_feedas_funnel_src_info(
            im::remix::QueryContext *q_ctx);

    int set_odin_tieba_profile_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //zhidao ziduan ru shitu
    int set_zhidao_info_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //dmp raw data ru shitu
    int set_raw_data_info_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //ei_query ru shitu
    int set_ei_query_info_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //translate ziduan tag ru shitu
    int set_translate_info_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //aiqiyi interest tag ru shitu
    int set_interest_tag_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //bes pc gif flag ru shitu
    int set_gif_flag_asplog(im::remix::QueryContext* q_ctx, advt_data_t& adv_data, b2log::ImAdResField& im_res_print);
    
    //nov chapter ru shitu
    int set_nov_chapter_info_asplog(im::remix::QueryContext *q_ctx, 
            advt_data_t& adv_data, b2log::ImAdResField& im_res_print);
    
    //posterior_info
    int set_posterior_floats_to_asp(im::remix::QueryContext* q_ctx, advt_data_t& adv_data, 
            b2log::ImAdResField& im_res_print);
 
    int set_new_interests_to_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_new_interests_num_to_asplog(im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_user_other_attribute_to_asplog(im::remix::QueryContext *q_ctx, 
            b2log::ImResField& im_res_print);
    
    int set_feed_xiangqing_info_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_wise_external_session_asplog( 
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_video_profile_info_to_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_uid_emb_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);
    int set_xiutan_to_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    int set_acg_credit_score_to_asplog(im::remix::QueryContext* q_ctx, b2log::ImResField& im_res_print);
    int set_acg_v2_credit_score_to_asplog(im::remix::QueryContext* q_ctx, b2log::ImResField& im_res_print);    

    int set_bes_time_info_asplog(im::remix::QueryContext * q_ctx, b2log::ImResField& im_res_print);

    void get_bidword_size_of_multiSources(
        im::remix::QueryContext* q_ctx,
        const conf::SrcConfig* src_config,
        uint32_t& cur_num_of_intent_query_bidword,
        uint32_t& cur_num_of_intent_title_bidword, 
        uint32_t& cur_num_of_bidword_from_goldengate);

    int set_ue_filt_info(ThreadData& td, b2log::ImResField& im_res_print);
   
    /**
     * 解析激励视频流量中百度阅读流量的相关字段,2018-12-18,add by hengleike
     * 设置视图日志目的：把相关字段设置进入视图日志中，用来后续模型进行使用
     */ 
    int set_reward_video_baiduyuedu_fields_into_asplog(
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    // 如果走了true view逻辑，则判断返回广告中是否有未真实曝光的广告返回
    int set_adv_not_true_view_filter(im::remix::QueryContext* q_ctx);

    // 判断是否是视频mt_id
    bool is_video_mtid(uint32_t mt_id);
    // 程序化创意基于竞胜能力的组合退场，组合物料胜出情况打印asp
    int set_program_idea_stage1_compete_info (
            im::remix::QueryContext *q_ctx, b2log::ImResField& im_res_print);

    //打印ocpc_bid和反馈系数
    im::remix::remix_ret_t ocpc_bid_and_coe_monitor(im::remix::QueryContext *q_ctx);
    
    //打印rrate
    im::remix::remix_ret_t response_rrate_monitor(im::remix::QueryContext *q_ctx);

    //shows重点指标监控
    im::remix::remix_ret_t shows_indicators_monitor(im::remix::QueryContext *q_ctx);

    //打印候选队列的指标notice日志
    void record_candidate_index_notice_log(im::remix::QueryContext *q_ctx);

    //判断refresh_state是否符合插入种草百家号文章的规则
    bool is_refresh_state_in_config(std::string refresh_state_list, std::string refresh_state);

    //判断广告匹配到的百家号文章的时效性
    bool is_nid_time_valid(bsl::string article_nid);
    
    // ue agile_card
    bool check_agile_feed_back_flag(im::remix::QueryContext *q_ctx, const advt_data_t& adv_data);
    void set_agile_bitmap(im::remix::QueryContext *q_ctx, 
            const advt_data_t& adv_data, 
            b2log::ImAdResField& im_ad_print,
            const uint32_t& agile_card_num_limit,
            const float& agile_card_random_prob); 

    int get_zc_adv_nid(im::remix::QueryContext *q_ctx, advt_data_t& adv_data);
    bsl::string get_global_bid_ratios_formatted(const feed::GlobalBidAdjustment::BidRatio& bid_ratio);
    // sonar
    int collect_sonar_info(im::remix::QueryContext* q_ctx);
    int collect_as_req_res(im::remix::QueryContext* q_ctx);
    int collect_proxy_req_res(im::remix::QueryContext* q_ctx);
    int collect_filter_info(im::remix::QueryContext* q_ctx);
    int collect_notice_log(im::remix::QueryContext* q_ctx);
    void set_redis_key_ttl(im::remix::QueryContext *q_ctx, uint32& key_ttl);
public:
    ResponseProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(ResponseProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(ResponseProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t register_conf();
    
    /*post_processing函数由remix在response返回给上游之后,调用
     * 可以在post_processing里做一些日志和监控的收集工作*/
    virtual im::remix::remix_ret_t post_processing(im::remix::Environment* env, 
            im::remix::QueryContext* ctx);

    // redis缓存更新
    int cache_info_update(im::remix::QueryContext *q_ctx);
    int cache_info_dedup(im::remix::QueryContext *q_ctx);
    int cache_info_truncate(im::remix::QueryContext *q_ctx);
    int cache_info_update_detail_page_title(im::remix::QueryContext *q_ctx);
    int cache_info_update_metainfo(im::remix::QueryContext *q_ctx);
    int dedup_filter_cache_info(im::remix::QueryContext *q_ctx);
    int dedup_qcache_info(im::remix::QueryContext *q_ctx);
    int merge_cache_info(im::remix::QueryContext *q_ctx);
    int filter_q_cache_info_update(im::remix::QueryContext *q_ctx);
    int generate_p_cache_pb(im::remix::QueryContext *q_ctx, redis::PredictorCacheRedisItem* redis_item);
    int write_back_to_predictor_cache_redis(im::remix::QueryContext *q_ctx);
    int clear_predictor_cache_useless_message_field(im::remix::QueryContext *q_ctx);

    // 记录返回的广告中是否包含视频
    int add_video_notice_log_response(im::remix::QueryContext* ctx);

    bool set_redis_write_keys(ThreadData &td, std::vector<double>& ratios);

    int nl_write_advs_to_redis_post(im::remix::QueryContext* q_ctx, uint64_t need_str_type);

private:
// =============请勿定义数据成员==========

};


} // namespace feedas
} // namespace feed
// test test
#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_RESPONSE_PROCESS_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
