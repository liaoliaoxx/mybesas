/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predict_schema_defines.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/25 23:52:18
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_DEFINES_H
#define  APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_DEFINES_H

namespace predictor_if {
class RequestData;
class ResponseData;
class ReqPairLevel;
}

namespace feed {

namespace predictor {
namespace api {
class RequestInnerData;
class ResponseData;
}
}

namespace feedas {
class im::remix::QueryContext;
class advt_data_t;
class NewSeparateModelConf;

namespace predict {

// 接口升级, query 和 pair层级区分形参
// typedef const char* (*query_schema_extractor)(im::remix::QueryContext*);
// typedef const char* (*pair_schema_extractor)(im::remix::QueryContext*, const advt_data_t*);

// 抽取query
const char* get_query(im::remix::QueryContext* q_ctx);

// 抽取baiduid
const char* get_baiduid(im::remix::QueryContext* q_ctx);

// 抽取ip
const char* get_ip(im::remix::QueryContext* q_ctx);

// 抽取ip
const char* get_ipv6(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取user_agent wise
const char* get_user_agent_wise(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取refer wise
const char* get_refer_wise(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取passport-id
const char* get_passport_id(im::remix::QueryContext* q_ctx);

// 抽取wpt
const char* get_wpt(im::remix::QueryContext* q_ctx);

// 抽取cuid
const char* get_cuid(im::remix::QueryContext* q_ctx);

// 抽取bes_data_src
const char* get_bes_data_src(im::remix::QueryContext* q_ctx);

// 抽取bes_deviceid_pv
const char* get_bes_deviceid_pv(im::remix::QueryContext* q_ctx);

// 抽取bes_deviceid_pv_group10
const char* get_bes_deviceid_pv_group10(im::remix::QueryContext* q_ctx);

// 抽取bes_deviceid_pv_group100
const char* get_bes_deviceid_pv_group100(im::remix::QueryContext* q_ctx);

// 抽取bes_cache_type
const char* get_cache_type(im::remix::QueryContext* q_ctx);

// 抽取媒体刷次
const char* get_media_pv(im::remix::QueryContext* q_ctx);

//bes session
const char* get_bes_userid_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_planid_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_unitid_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_ideaid_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_mtid_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_brand_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_subject_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_megtrade_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_cmatch_rank_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_tu_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_transtype_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
const char* get_bes_deviceidpv_timegap_clk_conv_profile_week(im::remix::QueryContext* q_ctx);
//hack_flowid
const char* get_hack_flowid(im::remix::QueryContext* q_ctx);

//bes deep session
const char* get_bes_subject_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_brand_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_userid_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_unitid_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_ideaid_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_feed_ori_mtid_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_transtype_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_cmatch_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_charge_name_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_app_sid_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_tu_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_media_category_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_wnettype_deep_session(im::remix::QueryContext* q_ctx);
const char* get_bes_ad_app_id_deep_session(im::remix::QueryContext* q_ctx);

const char* get_bes_tu_type(im::remix::QueryContext* q_ctx);

//bes hack brand
const char* get_hack_brand(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//bes_mtj_title_term_7day_profile    
const char* get_bes_mtj_title_term_7day_profile(im::remix::QueryContext* q_ctx);

//bes_interested_term
const char* get_clks_pattern_bes(im::remix::QueryContext* q_ctx);
const char* get_main_interest_2day_bes(im::remix::QueryContext* q_ctx);
const char* get_general_interest_2day_bes(im::remix::QueryContext* q_ctx);
const char* get_main_interest_7day_bes(im::remix::QueryContext* q_ctx);
const char* get_general_interest_7day_bes(im::remix::QueryContext* q_ctx);
const char* get_main_interest_14day_bes(im::remix::QueryContext* q_ctx);
const char* get_general_interest_14day_bes(im::remix::QueryContext* q_ctx);
const char* get_main_interest_30day_bes(im::remix::QueryContext* q_ctx);
const char* get_general_interest_30day_bes(im::remix::QueryContext* q_ctx);

const char* get_clks_pattern_mtj(im::remix::QueryContext* q_ctx);
const char* get_main_interest_2day_mtj(im::remix::QueryContext* q_ctx);
const char* get_general_interest_2day_mtj(im::remix::QueryContext* q_ctx);
const char* get_main_interest_7day_mtj(im::remix::QueryContext* q_ctx);
const char* get_general_interest_7day_mtj(im::remix::QueryContext* q_ctx);
const char* get_main_interest_14day_mtj(im::remix::QueryContext* q_ctx);
const char* get_general_interest_14day_mtj(im::remix::QueryContext* q_ctx);
const char* get_main_interest_30day_mtj(im::remix::QueryContext* q_ctx);
const char* get_general_interest_30day_mtj(im::remix::QueryContext* q_ctx);

//bes_trade_game_profile
const char* get_bes_game_query_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_title_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_gt_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_tag_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_mtj_title_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_entity_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_tieba_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_game_attention(im::remix::QueryContext* q_ctx);

// uid embed
const char* get_uid_embed(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_portrait_tag(im::remix::QueryContext* q_ctx);
int set_dnn_vector(im::remix::QueryContext* q_ctx,
        feed::predictor::api::RequestInnerData* request_data);
// haokan uid embed
int set_haokandnn_vector(im::remix::QueryContext* q_ctx,
        feed::predictor::api::RequestInnerData* request_data);
// 抽取wosid
const char* get_wosid(im::remix::QueryContext* q_ctx);

// 抽取tower_tag
const char* get_tower_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取wbwsid
const char* get_wbwsid(im::remix::QueryContext* q_ctx);

// 抽取wnettype
const char* get_wnettype(im::remix::QueryContext* q_ctx);

// 抽取screenwidth
const char* get_screenwidth(im::remix::QueryContext* q_ctx);

// 抽取screenheight
const char* get_screenheight(im::remix::QueryContext* q_ctx);

// 抽取page_no
const char* get_page_no(im::remix::QueryContext* q_ctx);

// 抽取gender_id
const char* get_gender_id(im::remix::QueryContext* q_ctx);

// 抽取age_id
const char* get_age_id(im::remix::QueryContext* q_ctx);

// 抽取new_age_id
const char* get_new_age_id(im::remix::QueryContext* q_ctx);

// 抽取long_term_query
const char* get_long_term_query(im::remix::QueryContext* q_ctx);

// 抽取wise_interest_list
const char* get_wise_interest_list(im::remix::QueryContext* q_ctx);

// 抽取gs_wise_multi_preq
const char* get_gs_wise_multi_preq(im::remix::QueryContext* q_ctx);

//抽取user_freshness
const char* get_user_freshness(im::remix::QueryContext* q_ctx);

//抽取1totle_profile
const char* get_total_profile(im::remix::QueryContext* q_ctx);

//抽取fid_profile
const char* get_fid_profile(im::remix::QueryContext* q_ctx);

//抽取category_profile
const char* get_category_profile(im::remix::QueryContext* q_ctx);

//抽取tag_profile
const char* get_tag_profile(im::remix::QueryContext* q_ctx);

//抽取site_profile
const char* get_site_profile(im::remix::QueryContext* q_ctx);

//抽取3ideaid_profile
const char* get_ideaid_profile(im::remix::QueryContext* q_ctx);

//抽取4mtid_profile
const char* get_mtid_profile(im::remix::QueryContext* q_ctx);

//抽取5cmatch_profile
const char* get_cmatch_profile(im::remix::QueryContext* q_ctx);

//抽取6rank_profile
const char* get_rank_profile(im::remix::QueryContext* q_ctx);

//抽取7cmatch_rank_profile
const char* get_cmatch_rank_profile(im::remix::QueryContext* q_ctx);

//抽取8title_profile
const char* get_title_profile(im::remix::QueryContext* q_ctx);

//抽取9word_profile
const char* get_word_profile(im::remix::QueryContext* q_ctx);

//抽取query_kaiwu_intent
const char* get_query_kaiwu_intent(im::remix::QueryContext* q_ctx);

//抽取behavior_source_kaiwu_intent
const char* get_behavior_source_kaiwu_intent(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取kaiwu_30day_wise_query
const char* get_kaiwu_30day_wise_query(im::remix::QueryContext* q_ctx);

//抽取1gs_feed_session_seq
const char* get_gs_feed_session_seq(im::remix::QueryContext* q_ctx);

//抽取2gs_feed_time_list
const char* get_gs_feed_time_list(im::remix::QueryContext* q_ctx);

//抽取3gs_feed_title_list
const char* get_gs_feed_title_list(im::remix::QueryContext* q_ctx);

//抽取4gs_feed_multi_preq
const char* get_gs_feed_multi_preq(im::remix::QueryContext* q_ctx);

//抽取5gs_feed_cat_his
const char* get_gs_feed_cat_his(im::remix::QueryContext* q_ctx);

//抽取6gs_feed_sub_cat_his
const char* get_gs_feed_sub_cat_his(im::remix::QueryContext* q_ctx);

//抽取7gs_feed_video_cat_his
const char* get_gs_feed_video_cat_his(im::remix::QueryContext* q_ctx);

//抽取8gs_feed_video_sub_cat_his
const char* get_gs_feed_video_sub_cat_his(im::remix::QueryContext* q_ctx);

//抽取9gs_feed_site_his
const char* get_gs_feed_site_his(im::remix::QueryContext* q_ctx);

//抽取10gs_feed_pos_hist
const char* get_gs_feed_pos_hist(im::remix::QueryContext* q_ctx);

//抽取11gs_feed_lda_ad
const char* get_gs_feed_lda_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//抽取12gs_feed_lda_as
const char* get_gs_feed_lda_as(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取gs_wise_session_seq
const char* get_gs_wise_session_seq(im::remix::QueryContext* q_ctx);

// 抽取gs_wise_term_list
const char* get_gs_wise_term_list(im::remix::QueryContext* q_ctx);

const char* get_ex_list(im::remix::QueryContext* q_ctx);

// 抽取day_hour
const char* get_day_hour(im::remix::QueryContext* q_ctx);
const char* get_minute(im::remix::QueryContext* q_ctx);

const char* get_bsq(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bucket_bsq(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_is_new_ideaid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sortq_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_transtype_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_paytype_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_roiq_cmatch_transtype_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_userid_cmatch_transtype_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取holiday
const char* get_holiday(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取cur_time
const char* get_cur_time(im::remix::QueryContext* q_ctx);

// 抽取time_list_wise
const char* get_time_list_wise(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取query_minning_strategy
const char* get_query_minning_strategy(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取query_tradeid
const char* get_query_tradeid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取预估的asq，经过log变形及分桶后作为特征
const char* get_dasq(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取预估的bsq，经过log变形及分桶后作为特征
const char* get_dbsq(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取预估的ctrq，经过log变形及分桶后作为特征
const char* get_dctrq(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取用户兴趣7天，30天，180天
const char* get_us_interest_180days_conv(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_us_interest_180days_clk(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_us_interest_30days_conv(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_us_interest_30days_clk(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_us_interest_7days_conv(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_us_interest_7days_clk(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// add us clk 14days 
const char* get_us_clk_14days(im::remix::QueryContext* q_ctx);

// add feed_ad_interest_tag
const char* get_feed_ad_interest_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// add global session
const char* get_cat_list(im::remix::QueryContext* q_ctx);
const char* get_cat_list7(im::remix::QueryContext* q_ctx);
const char* get_sub_cat_list(im::remix::QueryContext* q_ctx);
const char* get_sub_cat_list7(im::remix::QueryContext* q_ctx);
const char* get_tag_list(im::remix::QueryContext* q_ctx);
const char* get_tag_list7(im::remix::QueryContext* q_ctx);

// feedinterestq
int feedinterestq_interest(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);
int feedinterestq_parse_response(im::remix::QueryContext* q_ctx, 
        predictor_if::ResponseData* response_data);
bool feedinterestq_condition(im::remix::QueryContext* q_ctx);

// feedimageq
int fill_imageq_ad_independent_fea(
        im::remix::QueryContext* q_ctx,
        advt_data_t& adv_data,
        std::map<std::string, std::string>& fea_key_value);
int fill_imageq_img_related_fea(
        std::map<std::string, std::string>& fea_key_value,
        std::vector<std::string>& imageq_fea_vec,
        std::string& img_fea);
int feedimageq_info(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);
int feedimageq_extra_pair(im::remix::QueryContext* q_ctx,
        advt_data_t& adv,
        uint32_t& img_pos,
        predictor_if::RequestData* request_data);

// intentq抽取query
int intentq_get_query(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);

// intent trade
int intentxq_get_intent_type(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);

// intentq解析保存结果
int intentq_parse_response(im::remix::QueryContext*, predictor_if::ResponseData*);

// intent_xq
int intent_xq_parse_response(im::remix::QueryContext*, predictor_if::ResponseData*);

// simq抽取query
int simq_get_query(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);

// simq解析保存结果
int simq_parse_response(im::remix::QueryContext*, predictor_if::ResponseData*);

// 抽取charge name
const char* get_cn(im::remix::QueryContext* q_ctx);

// 抽取pid
const char* get_pid(im::remix::QueryContext* q_ctx);

// 抽取cid
const char* get_cid(im::remix::QueryContext* q_ctx);

// 抽取cmatch
const char* get_cmatch(im::remix::QueryContext* q_ctx);

// 抽取flow_type(实际为src_id，q监控用)
const char* get_flow_type(im::remix::QueryContext* q_ctx);

// 抽取query_trade(实际为bid_type，q监控用)
const char* get_query_trade(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// befor_minning_original_query
const char* get_befor_minning_original_query(im::remix::QueryContext* q_ctx);

// befor_minning_original_query_v2
const char* get_befor_minning_original_query_v2(im::remix::QueryContext* q_ctx);

// exmaq
const char* get_examq_rank(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//usq使用
const char* get_subject(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//usq使用
const char* get_qleft_cate(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//usq使用
const char* get_ori_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//usq使用
const char* get_ad_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//usq使用
const char* get_refresh_count_qt0(im::remix::QueryContext* q_ctx);

//usq使用
int get_qleft_log_bin(uint32_t orig_ctrq, float c, float v, float bin_size, 
        float upper_bound, uint32_t& qleft_cate);
int get_qleft_conf_bin(uint32_t orig_ctrq, const std::string& qleft_bounds, 
        const std::string& qleft_steps, uint32_t& qleft_cate);
int get_qleft_cate_v2(uint32_t orig_ctrq, uint32_t& qleft_cate);
const char* get_qleft_cate_v2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// labelmodel 使用
const char* get_orig_roiq_upstream(im::remix::QueryContext* q_ctx, const advt_data_t* adv);


const char* get_csid64(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_brand_top_common(im::remix::QueryContext* q_ctx);

const char* get_brand_up_common(im::remix::QueryContext* q_ctx);

const char* get_subject_top_common(im::remix::QueryContext* q_ctx);

const char* get_subject_up_common(im::remix::QueryContext* q_ctx);

const char* get_match_type_top_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_match_type_up_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_mt_id_top_common(im::remix::QueryContext* q_ctx);

const char* get_mt_id_up_common(im::remix::QueryContext* q_ctx);

const char* get_qleft_cate_top_common(im::remix::QueryContext* q_ctx);

const char* get_qleft_cate_up_common(im::remix::QueryContext* q_ctx);

const char* get_ssg_trade_top_common(im::remix::QueryContext* q_ctx);

const char* get_ssg_trade_up_common(im::remix::QueryContext* q_ctx);

const char* get_user_id_top_common(im::remix::QueryContext* q_ctx);

const char* get_user_id_up_common(im::remix::QueryContext* q_ctx);

const char* get_ori_title_top_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_ori_title_up_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_idea_id_top_common(im::remix::QueryContext* q_ctx);

const char* get_idea_id_up_common(im::remix::QueryContext* q_ctx);

const char* get_qleft_cate_v2_top_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_qleft_cate_v2_up_common(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_feed_ad_entity_tag_up_common(im::remix::QueryContext* q_ctx);

const char* get_feed_ad_entity_tag_top_common(im::remix::QueryContext* q_ctx);

// 抽取real_cmatch
const char* get_real_cmatch(im::remix::QueryContext* q_ctx);

// 抽取roiq_cmatch
const char* get_roiq_cmatch(im::remix::QueryContext* q_ctx);

// 抽取eshow_convq_cmatch
const char* get_eshow_convq_cmatch(im::remix::QueryContext* q_ctx);

// 抽取query_profile
const char* get_query_profile(im::remix::QueryContext* q_ctx);

// 抽取cookieid
const char* get_cookieid(im::remix::QueryContext* q_ctx);

// 抽取ui_url
const char* get_ui_url(im::remix::QueryContext* q_ctx);

// 抽取ua
const char* get_ua(im::remix::QueryContext* q_ctx);

// 抽取refer
const char* get_refer(im::remix::QueryContext* q_ctx);

// 抽取multi_preq
const char* get_multi_preq(im::remix::QueryContext* q_ctx);

// 抽取title
const char* get_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取userid
const char* get_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtype tag
const char* get_transtype_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取new transtype tag
const char* get_new_transtype_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_remainq_transtype_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtypeshop  tag
const char* get_transtype_shop_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtype shop jili  tag
const char* get_transtype_shop_jili_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtype flow tag
const char* get_transtype_flow_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtype tag
const char* get_level_transtype_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取transtypecoldtu  tag
const char* get_transtype_coldtu_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取deep_level_transtype tag
const char* get_deep_level_transtype_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取详情页中新闻类别
const char* get_news_sub_category(im::remix::QueryContext* q_ctx);
const char* get_content_title(im::remix::QueryContext* q_ctx);
const char* get_news_category(im::remix::QueryContext* q_ctx);

// 抽取planid
const char* get_planid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid
const char* get_ideaid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取url_from_json
const char* get_url_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取videoid_from_json
const char* get_videoid_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取item_url_from_json
const char* get_item_url_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取video_url_from_json
const char* get_video_url_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);


// 抽取系统id类型与客户归因id类型匹配情况
const char* get_media_idtype_info(im::remix::QueryContext* q_ctx);
const char* get_ad_idtype_num(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_media_valid_idtype_info(im::remix::QueryContext* q_ctx);
const char* get_all_idtype_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ad_media_matched_idtype_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ad_media_matched_valid_idtype_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ad_media_matched_idtype_num(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// bes shop
const char* get_bes_shop_bundle_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_market_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_base_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_download_num(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_comment_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_comment_count(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_dev_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_app_size(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_shop_is_sale(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_tu_for_pair(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_appsid_for_pair(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_video_s_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_video_m_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_video_l_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_title_s_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_m_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_l_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_vid_brightness(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_gender(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_age(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_format(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_price_advantage(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_sell_point(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_introduction_method(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_ending(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_vid_marketing(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取adappid_from_json_apkname
const char* get_adappid_from_json_apkname(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取bes_ctrq_split_tower_tag
const char* get_bes_ctrq_split_tower_tag(im::remix::QueryContext* q_ctx);

// 抽取 iad_applist
const char* get_iad_applist_appid(im::remix::QueryContext* q_ctx);

// 抽取 iad_applist is in
const char* get_iad_applist_appid_isin(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取 gt_applist is in
const char* get_gt_applist_isin(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取tradeid
const char* get_tradeid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取unitid
const char* get_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取avg_jaccard_score
const char* get_avg_jaccard_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取max_jaccard_score
const char* get_max_jaccard_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取max_simq_score
const char* get_max_simq_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取avg_simq_score
const char* get_avg_simq_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time
const char* get_ideaid_created_time(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的天数diff
const char* get_ideaid_created_time_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的天数diff的log转换
const char* get_ideaid_created_time_log_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的小时数diff
const char* get_ideaid_created_time_hour_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的小时数diff的log转换
const char* get_ideaid_created_time_hour_log_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的天数diff
const char* get_ideaid_created_time_day_cut_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ideaid_created_time与当前时间的小时数diff
const char* get_ideaid_created_time_hour_cut_diff(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_realtime_total_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_ideaid_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_mtid_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_cmatch_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_rank_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_cmatch_rank_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_word_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade1_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade2_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade3_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_brand_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_title_term_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_negative_title_term(im::remix::QueryContext* q_ctx);

const char* get_realtime_new_trade1_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_new_trade2_status(im::remix::QueryContext* q_ctx);

const char* get_realtime_total_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_ideaid_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_mtid_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_cmatch_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_rank_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_cmatch_rank_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_word_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade1_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade2_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade3_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_brand_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_title_term_status_xq(im::remix::QueryContext* q_ctx);

const char* get_realtime_negative_title_term_xq(im::remix::QueryContext* q_ctx);

const char* get_video_rt_total(im::remix::QueryContext* q_ctx);

const char* get_video_rt_cmatch(im::remix::QueryContext* q_ctx);

const char* get_video_rt_rank(im::remix::QueryContext* q_ctx);

const char* get_video_rt_ideaid(im::remix::QueryContext* q_ctx);

const char* get_video_rt_mtid(im::remix::QueryContext* q_ctx);

const char* get_video_rt_brand(im::remix::QueryContext* q_ctx);

const char* get_video_rt_word(im::remix::QueryContext* q_ctx);

const char* get_video_rt_trade2(im::remix::QueryContext* q_ctx);

const char* get_video_rt_trade3(im::remix::QueryContext* q_ctx);

const char* get_mtid_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_cmatch_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_atid_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_brand_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_transtype_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_mining_type_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_wnettype_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_title_term_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_userid_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_unitid_cvt_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_total_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_cmatch_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_csid_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_videoid_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_host2_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_host3_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_userid_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_atid_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_program_adv_flag_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_trans_type_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_feed_virtual_mt_ids_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_feed_ad_entity_tag_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_at_flag_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_adv_nst_info_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_company_show_clk_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_csid_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_videoid_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_company_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_at_flag_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_feed_ad_entity_tag_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_program_adv_flag_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_atid_clk_cvt_profile_oneweek(im::remix::QueryContext* q_ctx);

const char* get_mtid_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_cmatch_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_rank_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_title_term_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_word_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_atid_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_brand_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_trade2_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_transtype_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_wnettype_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_mining_type_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_total_cvt_profile(im::remix::QueryContext* q_ctx);

const char* get_realtime_cmatch_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_mtid_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_word_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_userid_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_brand_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_unitid_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade1_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_trade2_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_adv_nst_info_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_title_term_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_wnettype_eplay(im::remix::QueryContext* q_ctx);

const char* get_realtime_program_adv_flag_eplay(im::remix::QueryContext* q_ctx);

const char* get_brand_duration_profile_onemonth(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_cmatch_duration_profile_onemonth(im::remix::QueryContext* q_ctx);

const char* get_userid_duration_profile_onemonth(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_company_duration_profile_onemonth(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_play_time_list(im::remix::QueryContext* q_ctx);

const char* get_play_ratio_list(im::remix::QueryContext* q_ctx);

const char* get_expose_tonow_list(im::remix::QueryContext* q_ctx);

const char* get_time_tonow_list(im::remix::QueryContext* q_ctx);

const char* get_nums_tonow_list(im::remix::QueryContext* q_ctx);

const char* get_full_stat_list(im::remix::QueryContext* q_ctx);

const char* get_clk_userid_list(im::remix::QueryContext* q_ctx);

//splay_profile
const char* get_splay_mt_id_profile_8hour(im::remix::QueryContext* q_ctx);

const char* get_splay_total_profile_8hour(im::remix::QueryContext* q_ctx);

const char* get_splay_trade2_profile_8hour(im::remix::QueryContext* q_ctx);

const char* get_splay_bucket_nums(im::remix::QueryContext* q_ctx);

const char* get_trade2_playtime_list(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_brand_playtime_list(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// halfyear cvt
const char* get_total_cvt_profile_halfyear(im::remix::QueryContext* q_ctx);

const char* get_brand_cvt_profile_halfyear(im::remix::QueryContext* q_ctx);

const char* get_transtype_cvt_profile_halfyear(im::remix::QueryContext* q_ctx);

// rfm weight
const char* get_video_cate_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_video_subcate_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_video_tag_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_news_cate_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_news_subcate_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_news_tag_behw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//get car house fea
const char* get_car_level_id(im::remix::QueryContext* q_ctx);

const char* get_house_level_code(im::remix::QueryContext* q_ctx);

const char* get_house_level_rank(im::remix::QueryContext* q_ctx);

// 抽取idsg和video thread title 相关字段
const char* get_idsg_fans_kol(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_idsg_active_applist(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_idsg_fans_kol_related_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_idsg_active_applist_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_gs_feed_video_title_list(im::remix::QueryContext* q_ctx);

const char* get_gs_feed_video_new_catergory(im::remix::QueryContext* q_ctx);

const char* get_gs_feed_video_new_sub_catergory(im::remix::QueryContext* q_ctx);

const char* get_dt_agepoint(im::remix::QueryContext* q_ctx);

const char* get_dt_constellation(im::remix::QueryContext* q_ctx);

const char* get_dt_stage(im::remix::QueryContext* q_ctx);

const char* get_dt_assert(im::remix::QueryContext* q_ctx);

const char* get_dt_trade(im::remix::QueryContext* q_ctx);

const char* get_dt_educational_level(im::remix::QueryContext* q_ctx);

const char* get_dt_job(im::remix::QueryContext* q_ctx);

const char* get_dt_applist(im::remix::QueryContext* q_ctx);

const char* get_dt_applist_new(im::remix::QueryContext* q_ctx);

const char* get_dt_income(im::remix::QueryContext* q_ctx);

const char* get_dt_consumption(im::remix::QueryContext* q_ctx);

const char* get_dt_deviceinfo(im::remix::QueryContext* q_ctx);

const char* get_feed_csid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// liveroom
const char* get_liveroom(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//videoq mmdict
const char* get_clk_mmdict(im::remix::QueryContext* q_ctx);

const char* get_eplay_mmdict(im::remix::QueryContext* q_ctx);

const char* get_video_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_title_mmdict(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取wordid
const char* get_wordid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取bidword
const char* get_bidword(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取desc
const char* get_desc(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取desc2
const char* get_desc2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取intent
const char* get_intent(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取feed_ad_flag
const char* get_feed_ad_flag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取match_type
const char* get_match_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取word_type
const char* get_word_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取word
const char* get_word(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取word branch
const char* get_word_branch(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取mt_id
const char* get_mt_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取mt_type
const char* get_mt_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取mt_action_type
const char* get_action_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取原始mt_id
const char* get_ori_mtid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// proq
int proq_info(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);
int proq_extra_pair(im::remix::QueryContext* q_ctx,
        advt_data_t& adv,
        predictor_if::RequestData* request_data);

//brand
const char* get_brand(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
//user lda feature
const char* get_user_lda_ad(im::remix::QueryContext* q_ctx);
const char* get_user_lda_news(im::remix::QueryContext* q_ctx);
// req print
const char* get_uid(im::remix::QueryContext* q_ctx);
const char* get_wbwsver(im::remix::QueryContext* q_ctx);
const char* get_speed(im::remix::QueryContext* q_ctx);
const char* get_wadptid(im::remix::QueryContext* q_ctx);
const char* get_phone_num(im::remix::QueryContext* q_ctx);
const char* get_wosver(im::remix::QueryContext* q_ctx);
const char* get_coordinate(im::remix::QueryContext* q_ctx);
const char* get_os_version(im::remix::QueryContext* q_ctx);

// refresh
const char* get_refresh_state(im::remix::QueryContext* q_ctx);
const char* get_refresh_count(im::remix::QueryContext* q_ctx);
const char* get_asq_shallow_rank(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_adv_position_change_reason(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_asq_shallow_refresh_state(im::remix::QueryContext* q_ctx);
const char* get_asq_shallow_refresh_count(im::remix::QueryContext* q_ctx);

const char* get_session_refresh(im::remix::QueryContext* q_ctx);
const char* get_ad_session(im::remix::QueryContext* q_ctx);
const char* get_last_refresh2now(im::remix::QueryContext* q_ctx);
const char* get_session_start2now(im::remix::QueryContext* q_ctx);
const char* get_is_immersive_play(im::remix::QueryContext* q_ctx);

// video context status
const char* get_nid_qibo(im::remix::QueryContext* q_ctx);
const char* get_progress_all_pos_list(im::remix::QueryContext* q_ctx);
const char* get_progress_max_pos_list(im::remix::QueryContext* q_ctx);
const char* get_play_ratio_all_pos_list(im::remix::QueryContext* q_ctx);
const char* get_play_ratio_max_pos_list(im::remix::QueryContext* q_ctx);
const char* get_liked_pos_list(im::remix::QueryContext* q_ctx);
const char* get_finished_pos_dur_list(im::remix::QueryContext* q_ctx);
const char* get_replay_pos_dur_list(im::remix::QueryContext* q_ctx);

// 抽取req_ad_num
const char* get_req_ad_num(im::remix::QueryContext* q_ctx);

// 抽取trade1
const char* get_trade1(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取trade2
const char* get_trade2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取ssg_trade
const char* get_ssg_trade(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// meg_trade
const char* get_meg_trade(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// baidulite
const char* get_baidulite(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取 site trade
const char* get_site_trade(im::remix::QueryContext* q_ctx);

// 标记 cmatch 流量类型
const char* get_flow_id(im::remix::QueryContext* q_ctx);

// 获取图片tag
const char* get_img_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 获取图片类别
const char* get_img_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 获取 com_idea_id
const char* get_com_idea_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//extract dev_info
const char* get_dev_sale_price(im::remix::QueryContext* q_ctx);
const char* get_dev_cur_price(im::remix::QueryContext* q_ctx);
const char* get_dev_month_gap(im::remix::QueryContext* q_ctx);

//extract dev_clk_conv_entity
const char* get_dev_entity_clk_1m_profile(im::remix::QueryContext* q_ctx);
const char* get_dev_entity_cv_1m_profile(im::remix::QueryContext* q_ctx);
const char* get_dev_entity_clk_1m_cate_profile(im::remix::QueryContext* q_ctx);
const char* get_dev_entity_cv_1m_cate_profile(im::remix::QueryContext* q_ctx);



// 抽取 media_id
const char* get_media_id(im::remix::QueryContext* q_ctx);

// 抽取 media_category
const char* get_media_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 标记客户层级
const char* get_user_level(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 标记 京东、苏宁userid类型
const char* get_store_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 单元的总体ocpc表现
const char* get_coec_unitid_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// transtype-trade2-cmatch级别的coec特征
const char* get_coec_transtype_trade2_cmatch_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取 kaiwu_sdk 版本
const char* get_kaiwu_sdk_version(im::remix::QueryContext* q_ctx);

// 抽取 new_ttp
const char* get_new_ttp(im::remix::QueryContext* q_ctx);

// 抽取 app_trade1
const char* get_app_trade1(im::remix::QueryContext* q_ctx);

// 抽取 app_trade2
const char* get_app_trade2(im::remix::QueryContext* q_ctx);

//抽取bes_total_profile
const char* get_bes_total_profile(im::remix::QueryContext* q_ctx);

//抽取bes_ideaid_profile
const char* get_bes_ideaid_profile(im::remix::QueryContext* q_ctx);

//抽取bes_cmatch_profile
const char* get_bes_cmatch_profile(im::remix::QueryContext* q_ctx);

//抽取bes_tu_profile
const char* get_bes_tu_profile(im::remix::QueryContext* q_ctx);

//抽取bes_title_profile
const char* get_bes_title_profile(im::remix::QueryContext* q_ctx);

//抽取bes_mt_profile
const char* get_bes_mt_profile(im::remix::QueryContext* q_ctx);

// extract besctrq_cache_stat_truncate
const char* get_besctrq_cache_stat_truncate(im::remix::QueryContext* q_ctx);

//extract ocr
const char* get_image_entity(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_image_category_2rd(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_image_category_3rd(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocr_filter_text(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocr_raw_text(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//extract wz
const char* get_bes_userid_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_sub_userid_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_is_userid_wz(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_appsid_is_wz_v1(im::remix::QueryContext* q_ctx);
const char* get_appsid_sub_media_type_v1(im::remix::QueryContext* q_ctx);
const char* get_appsid_media_type_v1(im::remix::QueryContext* q_ctx);


//extract newtrade
const char* get_new_trade_point(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_new_trade_entity(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_is_new_trade(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_appsid_matrix(im::remix::QueryContext* q_ctx);
const char* get_appsid_trade_1st(im::remix::QueryContext* q_ctx);
const char* get_appsid_trade_2nd(im::remix::QueryContext* q_ctx);


//extract k_entity
const char* get_k_entity(im::remix::QueryContext* q_ctx);
const char* get_k_root_cate(im::remix::QueryContext* q_ctx);
const char* get_k_leaf_cate(im::remix::QueryContext* q_ctx);

//extract huawei_kw
const char* get_huawei_kw(im::remix::QueryContext* q_ctx);
const char* get_apk_name_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//extract address_level
const char* get_address_level(im::remix::QueryContext* q_ctx);

//extract operator
const char* get_operator(im::remix::QueryContext* q_ctx);

//抽取bes_media_id_profile
const char* get_bes_media_id_profile(im::remix::QueryContext* q_ctx);

//抽取bes_media_category_profile
const char* get_bes_media_category_profile(im::remix::QueryContext* q_ctx);

//抽取bes_cn_profile
const char* get_bes_cn_profile(im::remix::QueryContext* q_ctx);

// bes is in feature
const char* get_bes_cur_cn_profile_clk(im::remix::QueryContext* q_ctx);
const char* get_bes_cur_media_category_profile_clk(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_cur_tu_profile_clk_list(im::remix::QueryContext* q_ctx);
const char* get_bes_cur_media_id_profile_clk_list(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cur_app_isactive3(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cur_app_activedays3(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cur_app_activedays90(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// cur_bes_profile
const char* get_cur_bes_cn_profile(im::remix::QueryContext* q_ctx);
const char* get_cur_bes_tu_profile(im::remix::QueryContext* q_ctx);
const char* get_cur_bes_media_id_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cur_bes_ideaid_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// bes rtprofile
const char* get_bes_realtime_expand_info_cmatch(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_expand_info_tu(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_expand_info_appsid(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_expand_info_userid(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_expand_info_ideaid(im::remix::QueryContext* q_ctx);

// bes tu-ad profile
const char* get_tu_userid_8h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_userid_4h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_userid_2h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_userid_1h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_tu_unitid_8h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_unitid_4h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_unitid_2h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tu_unitid_1h_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// bes conv profile feature
const char* get_bes_conv_profile_cmatch_cvr(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_tu_cvr(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_userid_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_unitid_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_planid_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_transtype_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_gt_snd_level_interest_cvr(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_gt_trd_level_interest_cvr(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_cmatch(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_tu(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_planid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_transtype(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_conv_profile_gt_snd_level_interest(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_gt_trd_level_interest(im::remix::QueryContext* q_ctx);
const char* get_bes_conv_profile_ad_cvr(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// get fake transtype
const char* get_fake_transtype(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// add bes tu tag
const char* get_tu_trade(im::remix::QueryContext* q_ctx);
const char* get_tu_app_name(im::remix::QueryContext* q_ctx);
const char* get_tu_ud_trade(im::remix::QueryContext* q_ctx);
const char* get_tu_scene_tag1(im::remix::QueryContext* q_ctx);
const char* get_tu_scene_tag2(im::remix::QueryContext* q_ctx);
const char* get_tu_scene_tag3(im::remix::QueryContext* q_ctx);
const char* get_tu_scene_tag4(im::remix::QueryContext* q_ctx);
 
// get bes level
const char* get_bes_level(im::remix::QueryContext* q_ctx); 

// 由于上面的get_bes_level对bes_level做了最小值限制，导致在离线有diff，因此增加一个原始的bse_level，只对配置了ori_bes_level的q生效，观星key仍为bes_level
const char* get_ori_bes_level(im::remix::QueryContext* q_ctx); 

//抽取bes_bidword_profile
const char* get_bes_bidword_profile(im::remix::QueryContext* q_ctx);

// 抽取 bes流量上的品牌信息
const char* get_bes_brand(im::remix::QueryContext* q_ctx);

// 抽取 bes流量上的品牌信息 and format
const char* get_bes_brand_format(im::remix::QueryContext* q_ctx);

// 抽取bes流量上的广告位id
const char* get_tu(im::remix::QueryContext* q_ctx);

// 抽取bes流量上的app_sid
const char* get_app_sid(im::remix::QueryContext* q_ctx);

// 抽取bes流量上的sdkv
const char* get_bes_sdkv(im::remix::QueryContext* q_ctx);

// 抽取feed_interest_info
const char* get_feed_interest_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取upin_interest_info
const char* get_upin_interest_info(im::remix::QueryContext* q_ctx);

// 抽取shoubai_longitude
const char* get_shoubai_longitude(im::remix::QueryContext* q_ctx);

// 抽取shoubai_latitude
const char* get_shoubai_latitude(im::remix::QueryContext* q_ctx);

const char* get_triggered_query(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_triggered_strategy(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取coordinate_type
const char* get_coordinate_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取unsigned_poi_name
const char* get_unsigned_poi_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取视频首桢签名：video_sign
const char* get_video_sign(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//ocpc_bid
const char* get_ocpc_bid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//winfoid
const char* get_winfoid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// style
const char* get_style_template_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_style_legal_plugin(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_style_slot_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_style_plugin_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_style_plugin_param(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_style_legal_param(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// long status profile
const char* get_long_total_status(im::remix::QueryContext* q_ctx);
const char* get_long_ideaid_status(im::remix::QueryContext* q_ctx);
const char* get_long_mtid_status(im::remix::QueryContext* q_ctx);
const char* get_long_cmatch_status(im::remix::QueryContext* q_ctx);
const char* get_long_rank_status(im::remix::QueryContext* q_ctx);
const char* get_long_cmatch_rank_status(im::remix::QueryContext* q_ctx);
const char* get_long_word_status(im::remix::QueryContext* q_ctx);
const char* get_long_trade1_status(im::remix::QueryContext* q_ctx);
const char* get_long_trade2_status(im::remix::QueryContext* q_ctx);
const char* get_long_trade3_status(im::remix::QueryContext* q_ctx);
const char* get_long_brand_status(im::remix::QueryContext* q_ctx);
const char* get_long_title_term_status(im::remix::QueryContext* q_ctx);
const char* get_long_new_trade1_status(im::remix::QueryContext* q_ctx);
const char* get_long_new_trade2_status(im::remix::QueryContext* q_ctx);

// tieba
const char* get_union_title_forum_id(im::remix::QueryContext* q_ctx);
const char* get_union_title_forum_name(im::remix::QueryContext* q_ctx);
const char* get_union_title_page_name(im::remix::QueryContext* q_ctx);
const char* get_union_title_thread_title(im::remix::QueryContext* q_ctx);
const char* get_union_title_forum_dir(im::remix::QueryContext* q_ctx);
const char* get_union_title_forum_second_dir(im::remix::QueryContext* q_ctx);

// cookie profile
const char* get_co_sclk_w(im::remix::QueryContext* q_ctx);
const char* get_co_qry_sclk_w(im::remix::QueryContext* q_ctx);
const char* get_passp_sclk_w(im::remix::QueryContext* q_ctx);
const char* get_passp_sclk_p(im::remix::QueryContext* q_ctx);
const char* get_passp_qry_sclk_w(im::remix::QueryContext* q_ctx);
const char* get_passp_qry_sclk_p(im::remix::QueryContext* q_ctx);

// fcr session
const char* get_time_list(im::remix::QueryContext* q_ctx);
const char* get_session_seq(im::remix::QueryContext* q_ctx);
// 抽取term_list
const char* get_term_list(im::remix::QueryContext* q_ctx);

// -
const char* get_top_freq_ip(im::remix::QueryContext* q_ctx);
const char* get_top_freq_query(im::remix::QueryContext* q_ctx);

// 
const char* get_as_url(im::remix::QueryContext* q_ctx);
const char* get_ad_url(im::remix::QueryContext* q_ctx);

const char* get_title_hilight(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_desc_hilight(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_zh_phone_num(im::remix::QueryContext* q_ctx);
const char* get_wmatch(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// feedroiq
const char* get_ocpc_lab_status(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_plus_strategy_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mining_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// 抽取deep_trans_type
const char* get_deep_trans_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_deep_trade_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_trans_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_predict_trans_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_predict_dxd_trans_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_trans_form(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_trans_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_trans_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_level(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_keyword1(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_keyword2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_download_number(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_recommendation(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_comments(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_num_of_comments(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_package_size(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_lp_age_class(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pkg(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_entity_id_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_unitid_query_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unitid_secondary_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unitid_attention_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unitid_video_sub_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unitid_short_attentions(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//pricedist_sdk_profile
const char* get_pricedist_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sdk_total_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_cmatch_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_trade_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_brand_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_apppkg_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_gamename_profile(im::remix::QueryContext* q_ctx);
const char* get_sdk_gametag_profile(im::remix::QueryContext* q_ctx);

//epvq 
const char* get_kaiwu_education_profile(im::remix::QueryContext* q_ctx);
const char* get_weekday(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//clkq
const char* get_target_url(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_target_url_raw(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// huichuan
const char* get_original_query(im::remix::QueryContext* q_ctx);
const char* get_personal_query(im::remix::QueryContext* q_ctx);

//ums feature
const char* get_feed_attention_statics(im::remix::QueryContext* q_ctx);
const char* get_feed_news_category(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_attentions(im::remix::QueryContext* q_ctx);
const char* get_feed_news_sub_category(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_recent_click(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_dislike_attention(im::remix::QueryContext* q_ctx);
const char* get_feed_primary_category(im::remix::QueryContext* q_ctx);
const char* get_feed_secondary_category(im::remix::QueryContext* q_ctx);
const char* get_feed_news_style_super(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_dislike(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_video(im::remix::QueryContext* q_ctx);
const char* get_feed_video_category(im::remix::QueryContext* q_ctx);
const char* get_feed_video_sub_category(im::remix::QueryContext* q_ctx);

//new ums feature
const char* get_feed_attention_statics_new(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_attentions_new(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_recent_click_new(im::remix::QueryContext* q_ctx);
const char* get_feed_attention_short_dislike_attention_new(im::remix::QueryContext* q_ctx);
const char* get_feed_primary_category_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_secondary_category_new(im::remix::QueryContext* q_ctx);
const char* get_feed_news_style_super_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_attention_video_new(im::remix::QueryContext* q_ctx);
const char* get_feed_video_category_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_video_sub_category_new(im::remix::QueryContext* q_ctx);
// video flow device fea
const char* get_video_vid(im::remix::QueryContext* q_ctx);
const char* get_video_time_length(im::remix::QueryContext* q_ctx);
const char* get_read_vid_list(im::remix::QueryContext* q_ctx);
const char* get_mobile_model(im::remix::QueryContext* q_ctx);
const char* get_client_version(im::remix::QueryContext* q_ctx);
// eplayq
const char* get_adv_videoid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_adv_duration(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
// 上面的get_adv_duration做了处理，不是原始的duration，使用duration_from_bs也发现存在不一致，因此从json获取原始duration(duration_from_json)，观星key仍为duration
const char* get_duration_from_json(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_attention_short_recent_click_video2(im::remix::QueryContext* q_ctx);
const char* get_video_reads(im::remix::QueryContext* q_ctx);
const char* get_use_duration(im::remix::QueryContext* q_ctx);
// 获取是否存在na_url
const char* get_has_deeplink(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
// fix asq一致性问题 抽取ns_refer ns_user_agent new_cur_time
const char* get_ns_refer(im::remix::QueryContext* q_ctx);
const char* get_ns_user_agent(im::remix::QueryContext* q_ctx);
const char* get_new_cur_time(im::remix::QueryContext* q_ctx);

// pass three parameter to feedbesroiq by hengleike
// 激励视频广告给观星传递参数V2,add by hengleike
const char* get_bes_dev_md5(im::remix::QueryContext* q_ctx);
const char* get_adclass(im::remix::QueryContext* q_ctx);
const char* get_screen_direction(im::remix::QueryContext* q_ctx);

// 激励视频广告给观星传递参数V2，add by hengleike , 2019-01-14
const char* get_reward_video_poster_url(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_poster_csid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_poster_layout(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_layout(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_comments(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_downloads(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_file_size(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_reward_video_duration(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
// 激励视频广告给观星传递参数V3，add by hengleike , 2019-03-14
const char* get_reward_video_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);


// 视频广告视图增加字段
const char* get_feed_virtual_mt_ids(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// author_id
const char* get_author_id(im::remix::QueryContext* q_ctx);

// videofeedasq fix education
const char* get_education_str(im::remix::QueryContext* q_ctx);

// 抽取richq_rl
const char* get_richq_rl_trade1_clk_0(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_1(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_2(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_3(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_4(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_5(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_6(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_7(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_8(im::remix::QueryContext* q_ctx);
const char* get_richq_rl_trade1_clk_9(im::remix::QueryContext* q_ctx);

// 抽取小程序字段
const char* get_sp_content_page_id(im::remix::QueryContext* q_ctx);
const char* get_sp_content_url(im::remix::QueryContext* q_ctx);
const char* get_sp_content_wd_title(im::remix::QueryContext* q_ctx);
const char* get_sp_content_keywords(im::remix::QueryContext* q_ctx);
const char* get_mini_program_scene(im::remix::QueryContext* q_ctx);

//抽取贴吧上下文字段
const char* get_tieba_context_tid(im::remix::QueryContext* q_ctx);
const char* get_tieba_context_fname(im::remix::QueryContext* q_ctx);
const char* get_tieba_context_title(im::remix::QueryContext* q_ctx);
const char* get_tieba_context_desc(im::remix::QueryContext* q_ctx);
const char* get_tieba_context_author(im::remix::QueryContext* q_ctx);
const char* get_tieba_context_video(im::remix::QueryContext* q_ctx);

// place_id channel_id
const char* get_place_id(im::remix::QueryContext* q_ctx);
const char* get_channel_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// trade1_clk_seq
const char* get_trade1_clk_seq(im::remix::QueryContext* q_ctx);

// trade2_clk_seq
const char* get_trade2_clk_seq(im::remix::QueryContext* q_ctx);

// brand_clk_seq
const char* get_brand_clk_seq(im::remix::QueryContext* q_ctx);

// word_clk_seq
const char* get_word_clk_seq(im::remix::QueryContext* q_ctx);

// context news original features 
const char* get_feed_upload_news_id(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_category(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_category_2(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_clk(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_refresh_count(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_tag(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_clk_ts(im::remix::QueryContext* q_ctx);
const char* get_feed_upload_src(im::remix::QueryContext* q_ctx);

const char* get_news_show_clk(im::remix::QueryContext* q_ctx);
const char* get_news_type_show_clk(im::remix::QueryContext* q_ctx);
const char* get_news_cate_show_clk(im::remix::QueryContext* q_ctx);
const char* get_news_subcate_show_clk(im::remix::QueryContext* q_ctx);

const char* get_async_news_show_clk(im::remix::QueryContext* q_ctx);
const char* get_async_news_type_show_clk(im::remix::QueryContext* q_ctx);
const char* get_async_news_cate_show_clk(im::remix::QueryContext* q_ctx);
const char* get_async_news_subcate_show_clk(im::remix::QueryContext* q_ctx);

const char* get_news_type_clked(im::remix::QueryContext* q_ctx);
const char* get_news_cate_clked(im::remix::QueryContext* q_ctx);
const char* get_news_subcate_clked(im::remix::QueryContext* q_ctx);

const char* get_async_news_type_clked(im::remix::QueryContext* q_ctx);
const char* get_async_news_cate_clked(im::remix::QueryContext* q_ctx);
const char* get_async_news_subcate_clked(im::remix::QueryContext* q_ctx);

const char* get_is_feed_async(im::remix::QueryContext* q_ctx);
const char* get_last_refresh_interval(im::remix::QueryContext* q_ctx);
const char* get_last_refresh_interval_cate(im::remix::QueryContext* q_ctx);

const char* get_bid_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_pay_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_pricing_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_lp_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_lp_query_profile(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocpc_lp_query_profile2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_target_url_sign(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_session_id(im::remix::QueryContext* q_ctx);

// iad applist
const char* get_iad_applist(im::remix::QueryContext* q_ctx);

// device
const char* get_is_power_saving(im::remix::QueryContext* q_ctx);
const char* get_cur_power(im::remix::QueryContext* q_ctx);
const char* get_is_power_charging(im::remix::QueryContext* q_ctx);
const char* get_is_link_earphone(im::remix::QueryContext* q_ctx);
const char* get_is_music_playing(im::remix::QueryContext* q_ctx);
const char* get_is_night_mode(im::remix::QueryContext* q_ctx);

// scroll
const char* get_tot_scroll_num(im::remix::QueryContext* q_ctx);
const char* get_scroll_avg_v(im::remix::QueryContext* q_ctx);
const char* get_scroll_max_v(im::remix::QueryContext* q_ctx);
const char* get_scroll_min_v(im::remix::QueryContext* q_ctx);
const char* get_scroll_avg_gap(im::remix::QueryContext* q_ctx);
const char* get_scroll_max_gap(im::remix::QueryContext* q_ctx);
const char* get_scroll_min_gap(im::remix::QueryContext* q_ctx);
const char* get_scroll_down_num(im::remix::QueryContext* q_ctx);
const char* get_scroll_up_num(im::remix::QueryContext* q_ctx);

// user feed info
const char* get_feed_eshow_level(im::remix::QueryContext* q_ctx);
const char* get_feed_charge_level(im::remix::QueryContext* q_ctx);
const char* get_fau(im::remix::QueryContext* q_ctx);
const char* get_is_new_user(im::remix::QueryContext* q_ctx);
const char* get_feed_ctr_last_pv(im::remix::QueryContext* q_ctx);
const char* get_feed_browsing_time_last_pv(im::remix::QueryContext* q_ctx);

// ad position info
const char* get_rank(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_position_step(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_scvrq_coec_ctr_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_cvr_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_ctcvr_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_show_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_clk_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_conv_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_scvrq_coec_ctr_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_cvr_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_ctcvr_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_show_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_clk_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_scvrq_coec_conv_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// iqiyi user tag
const char* get_iqiyi_user_tag1(im::remix::QueryContext* q_ctx);
const char* get_iqiyi_user_tag2(im::remix::QueryContext* q_ctx);
const char* get_iqiyi_user_tag3(im::remix::QueryContext* q_ctx);
const char* get_iqiyi_user_tag4(im::remix::QueryContext* q_ctx);

const char* get_pa_nid(im::remix::QueryContext* q_ctx);
const char* get_long_term_fea_browse(im::remix::QueryContext* q_ctx);
const char* get_long_term_fea_ad(im::remix::QueryContext* q_ctx);
const char* get_long_term_fea_search(im::remix::QueryContext* q_ctx);

const char* get_user_intention_query_list(im::remix::QueryContext* q_ctx);
const char* get_user_intention_ad_list(im::remix::QueryContext* q_ctx);

//novel scene fea
const char* get_ns_gid(im::remix::QueryContext* q_ctx);
const char* get_ns_penname(im::remix::QueryContext* q_ctx);
const char* get_ns_site(im::remix::QueryContext* q_ctx);
const char* get_ns_description(im::remix::QueryContext* q_ctx);
const char* get_ns_chaptercount(im::remix::QueryContext* q_ctx);
const char* get_ns_category(im::remix::QueryContext* q_ctx);
const char* get_ns_tagname(im::remix::QueryContext* q_ctx);
const char* get_ns_bookstatus(im::remix::QueryContext* q_ctx);
const char* get_ns_word_sum(im::remix::QueryContext* q_ctx);
const char* get_ns_price_status(im::remix::QueryContext* q_ctx);
const char* get_ns_book_type(im::remix::QueryContext* q_ctx);
const char* get_ns_bookemb(im::remix::QueryContext* q_ctx);
const char* get_ns_pretrain_emb1(im::remix::QueryContext* q_ctx);
const char* get_ns_pretrain_emb2(im::remix::QueryContext* q_ctx);
const char* get_ns_placeholder1(im::remix::QueryContext* q_ctx);
const char* get_ns_placeholder2(im::remix::QueryContext* q_ctx);
const char* get_novel_pagespeed(im::remix::QueryContext* q_ctx);
const char* get_novel_fontsize(im::remix::QueryContext* q_ctx);
const char* get_novel_chapttitle(im::remix::QueryContext* q_ctx);
const char* get_fontsize_level(im::remix::QueryContext* q_ctx);
const char* get_novel_readBg(im::remix::QueryContext* q_ctx);
const char* get_bright_level(im::remix::QueryContext* q_ctx);
const char* get_novel_linespace(im::remix::QueryContext* q_ctx);
const char* get_flip_style(im::remix::QueryContext* q_ctx);
const char* get_is_banner(im::remix::QueryContext* q_ctx);
const char* get_is_program(im::remix::QueryContext* q_ctx);
const char* get_pa_device_id(im::remix::QueryContext* q_ctx);

//bes attention fea
const char* get_bes_refresh_state(im::remix::QueryContext* q_ctx);
const char* get_bes_refresh_count(im::remix::QueryContext* q_ctx);
const char* get_bes_category_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_site_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_feed_attention_video(im::remix::QueryContext* q_ctx);
const char* get_bes_feed_attention_short_attentions(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_total_status(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_ideaid_status(im::remix::QueryContext* q_ctx);
const char* get_bes_realtime_mtid_status(im::remix::QueryContext* q_ctx);

//videoq profile from xbox
const char* get_history_shows_7day(im::remix::QueryContext* q_ctx);
const char* get_history_fplays_7day(im::remix::QueryContext* q_ctx);
const char* get_history_clks_7day(im::remix::QueryContext* q_ctx);
const char* get_seqs_time_bucket_clk_7day(im::remix::QueryContext* q_ctx);
const char* get_history_splays_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_hour_show_splay_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_time_bucket_show_clk_3day(im::remix::QueryContext* q_ctx);
const char* get_profile_video_url_sign_show_clk_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_trade2_kuaihua_clk_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_mt_id_kuaihua_clk_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_brand_kuaihua_clk_7day(im::remix::QueryContext* q_ctx);
const char* get_profile_hour_show_clk_7day(im::remix::QueryContext* q_ctx);

//bes clk conv profile merge 30 and 7 days
const char* get_bes_clk_conv_total_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_cmatch_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_userid_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_ideaid_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_title_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mtid_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_tu_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_cn_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mediaid_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mediacategory_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_appsid_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_transtype_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_subject_profile_day30(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_megtrade_profile_day30(im::remix::QueryContext* q_ctx);

const char* get_bes_clk_conv_total_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_cmatch_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_userid_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_ideaid_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_title_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mtid_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_tu_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_cn_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mediaid_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_mediacategory_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_appsid_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_transtype_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_subject_profile_day7(im::remix::QueryContext* q_ctx);
const char* get_bes_clk_conv_megtrade_profile_day7(im::remix::QueryContext* q_ctx);

// bes realtime total info from uc
const char* get_bes_cmatch_total_info(im::remix::QueryContext* q_ctx);
const char* get_bes_appsid_total_info(im::remix::QueryContext* q_ctx);
const char* get_bes_tu_total_info(im::remix::QueryContext* q_ctx);

// bes realtime total info from uc fix
const char* get_bes_cmatch_total_info_fix(im::remix::QueryContext* q_ctx);
const char* get_bes_appsid_total_info_fix(im::remix::QueryContext* q_ctx);
const char* get_bes_tu_total_info_fix(im::remix::QueryContext* q_ctx);

// uas offline interests
const char* get_uas_offline_interest_tag2(im::remix::QueryContext* q_ctx);
const char* get_uas_offline_interest_tag3(im::remix::QueryContext* q_ctx);

// uas social relations
const char* get_uas_social_relation_adj1(im::remix::QueryContext* q_ctx);

// qimao book features
const char* get_bes_novel_book_id(im::remix::QueryContext* q_ctx);
const char* get_bes_novel_book_cate(im::remix::QueryContext* q_ctx);
const char* get_bes_novel_book_words(im::remix::QueryContext* q_ctx);

// bes tu group
const char* get_bes_tu_group(im::remix::QueryContext* q_ctx);

// deeproiq coec info
const char* get_unit_oneday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unit_threeday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_unit_hour_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_user_oneday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_user_threeday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_user_hour_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_oneday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_threeday_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_hour_coec_info(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// feed convprofile feature
const char* get_age_gender_convprofile(im::remix::QueryContext* q_ctx);
const char* get_refresh_convprofile(im::remix::QueryContext* q_ctx);

const char* get_attention_video_convprofile(im::remix::QueryContext* q_ctx);
const char* get_short_attentions_convprofile(im::remix::QueryContext* q_ctx);
const char* get_attention_statics_convprofile(im::remix::QueryContext* q_ctx);
const char* get_secondary_cate_convprofile(im::remix::QueryContext* q_ctx);
const char* get_video_subcate_convprofile(im::remix::QueryContext* q_ctx);
const char* get_news_style_convprofile(im::remix::QueryContext* q_ctx);
const char* get_short_recent_convprofile(im::remix::QueryContext* q_ctx);

// feed convprofile feature new
const char* get_age_gender_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_refresh_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_attention_video_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_short_attentions_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_attention_statics_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_secondary_cate_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_video_subcate_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_news_style_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_short_recent_convprofile_new(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// video img feature
const char* get_is_video_mt(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// clk tags
const char* get_clk_csid_as_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_clk_csid_vs_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_clk_vid_as_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_clk_vid_vs_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// clk prof
const char* get_clk_as_csid_prof(im::remix::QueryContext* q_ctx);
const char* get_clk_as_vid_prof(im::remix::QueryContext* q_ctx);
const char* get_clk_as_4w1_prof(im::remix::QueryContext* q_ctx);
const char* get_clk_vs_csid_prof(im::remix::QueryContext* q_ctx);
const char* get_clk_vs_vid_prof(im::remix::QueryContext* q_ctx);
const char* get_clk_vs_4w1_prof(im::remix::QueryContext* q_ctx);

// eplay coec
const char* get_eplay_ideaid_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_eplay_unitid_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_eplay_vs_coec(im::remix::QueryContext* q_ctx);

// conv tags
const char* get_conv_csid_as_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_csid_vs_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_vid_as_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_vid_vs_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// conv coec
const char* get_conv_csid_as_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_csid_vs_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_vid_as_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_vid_vs_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);


// common videoid
const char* get_common_videoid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_common_videoid_fix(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ori_videoid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_videoid_from_bs(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_videourl_from_bs(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_duration_from_bs(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_program_video_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_program_video_sign(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_roiq_unitid_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_userid_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_brand_coec(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_roiq_spu_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_spu_price(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_roiq_spu_product_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_rep_planid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_rep_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_rep_ideaid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_rep_transid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_rep_ocpc_trans_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_rep_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// id mapping - zxp
const char* get_mp_userid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_planid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_unitid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_ideaid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_transid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_mtid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_brand(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_title(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_transtype(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mp_deeptranstype(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// image info
const char* get_text_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_table_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_screen_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_card_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_doctor_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_board_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_disgust_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_qr_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_pure_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_college_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_face_number(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocr_content(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocr_ratio(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ocr_filter(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_aesthetic_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sharpness_score(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop1(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop3(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top1(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top3(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop1_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop2_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_4wtop3_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top1_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top2_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_class_970top3_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
// video_profile_info
const char* get_video_profile_weekday_clks(im::remix::QueryContext* q_ctx);
const char* get_video_profile_daytime_clks(im::remix::QueryContext* q_ctx);
const char* get_video_profile_gapday_clks(im::remix::QueryContext* q_ctx);
const char* get_video_profile_truncate_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dt_interest_1(im::remix::QueryContext* q_ctx);
const char* get_dt_interest_2(im::remix::QueryContext* q_ctx);
const char* get_iad_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dt_consum_intent(im::remix::QueryContext* q_ctx);
const char* get_feed_ad_entity_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_xiutan_app_name(im::remix::QueryContext* q_ctx);
const char* get_xiutan_app_trade(im::remix::QueryContext* q_ctx);

const char* get_k12_price(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_k12_price_bucket(im::remix::QueryContext* q_ctx, const advt_data_t* adv);


const char* get_acg_person_credit(im::remix::QueryContext* q_ctx);
const char* get_acg_job_stable(im::remix::QueryContext* q_ctx);
const char* get_acg_high_consumer(im::remix::QueryContext* q_ctx);
const char* get_acg_bx_score_13(im::remix::QueryContext* q_ctx);
const char* get_acg_bx_score_10(im::remix::QueryContext* q_ctx);
const char* get_acg_wx_model_694(im::remix::QueryContext* q_ctx);
const char* get_acg_newuser(im::remix::QueryContext* q_ctx);
const char* get_acg_za_fraud(im::remix::QueryContext* q_ctx);
const char* get_acg_jiexin_score(im::remix::QueryContext* q_ctx);

const char* get_acg_v2_baixin_r0_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_baixin_r1_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv1_r0_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv1_r1_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r0_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r1_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r2_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_jiexin_score_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_paipaidai_score_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_wx_score_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_za_score_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_person_credit_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_high_consumer_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_job_stable_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_za_fraud_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_small_break_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_after_mid_break_raw(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_mid_break_raw(im::remix::QueryContext* q_ctx);

const char* get_acg_v2_baixin_r0(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_baixin_r1(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv1_r0(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv1_r1(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r0(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r1(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_an_fraudv2_r2(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_jiexin_score(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_paipaidai_score(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_wx_score(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_za_score(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_person_credit(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_high_consumer(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_job_stable(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_za_fraud(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_small_break(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_after_mid_break(im::remix::QueryContext* q_ctx);
const char* get_acg_v2_mid_break(im::remix::QueryContext* q_ctx);


const char* get_roiq_cmatch_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cmatch_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_deeptranstype_tower_idx(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_getui_consume_level(im::remix::QueryContext* q_ctx);
const char* get_getui_consume_behavior(im::remix::QueryContext* q_ctx);
const char* get_getui_mobile_brand(im::remix::QueryContext* q_ctx);
const char* get_getui_mobile_language(im::remix::QueryContext* q_ctx);
const char* get_getui_life_stage(im::remix::QueryContext* q_ctx);
const char* get_getui_interest(im::remix::QueryContext* q_ctx);
const char* get_getui_interest_weight(im::remix::QueryContext* q_ctx);
const char* get_getui_applist(im::remix::QueryContext* q_ctx);

const char* get_getui_uservec(im::remix::QueryContext* q_ctx);
// fro bes_assistq
const char* get_brand_mapping_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_model_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_model_version(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_gt_consume_level(im::remix::QueryContext* q_ctx);
const char* get_gt_consume_behavior(im::remix::QueryContext* q_ctx);
const char* get_gt_mobile_brand(im::remix::QueryContext* q_ctx);
const char* get_gt_mobile_language(im::remix::QueryContext* q_ctx);
const char* get_gt_snd_level_interest(im::remix::QueryContext* q_ctx);
const char* get_gt_trd_level_interest(im::remix::QueryContext* q_ctx);
const char* get_gt_interest(im::remix::QueryContext* q_ctx);
const char* get_gt_applist(im::remix::QueryContext* q_ctx);
const char* get_gt_interest_activelevel(im::remix::QueryContext* q_ctx);
const char* get_gt_active_applist(im::remix::QueryContext* q_ctx);
const char* get_gt_social_active_pattern(im::remix::QueryContext* q_ctx);
const char* get_gt_game_active_pattern(im::remix::QueryContext* q_ctx);
const char* get_gt_finance_active_pattern(im::remix::QueryContext* q_ctx);
const char* get_gt_education_active_pattern(im::remix::QueryContext* q_ctx);

// ocpc feature
const char* get_showurl(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_pic_ids(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_atid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_clk_stay_time(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// quant id, mmdict id
const char* get_rec24h_quant_cluster_list(im::remix::QueryContext* q_ctx);
const char* get_rec24h_quant_category(im::remix::QueryContext* q_ctx);
const char* get_rec24h_quant_cluster1(im::remix::QueryContext* q_ctx);
const char* get_rec24h_quant_cluster2(im::remix::QueryContext* q_ctx);
const char* get_rec24h_quant_cluster3(im::remix::QueryContext* q_ctx);
const char* get_rec24h_quant_cluster4(im::remix::QueryContext* q_ctx);

const char* get_eplay_30d_title_coa_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_title_fine_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_title_coa_wcnt_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_title_fine_wcnt_mmdict(im::remix::QueryContext* q_ctx);

const char* get_eplay_30d_url_coa_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_url_fine_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_url_coa_wcnt_mmdict(im::remix::QueryContext* q_ctx);
const char* get_eplay_30d_url_fine_wcnt_mmdict(im::remix::QueryContext* q_ctx);

const char* get_title_quant_cluster_list(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//抽取 bes_media_group 和 bes_scene_group 
const char* get_bes_media_group(im::remix::QueryContext* q_ctx);
const char* get_bes_scene_group(im::remix::QueryContext* q_ctx);

const char* get_bes_media_group_new(im::remix::QueryContext* q_ctx);
const char* get_bes_scene_group_new(im::remix::QueryContext* q_ctx);

// get remain_deep_trans_type 
const char* get_remain_deep_trans_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
 
//mobile_info price_id
const char* get_mobile_info_price_id(im::remix::QueryContext* q_ctx);

// 抽取 带叠加样式的mtid 16518#16545
const char* get_mt_id_comp(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

/* 拼接query,branch_id,other_rec_querys*/
int epvq_get_query(im::remix::QueryContext* q_ctx, predictor_if::RequestData* request_data);
// epvq解析保存结果
int epvq_parse_response(im::remix::QueryContext*, predictor_if::ResponseData*);


// 解析feedctrq
int feedctrq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);
// 解析feedxq返回
int feedxq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 定制化user_model feedasq请求
int feedasq_user_model_set_query_reserved(im::remix::QueryContext* q_ctx,
    predictor_if::RequestData* request_data);

// 定制化feedasq请求
int feedasq_set_query_reserved(im::remix::QueryContext* q_ctx,
    predictor_if::RequestData* request_data);

//解析feedasq
int feedasq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// roiq set unitid history cvr
int roiq_set_pair_reserved(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
        std::string& serialized_str, uint32_t& str_size);

// orig_roiq_reserved
int orig_roiq_reserved(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
        std::string& serialized_str, uint32_t& str_size);

// 解析feednnq
int feednnq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// userq request
int get_userinfo(im::remix::QueryContext* q_ctx,
    predictor_if::RequestData* request_data);

// feedusq request
int feedusq_get_pair_schema(im::remix::QueryContext* q_ctx,
    feed::predictor::api::RequestInnerData* request_data);

// 定制化feedasq请求
int new_feedasq_set_query_reserved(im::remix::QueryContext* q_ctx,
    feed::predictor::api::RequestInnerData* request_data);

// 定制化videofeedasq请求,解析中台透传的emb到观星
int videoq_set_title_emb(im::remix::QueryContext* q_ctx,
    feed::predictor::api::RequestInnerData* request_data);

int uid_title_emb(im::remix::QueryContext* q_ctx,
    feed::predictor::api::RequestInnerData* request_data);
// 解析feeduserq
int feeduserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedasq user model
int feedasq_user_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feeduserqx
int feeduserqx_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feeduserqhc
int feeduserqhc_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feeduserqtb
int feeduserqtb_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feeduserqtbexp
int feeduserqtbexp_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedannq
int feedannq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析ocpcuserq
int ocpcuserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析ctcvruserq
int ctcvruserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析roiuserq
int roiuserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析wtiebaq
int wtiebaq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedtbq
int feedtbq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

//gxyfeedtbappq
int gxyfeedtbappq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedhcq
int feedhcq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析roiq
int roiq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_general deprecated
int roiq_general_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_form deprecated
int roiq_form_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_activate deprecated
int roiq_activate_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_general
int feedroiq_general_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_form
int feedroiq_form_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq_activate
int feedroiq_activate_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析clkq
int clkq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 定制化user_model feedasq请求
int new_feedasq_user_model_set_query_reserved(im::remix::QueryContext* q_ctx,
        feed::predictor::api::RequestInnerData* request_data);

// simq抽取query
int new_simq_get_query(im::remix::QueryContext* q_ctx,
        feed::predictor::api::RequestInnerData* request_data);

// 解析feedrichq_rl
int feedrichq_rl_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析wconvq
int feedwconvq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedbes_roiq
int feedbesroiq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析besroideepq
int besroideepq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析videofeedctrq
int videofeedctrq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析videofeedasq
int videofeedasq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedclosq
int feedcloseq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析rewardvideoq
int rewardvideoq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedbesq
int feedbesq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feednsq
int feednsq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedbeslq
int feedbeslq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feeddnnbesq
int feeddnnbesq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedimageq
int feedimageq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析imageuserq
int imageuserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析imageuserq_xq
int imageuserqx_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析imageuserq_video
int imageuserqv_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析imageuserq_small
int imageuserq_small_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析credit_imageuserq
int credit_imageuserq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedunifysortq
int feedunifysortq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedeplayq
int feedeplayq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedscvrq
int feedscvrq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析proq
int proq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析feedroiq only for ocpm 
int feedroiq_ocpm_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析deepcfq
int deepcfq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析videoannq
int videoannq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 解析novelannq
int novelannq_parse_response(im::remix::QueryContext* q_ctx,
    predictor_if::ResponseData* response_data);

// 默认的请求条件判断，返回true
bool default_no_condition(im::remix::QueryContext*);

// feedctrq请求条件判断
bool feedctrq_condition(im::remix::QueryContext*);

// feedxq 请求条件判断
bool feedxq_condition(im::remix::QueryContext*);

// intentq 请求条件判断
bool intentq_condition(im::remix::QueryContext*);

// intentxq
bool intent_xq_condition(im::remix::QueryContext*);

// simq  请求条件判断
bool simq_condition(im::remix::QueryContext*);

// wtiebaq请求条件判断
bool wtiebaq_condition(im::remix::QueryContext*);

// roiq请求条件判断
bool roiq_condition(im::remix::QueryContext*);

// clkq请求条件判断
bool clkq_condition(im::remix::QueryContext*);

// dislikeq请求条件判断
bool dislikeq_condition(im::remix::QueryContext*);

// dislikeq请求条件判断
bool infor_titleq_condition(im::remix::QueryContext*);

// examq request condition
bool examq_condition(im::remix::QueryContext*);

// positionq请求条件判断
bool positionq_condition(im::remix::QueryContext*);

bool positionq_ue_condition(im::remix::QueryContext*);

bool positionq_eshow_condition(im::remix::QueryContext*);

// feedrichq_rl请求条件判断
bool feedrichq_rl_condition(im::remix::QueryContext*);

// usq请求条件判断
bool usq_condition(im::remix::QueryContext*);

// wconvq请求条件判断
bool feedwconvq_condition(im::remix::QueryContext*);
bool feedwconvlq_condition(im::remix::QueryContext*);

// feedevpq请求的条件判断
bool feedepvq_condition(im::remix::QueryContext*);

// 默认的需要有广告的条件
bool not_empty_original_advlist(im::remix::QueryContext*);

// feedasq请求条件判断
bool feedasq_condition(im::remix::QueryContext*);

// feedasq请求条件判断
bool feedasq_user_condition(im::remix::QueryContext*);

// feedasq请求条件判断
bool feedqueryasq_ad_condition(im::remix::QueryContext*);

// feedasq请求条件判断
bool feedqueryasq_user_condition(im::remix::QueryContext*);

// feedasq请求条件判断
bool feedasq_ad_condition(im::remix::QueryContext*);

// mixcmd_asq_and_roiq请求条件判断
bool mixcmd_asq_and_roiq_condition(im::remix::QueryContext*);

// feeduserq请求条件判断
bool feeduserq_condition(im::remix::QueryContext*);

// feeduserqx请求条件判断
bool feeduserqx_condition(im::remix::QueryContext*);

// feeduserqhc请求条件判断
bool feeduserqhc_condition(im::remix::QueryContext*);

// feeduserqtb请求条件判断
bool feeduserqtb_condition(im::remix::QueryContext*);

// feeduserqtbexp请求条件判断
bool feeduserqtbexp_condition(im::remix::QueryContext*);

// feeduserqrewardvideo请求条件判断
bool feeduserqrewardvideo_condition(im::remix::QueryContext*);

// feedannq请求条件判断
bool feedannq_condition(im::remix::QueryContext*);

// ocpcuserq请求条件判断
bool ocpcuserq_condition(im::remix::QueryContext*);

// ctcvruserq请求条件判断
bool ctcvruserq_condition(im::remix::QueryContext*);

//deeproiuserq 请求条件判断
bool deeproiuserq_condition(im::remix::QueryContext*);

//dislikeuserq 请求条件判断
bool dislikeuserq_condition(im::remix::QueryContext*);

//dislikeasnnq 请求条件判断
bool dislikeasnnq_condition(im::remix::QueryContext*);

// dssm query res conditional request
bool dssm_query_condition(im::remix::QueryContext*);

// ctcvruserqx请求条件判断
bool ctcvruserqx_condition(im::remix::QueryContext*);

// ctcvruserqx_exp请求条件判断
bool ctcvruserqx_exp_condition(im::remix::QueryContext*);

// tbctcvruserq请求条件判断
bool tbctcvruserq_condition(im::remix::QueryContext*);

// verctcvruserq请求条件判断
bool verctcvruserq_condition(im::remix::QueryContext*);

// roiuserq请求条件判断
bool roiuserq_condition(im::remix::QueryContext*);

// abacus_verctcvruserq请求条件判断
bool abacus_verctcvruserq_condition(im::remix::QueryContext*);

// verroinnq 请求条件判断
bool verroinnq_condition(im::remix::QueryContext*);

// feedtbq请求条件判断
bool feedtbq_condition(im::remix::QueryContext*);

// feedtbappq请求条件判断
bool gxyfeedtbappq_condition(im::remix::QueryContext*);

// feedtbq请求条件判断
bool feedhcq_condition(im::remix::QueryContext*);

// feedbes_roiq请求条件判断
bool feedbesroiq_condition(im::remix::QueryContext*);

// besroideepq请求条件判断
bool besroideepq_condition(im::remix::QueryContext*);

// feedstoreroiq请求条件判断
bool feedstoreroiq_condition(im::remix::QueryContext*);

// videoroiq请求条件判断
bool videoroiq_condition(im::remix::QueryContext*);

// feedbesroihq condition
bool feedbesroihq_condition(im::remix::QueryContext*);

// videofeedctrq请求条件判断
bool videofeedctrq_condition(im::remix::QueryContext*);

// videofeedasq请求条件判断
bool videofeedasq_condition(im::remix::QueryContext*);

// smallvideoasq请求条件判断
bool smallvideoasq_condition(im::remix::QueryContext*);

// videofeedasq_eplayq请求条件判断
bool videofeedasq_eplayq_condition(im::remix::QueryContext*);

// feedcloseq请求条件判断
bool feedcloseq_condition(im::remix::QueryContext*);

// rewardvideoq请求条件判断
bool rewardvideoq_condition(im::remix::QueryContext*);

// rewardvideoroiq请求条件判断
bool rewardvideoroiq_condition(im::remix::QueryContext*);

// rewardvideoctrq请求条件判断
bool rewardvideoctrq_condition(im::remix::QueryContext*);

// 669 videofeedasq模型请求条件判断
bool videoasq_ctrq_eplayq_condition(im::remix::QueryContext*);

// 719 videofeedasq模型请求条件判断
bool videoasq_smallctrq_eplayq_condition(im::remix::QueryContext*);

// 小流量 videofeedasq模型请求条件判断
bool videoasq_only_ctrq_condition(im::remix::QueryContext*);

// rewardvideocvrq请求条件判断
bool rewardvideocvrq_condition(im::remix::QueryContext*);

// feedbesq请求条件判断
bool feedbesq_condition(im::remix::QueryContext*);

// feednsq请求条件判断
bool feednsq_condition(im::remix::QueryContext*);

//feeddnnnsq请求条件判断
bool feeddnnnsq_condition(im::remix::QueryContext*);

// feedbeslq请求条件判断
bool feedbeslq_condition(im::remix::QueryContext*);

// winq 请求条件判断
bool bes_winq_condition(im::remix::QueryContext*);

// winq_adx 请求条件判断
bool bes_winq_adx_condition(im::remix::QueryContext*);

// remarketq 请求条件判断
bool bes_remarketq_condition(im::remix::QueryContext*);

// feeddnnbesq请求条件判断
bool feeddnnbesq_gpu_condition(im::remix::QueryContext*);
bool feeddnnbesq_condition(im::remix::QueryContext*);
bool feeddnnbeslq_condition(im::remix::QueryContext*);

// feedimageq请求条件判断
bool feedimageq_condition(im::remix::QueryContext*);

// imageuserq请求条件判断
bool imageuserq_condition(im::remix::QueryContext*);

// imageuserq_xq请求条件判断
bool imageuserqx_condition(im::remix::QueryContext*);

// imageuserq_video请求条件判断
bool imageuserqv_condition(im::remix::QueryContext*);

// imageuserq_small请求条件判断
bool imageuserq_small_condition(im::remix::QueryContext*);

// credit_imageuserq请求条件判断
bool credit_imageuserq_condition(im::remix::QueryContext*);

// feedbs_deeproiuserq请求条件判断
bool feedbs_deeproiuserq_condition(im::remix::QueryContext*);

// feedunifysortq请求条件判断
bool feedunifysortq_condition(im::remix::QueryContext*);

// mtq eplay请求条件判断
bool mtq_eplay_condition(im::remix::QueryContext*);

// feedeplayq请求条件判断
bool feedeplayq_condition(im::remix::QueryContext*);

// eplay_convq请求条件判断
bool eplay_convq_condition(im::remix::QueryContext*);

bool bes_eplay_convq_condition(im::remix::QueryContext*);

// feed_e2eq 请求条件判断
bool feed_e2eq_condition(im::remix::QueryContext*);

// feedroiq_labelmodel 请求条件判断
bool feedroiq_labelmodel_condition(im::remix::QueryContext*);


// feedscvrq_xq 请求条件判断
bool feedscvrq_xq_condition(im::remix::QueryContext*);

// feedscvrq 请求条件判断
bool feedscvrq_condition(im::remix::QueryContext*);
bool feedroi_sortq_condition(im::remix::QueryContext*);

bool unified_feedroiq_activate_condition(im::remix::QueryContext*);
bool unified_feedroiq_form_condition(im::remix::QueryContext*);
bool feedroiq_dnn_ecommerce_condition(im::remix::QueryContext*);
bool feedroiq_dnn_paytype_condition(im::remix::QueryContext*);

// proq请求条件判断
bool proq_condition(im::remix::QueryContext*);

// feedroiq only for ocpm请求条件判断
bool feedroiq_ocpm_condition(im::remix::QueryContext*);

// deepcfq请求条件判断
bool deepcfq_condition(im::remix::QueryContext*);

// videoannq请求条件判断
bool videoannq_condition(im::remix::QueryContext*);

// videofeedannq
bool videofeedannq_condition(im::remix::QueryContext*);

// novelannq请求条件判断
bool novelannq_condition(im::remix::QueryContext*);

// tiebaannq请求条件判断
bool tiebaannq_condition(im::remix::QueryContext*);

// besannq请求条件判断
bool besannq_condition(im::remix::QueryContext*);

// besannq请求条件判断
bool besdeepannq_condition(im::remix::QueryContext*);

// besu2iq请求条件判断
bool besu2i_condition(im::remix::QueryContext*);

// besappstoreq请求条件判断
bool appstore_condition(im::remix::QueryContext*);

// besnovelannq请求条件判断
bool besnovelannq_condition(im::remix::QueryContext*);

// vernovelannq请求条件判断
bool vernovelannq_condition(im::remix::QueryContext*);

// shoubai_bes_overlap_annq请求条件判断
bool shoubai_bes_overlap_annq_condition(im::remix::QueryContext* q_ctx);

bool besintentq_condition(im::remix::QueryContext*);

// besscvrannq 请求条件判断
bool besscvrannq_condition(im::remix::QueryContext*);

// besctcvruserq请求条件判断
bool besctcvruserq_condition(im::remix::QueryContext*);

bool bescvruserq_condition(im::remix::QueryContext*);

bool besdeepcvruserq_condition(im::remix::QueryContext*);

// feedroiq_deep请求条件判断
bool feedroiq_deep_condition(im::remix::QueryContext*);
// feedroiq_game请求条件判断
bool feedroiq_game_condition(im::remix::QueryContext*);

//feedroiq_deep_general 请求条件判断
bool feedroiq_deep_general_condition(im::remix::QueryContext*);

//bes_deeproiq_condition
bool bes_deeproiq_condition(im::remix::QueryContext*);
bool bes_deeproilq_condition(im::remix::QueryContext*);

// preconvq请求条件判断
bool preconvq_condition(im::remix::QueryContext*);

// reachq请求条件判断
bool reachq_condition(im::remix::QueryContext*);

// feedpayq请求条件判断
bool feedpayq_condition(im::remix::QueryContext*);
bool feedpaylq_condition(im::remix::QueryContext*);

// feedpayq请求条件判断
bool bes_assistq_condition(im::remix::QueryContext*);

// feedpayroiq query condition
bool feedpayroiq_condition(im::remix::QueryContext*);

// ltvq query condition
bool ltvq_condition(im::remix::QueryContext*);

// ltvq_multi_class query condition
bool ltvq_multi_class_condition(im::remix::QueryContext*);

// k12flq请求条件判断
bool k12flq_condition(im::remix::QueryContext*);

//bes_paydeeproiq_condition
bool bes_paydeeproiq_condition(im::remix::QueryContext*);

//bes_rawdeeproiq_condition
bool bes_rawdeeproiq_condition(im::remix::QueryContext*);
bool bes_rawdeeproilq_condition(im::remix::QueryContext*);

// vc cvrq conditon
bool vc_novelcvrq_condition(im::remix::QueryContext*);
bool vc_rewardcvrq_condition(im::remix::QueryContext*);
bool vc_tbcvrq_condition(im::remix::QueryContext*);

//bes_remaindeeproiq_condition
bool bes_remaindeeproiq_condition(im::remix::QueryContext*);

// 默认的请求条件判断，返回true
bool default_no_ad_condition(im::remix::QueryContext*, advt_data_t*, const NewSeparateModelConf*);


// 用于前置到user_embedding_phase的pv级别助攻q的请求判断条件 pv级别
bool feedcpc_pv_assistq_condition(im::remix::QueryContext*);
//  用于前置到user_embedding_phase的pv级别助攻q的请求判断条件 adv级别
bool feedcpc_pv_assistq_condition_adv(im::remix::QueryContext*, advt_data_t*, const NewSeparateModelConf*);

// 助攻q的请求判断条件 pv级别
bool assistq_condition_pv(im::remix::QueryContext*);
// 助攻q的请求判断条件 adv级别
bool assistq_condition_adv(im::remix::QueryContext*, advt_data_t*, const NewSeparateModelConf*);
// 用于查询antiq词表
bool antiq_seek_dict(im::remix::QueryContext* q_ctx, advt_data_t* adv, const int32_t antiq_type);
// 用于查询vvq词表
bool vvq_seek_dict(im::remix::QueryContext* q_ctx, advt_data_t* adv, const int32_t vvq_type);
// new_pv_assistq_condition
bool new_pv_besassistq_condition(im::remix::QueryContext*);
bool new_pv_besassistq_condition_adv(im::remix::QueryContext*, advt_data_t*, const NewSeparateModelConf*);

// ann引入中台出词和兴趣
const char* get_bes_rec_query(im::remix::QueryContext* q_ctx);
const char* get_bes_dt_fc_interest_id(im::remix::QueryContext* q_ctx);

// bes_appstore_search_query
const char* get_bes_appstore_search_query_short(im::remix::QueryContext* q_ctx);
const char* get_bes_appstore_search_query_long(im::remix::QueryContext* q_ctx);

// applist 安装列表
const char* get_getui_applist_install(im::remix::QueryContext* q_ctx);
// applist 活跃数据
const char* get_getui_applist_active_level0(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level1(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level2(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level3(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level4(im::remix::QueryContext* q_ctx);
// 团图uservec
const char* get_clique_graph_uservec_128d(im::remix::QueryContext* q_ctx);
// 团图uservec，精排使用
const char* get_sortq_clique_graph_uservec_128d(im::remix::QueryContext* q_ctx);

// applist 安装列表中app分类
const char* get_getui_applist_install_class(im::remix::QueryContext* q_ctx);
// applist 活跃数据中app分类
const char* get_getui_applist_active_level0_class(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level1_class(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level2_class(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level3_class(im::remix::QueryContext* q_ctx);
const char* get_getui_applist_active_level4_class(im::remix::QueryContext* q_ctx);

// cuid sequential event
const char* get_show_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_conv_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_entity_eshow_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_entity_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_entity_conv_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//sdk data
const char* get_screen_width(im::remix::QueryContext* q_ctx);
const char* get_screen_height(im::remix::QueryContext* q_ctx);
const char* get_screen_density(im::remix::QueryContext* q_ctx);
const char* get_device_memory_size(im::remix::QueryContext* q_ctx);
const char* get_left_memory_size(im::remix::QueryContext* q_ctx);
const char* get_carrier_id(im::remix::QueryContext* q_ctx);
const char* get_brand_eshow_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_conv_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_contents_level1(im::remix::QueryContext* q_ctx);
const char* get_contents_level2(im::remix::QueryContext* q_ctx);
const char* get_user_info_fav_book(im::remix::QueryContext* q_ctx);
const char* get_screen_density_raw(im::remix::QueryContext* q_ctx);
const char* get_device_memory_size_raw(im::remix::QueryContext* q_ctx);
const char* get_left_memory_size_raw(im::remix::QueryContext* q_ctx);
const char* get_carrier_id_raw(im::remix::QueryContext* q_ctx);

const char* get_realtime_subject_eshow_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_realtime_subject_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_realtime_entity_eshow_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_realtime_entity_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_realtime_brand_eshow_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_realtime_brand_click_sequence(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

//tu 属性
const char* get_tu_material_type(im::remix::QueryContext* q_ctx);
const char* get_tu_inventory_type(im::remix::QueryContext* q_ctx);
const char* get_tu_style_type(im::remix::QueryContext* q_ctx);
// app dau
const char* get_app_daus(im::remix::QueryContext* q_ctx);
// 合作安装app分行业applist
const char* get_install_gtapplist_finance(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_social(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_game(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_education(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_shopping(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_reading(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_tools(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_redenvelope(im::remix::QueryContext* q_ctx);
const char* get_install_gtapplist_entertainment(im::remix::QueryContext* q_ctx);
// 合作安装app行业序列
const char* get_install_gttradelist_trade1(im::remix::QueryContext* q_ctx);
const char* get_install_gttradelist_trade2(im::remix::QueryContext* q_ctx);



// 因相同的特征在线同时配置在pair和query层级, 临时添加重复特征, 待在线统一后删除
const char* get_refresh_state_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_cmatch_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_cmatch_total_info_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_refresh_count_qt0_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_appsid_total_info_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bes_tu_total_info_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_media_id_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_media_category_query(im::remix::QueryContext* q_ctx);
const char* get_query_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_flow_id_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ua_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_req_ad_num_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_brand_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subject_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subject_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mt_id_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mt_id_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_qleft_cate_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_qleft_cate_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ssg_trade_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ssg_trade_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_user_id_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_user_id_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_idea_id_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_idea_id_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_ad_entity_tag_up_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_feed_ad_entity_tag_top_common_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_zh_phone_num_ad(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_is_video_coldboot_support(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_subject_recent_show_click_event(im::remix::QueryContext* q_ctx);
const char* get_subject_recent_click_event(im::remix::QueryContext* q_ctx);
const char* get_subject_recent_click_conv_event(im::remix::QueryContext* q_ctx);
const char* get_subject_recent_conv_event(im::remix::QueryContext* q_ctx);
const char* get_entity_recent_show_click_event(im::remix::QueryContext* q_ctx);
const char* get_entity_recent_click_event(im::remix::QueryContext* q_ctx);
const char* get_entity_recent_click_conv_event(im::remix::QueryContext* q_ctx);
const char* get_entity_recent_conv_event(im::remix::QueryContext* q_ctx);
const char* get_brand_recent_show_click_event(im::remix::QueryContext* q_ctx);
const char* get_brand_recent_click_event(im::remix::QueryContext* q_ctx);
const char* get_brand_recent_click_conv_event(im::remix::QueryContext* q_ctx);
const char* get_brand_recent_conv_event(im::remix::QueryContext* q_ctx);

const char* get_title_mmdict_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_mmdict_first_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_mmdict_second_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_mmdict_third_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_mmdict_fourth_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_first_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_second_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_third_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_fourth_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_url_mmdict_cluster_session(im::remix::QueryContext* q_ctx);
const char* get_title_mmdict_cluster_profile(im::remix::QueryContext* q_ctx);
const char* get_url_mmdict_cluster_profile(im::remix::QueryContext* q_ctx);

const char* get_title_mmdict_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_mmdict_first_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_mmdict_second_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_mmdict_third_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_mmdict_fourth_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_first_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_second_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_third_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_fourth_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_url_mmdict_cluster_stat(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_title_mmdict_cluster(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_url_mmdict_cluster(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_clk_mmdict_subid_all(im::remix::QueryContext* q_ctx);
const char* get_clk_format(im::remix::QueryContext* q_ctx);
const char* get_clk_mmdict_rootid(im::remix::QueryContext* q_ctx);
const char* get_clk_brightness(im::remix::QueryContext* q_ctx);
const char* get_clk_content_type(im::remix::QueryContext* q_ctx);
const char* get_clk_marketing_cls(im::remix::QueryContext* q_ctx);
const char* get_clk_subtitle_position(im::remix::QueryContext* q_ctx);
const char* get_eplay_price_advantage(im::remix::QueryContext* q_ctx);
const char* get_eplay_format(im::remix::QueryContext* q_ctx);
const char* get_eplay_marketing_cls(im::remix::QueryContext* q_ctx);

const char* get_mmdict_subid_all(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_format(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_content_type(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
//ad devid matched term
const char* get_matched_term_2day_bes(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_7day_bes(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_14day_bes(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_30day_bes(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_2day_mtj(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_7day_mtj(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_14day_mtj(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_matched_term_30day_mtj(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
// add lp sdktime profile
const char* get_bes_lptime_cmatch_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_mtid_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_userid_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_company_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_brand_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_transtype_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_title_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_wnettype_profile(im::remix::QueryContext* q_ctx);
const char* get_bes_lptime_atflag_profile(im::remix::QueryContext* q_ctx);

//add bes device_id info
const char* get_bes_device_id_v2(im::remix::QueryContext* q_ctx);
const char* get_bes_cuid_v2(im::remix::QueryContext* q_ctx);
const char* get_bes_baidu_id_v2(im::remix::QueryContext* q_ctx);
const char* get_bes_device_id_v2_type(im::remix::QueryContext* q_ctx);

// bes cuidbook
const char* get_game_pay_name(im::remix::QueryContext* q_ctx);
const char* get_game_pay_name_count(im::remix::QueryContext* q_ctx);
const char* get_game_pay_name_value(im::remix::QueryContext* q_ctx);
const char* get_game_pay_category(im::remix::QueryContext* q_ctx);
const char* get_game_clk_name(im::remix::QueryContext* q_ctx);
const char* get_game_clk_name_count(im::remix::QueryContext* q_ctx);
const char* get_game_clk_category(im::remix::QueryContext* q_ctx);
const char* get_game_activate_name(im::remix::QueryContext* q_ctx);
const char* get_game_activate_name_count(im::remix::QueryContext* q_ctx);
const char* get_game_activate_category(im::remix::QueryContext* q_ctx);
const char* get_game_query_name(im::remix::QueryContext* q_ctx);
const char* get_game_query_name_count(im::remix::QueryContext* q_ctx);
const char* get_game_query_category(im::remix::QueryContext* q_ctx);
const char* get_game_applist_name_install_longdays(im::remix::QueryContext* q_ctx);
const char* get_game_applist_name_install_longdays_count(im::remix::QueryContext* q_ctx);
const char* get_game_applist_category_install_longdays(im::remix::QueryContext* q_ctx);
const char* get_game_ry_fh_game_label_weight_longdays(im::remix::QueryContext* q_ctx);

const char* get_game_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ad_entity_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_prod_cate1(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_prod_cate2(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_prod_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_prod_price(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_has_discounts(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_shop_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_seller_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_prod_brand(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_game_gdt_result_pay_label_months(im::remix::QueryContext* q_ctx);
const char* get_game_gdt_result_pay_class_months(im::remix::QueryContext* q_ctx);
const char* get_game_name_app_stay_times(im::remix::QueryContext* q_ctx);
const char* get_game_name_app_stay_times_count(im::remix::QueryContext* q_ctx);
const char* get_game_cate_app_stay_times(im::remix::QueryContext* q_ctx);
const char* get_game_name_app_start_up(im::remix::QueryContext* q_ctx);
const char* get_game_name_app_start_up_count(im::remix::QueryContext* q_ctx);
const char* get_game_cate_app_start_up(im::remix::QueryContext* q_ctx);

const char* get_app_inst_num(im::remix::QueryContext* q_ctx);
const char* get_app_act_num_in30days(im::remix::QueryContext* q_ctx);
const char* get_app_act_days_in30days(im::remix::QueryContext* q_ctx);
const char* get_app_act_minutes_in30days_from_media_req(im::remix::QueryContext* q_ctx);
const char* get_app_act_hours_in30days_from_media_req(im::remix::QueryContext* q_ctx);
const char* get_first_pv_interval(im::remix::QueryContext* q_ctx);
const char* get_pkg_whitelist(im::remix::QueryContext* q_ctx);
const char* get_media_apk_name(im::remix::QueryContext* q_ctx);
const char* get_is_zhitou(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_commerce_pay_name(im::remix::QueryContext* q_ctx);
const char* get_commerce_pay_name_count(im::remix::QueryContext* q_ctx);
const char* get_commerce_pay_category(im::remix::QueryContext* q_ctx);
const char* get_commerce_collect_name(im::remix::QueryContext* q_ctx);
const char* get_commerce_collect_name_count(im::remix::QueryContext* q_ctx);
const char* get_commerce_collect_category(im::remix::QueryContext* q_ctx);
const char* get_commerce_add_name(im::remix::QueryContext* q_ctx);
const char* get_commerce_add_name_count(im::remix::QueryContext* q_ctx);
const char* get_commerce_add_category(im::remix::QueryContext* q_ctx);
const char* get_qimao_competitor_adcpm(im::remix::QueryContext* q_ctx);
const char* get_qimao_competitor_count(im::remix::QueryContext* q_ctx);
const char* get_qimao_competitor_brand_list(im::remix::QueryContext* q_ctx);
const char* get_qimao_competitor_term_list(im::remix::QueryContext* q_ctx);
const char* get_deep_level_transtype_flow_tag(im::remix::QueryContext* q_ctx);
const char* get_deep_level_longremain_retention_flow_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_deep_level_longremain_shop_nonshopciliu_flow_tag(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sniff_applist_size(im::remix::QueryContext* q_ctx);
const char* get_gt_applist_size(im::remix::QueryContext* q_ctx);
const char* get_gt_active_applist_3(im::remix::QueryContext* q_ctx);
const char* get_gt_active_applist_90(im::remix::QueryContext* q_ctx);
const char* get_dxd_catelist(im::remix::QueryContext* q_ctx);
const char* get_dxd_catelist_match(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dxd_catelist(im::remix::QueryContext* q_ctx);
const char* get_ads_entity(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ads_cate(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_isin_entity(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_common_entity(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_isin_entity_cate(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_common_entity_cate(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_mobile_brand(im::remix::QueryContext* q_ctx);
const char* get_os_version_new(im::remix::QueryContext* q_ctx);
const char* get_dev_entity_profile(im::remix::QueryContext* q_ctx);
const char* get_dev_entity_cate_profile(im::remix::QueryContext* q_ctx);
const char* get_appsid_medium_category(im::remix::QueryContext* q_ctx);
const char* get_appsid_sub_medium_category(im::remix::QueryContext* q_ctx);
const char* get_appsid_is_earning_online(im::remix::QueryContext* q_ctx);
const char* get_history_query(im::remix::QueryContext* q_ctx);
const char* get_history_query_applist(im::remix::QueryContext* q_ctx);
const char* get_history_query_isin(im::remix::QueryContext* q_ctx);
//bes app pair
const char* get_app_pair_sniff_pos(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pair_sniff_neg(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pair_visit_pos(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pair_visit_neg(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pair_active_pos(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_app_pair_active_neg(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
//bes user action
const char* get_is_shop(im::remix::QueryContext* q_ctx);
const char* get_cur_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_days(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_hours(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_days_last_week(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_d1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_top_freq_visit_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_top_freq_visit_hour(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_seq_last_week_by_time(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_seq_last_week_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_hours_holiday(im::remix::QueryContext* q_ctx);
// bes user action v2
const char* get_cur_weekday1(im::remix::QueryContext* q_ctx);
const char* get_cur_weekday2(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_count(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_days_last_week_new(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_hours_last_week_new(im::remix::QueryContext* q_ctx);
const char* get_appsid_top_freq_visit_hour_new(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_0_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_a1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_d1_hours_by_weekday_new(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_gap_last_days(im::remix::QueryContext* q_ctx);
const char* get_appsid_visit_gap_first_days(im::remix::QueryContext* q_ctx);
const char* get_novel_visit_days_last_week(im::remix::QueryContext* q_ctx);
const char* get_novel_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_novel_visit_seq_last_week_by_time(im::remix::QueryContext* q_ctx);
const char* get_novel_visit_d1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_novel_visit_gap_first_days(im::remix::QueryContext* q_ctx);
const char* get_video_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_online_earning_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_shop_visit_days(im::remix::QueryContext* q_ctx);
const char* get_shop_visit_hours(im::remix::QueryContext* q_ctx);
const char* get_shop_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_other_visit_d1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_other_top_freq_visit_hour(im::remix::QueryContext* q_ctx);
const char* get_other_visit_gap_first_days(im::remix::QueryContext* q_ctx);
const char* get_trade_visit_count(im::remix::QueryContext* q_ctx);
const char* get_visit_list(im::remix::QueryContext* q_ctx);
// bes user action v3
const char* get_k_appsid_visit_count(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_days(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_days_last_week(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_hours(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_hours_last_week(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_0_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_a1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_d1_hours_by_weekday(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_gap_last_days(im::remix::QueryContext* q_ctx);
const char* get_k_appsid_visit_gap_first_days(im::remix::QueryContext* q_ctx);
const char* get_k_novel_visit_days(im::remix::QueryContext* q_ctx);
const char* get_k_novel_visit_hours(im::remix::QueryContext* q_ctx);
const char* get_k_shop_visit_days(im::remix::QueryContext* q_ctx);
const char* get_k_shop_visit_gap_last_days(im::remix::QueryContext* q_ctx);
const char* get_k_shop_visit_top_freq_hour(im::remix::QueryContext* q_ctx);
const char* get_sniff_minus_gt_applist(im::remix::QueryContext* q_ctx);
const char* get_gt_minus_sniff_applist(im::remix::QueryContext* q_ctx);
// bes_pay_action
const char* get_watch_video_gap_first_day(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_video_gap_first_day(im::remix::QueryContext* q_ctx);
const char* get_watch_video_gap_last_day(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_video_gap_last_day(im::remix::QueryContext* q_ctx);
const char* get_watch_length_lw(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_length_lw(im::remix::QueryContext* q_ctx);
const char* get_watch_length_lm(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_length_lm(im::remix::QueryContext* q_ctx);
const char* get_watch_free_pay_days_lw(im::remix::QueryContext* q_ctx);
const char* get_watch_video_id_lm(im::remix::QueryContext* q_ctx);
const char* get_watch_video_id_lw(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_video_days_lw(im::remix::QueryContext* q_ctx);
const char* get_watch_pay_video_days_lm(im::remix::QueryContext* q_ctx);
const char* get_gs_pay_userid_fea(im::remix::QueryContext* q_ctx);
const char* get_gs_pay_trade2_fea(im::remix::QueryContext* q_ctx);
// bes_long_gs
const char* get_clk_session_cmatch(im::remix::QueryContext* q_ctx);
const char* get_clk_session_trade2(im::remix::QueryContext* q_ctx);
const char* get_clk_session_entity(im::remix::QueryContext* q_ctx);
const char* get_clk_session_brand(im::remix::QueryContext* q_ctx);
const char* get_clk_session_cate2(im::remix::QueryContext* q_ctx);
const char* get_clk_session_actor_seller(im::remix::QueryContext* q_ctx);
const char* get_cv_session_cmatch(im::remix::QueryContext* q_ctx);
const char* get_cv_session_trade2(im::remix::QueryContext* q_ctx);
const char* get_cv_session_entity(im::remix::QueryContext* q_ctx);
const char* get_cv_session_brand(im::remix::QueryContext* q_ctx);
const char* get_cv_session_cate2(im::remix::QueryContext* q_ctx);
const char* get_cv_session_actor_seller(im::remix::QueryContext* q_ctx);
const char* get_cv_session_cv_type(im::remix::QueryContext* q_ctx);

//bes eshow click session
const char* get_bes_cmatch_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_userid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_ideaid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_rank_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_query_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_brand_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_planid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_unitid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_appid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_app_sid_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_mt_id_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_deviceid_pv_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_video_id_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_subject_sign_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_app_trade2_eshow_click_session_48hour(im::remix::QueryContext* q_ctx);

//bes click session
const char* get_bes_cmatch_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_userid_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_ideaid_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_unitid_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_appid_click_session_48hour(im::remix::QueryContext* q_ctx);
const char* get_bes_app_sid_click_session_48hour(im::remix::QueryContext* q_ctx);

const char* default_auto_query_schema(im::remix::QueryContext*, const std::string&);

// device prices
const char* get_device_selling_price(im::remix::QueryContext* q_ctx);
const char* get_device_current_price(im::remix::QueryContext* q_ctx);
const char* get_device_selling_timestamp(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_3_0(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_7_0(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_30_0(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_90_0(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_7_3(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_30_20(im::remix::QueryContext* q_ctx);
const char* get_active_applist_by_day_90_60(im::remix::QueryContext* q_ctx);

// sdpa info
const char* get_raw_product_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_orig_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_content_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_seller_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_price_hot_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

// dca info
const char* get_schemaid(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_product_id(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dca_name(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dca_brand(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bizcategory(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sellername(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_actor(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_director(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tags(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_price(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ori_price(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_discount(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_dca_name_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dca_brand_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_actor_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_director_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tags_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory_of_long_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_dca_name_of_short_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category_of_short_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory_of_short_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory_of_short_video(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_dca_name_of_novel(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category_of_novel(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory_of_novel(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory_of_novel(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_dca_name_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dca_brand_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sellername_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_price_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ori_price_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_discount_of_shop(im::remix::QueryContext* q_ctx, const advt_data_t* adv);

const char* get_dca_name_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_dca_brand_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_bizcategory_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_sellername_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_actor_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_director_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_tags_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_category_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_subcategory_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_thirdcategory_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_price_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_ori_price_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);
const char* get_discount_of_zixun(im::remix::QueryContext* q_ctx, const advt_data_t* adv);




}
}
}



#endif  //APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_DEFINES_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
