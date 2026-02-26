/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file /home/fangyanwu/work_dir/feedas/app/ecom/feed/feedas/include/predict_schema_extractor.c
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/23 18:58:11
 * @brief 
 *  
 **/

#include "ul_sign.h"
#include "feedas_defines.h"
#include "predict_schema_defines.h"
#include "predict_schema_extractor.h"
#include "predictor_handler.h"

namespace feed {
namespace feedas {

// 初始化map
int SchemaExtractorManager::initialize() {
    CHECK_FUNC_FATAL(_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_mapping");

    CHECK_FUNC_FATAL(_key_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_key_mapping");

    CHECK_FUNC_FATAL(_idx_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_idx_mapping");

    CHECK_FUNC_FATAL(_res_handler_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_res_handler_mapping");

    CHECK_FUNC_FATAL(_adv_response_handler_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_adv_response_handler_mapping");

    CHECK_FUNC_FATAL(_condition_handler_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_condition_handler_mapping");

    CHECK_FUNC_FATAL(_ad_condition_handler_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_ad_condition_handler_mapping");

    CHECK_FUNC_FATAL(_handler_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_handler_mapping");

    CHECK_FUNC_FATAL(_handler_mapping_new.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_handler_mapping_new");

    CHECK_FUNC_FATAL(_pair_reserved_mapping.create(FLAGS_predictor_schema_max_num), -1, 
            "failed to init SchemaExtractorManager::_pair_reserved_mapping");

    // 注册schema extractor
    CHECK_FUNC_FATAL(register_extractor(), -1, 
            "failed to register extractors");

    // 注册extra schema extractor
    CHECK_FUNC_FATAL(register_extra_extractor(), -1, 
            "failed to register extra extractors");

    // 注册处理结果的回调
    CHECK_FUNC_FATAL(register_response_handler(), -1, 
            "failed to register response handler");

    // 注册请求的条件判断
    CHECK_FUNC_FATAL(register_condition_handler(), -1, 
            "failed to register condition handler");

    // 注册pair reserved schema extractor
    CHECK_FUNC_FATAL(register_pair_reserved_extractor(), -1, 
            "failed to register pair reserved extractors");

    return 0;
}

int SchemaExtractorManager::finalize() {
    for (auto& v : _mapping) {
        if (nullptr != v.second) {
            delete v.second;
        }
    }
    _mapping.clear();
    return 0;
}

// 注册schema extractor
// 参数一表示配置中注册的schema
// 参数二表示其在观星请求中设置的schema-key
// 参数三表示处理函数
// 之所以将函数名和schema-key分开，是为了:
// 1. 支持不同的model使用不同的函数来处理同一个schema-key
// 2. 支持实验将某一个schema-key的处理换成另一个
int SchemaExtractorManager::register_extractor() {

// 因相同的特征在线同时配置在pair和query层级, 临时定义FEEDAS_REG_EXTRACTOR_BOTH兼容升级, 在线统一后删除
// 禁止新增特征使用该宏进行注册
// 禁止新增特征使用该宏进行注册
// 禁止新增特征使用该宏进行注册
#define FEEDAS_REG_EXTRACTOR_BOTH(identifier, schema_key, extractor_query, extractor_ad)\
    {\
        CHECK_STAT_FATAL((identifier != NULL), -1, \
            "identifier[%p] is NULL", identifier);\
        CHECK_STAT_FATAL((schema_key != NULL), -1, \
            "schema key[%p] is NULL", schema_key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(identifier, &sign), -1,\
            "failed to generate_key_sign for identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_mapping.set(sign, new SchemaExtractor(extractor_query, extractor_ad)), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_key_mapping.set(sign, schema_key), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_idx_mapping.set(sign, _key_mapping.size() - 1), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
    }\

    FEEDAS_REG_EXTRACTOR_BOTH("refresh_state", "refresh_state", predict::get_refresh_state,
            predict::get_refresh_state_ad)
    FEEDAS_REG_EXTRACTOR_BOTH("cmatch", "cmatch", predict::get_cmatch, predict::get_cmatch_ad)
    FEEDAS_REG_EXTRACTOR_BOTH("bes_cmatch_total_info", "bes_cmatch_total_info",
            predict::get_bes_cmatch_total_info, predict::get_bes_cmatch_total_info_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("refresh_count_qt0", "refresh_count_qt0",
            predict::get_refresh_count_qt0, predict::get_refresh_count_qt0_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("bes_appsid_total_info", "bes_appsid_total_info",
            predict::get_bes_appsid_total_info, predict::get_bes_appsid_total_info_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("bes_tu_total_info", "bes_tu_total_info",
            predict::get_bes_tu_total_info, predict::get_bes_tu_total_info_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("media_id", "media_id", predict::get_media_id,
            predict::get_media_id_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("media_category", "media_category", predict::get_media_category_query,
            predict::get_media_category);
    FEEDAS_REG_EXTRACTOR_BOTH("query", "query", predict::get_query,  predict::get_query_ad)
    FEEDAS_REG_EXTRACTOR_BOTH("flow_id", "flow_id", predict::get_flow_id, predict::get_flow_id_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("ua", "ua", predict::get_ua, predict::get_ua_ad)
    FEEDAS_REG_EXTRACTOR_BOTH("req_ad_num", "req_ad_num", predict::get_req_ad_num,
            predict::get_req_ad_num_ad)
    FEEDAS_REG_EXTRACTOR_BOTH("brand_top_common", "brand_top_common", predict::get_brand_top_common,
            predict::get_brand_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("brand_up_common", "brand_up_common", predict::get_brand_up_common,
             predict::get_brand_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("subject_top_common", "subject_top_common",
            predict::get_subject_top_common, predict::get_subject_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("subject_up_common", "subject_up_common", predict::get_subject_up_common,
            predict::get_subject_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("mt_id_top_common", "mt_id_top_common", predict::get_mt_id_top_common,
            predict::get_mt_id_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("mt_id_up_common", "mt_id_up_common", predict::get_mt_id_up_common,
            predict::get_mt_id_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("qleft_cate_top_common", "qleft_cate_top_common",
            predict::get_qleft_cate_top_common, predict::get_qleft_cate_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("qleft_cate_up_common", "qleft_cate_up_common",
            predict::get_qleft_cate_up_common, predict::get_qleft_cate_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("ssg_trade_top_common", "ssg_trade_top_common",
            predict::get_ssg_trade_top_common, predict::get_ssg_trade_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("ssg_trade_up_common", "ssg_trade_up_common",
            predict::get_ssg_trade_up_common, predict::get_ssg_trade_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("userid_top_common", "userid_top_common", predict::get_user_id_top_common,
            predict::get_user_id_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("userid_up_common", "userid_up_common", predict::get_user_id_up_common,
            predict::get_user_id_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("ideaid_top_common", "ideaid_top_common", predict::get_idea_id_top_common,
            predict::get_idea_id_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("ideaid_up_common", "ideaid_up_common", predict::get_idea_id_up_common,
            predict::get_idea_id_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("feed_ad_entity_tag_up_common", "feed_ad_entity_tag_up_common",
            predict::get_feed_ad_entity_tag_up_common, predict::get_feed_ad_entity_tag_up_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("feed_ad_entity_tag_top_common", "feed_ad_entity_tag_top_common",
            predict::get_feed_ad_entity_tag_top_common, predict::get_feed_ad_entity_tag_top_common_ad);
    FEEDAS_REG_EXTRACTOR_BOTH("zh_phone_num", "zh_phone_num", predict::get_zh_phone_num,
            predict::get_zh_phone_num_ad);
#undef FEEDAS_REG_EXTRACTOR_BOTH

#define FEEDAS_REG_EXTRACTOR(identifier, schema_key, extractor)\
    {\
        CHECK_STAT_FATAL((identifier != NULL), -1, \
            "identifier[%p] is NULL", identifier);\
        CHECK_STAT_FATAL((schema_key != NULL), -1, \
            "schema key[%p] is NULL", schema_key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(identifier, &sign), -1,\
            "failed to generate_key_sign for identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_mapping.set(sign, new SchemaExtractor(extractor)), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_key_mapping.set(sign, schema_key), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_idx_mapping.set(sign, _key_mapping.size() - 1), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
    }\

    /// start
    FEEDAS_REG_EXTRACTOR("baiduid", "baiduid", predict::get_baiduid)
    FEEDAS_REG_EXTRACTOR("ip", "ip", predict::get_ip)
    FEEDAS_REG_EXTRACTOR("ipv6", "ipv6", predict::get_ipv6)
    FEEDAS_REG_EXTRACTOR("user_agent_wise", "user_agent_wise", predict::get_user_agent_wise)
    FEEDAS_REG_EXTRACTOR("wbwsid", "wbwsid", predict::get_wbwsid)
    FEEDAS_REG_EXTRACTOR("refer_wise", "refer_wise", predict::get_refer_wise)
    FEEDAS_REG_EXTRACTOR("passport_id", "passport_id", predict::get_passport_id)
    FEEDAS_REG_EXTRACTOR("wpt", "wpt", predict::get_wpt)
    FEEDAS_REG_EXTRACTOR("cuid", "cuid", predict::get_cuid)
    FEEDAS_REG_EXTRACTOR("uid_embed", "uid_embed", predict::get_uid_embed)
    FEEDAS_REG_EXTRACTOR("portrait_tag", "portrait_tag", predict::get_portrait_tag)
    FEEDAS_REG_EXTRACTOR("wosid", "wosid", predict::get_wosid)
    FEEDAS_REG_EXTRACTOR("tower_tag", "tower_tag", predict::get_tower_tag)
    FEEDAS_REG_EXTRACTOR("wnettype", "wnettype", predict::get_wnettype)
    FEEDAS_REG_EXTRACTOR("screenwidth", "screenwidth", predict::get_screenwidth)
    FEEDAS_REG_EXTRACTOR("screenheight", "screenheight", predict::get_screenheight)
    FEEDAS_REG_EXTRACTOR("page_no", "page_no", predict::get_page_no)
    FEEDAS_REG_EXTRACTOR("gender_id", "gender_id", predict::get_gender_id)
    FEEDAS_REG_EXTRACTOR("age_id", "age_id", predict::get_age_id)
    FEEDAS_REG_EXTRACTOR("long_term_query", "long_term_query", predict::get_long_term_query)
    FEEDAS_REG_EXTRACTOR("wise_interest_list", "wise_interest_list", 
            predict::get_wise_interest_list)
    FEEDAS_REG_EXTRACTOR("gs_wise_multi_preq", "gs_wise_multi_preq", 
            predict::get_gs_wise_multi_preq)
    FEEDAS_REG_EXTRACTOR("gs_wise_session_seq", 
            "gs_wise_session_seq", predict::get_gs_wise_session_seq)
    FEEDAS_REG_EXTRACTOR("gs_wise_term_list", 
            "gs_wise_term_list", predict::get_gs_wise_term_list)
    FEEDAS_REG_EXTRACTOR("ex_list", "ex_list", predict::get_ex_list) // to be deleted
    FEEDAS_REG_EXTRACTOR("day_hour", "day_hour", predict::get_day_hour)
    FEEDAS_REG_EXTRACTOR("holiday", "holiday", predict::get_holiday)
    FEEDAS_REG_EXTRACTOR("cur_time", "cur_time", predict::get_cur_time)
    FEEDAS_REG_EXTRACTOR("time_list_wise", "time_list_wise", predict::get_time_list_wise)
    FEEDAS_REG_EXTRACTOR("query_minning_strategy", 
            "query_minning_strategy", predict::get_query_minning_strategy)
    FEEDAS_REG_EXTRACTOR("query_tradeid", "query_tradeid", predict::get_query_tradeid)
    FEEDAS_REG_EXTRACTOR("refresh_count", "refresh_count", predict::get_refresh_count)
    FEEDAS_REG_EXTRACTOR("asq_shallow_refresh_state", "asq_shallow_refresh_state", 
            predict::get_asq_shallow_refresh_state)
    FEEDAS_REG_EXTRACTOR("asq_shallow_refresh_count", "asq_shallow_refresh_count", 
            predict::get_asq_shallow_refresh_count)
    FEEDAS_REG_EXTRACTOR("asq_shallow_rank", "asq_shallow_rank", predict::get_asq_shallow_rank)
    FEEDAS_REG_EXTRACTOR("feed_adv_position_change_reason", "feed_adv_position_change_reason", 
            predict::get_feed_adv_position_change_reason)
    FEEDAS_REG_EXTRACTOR("session_refresh", "session_refresh", predict::get_session_refresh)
    FEEDAS_REG_EXTRACTOR("ad_session", "ad_session", predict::get_ad_session)
    FEEDAS_REG_EXTRACTOR("last_refresh2now", "last_refresh2now",
            predict::get_last_refresh2now)
    FEEDAS_REG_EXTRACTOR("session_start2now", "session_start2now",
            predict::get_session_start2now)
    FEEDAS_REG_EXTRACTOR("is_immersive_play", "is_immersive_play",
            predict::get_is_immersive_play)
    FEEDAS_REG_EXTRACTOR("trade2", "trade2", predict::get_trade2)
    FEEDAS_REG_EXTRACTOR("shoubai_longitude", "shoubai_longitude",
            predict::get_shoubai_longitude)
    FEEDAS_REG_EXTRACTOR("shoubai_latitude", "shoubai_latitude",
            predict::get_shoubai_latitude)
    FEEDAS_REG_EXTRACTOR("coordinate_type", "coordinate_type",
            predict::get_coordinate_type)
    FEEDAS_REG_EXTRACTOR("unsigned_poi_name", "unsigned_poi_name",
            predict::get_unsigned_poi_name)
    FEEDAS_REG_EXTRACTOR("video_sign", "video_sign", predict::get_video_sign)
    FEEDAS_REG_EXTRACTOR("feed_interest_info", "feed_interest_info",
            predict::get_feed_interest_info)
    FEEDAS_REG_EXTRACTOR("upin_interest_info", "upin_interest_info",
            predict::get_upin_interest_info)
    FEEDAS_REG_EXTRACTOR("long_total_status", "long_total_status", predict::get_long_total_status)
    FEEDAS_REG_EXTRACTOR("long_ideaid_status", "long_ideaid_status", predict::get_long_ideaid_status)
    FEEDAS_REG_EXTRACTOR("long_mtid_status", "long_mtid_status", predict::get_long_mtid_status)
    FEEDAS_REG_EXTRACTOR("long_cmatch_status", "long_cmatch_status", predict::get_long_cmatch_status)
    FEEDAS_REG_EXTRACTOR("long_rank_status", "long_rank_status", predict::get_long_rank_status)
    FEEDAS_REG_EXTRACTOR("long_cmatch_rank_status", "long_cmatch_rank_status", predict::get_long_cmatch_rank_status)
    FEEDAS_REG_EXTRACTOR("long_word_status", "long_word_status", predict::get_long_word_status)
    FEEDAS_REG_EXTRACTOR("long_trade1_status", "long_trade1_status", predict::get_long_trade1_status)
    FEEDAS_REG_EXTRACTOR("long_trade2_status", "long_trade2_status", predict::get_long_trade2_status)
    FEEDAS_REG_EXTRACTOR("long_trade3_status", "long_trade3_status", predict::get_long_trade3_status)
    FEEDAS_REG_EXTRACTOR("long_brand_status", "long_brand_status", predict::get_long_brand_status)
    FEEDAS_REG_EXTRACTOR("long_title_term_status", "long_title_term_status", predict::get_long_title_term_status)
    FEEDAS_REG_EXTRACTOR("long_new_trade1_status", "long_new_trade1_status", predict::get_long_new_trade1_status)
    FEEDAS_REG_EXTRACTOR("long_new_trade2_status", "long_new_trade2_status", predict::get_long_new_trade2_status)

    //feedxq 详情页q
    FEEDAS_REG_EXTRACTOR("news_sub_category", "news_sub_category", predict::get_news_sub_category)
    FEEDAS_REG_EXTRACTOR("content_title", "content_title", predict::get_content_title)
    FEEDAS_REG_EXTRACTOR("news_category", "news_category", predict::get_news_category)
    
    // feedctrq
    FEEDAS_REG_EXTRACTOR("cn", "cn", predict::get_cn)
    FEEDAS_REG_EXTRACTOR("cid", "cid", predict::get_cid)
    FEEDAS_REG_EXTRACTOR("pid", "pid", predict::get_pid)
    FEEDAS_REG_EXTRACTOR("flow_type", "flow_type", predict::get_flow_type)
    FEEDAS_REG_EXTRACTOR("query_trade", "query_trade", predict::get_query_trade)
    FEEDAS_REG_EXTRACTOR("real_cmatch", "cmatch", predict::get_real_cmatch)
    FEEDAS_REG_EXTRACTOR("roiq_cmatch", "cmatch", predict::get_roiq_cmatch)
    FEEDAS_REG_EXTRACTOR("eshow_convq_cmatch", "cmatch", predict::get_eshow_convq_cmatch)
    FEEDAS_REG_EXTRACTOR("query_profile", "query_profile", predict::get_query_profile)
    FEEDAS_REG_EXTRACTOR("cookieid", "cookieid", predict::get_cookieid)
    FEEDAS_REG_EXTRACTOR("ui_url", "ui_url", predict::get_ui_url)
    FEEDAS_REG_EXTRACTOR("refer", "refer", predict::get_refer)
    FEEDAS_REG_EXTRACTOR("multi_preq", "multi_preq", predict::get_multi_preq)
    FEEDAS_REG_EXTRACTOR("passport", "passport", predict::get_passport_id)
    FEEDAS_REG_EXTRACTOR("title", "title", predict::get_title)
    FEEDAS_REG_EXTRACTOR("ocpc_lab_status", "ocpc_lab_status", predict::get_ocpc_lab_status)
    FEEDAS_REG_EXTRACTOR("ocpc_plus_strategy_type", "ocpc_plus_strategy_type", predict::get_ocpc_plus_strategy_type)
    FEEDAS_REG_EXTRACTOR("mining_type", "mining_type", predict::get_mining_type)

    FEEDAS_REG_EXTRACTOR("userid", "userid", predict::get_userid)
    FEEDAS_REG_EXTRACTOR("planid", "planid", predict::get_planid)
    FEEDAS_REG_EXTRACTOR("ideaid", "ideaid", predict::get_ideaid)
    FEEDAS_REG_EXTRACTOR("tradeid", "tradeid", predict::get_tradeid)
    FEEDAS_REG_EXTRACTOR("unitid", "unitid", predict::get_unitid)
    FEEDAS_REG_EXTRACTOR("wordid", "wordid", predict::get_wordid)
    FEEDAS_REG_EXTRACTOR("bidword", "bidword", predict::get_bidword)
    FEEDAS_REG_EXTRACTOR("desc", "desc", predict::get_desc)
    FEEDAS_REG_EXTRACTOR("desc2", "desc2", predict::get_desc2)
    FEEDAS_REG_EXTRACTOR("intent", "intent", predict::get_intent)
    FEEDAS_REG_EXTRACTOR("feed_ad_flag", "feed_ad_flag", predict::get_feed_ad_flag)
    FEEDAS_REG_EXTRACTOR("match_type", "match_type", predict::get_match_type)
    FEEDAS_REG_EXTRACTOR("word_type", "word_type", predict::get_word_type)
    FEEDAS_REG_EXTRACTOR("word", "word", predict::get_word)
    FEEDAS_REG_EXTRACTOR("word_branch", "word_branch", predict::get_word_branch)
    FEEDAS_REG_EXTRACTOR("mt_id", "mt_id", predict::get_mt_id)

    //added by shaomingrui01
    FEEDAS_REG_EXTRACTOR("ocpc_bid", "ocpc_bid", predict::get_ocpc_bid)
    FEEDAS_REG_EXTRACTOR("winfoid", "winfoid", predict::get_winfoid)
    FEEDAS_REG_EXTRACTOR("tieba_context_tid", "tieba_context_tid", predict::get_tieba_context_tid)
    FEEDAS_REG_EXTRACTOR("tieba_context_fname", "tieba_context_fname", predict::get_tieba_context_fname)
    FEEDAS_REG_EXTRACTOR("tieba_context_title", "tieba_context_title", predict::get_tieba_context_title)
    FEEDAS_REG_EXTRACTOR("tieba_context_desc", "tieba_context_desc", predict::get_tieba_context_desc)
    FEEDAS_REG_EXTRACTOR("tieba_context_author", "tieba_context_author", predict::get_tieba_context_author)
    FEEDAS_REG_EXTRACTOR("tieba_context_video", "tieba_context_video", predict::get_tieba_context_video)

    // added by liupeisen
    FEEDAS_REG_EXTRACTOR("mt_type", "mt_type", predict::get_mt_type)
    FEEDAS_REG_EXTRACTOR("action_type", "action_type", predict::get_action_type)

    FEEDAS_REG_EXTRACTOR("ori_mtid", "ori_mtid", predict::get_ori_mtid);
    FEEDAS_REG_EXTRACTOR("user_freshness", "user_freshness", predict::get_user_freshness);
    FEEDAS_REG_EXTRACTOR("total_profile", "total_profile", predict::get_total_profile);
    FEEDAS_REG_EXTRACTOR("fid_profile", "fid_profile", predict::get_fid_profile);
    FEEDAS_REG_EXTRACTOR("category_profile", "category_profile", predict::get_category_profile);
    FEEDAS_REG_EXTRACTOR("tag_profile", "tag_profile", predict::get_tag_profile);
    FEEDAS_REG_EXTRACTOR("site_profile", "site_profile", predict::get_site_profile);
    FEEDAS_REG_EXTRACTOR("ideaid_profile", "ideaid_profile", predict::get_ideaid_profile);
    FEEDAS_REG_EXTRACTOR("mtid_profile", "mtid_profile", predict::get_mtid_profile);
    FEEDAS_REG_EXTRACTOR("cmatch_profile", "cmatch_profile", predict::get_cmatch_profile);
    FEEDAS_REG_EXTRACTOR("rank_profile", "rank_profile", predict::get_rank_profile);
    FEEDAS_REG_EXTRACTOR("cmatch_rank_profile", "cmatch_rank_profile", predict::get_cmatch_rank_profile);
    FEEDAS_REG_EXTRACTOR("title_profile", "title_profile", predict::get_title_profile);
    FEEDAS_REG_EXTRACTOR("word_profile", "word_profile", predict::get_word_profile);
    // added by zhangyule01
    FEEDAS_REG_EXTRACTOR("fake_transtype", "fake_transtype", predict::get_fake_transtype);
    FEEDAS_REG_EXTRACTOR("user_level", "user_level", predict::get_user_level);
    FEEDAS_REG_EXTRACTOR("transtype_tag", "transtype_tag", predict::get_transtype_tag);
    FEEDAS_REG_EXTRACTOR("transtype_shop_tag", "transtype_shop_tag", predict::get_transtype_shop_tag);
    FEEDAS_REG_EXTRACTOR("transtype_shop_jili_tag", "transtype_shop_jili_tag", predict::get_transtype_shop_jili_tag);
    FEEDAS_REG_EXTRACTOR("transtype_coldtu_tag", "transtype_coldtu_tag", predict::get_transtype_coldtu_tag);
    FEEDAS_REG_EXTRACTOR("level_transtype_tag", "level_transtype_tag", predict::get_level_transtype_tag);
    FEEDAS_REG_EXTRACTOR("deep_level_transtype_tag", "deep_level_transtype_tag", predict::get_deep_level_transtype_tag);
    FEEDAS_REG_EXTRACTOR("transtype_flow_tag", "transtype_flow_tag", predict::get_transtype_flow_tag);
    FEEDAS_REG_EXTRACTOR("coec_unitid_cvr", "coec_unitid_cvr", predict::get_coec_unitid_cvr);
    FEEDAS_REG_EXTRACTOR("coec_transtype_trade2_cmatch_cvr", "coec_transtype_trade2_cmatch_cvr",
            predict::get_coec_transtype_trade2_cmatch_cvr);
    FEEDAS_REG_EXTRACTOR("trade1", "trade1", predict::get_trade1);
    FEEDAS_REG_EXTRACTOR("app_trade1", "app_trade1", predict::get_app_trade1);
    FEEDAS_REG_EXTRACTOR("app_trade2", "app_trade2", predict::get_app_trade2);
    FEEDAS_REG_EXTRACTOR("site_trade", "site_trade", predict::get_site_trade);
    FEEDAS_REG_EXTRACTOR("sdk_v", "sdk_v", predict::get_kaiwu_sdk_version);
    FEEDAS_REG_EXTRACTOR("new_ttp", "new_ttp", predict::get_new_ttp);
    FEEDAS_REG_EXTRACTOR("bes_brand", "bes_brand", predict::get_bes_brand);
    FEEDAS_REG_EXTRACTOR("img_tag", "img_tag", predict::get_img_tag);
    FEEDAS_REG_EXTRACTOR("com_idea_id", "com_idea_id", predict::get_com_idea_id);
    FEEDAS_REG_EXTRACTOR("img_category", "img_category", predict::get_img_category);
    FEEDAS_REG_EXTRACTOR("bes_brand_format", "bes_brand_format", predict::get_bes_brand_format);
    FEEDAS_REG_EXTRACTOR("bes_level", "bes_level", predict::get_bes_level);
    FEEDAS_REG_EXTRACTOR("ori_bes_level", "bes_level", predict::get_ori_bes_level);
    FEEDAS_REG_EXTRACTOR("bes_tu_trade", "bes_tu_trade", predict::get_tu_trade);
    FEEDAS_REG_EXTRACTOR("bes_tu_app_name", "bes_tu_app_name", predict::get_tu_app_name);
    FEEDAS_REG_EXTRACTOR("bes_tu_ud_trade", "bes_tu_ud_trade", predict::get_tu_ud_trade);
    FEEDAS_REG_EXTRACTOR("bes_tu_scene_tag1", "bes_tu_scene_tag1", predict::get_tu_scene_tag1);
    FEEDAS_REG_EXTRACTOR("bes_tu_scene_tag2", "bes_tu_scene_tag2", predict::get_tu_scene_tag2);
    FEEDAS_REG_EXTRACTOR("bes_tu_scene_tag3", "bes_tu_scene_tag3", predict::get_tu_scene_tag3);
    FEEDAS_REG_EXTRACTOR("bes_tu_scene_tag4", "bes_tu_scene_tag4", predict::get_tu_scene_tag4);
    FEEDAS_REG_EXTRACTOR("tu", "tu", predict::get_tu);
    FEEDAS_REG_EXTRACTOR("app_sid", "app_sid", predict::get_app_sid);
    FEEDAS_REG_EXTRACTOR("bes_sdkv", "bes_sdkv", predict::get_bes_sdkv);

    //added by wangwenjing05
    FEEDAS_REG_EXTRACTOR("bes_deviceid_pv", "bes_deviceid_pv", predict::get_bes_deviceid_pv);
    FEEDAS_REG_EXTRACTOR("bes_deviceid_pv_group10", "bes_deviceid_pv_group10", predict::get_bes_deviceid_pv_group10);
    FEEDAS_REG_EXTRACTOR("bes_deviceid_pv_group100", "bes_deviceid_pv_group100", predict::get_bes_deviceid_pv_group100);
    FEEDAS_REG_EXTRACTOR("data_src", "data_src", predict::get_bes_data_src);
    FEEDAS_REG_EXTRACTOR("gt_interest_activelevel", "gt_interest_activelevel", predict::get_gt_interest_activelevel);
    FEEDAS_REG_EXTRACTOR("gt_active_applist", "gt_active_applist", predict::get_gt_active_applist);
    FEEDAS_REG_EXTRACTOR("gt_social_active_pattern", "gt_social_active_pattern", predict::get_gt_social_active_pattern);
    FEEDAS_REG_EXTRACTOR("gt_game_active_pattern", "gt_game_active_pattern", predict::get_gt_game_active_pattern);
    FEEDAS_REG_EXTRACTOR("gt_finance_active_pattern", "gt_finance_active_pattern", predict::get_gt_finance_active_pattern);
    FEEDAS_REG_EXTRACTOR("gt_education_active_pattern", "gt_education_active_pattern", predict::get_gt_education_active_pattern);
    FEEDAS_REG_EXTRACTOR("url_from_json", "url_from_json", predict::get_url_from_json);
    FEEDAS_REG_EXTRACTOR("videoid_from_json", "videoid_from_json", predict::get_videoid_from_json);
    FEEDAS_REG_EXTRACTOR("adappid_from_json_apkname", "adappid_from_json_apkname", predict::get_adappid_from_json_apkname);
    FEEDAS_REG_EXTRACTOR("cache_type", "cache_type", predict::get_cache_type);
    FEEDAS_REG_EXTRACTOR("media_pv", "media_pv", predict::get_media_pv);

    FEEDAS_REG_EXTRACTOR("tu_material_type", "tu_material_type", predict::get_tu_material_type);
    FEEDAS_REG_EXTRACTOR("tu_inventory_type", "tu_inventory_type", predict::get_tu_inventory_type);
    FEEDAS_REG_EXTRACTOR("tu_style_type", "tu_style_type", predict::get_tu_style_type);
    FEEDAS_REG_EXTRACTOR("app_daus", "app_daus", predict::get_app_daus);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_finance", "install_gtapplist_finance", predict::get_install_gtapplist_finance);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_social", "install_gtapplist_social", predict::get_install_gtapplist_social);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_game", "install_gtapplist_game", predict::get_install_gtapplist_game);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_education", "install_gtapplist_education", predict::get_install_gtapplist_education);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_shopping", "install_gtapplist_shopping", predict::get_install_gtapplist_shopping);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_reading", "install_gtapplist_reading", predict::get_install_gtapplist_reading);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_tools", "install_gtapplist_tools", predict::get_install_gtapplist_tools);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_redenvelope", "install_gtapplist_redenvelope", predict::get_install_gtapplist_redenvelope);
    FEEDAS_REG_EXTRACTOR("install_gtapplist_entertainment", "install_gtapplist_entertainment", predict::get_install_gtapplist_entertainment);

    FEEDAS_REG_EXTRACTOR("install_gttradelist_trade1", "install_gttradelist_trade1", predict::get_install_gttradelist_trade1);
    FEEDAS_REG_EXTRACTOR("install_gttradelist_trade2", "install_gttradelist_trade2", predict::get_install_gttradelist_trade2);

    // sdk data
    FEEDAS_REG_EXTRACTOR("screen_width", "screen_width", predict::get_screen_width);
    FEEDAS_REG_EXTRACTOR("screen_height", "screen_height", predict::get_screen_height);
    FEEDAS_REG_EXTRACTOR("screen_density", "screen_density", predict::get_screen_density);
    FEEDAS_REG_EXTRACTOR("device_memory_size", "device_memory_size", predict::get_device_memory_size);
    FEEDAS_REG_EXTRACTOR("left_memory_size", "left_memory_size", predict::get_left_memory_size);
    FEEDAS_REG_EXTRACTOR("carrier_id", "carrier_id", predict::get_carrier_id);
    FEEDAS_REG_EXTRACTOR("contents_level1", "contents_level1", predict::get_contents_level1);
    FEEDAS_REG_EXTRACTOR("contents_level2", "contents_level2", predict::get_contents_level2);
    FEEDAS_REG_EXTRACTOR("user_info_fav_book", "user_info_fav_book", predict::get_user_info_fav_book);
    FEEDAS_REG_EXTRACTOR("screen_density_raw", "screen_density_raw", predict::get_screen_density_raw);
    FEEDAS_REG_EXTRACTOR("device_memory_size_raw", "device_memory_size_raw", predict::get_device_memory_size_raw);
    FEEDAS_REG_EXTRACTOR("left_memory_size_raw", "left_memory_size_raw", predict::get_left_memory_size_raw);
    FEEDAS_REG_EXTRACTOR("carrier_id_raw", "carrier_id_raw", predict::get_carrier_id_raw);

    // added by gaoyuan28
    FEEDAS_REG_EXTRACTOR("iad_applist_appid", "iad_applist_appid", predict::get_iad_applist_appid);
    FEEDAS_REG_EXTRACTOR("iad_applist_appid_isin", "iad_applist_appid_isin", predict::get_iad_applist_appid_isin);
    FEEDAS_REG_EXTRACTOR("gt_applist_isin", "gt_applist_isin", predict::get_gt_applist_isin);
    FEEDAS_REG_EXTRACTOR("bes_cur_cn_profile_clk", "bes_cur_cn_profile_clk", predict::get_bes_cur_cn_profile_clk);
    FEEDAS_REG_EXTRACTOR("bes_cur_media_category_profile_clk", "bes_cur_media_category_profile_clk", predict::get_bes_cur_media_category_profile_clk);
    FEEDAS_REG_EXTRACTOR("bes_cur_tu_profile_clk_list", "bes_cur_tu_profile_clk_list", predict::get_bes_cur_tu_profile_clk_list);
    FEEDAS_REG_EXTRACTOR("bes_cur_media_id_profile_clk_list", "bes_cur_media_id_profile_clk_list", predict::get_bes_cur_media_id_profile_clk_list);
    FEEDAS_REG_EXTRACTOR("cur_app_isactive3", "cur_app_isactive3", predict::get_cur_app_isactive3);
    FEEDAS_REG_EXTRACTOR("cur_app_activedays3", "cur_app_activedays3", predict::get_cur_app_activedays3);
    FEEDAS_REG_EXTRACTOR("cur_app_activedays90", "cur_app_activedays90", predict::get_cur_app_activedays90);
    FEEDAS_REG_EXTRACTOR("bes_realtime_expand_info_cmatch", "bes_realtime_expand_info_cmatch", predict::get_bes_realtime_expand_info_cmatch);
    FEEDAS_REG_EXTRACTOR("bes_realtime_expand_info_tu", "bes_realtime_expand_info_tu", predict::get_bes_realtime_expand_info_tu);
    FEEDAS_REG_EXTRACTOR("bes_realtime_expand_info_appsid", "bes_realtime_expand_info_appsid", predict::get_bes_realtime_expand_info_appsid);
    FEEDAS_REG_EXTRACTOR("bes_realtime_expand_info_userid", "bes_realtime_expand_info_userid", predict::get_bes_realtime_expand_info_userid);
    FEEDAS_REG_EXTRACTOR("bes_realtime_expand_info_ideaid", "bes_realtime_expand_info_ideaid", predict::get_bes_realtime_expand_info_ideaid);
    FEEDAS_REG_EXTRACTOR("bes_ctrq_split_tower_tag", "bes_ctrq_split_tower_tag", predict::get_bes_ctrq_split_tower_tag);
    FEEDAS_REG_EXTRACTOR("tu_userid_8h_profile", "tu_userid_8h_profile", predict::get_tu_userid_8h_profile);
    FEEDAS_REG_EXTRACTOR("tu_userid_4h_profile", "tu_userid_4h_profile", predict::get_tu_userid_4h_profile);
    FEEDAS_REG_EXTRACTOR("tu_userid_2h_profile", "tu_userid_2h_profile", predict::get_tu_userid_2h_profile);
    FEEDAS_REG_EXTRACTOR("tu_userid_1h_profile", "tu_userid_1h_profile", predict::get_tu_userid_1h_profile);
    FEEDAS_REG_EXTRACTOR("tu_unitid_8h_profile", "tu_unitid_8h_profile", predict::get_tu_unitid_8h_profile);
    FEEDAS_REG_EXTRACTOR("tu_unitid_4h_profile", "tu_unitid_4h_profile", predict::get_tu_unitid_4h_profile);
    FEEDAS_REG_EXTRACTOR("tu_unitid_2h_profile", "tu_unitid_2h_profile", predict::get_tu_unitid_2h_profile);
    FEEDAS_REG_EXTRACTOR("tu_unitid_1h_profile", "tu_unitid_1h_profile", predict::get_tu_unitid_1h_profile);
    
    // added by lvzhihao
    FEEDAS_REG_EXTRACTOR("new_transtype_tag", "new_transtype_tag", predict::get_new_transtype_tag);
    FEEDAS_REG_EXTRACTOR("remainq_transtype_tag", "remainq_transtype_tag", predict::get_remainq_transtype_tag);
    FEEDAS_REG_EXTRACTOR("dev_sale_price", "dev_sale_price", predict::get_dev_sale_price);
    FEEDAS_REG_EXTRACTOR("dev_cur_price", "dev_cur_price", predict::get_dev_cur_price);
    FEEDAS_REG_EXTRACTOR("dev_month_gap", "dev_month_gap", predict::get_dev_month_gap);
    FEEDAS_REG_EXTRACTOR("dev_entity_clk_1m_profile", "dev_entity_clk_1m_profile", predict::get_dev_entity_clk_1m_profile);
    FEEDAS_REG_EXTRACTOR("dev_entity_cv_1m_profile", "dev_entity_cv_1m_profile", predict::get_dev_entity_cv_1m_profile);
    FEEDAS_REG_EXTRACTOR("dev_entity_clk_1m_cate_profile", "dev_entity_clk_1m_cate_profile", predict::get_dev_entity_clk_1m_cate_profile);
    FEEDAS_REG_EXTRACTOR("dev_entity_cv_1m_cate_profile", "dev_entity_cv_1m_cate_profile", predict::get_dev_entity_cv_1m_cate_profile);
    FEEDAS_REG_EXTRACTOR("besctrq_cache_stat_truncate", "besctrq_cache_stat_truncate", predict::get_besctrq_cache_stat_truncate);
    FEEDAS_REG_EXTRACTOR("address_level", "address_level", predict::get_address_level);
    FEEDAS_REG_EXTRACTOR("operator", "operator", predict::get_operator);
    FEEDAS_REG_EXTRACTOR("k_entity", "k_entity", predict::get_k_entity);    
    FEEDAS_REG_EXTRACTOR("k_root_cate", "k_root_cate", predict::get_k_root_cate);
    FEEDAS_REG_EXTRACTOR("k_leaf_cate", "k_leaf_cate", predict::get_k_leaf_cate);
    FEEDAS_REG_EXTRACTOR("appsid_media_type_v1", "appsid_media_type_v1", predict::get_appsid_media_type_v1);
    FEEDAS_REG_EXTRACTOR("appsid_sub_media_type_v1", "appsid_sub_media_type_v1", predict::get_appsid_sub_media_type_v1); 
    FEEDAS_REG_EXTRACTOR("appsid_is_wz_v1", "appsid_is_wz_v1", predict::get_appsid_is_wz_v1);
    FEEDAS_REG_EXTRACTOR("bes_userid_type", "bes_userid_type", predict::get_bes_userid_type);
    FEEDAS_REG_EXTRACTOR("bes_sub_userid_type", "bes_sub_userid_type", predict::get_bes_sub_userid_type);
    FEEDAS_REG_EXTRACTOR("bes_is_userid_wz", "bes_is_userid_wz", predict::get_bes_is_userid_wz);
    FEEDAS_REG_EXTRACTOR("image_entity", "image_entity", predict::get_image_entity);
    FEEDAS_REG_EXTRACTOR("image_category_2rd", "image_category_2rd", predict::get_image_category_2rd);
    FEEDAS_REG_EXTRACTOR("image_category_3rd", "image_category_3rd", predict::get_image_category_3rd);
    FEEDAS_REG_EXTRACTOR("ocr_filter_text", "ocr_filter_text", predict::get_ocr_filter_text);
    FEEDAS_REG_EXTRACTOR("ocr_raw_text", "ocr_raw_text", predict::get_ocr_raw_text);
    FEEDAS_REG_EXTRACTOR("apk_name_from_json", "apk_name_from_json", predict::get_apk_name_from_json);
    FEEDAS_REG_EXTRACTOR("huawei_kw", "huawei_kw", predict::get_huawei_kw);
    FEEDAS_REG_EXTRACTOR("new_trade_point", "new_trade_point", predict::get_new_trade_point);
    FEEDAS_REG_EXTRACTOR("new_trade_entity", "new_trade_entity", predict::get_new_trade_entity);
    FEEDAS_REG_EXTRACTOR("is_new_trade", "is_new_trade", predict::get_is_new_trade);
    FEEDAS_REG_EXTRACTOR("appsid_matrix", "appsid_matrix", predict::get_appsid_matrix);
    FEEDAS_REG_EXTRACTOR("appsid_trade_1st", "appsid_trade_1st", predict::get_appsid_trade_1st);
    FEEDAS_REG_EXTRACTOR("appsid_trade_2nd", "appsid_trade_2nd", predict::get_appsid_trade_2nd);


    // added by fanmengzhen 
    FEEDAS_REG_EXTRACTOR("item_url_from_json", "item_url_from_json", predict::get_item_url_from_json);
    FEEDAS_REG_EXTRACTOR("video_url_from_json", "video_url_from_json", predict::get_video_url_from_json);
    
    // added by zhangweidong04
    FEEDAS_REG_EXTRACTOR("cur_bes_cn_profile", "cur_bes_cn_profile", predict::get_cur_bes_cn_profile);
    FEEDAS_REG_EXTRACTOR("cur_bes_tu_profile", "cur_bes_tu_profile", predict::get_cur_bes_tu_profile);
    FEEDAS_REG_EXTRACTOR("cur_bes_media_id_profile", "cur_bes_media_id_profile", predict::get_cur_bes_media_id_profile);
    FEEDAS_REG_EXTRACTOR("cur_bes_ideaid_profile", "cur_bes_ideaid_profile", predict::get_cur_bes_ideaid_profile); 
    FEEDAS_REG_EXTRACTOR("bes_mtj_title_term_7day_profile", "bes_mtj_title_term_7day_profile", predict::get_bes_mtj_title_term_7day_profile);


    // added by lijingling
    FEEDAS_REG_EXTRACTOR("ssg_trade", "ssg_trade", predict::get_ssg_trade);
    
    // added by lilu19
    FEEDAS_REG_EXTRACTOR("meg_trade", "meg_trade", predict::get_meg_trade);

    // added by yuanguorui
    FEEDAS_REG_EXTRACTOR("is_baidulite", "is_baidulite", predict::get_baidulite);

    // added by yuchengchao
    FEEDAS_REG_EXTRACTOR("store_id", "store_id", predict::get_store_id);

    // add by hubinfeng fix asq refer user_agent cur_time一致性问题
    FEEDAS_REG_EXTRACTOR("ns_refer", "ns_refer", predict::get_ns_refer);
    FEEDAS_REG_EXTRACTOR("ns_user_agent", "ns_user_agent", predict::get_ns_user_agent);
    FEEDAS_REG_EXTRACTOR("new_cur_time", "new_cur_time", predict::get_new_cur_time);

    // add by wangyabin01
    FEEDAS_REG_EXTRACTOR("tu_for_pair", "tu_for_pair", predict::get_tu_for_pair);
    FEEDAS_REG_EXTRACTOR("appsid_for_pair", "appsid_for_pair", predict::get_appsid_for_pair);

    FEEDAS_REG_EXTRACTOR("video_s_mmdict", "video_s_mmdict", predict::get_video_s_mmdict);
    FEEDAS_REG_EXTRACTOR("video_m_mmdict", "video_m_mmdict", predict::get_video_m_mmdict);
    FEEDAS_REG_EXTRACTOR("video_l_mmdict", "video_l_mmdict", predict::get_video_l_mmdict);

    FEEDAS_REG_EXTRACTOR("title_s_mmdict", "title_s_mmdict", predict::get_title_s_mmdict);
    FEEDAS_REG_EXTRACTOR("title_m_mmdict", "title_m_mmdict", predict::get_title_m_mmdict);
    FEEDAS_REG_EXTRACTOR("title_l_mmdict", "title_l_mmdict", predict::get_title_l_mmdict);

    FEEDAS_REG_EXTRACTOR("vid_brightness", "vid_brightness", predict::get_vid_brightness);
    FEEDAS_REG_EXTRACTOR("vid_gender", "vid_gender", predict::get_vid_gender);
    FEEDAS_REG_EXTRACTOR("vid_age", "vid_age", predict::get_vid_age);
    FEEDAS_REG_EXTRACTOR("vid_format", "vid_format", predict::get_vid_format);
    FEEDAS_REG_EXTRACTOR("vid_price_advantage", "vid_price_advantage", predict::get_vid_price_advantage);
    FEEDAS_REG_EXTRACTOR("vid_sell_point", "vid_sell_point", predict::get_vid_sell_point);
    FEEDAS_REG_EXTRACTOR("vid_introduction_method", "vid_introduction_method", predict::get_vid_introduction_method);
    FEEDAS_REG_EXTRACTOR("vid_ending", "vid_ending", predict::get_vid_ending);
    FEEDAS_REG_EXTRACTOR("vid_marketing", "vid_marketing", predict::get_vid_marketing);

    FEEDAS_REG_EXTRACTOR("query_kaiwu_intent", "query_kaiwu_intent", \
            predict::get_query_kaiwu_intent);
    FEEDAS_REG_EXTRACTOR("behavior_source_kaiwu_intent", "behavior_source_kaiwu_intent", predict::get_behavior_source_kaiwu_intent);
    FEEDAS_REG_EXTRACTOR("kaiwu_30day_wise_query", "kaiwu_30day_wise_query", predict::get_kaiwu_30day_wise_query);

    FEEDAS_REG_EXTRACTOR("gs_feed_session_seq", "gs_feed_session_seq", predict::get_gs_feed_session_seq);
    FEEDAS_REG_EXTRACTOR("gs_feed_time_list", "gs_feed_time_list", predict::get_gs_feed_time_list);
    FEEDAS_REG_EXTRACTOR("gs_feed_title_list", "gs_feed_title_list", predict::get_gs_feed_title_list);
    FEEDAS_REG_EXTRACTOR("gs_feed_multi_preq", "gs_feed_multi_preq", predict::get_gs_feed_multi_preq);
    FEEDAS_REG_EXTRACTOR("gs_feed_cat_his", "gs_feed_cat_his", predict::get_gs_feed_cat_his);
    FEEDAS_REG_EXTRACTOR("gs_feed_sub_cat_his", "gs_feed_sub_cat_his", predict::get_gs_feed_sub_cat_his);
    FEEDAS_REG_EXTRACTOR("gs_feed_video_cat_his", "gs_feed_video_cat_his", predict::get_gs_feed_video_cat_his);
    FEEDAS_REG_EXTRACTOR("gs_feed_video_sub_cat_his", "gs_feed_video_sub_cat_his", predict::get_gs_feed_video_sub_cat_his);
    FEEDAS_REG_EXTRACTOR("gs_feed_site_his", "gs_feed_site_his", predict::get_gs_feed_site_his);
    FEEDAS_REG_EXTRACTOR("gs_feed_pos_hist", "gs_feed_pos_hist", predict::get_gs_feed_pos_hist);
    FEEDAS_REG_EXTRACTOR("gs_feed_lda_ad", "gs_feed_lda_ad", predict::get_gs_feed_lda_ad);
    FEEDAS_REG_EXTRACTOR("gs_feed_lda_as", "gs_feed_lda_as", predict::get_gs_feed_lda_as);

    FEEDAS_REG_EXTRACTOR("brand", "brand", predict::get_brand);
    FEEDAS_REG_EXTRACTOR("user_lda_ad", "user_lda_ad", predict::get_user_lda_ad);
    FEEDAS_REG_EXTRACTOR("user_lda_news", "user_lda_news", predict::get_user_lda_news);
    FEEDAS_REG_EXTRACTOR("uid", "uid", predict::get_uid);
    FEEDAS_REG_EXTRACTOR("wbwsver", "wbwsver", predict::get_wbwsver);
    FEEDAS_REG_EXTRACTOR("speed", "speed", predict::get_speed);
    FEEDAS_REG_EXTRACTOR("wadptid", "wadptid", predict::get_wadptid);
    FEEDAS_REG_EXTRACTOR("phone_num", "phone_num", predict::get_phone_num);
    FEEDAS_REG_EXTRACTOR("wosver", "wosver", predict::get_wosver);
    FEEDAS_REG_EXTRACTOR("os_version", "os_version", predict::get_os_version);
    FEEDAS_REG_EXTRACTOR("coordinate", "coordinate", predict::get_coordinate);
    FEEDAS_REG_EXTRACTOR("co_sclk_w", "co_sclk_w", predict::get_co_sclk_w);
    FEEDAS_REG_EXTRACTOR("co_qry_sclk_w", "co_qry_sclk_w", predict::get_co_qry_sclk_w);
    FEEDAS_REG_EXTRACTOR("passp_sclk_w", "passp_sclk_w", predict::get_passp_sclk_w);
    FEEDAS_REG_EXTRACTOR("passp_sclk_p", "passp_sclk_p", predict::get_passp_sclk_p);
    FEEDAS_REG_EXTRACTOR("passp_qry_sclk_w", "passp_qry_sclk_w", predict::get_passp_qry_sclk_w);
    FEEDAS_REG_EXTRACTOR("passp_qry_sclk_p", "passp_qry_sclk_p", predict::get_passp_qry_sclk_p);
    FEEDAS_REG_EXTRACTOR("time_list", "time_list", predict::get_time_list);
    FEEDAS_REG_EXTRACTOR("session_seq", "session_seq", predict::get_session_seq);
    FEEDAS_REG_EXTRACTOR("term_list", "term_list", predict::get_term_list);
    FEEDAS_REG_EXTRACTOR("top_freq_ip", "top_freq_ip", predict::get_top_freq_ip);
    FEEDAS_REG_EXTRACTOR("top_freq_query", "top_freq_query", predict::get_top_freq_query);
    FEEDAS_REG_EXTRACTOR("as_url", "as_url", predict::get_as_url);
    FEEDAS_REG_EXTRACTOR("ad_url", "ad_url", predict::get_ad_url);

    FEEDAS_REG_EXTRACTOR("union_title_forum_id", "union_title_forum_id",
            predict::get_union_title_forum_id);
    FEEDAS_REG_EXTRACTOR("union_title_forum_name", "union_title_forum_name",
            predict::get_union_title_forum_name);
    FEEDAS_REG_EXTRACTOR("union_title_forum_dir", "union_title_forum_dir",
            predict::get_union_title_forum_dir);
    FEEDAS_REG_EXTRACTOR("union_title_forum_second_dir", "union_title_forum_second_dir",
            predict::get_union_title_forum_second_dir);
    FEEDAS_REG_EXTRACTOR("union_title_page_name", "union_title_page_name",
            predict::get_union_title_page_name);
    FEEDAS_REG_EXTRACTOR("union_title_thread_title", "union_title_thread_title",
            predict::get_union_title_thread_title);

    FEEDAS_REG_EXTRACTOR("title_hilight", "title_hilight", predict::get_title_hilight);
    FEEDAS_REG_EXTRACTOR("desc_hilight", "desc_hilight", predict::get_desc_hilight);
    FEEDAS_REG_EXTRACTOR("wmatch", "wmatch", predict::get_wmatch);

    //epvq 
    FEEDAS_REG_EXTRACTOR("kaiwu_education_profile", "kaiwu_education_profile", 
            predict::get_kaiwu_education_profile);
    FEEDAS_REG_EXTRACTOR("weekday", "weekday", predict::get_weekday);
    FEEDAS_REG_EXTRACTOR("hour", "hour", predict::get_day_hour);

    //clkq
    FEEDAS_REG_EXTRACTOR("target_url", "target_url", predict::get_target_url);
    FEEDAS_REG_EXTRACTOR("target_url_raw", "target_url_raw", predict::get_target_url_raw);

    // richq rl
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_0", "richq_rl_trade1_clk_0", predict::get_richq_rl_trade1_clk_0);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_1", "richq_rl_trade1_clk_1", predict::get_richq_rl_trade1_clk_1);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_2", "richq_rl_trade1_clk_2", predict::get_richq_rl_trade1_clk_2);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_3", "richq_rl_trade1_clk_3", predict::get_richq_rl_trade1_clk_3);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_4", "richq_rl_trade1_clk_4", predict::get_richq_rl_trade1_clk_4);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_5", "richq_rl_trade1_clk_5", predict::get_richq_rl_trade1_clk_5);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_6", "richq_rl_trade1_clk_6", predict::get_richq_rl_trade1_clk_6);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_7", "richq_rl_trade1_clk_7", predict::get_richq_rl_trade1_clk_7);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_8", "richq_rl_trade1_clk_8", predict::get_richq_rl_trade1_clk_8);
    FEEDAS_REG_EXTRACTOR("richq_rl_trade1_clk_9", "richq_rl_trade1_clk_9", predict::get_richq_rl_trade1_clk_9);

    // feedroiq
    FEEDAS_REG_EXTRACTOR("deep_trans_type", "deep_trans_type", predict::get_deep_trans_type);
    FEEDAS_REG_EXTRACTOR("deep_trade_id", "deep_trade_id", predict::get_deep_trade_id);
    FEEDAS_REG_EXTRACTOR("trans_type", "trans_type", predict::get_trans_type);
    FEEDAS_REG_EXTRACTOR("predict_trans_type", "trans_type", predict::get_predict_trans_type);
    FEEDAS_REG_EXTRACTOR("predict_dxd_trans_type", "trans_type", predict::get_predict_dxd_trans_type);
    FEEDAS_REG_EXTRACTOR("trans_form", "trans_form", predict::get_trans_form);
    FEEDAS_REG_EXTRACTOR("trans_id", "trans_id", predict::get_trans_id);
    FEEDAS_REG_EXTRACTOR("ocpc_trans_id", "ocpc_trans_id", predict::get_ocpc_trans_id);
    FEEDAS_REG_EXTRACTOR("ocpc_level", "ocpc_level", predict::get_ocpc_level);
    FEEDAS_REG_EXTRACTOR("app_pkg", "app_pkg", predict::get_app_pkg);
    FEEDAS_REG_EXTRACTOR("entity_id_new", "entity_id_new", predict::get_entity_id_new);

    FEEDAS_REG_EXTRACTOR("lp_title", "lp_title", predict::get_lp_title);
    FEEDAS_REG_EXTRACTOR("lp_keyword1", "lp_keyword1", predict::get_lp_keyword1);
    FEEDAS_REG_EXTRACTOR("lp_keyword2", "lp_keyword2", predict::get_lp_keyword2);
    FEEDAS_REG_EXTRACTOR("lp_download_number", "lp_download_number", predict::get_lp_download_number);
    FEEDAS_REG_EXTRACTOR("lp_recommendation", "lp_recommendation", predict::get_lp_recommendation);
    FEEDAS_REG_EXTRACTOR("lp_tags", "lp_tags", predict::get_lp_tags);
    FEEDAS_REG_EXTRACTOR("lp_score", "lp_score", predict::get_lp_score);
    FEEDAS_REG_EXTRACTOR("lp_comments", "lp_comments", predict::get_lp_comments);
    FEEDAS_REG_EXTRACTOR("lp_num_of_comments", "lp_num_of_comments", predict::get_lp_num_of_comments);
    FEEDAS_REG_EXTRACTOR("lp_package_size", "lp_package_size", predict::get_lp_package_size);
    FEEDAS_REG_EXTRACTOR("lp_age_class", "lp_age_class", predict::get_lp_age_class);


    FEEDAS_REG_EXTRACTOR("unitid_query_profile", "unitid_query_profile", predict::get_unitid_query_profile);
    FEEDAS_REG_EXTRACTOR("unitid_secondary_category", "unitid_secondary_category", predict::get_unitid_secondary_category);
    FEEDAS_REG_EXTRACTOR("unitid_attention_video", "unitid_attention_video", predict::get_unitid_attention_video);
    FEEDAS_REG_EXTRACTOR("unitid_video_sub_category", "unitid_video_sub_category", predict::get_unitid_video_sub_category);
    FEEDAS_REG_EXTRACTOR("unitid_short_attentions", "unitid_short_attentions", predict::get_unitid_short_attentions);

    //pricedist_sdk_profile
    FEEDAS_REG_EXTRACTOR("pricedist_profile", "pricedist_profile", predict::get_pricedist_profile);
    FEEDAS_REG_EXTRACTOR("sdk_total_profile", "sdk_total_profile", predict::get_sdk_total_profile);
    FEEDAS_REG_EXTRACTOR("sdk_cmatch_profile", "sdk_cmatch_profile", predict::get_sdk_cmatch_profile);
    FEEDAS_REG_EXTRACTOR("sdk_trade_profile", "sdk_trade_profile", predict::get_sdk_trade_profile);
    FEEDAS_REG_EXTRACTOR("sdk_brand_profile", "sdk_brand_profile", predict::get_sdk_brand_profile);
    FEEDAS_REG_EXTRACTOR("sdk_apppkg_profile", "sdk_apppkg_profile", predict::get_sdk_apppkg_profile);
    FEEDAS_REG_EXTRACTOR("sdk_gamename_profile", "sdk_gamename_profile", predict::get_sdk_gamename_profile);
    FEEDAS_REG_EXTRACTOR("sdk_gametag_profile", "sdk_gametag_profile", predict::get_sdk_gametag_profile);

    // add by chenshuaihua
    FEEDAS_REG_EXTRACTOR("bes_userid_timegap_clk_conv_profile_week", "bes_userid_timegap_clk_conv_profile_week", 
            predict::get_bes_userid_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_planid_timegap_clk_conv_profile_week", "bes_planid_timegap_clk_conv_profile_week", 
            predict::get_bes_planid_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_unitid_timegap_clk_conv_profile_week", "bes_unitid_timegap_clk_conv_profile_week", 
            predict::get_bes_unitid_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_ideaid_timegap_clk_conv_profile_week", "bes_ideaid_timegap_clk_conv_profile_week", 
            predict::get_bes_ideaid_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_mtid_timegap_clk_conv_profile_week", "bes_mtid_timegap_clk_conv_profile_week", 
            predict::get_bes_mtid_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_brand_timegap_clk_conv_profile_week", "bes_brand_timegap_clk_conv_profile_week", 
            predict::get_bes_brand_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_subject_timegap_clk_conv_profile_week", "bes_subject_timegap_clk_conv_profile_week", 
            predict::get_bes_subject_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_megtrade_timegap_clk_conv_profile_week", "bes_megtrade_timegap_clk_conv_profile_week", 
            predict::get_bes_megtrade_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_cmatch_rank_timegap_clk_conv_profile_week", "bes_cmatch_rank_timegap_clk_conv_profile_week", 
            predict::get_bes_cmatch_rank_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_tu_timegap_clk_conv_profile_week", "bes_tu_timegap_clk_conv_profile_week", 
            predict::get_bes_tu_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_transtype_timegap_clk_conv_profile_week", "bes_transtype_timegap_clk_conv_profile_week", 
            predict::get_bes_transtype_timegap_clk_conv_profile_week);
    FEEDAS_REG_EXTRACTOR("bes_deviceidpv_timegap_clk_conv_profile_week", "bes_deviceidpv_timegap_clk_conv_profile_week", 
            predict::get_bes_deviceidpv_timegap_clk_conv_profile_week);
    // hack_flowid
    FEEDAS_REG_EXTRACTOR("hack_flowid", "hack_flowid", predict::get_hack_flowid);

    // bes deep session by wangwenjing05
    FEEDAS_REG_EXTRACTOR("bes_subject_deep_session", "bes_subject_deep_session", predict::get_bes_subject_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_brand_deep_session", "bes_brand_deep_session", predict::get_bes_brand_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_userid_deep_session", "bes_userid_deep_session", predict::get_bes_userid_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_unitid_deep_session", "bes_unitid_deep_session", predict::get_bes_unitid_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_ideaid_deep_session", "bes_ideaid_deep_session", predict::get_bes_ideaid_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_feed_ori_mtid_deep_session", "bes_feed_ori_mtid_deep_session", predict::get_bes_feed_ori_mtid_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_transtype_deep_session", "bes_transtype_deep_session", predict::get_bes_transtype_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_cmatch_deep_session", "bes_cmatch_deep_session", predict::get_bes_cmatch_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_charge_name_deep_session", "bes_charge_name_deep_session", predict::get_bes_charge_name_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_app_sid_deep_session", "bes_app_sid_deep_session", predict::get_bes_app_sid_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_tu_deep_session", "bes_tu_deep_session", predict::get_bes_tu_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_media_category_deep_session", "bes_media_category_deep_session", predict::get_bes_media_category_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_wnettype_deep_session", "bes_wnettype_deep_session", predict::get_bes_wnettype_deep_session);
    FEEDAS_REG_EXTRACTOR("bes_ad_app_id_deep_session", "bes_ad_app_id_deep_session", predict::get_bes_ad_app_id_deep_session);

    FEEDAS_REG_EXTRACTOR("bes_tu_type", "bes_tu_type", predict::get_bes_tu_type);

    // hack brand by wangwenjing05
    FEEDAS_REG_EXTRACTOR("hack_brand", "hack_brand", predict::get_hack_brand);

    // union sdpa
    FEEDAS_REG_EXTRACTOR("raw_product_id", "raw_product_id", predict::get_raw_product_id);
    FEEDAS_REG_EXTRACTOR("product_name", "product_name", predict::get_product_name);
    FEEDAS_REG_EXTRACTOR("product_category", "product_category", predict::get_product_category);
    FEEDAS_REG_EXTRACTOR("product_orig_tags", "product_orig_tags", predict::get_product_orig_tags);
    FEEDAS_REG_EXTRACTOR("product_content_tags", "product_content_tags", predict::get_product_content_tags);
    FEEDAS_REG_EXTRACTOR("product_seller_tags", "product_seller_tags", predict::get_product_seller_tags);
    FEEDAS_REG_EXTRACTOR("product_price_hot_tags", "product_price_hot_tags", predict::get_product_price_hot_tags);

    // dca
    
    FEEDAS_REG_EXTRACTOR("schemaid", "schemaid", predict::get_schemaid);
    FEEDAS_REG_EXTRACTOR("product_id", "product_id", predict::get_product_id);
    FEEDAS_REG_EXTRACTOR("dca_name", "dca_name", predict::get_dca_name);
    FEEDAS_REG_EXTRACTOR("dca_brand", "dca_brand", predict::get_dca_brand);
    FEEDAS_REG_EXTRACTOR("bizcategory", "bizcategory", predict::get_bizcategory);
    FEEDAS_REG_EXTRACTOR("sellername", "sellername", predict::get_sellername);
    FEEDAS_REG_EXTRACTOR("actor", "actor", predict::get_actor);
    FEEDAS_REG_EXTRACTOR("director", "director", predict::get_director);
    FEEDAS_REG_EXTRACTOR("tags", "tags", predict::get_tags);
    FEEDAS_REG_EXTRACTOR("category", "category", predict::get_category);
    FEEDAS_REG_EXTRACTOR("subcategory", "subcategory", predict::get_subcategory);
    FEEDAS_REG_EXTRACTOR("thirdcategory", "thirdcategory", predict::get_thirdcategory);
    FEEDAS_REG_EXTRACTOR("price", "price", predict::get_price);
    FEEDAS_REG_EXTRACTOR("ori_price", "ori_price", predict::get_ori_price);
    FEEDAS_REG_EXTRACTOR("discount", "discount", predict::get_discount);

    FEEDAS_REG_EXTRACTOR("name_of_long_video", "name_of_long_video", predict::get_dca_name_of_long_video);
    FEEDAS_REG_EXTRACTOR("brand_of_long_video", "brand_of_long_video", predict::get_dca_brand_of_long_video);
    FEEDAS_REG_EXTRACTOR("actor_of_long_video", "actor_of_long_video", predict::get_actor_of_long_video);
    FEEDAS_REG_EXTRACTOR("director_of_long_video", "director_of_long_video", predict::get_director_of_long_video);
    FEEDAS_REG_EXTRACTOR("tags_of_long_video", "tags_of_long_video", predict::get_tags_of_long_video);
    FEEDAS_REG_EXTRACTOR("category_of_long_video", "category_of_long_video", predict::get_category_of_long_video);
    FEEDAS_REG_EXTRACTOR("subcategory_of_long_video", "subcategory_of_long_video", predict::get_subcategory_of_long_video);
    FEEDAS_REG_EXTRACTOR("thirdcategory_of_long_video", "thirdcategory_of_long_video", predict::get_thirdcategory_of_long_video);

    FEEDAS_REG_EXTRACTOR("name_of_short_video", "name_of_short_video", predict::get_dca_name_of_short_video);
    FEEDAS_REG_EXTRACTOR("category_of_short_video", "category_of_short_video", predict::get_category_of_short_video);
    FEEDAS_REG_EXTRACTOR("subcategory_of_short_video", "subcategory_of_short_video", predict::get_subcategory_of_short_video);
    FEEDAS_REG_EXTRACTOR("thirdcategory_of_short_video", "thirdcategory_of_short_video", predict::get_thirdcategory_of_short_video);


    FEEDAS_REG_EXTRACTOR("name_of_novel", "name_of_novel", predict::get_dca_name_of_novel);
    FEEDAS_REG_EXTRACTOR("category_of_novel", "category_of_novel", predict::get_category_of_novel);
    FEEDAS_REG_EXTRACTOR("subcategory_of_novel", "subcategory_of_novel", predict::get_subcategory_of_novel);
    FEEDAS_REG_EXTRACTOR("thirdcategory_of_novel", "thirdcategory_of_novel", predict::get_thirdcategory_of_novel);

    FEEDAS_REG_EXTRACTOR("name_of_shop", "name_of_shop", predict::get_dca_name_of_shop);
    FEEDAS_REG_EXTRACTOR("brand_of_shop", "brand_of_shop", predict::get_dca_brand_of_shop);
    FEEDAS_REG_EXTRACTOR("sellername_of_shop", "sellername_of_shop", predict::get_sellername_of_shop);
    FEEDAS_REG_EXTRACTOR("category_of_shop", "category_of_shop", predict::get_category_of_shop);
    FEEDAS_REG_EXTRACTOR("subcategory_of_shop", "subcategory_of_shop", predict::get_subcategory_of_shop);
    FEEDAS_REG_EXTRACTOR("thirdcategory_of_shop", "thirdcategory_of_shop", predict::get_thirdcategory_of_shop);
    FEEDAS_REG_EXTRACTOR("price_of_shop", "price_of_shop", predict::get_price_of_shop);
    FEEDAS_REG_EXTRACTOR("ori_price_of_shop", "ori_price_of_shop", predict::get_ori_price_of_shop);
    FEEDAS_REG_EXTRACTOR("discount_of_shop", "discount_of_shop", predict::get_discount_of_shop);

    FEEDAS_REG_EXTRACTOR("name_of_zixun", "name_of_zixun", predict::get_dca_name_of_zixun);
    FEEDAS_REG_EXTRACTOR("brand_of_zixun", "brand_of_zixun", predict::get_dca_brand_of_zixun);
    FEEDAS_REG_EXTRACTOR("bizcategory_of_zixun", "bizcategory_of_zixun", predict::get_bizcategory_of_zixun);
    FEEDAS_REG_EXTRACTOR("sellername_of_zixun", "sellername_of_zixun", predict::get_sellername_of_zixun);
    FEEDAS_REG_EXTRACTOR("actor_of_zixun", "actor_of_zixun", predict::get_actor_of_zixun);
    FEEDAS_REG_EXTRACTOR("director_of_zixun", "director_of_zixun", predict::get_director_of_zixun);
    FEEDAS_REG_EXTRACTOR("tags_of_zixun", "tags_of_zixun", predict::get_tags_of_zixun);
    FEEDAS_REG_EXTRACTOR("category_of_zixun", "category_of_zixun", predict::get_category_of_zixun);
    FEEDAS_REG_EXTRACTOR("subcategory_of_zixun", "subcategory_of_zixun", predict::get_subcategory_of_zixun);
    FEEDAS_REG_EXTRACTOR("thirdcategory_of_zixun", "thirdcategory_of_zixun", predict::get_thirdcategory_of_zixun);
    FEEDAS_REG_EXTRACTOR("price_of_zixun", "price_of_zixun", predict::get_price_of_zixun);
    FEEDAS_REG_EXTRACTOR("ori_price_of_zixun", "ori_price_of_zixun", predict::get_ori_price_of_zixun);
    FEEDAS_REG_EXTRACTOR("discount_of_zixun", "discount_of_zixun", predict::get_discount_of_zixun);

    //bes eshow click session by yuanchangtian
    FEEDAS_REG_EXTRACTOR("bes_cmatch_eshow_click_session_48hour", "bes_cmatch_eshow_click_session_48hour", predict::get_bes_cmatch_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_userid_eshow_click_session_48hour", "bes_userid_eshow_click_session_48hour", predict::get_bes_userid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_ideaid_eshow_click_session_48hour", "bes_ideaid_eshow_click_session_48hour", predict::get_bes_ideaid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_rank_eshow_click_session_48hour", "bes_rank_eshow_click_session_48hour", predict::get_bes_rank_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_query_eshow_click_session_48hour", "bes_query_eshow_click_session_48hour", predict::get_bes_query_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_brand_eshow_click_session_48hour", "bes_brand_eshow_click_session_48hour", predict::get_bes_brand_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_planid_eshow_click_session_48hour", "bes_planid_eshow_click_session_48hour", predict::get_bes_planid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_unitid_eshow_click_session_48hour", "bes_unitid_eshow_click_session_48hour", predict::get_bes_unitid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_appid_eshow_click_session_48hour", "bes_appid_eshow_click_session_48hour", predict::get_bes_appid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_app_sid_eshow_click_session_48hour", "bes_app_sid_eshow_click_session_48hour", predict::get_bes_app_sid_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_mt_id_eshow_click_session_48hour", "bes_mt_id_eshow_click_session_48hour", predict::get_bes_mt_id_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_deviceid_pv_eshow_click_session_48hour", "bes_deviceid_pv_eshow_click_session_48hour", predict::get_bes_deviceid_pv_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_video_id_eshow_click_session_48hour", "bes_video_id_eshow_click_session_48hour", predict::get_bes_video_id_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_subject_sign_eshow_click_session_48hour", "bes_subject_sign_eshow_click_session_48hour", predict::get_bes_subject_sign_eshow_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_app_trade2_eshow_click_session_48hour", "bes_app_trade2_eshow_click_session_48hour", predict::get_bes_app_trade2_eshow_click_session_48hour);

    //bes click session by yuanchangtian
    FEEDAS_REG_EXTRACTOR("bes_cmatch_click_session_48hour", "bes_cmatch_click_session_48hour", predict::get_bes_cmatch_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_userid_click_session_48hour", "bes_userid_click_session_48hour", predict::get_bes_userid_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_ideaid_click_session_48hour", "bes_ideaid_click_session_48hour", predict::get_bes_ideaid_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_unitid_click_session_48hour", "bes_unitid_click_session_48hour", predict::get_bes_unitid_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_appid_click_session_48hour", "bes_appid_click_session_48hour", predict::get_bes_appid_click_session_48hour);
    FEEDAS_REG_EXTRACTOR("bes_app_sid_click_session_48hour", "bes_app_sid_click_session_48hour", predict::get_bes_app_sid_click_session_48hour);
    
    // huichuan
    FEEDAS_REG_EXTRACTOR("original_query", "original_query", predict::get_original_query);
    FEEDAS_REG_EXTRACTOR("personal_query", "personal_query", predict::get_personal_query);

    // ums feature
    FEEDAS_REG_EXTRACTOR("feed_attention_statics", "feed_attention_statics",
            predict::get_feed_attention_statics);
    FEEDAS_REG_EXTRACTOR("feed_news_category", "feed_news_category", 
            predict::get_feed_news_category);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_attentions", "feed_attention_short_attentions",
            predict::get_feed_attention_short_attentions);
    FEEDAS_REG_EXTRACTOR("feed_news_sub_category", "feed_news_sub_category",
            predict::get_feed_news_sub_category);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_recent_click", "feed_attention_short_recent_click",
            predict::get_feed_attention_short_recent_click);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_dislike_attention",
            "feed_attention_short_dislike_attention",
            predict::get_feed_attention_short_dislike_attention);
    FEEDAS_REG_EXTRACTOR("feed_primary_category", "feed_primary_category",
            predict::get_feed_primary_category);
    FEEDAS_REG_EXTRACTOR("feed_secondary_category", "feed_secondary_category",
            predict::get_feed_secondary_category);
    FEEDAS_REG_EXTRACTOR("feed_news_style_super", "feed_news_style_super",
            predict::get_feed_news_style_super);
    FEEDAS_REG_EXTRACTOR("feed_attention_dislike", "feed_attention_dislike",
            predict::get_feed_attention_dislike);
    FEEDAS_REG_EXTRACTOR("feed_attention_video", "feed_attention_video",
            predict::get_feed_attention_video);
    FEEDAS_REG_EXTRACTOR("feed_video_category", "feed_video_category",
            predict::get_feed_video_category);
    FEEDAS_REG_EXTRACTOR("feed_video_sub_category", "feed_video_sub_category",
            predict::get_feed_video_sub_category);
    FEEDAS_REG_EXTRACTOR("video_vid", "video_vid", predict::get_video_vid);
    FEEDAS_REG_EXTRACTOR("video_time_length", "video_time_length", predict::get_video_time_length);
    FEEDAS_REG_EXTRACTOR("read_vid_list", "read_vid_list", predict::get_read_vid_list);
    FEEDAS_REG_EXTRACTOR("mobile_model", "mobile_model", predict::get_mobile_model);
    FEEDAS_REG_EXTRACTOR("client_version", "client_version", predict::get_client_version);
    // new ums feature 
    FEEDAS_REG_EXTRACTOR("feed_attention_statics_new", "feed_attention_statics_new",
            predict::get_feed_attention_statics_new);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_attentions_new", "feed_attention_short_attentions_new",
            predict::get_feed_attention_short_attentions_new);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_recent_click_new", "feed_attention_short_recent_click_new",
            predict::get_feed_attention_short_recent_click_new);
    FEEDAS_REG_EXTRACTOR("feed_attention_short_dislike_attention_new",
            "feed_attention_short_dislike_attention_new",
            predict::get_feed_attention_short_dislike_attention_new);
    FEEDAS_REG_EXTRACTOR("feed_primary_category_new", "feed_primary_category_new",
            predict::get_feed_primary_category_new);
    FEEDAS_REG_EXTRACTOR("feed_secondary_category_new", "feed_secondary_category_new",
            predict::get_feed_secondary_category_new);
    FEEDAS_REG_EXTRACTOR("feed_news_style_super_new", "feed_news_style_super_new",
            predict::get_feed_news_style_super_new);
    FEEDAS_REG_EXTRACTOR("feed_attention_video_new", "feed_attention_video_new",
            predict::get_feed_attention_video_new);
    FEEDAS_REG_EXTRACTOR("feed_video_category_new", "feed_video_category_new",
            predict::get_feed_video_category_new);
    FEEDAS_REG_EXTRACTOR("feed_video_sub_category_new", "feed_video_sub_category_new",
            predict::get_feed_video_sub_category_new);
    // add by hubinfeng 视频视图增加feed_virtual_mt_ids  asq, roiq
    FEEDAS_REG_EXTRACTOR("feed_virtual_mt_ids", "feed_virtual_mt_ids", 
            predict::get_feed_virtual_mt_ids);
    //add by luojianhui for eplayq
    FEEDAS_REG_EXTRACTOR("videoid", "videoid", predict::get_adv_videoid);
    FEEDAS_REG_EXTRACTOR("common_videoid_fix", "videoid", predict::get_common_videoid_fix);
    FEEDAS_REG_EXTRACTOR("ori_videoid", "ori_videoid", predict::get_ori_videoid);
    FEEDAS_REG_EXTRACTOR("videoid_from_bs", "videoid_from_bs", predict::get_videoid_from_bs);
    FEEDAS_REG_EXTRACTOR("videourl_from_bs", "videourl_from_bs", predict::get_videourl_from_bs);   
    FEEDAS_REG_EXTRACTOR("duration_from_bs", "duration_from_bs", predict::get_duration_from_bs);        
    FEEDAS_REG_EXTRACTOR("minute", "minute", predict::get_minute);
    
    FEEDAS_REG_EXTRACTOR("duration", "duration", predict::get_adv_duration);
    FEEDAS_REG_EXTRACTOR("duration_from_json", "duration", predict::get_duration_from_json);
    // add has_deeplink 
    FEEDAS_REG_EXTRACTOR("has_deeplink", "has_deeplink", predict::get_has_deeplink);

    //add by zhengjingwei
    FEEDAS_REG_EXTRACTOR("nid_qibo", "nid_qibo", predict::get_nid_qibo);
    FEEDAS_REG_EXTRACTOR("progress_all_pos_list", "progress_all_pos_list", predict::get_progress_all_pos_list);
    FEEDAS_REG_EXTRACTOR("progress_max_pos_list", "progress_max_pos_list", predict::get_progress_max_pos_list);
    FEEDAS_REG_EXTRACTOR("play_ratio_all_pos_list", "play_ratio_all_pos_list", predict::get_play_ratio_all_pos_list);
    FEEDAS_REG_EXTRACTOR("play_ratio_max_pos_list", "play_ratio_max_pos_list", predict::get_play_ratio_max_pos_list);
    FEEDAS_REG_EXTRACTOR("liked_pos_list", "liked_pos_list", predict::get_liked_pos_list);
    FEEDAS_REG_EXTRACTOR("finished_pos_dur_list", "finished_pos_dur_list", predict::get_finished_pos_dur_list);
    FEEDAS_REG_EXTRACTOR("replay_pos_dur_list", "replay_pos_dur_list", predict::get_replay_pos_dur_list);

    //add by shenmengmeng for videoq
    FEEDAS_REG_EXTRACTOR("author_id", "author_id", predict::get_author_id);
    // videofeedasq fix education 
    FEEDAS_REG_EXTRACTOR("education_str", "education_str", predict::get_education_str);

    // get car house fea
    FEEDAS_REG_EXTRACTOR("car_level_id", "car_level_id", predict::get_car_level_id);
    FEEDAS_REG_EXTRACTOR("house_level_code", "house_level_code", predict::get_house_level_code);
    FEEDAS_REG_EXTRACTOR("house_level_rank", "house_level_rank", predict::get_house_level_rank);

    // idsg feature and video thread title feature added by zhengyandan for asq
    FEEDAS_REG_EXTRACTOR("idsg_fans_kol", "idsg_fans_kol", predict::get_idsg_fans_kol);
    FEEDAS_REG_EXTRACTOR("idsg_active_applist", "idsg_active_applist", predict::get_idsg_active_applist);
    FEEDAS_REG_EXTRACTOR("idsg_fans_kol_related_ad", "idsg_fans_kol_related_ad", predict::get_idsg_fans_kol_related_ad);
    FEEDAS_REG_EXTRACTOR("idsg_active_applist_category", "idsg_active_applist_category", predict::get_idsg_active_applist_category);
    FEEDAS_REG_EXTRACTOR("gs_feed_video_title_list", "gs_feed_video_title_list", predict::get_gs_feed_video_title_list);
    FEEDAS_REG_EXTRACTOR("gs_feed_video_new_catergory", "gs_feed_video_new_catergory", predict::get_gs_feed_video_new_catergory);
    FEEDAS_REG_EXTRACTOR("gs_feed_video_new_sub_catergory", "gs_feed_video_new_sub_catergory", predict::get_gs_feed_video_new_sub_catergory);
    FEEDAS_REG_EXTRACTOR("dt_agepoint", "dt_agepoint", predict::get_dt_agepoint);
    FEEDAS_REG_EXTRACTOR("dt_constellation", "dt_constellation", predict::get_dt_constellation);
    FEEDAS_REG_EXTRACTOR("dt_stage", "dt_stage", predict::get_dt_stage);
    FEEDAS_REG_EXTRACTOR("dt_assert", "dt_assert", predict::get_dt_assert);
    FEEDAS_REG_EXTRACTOR("dt_trade", "dt_trade", predict::get_dt_trade);
    FEEDAS_REG_EXTRACTOR("dt_educational_level", "dt_educational_level", predict::get_dt_educational_level);
    FEEDAS_REG_EXTRACTOR("dt_job", "dt_job", predict::get_dt_job);
    FEEDAS_REG_EXTRACTOR("dt_applist", "dt_applist", predict::get_dt_applist);
    FEEDAS_REG_EXTRACTOR("dt_applist_new", "dt_applist_new", predict::get_dt_applist_new);
    FEEDAS_REG_EXTRACTOR("dt_income", "dt_income", predict::get_dt_income);
    FEEDAS_REG_EXTRACTOR("dt_consumption", "dt_consumption", predict::get_dt_consumption);
    FEEDAS_REG_EXTRACTOR("dt_deviceinfo", "dt_deviceinfo", predict::get_dt_deviceinfo);
    FEEDAS_REG_EXTRACTOR("feed_csid", "feed_csid", predict::get_feed_csid);

    // similarity feature added by zouguozhi for asq
    FEEDAS_REG_EXTRACTOR("avg_jaccard_score", "avg_jaccard_score", predict::get_avg_jaccard_score);
    FEEDAS_REG_EXTRACTOR("max_jaccard_score", "max_jaccard_score", predict::get_max_jaccard_score);
    FEEDAS_REG_EXTRACTOR("avg_simq_score", "avg_simq_score", predict::get_avg_simq_score);
    FEEDAS_REG_EXTRACTOR("max_simq_score", "max_simq_score", predict::get_max_simq_score);

    // realtime feature added by zouguozhi for asq
    FEEDAS_REG_EXTRACTOR("realtime_total_status", "realtime_total_status", predict::get_realtime_total_status);
    FEEDAS_REG_EXTRACTOR("realtime_ideaid_status", "realtime_ideaid_status", predict::get_realtime_ideaid_status);
    FEEDAS_REG_EXTRACTOR("realtime_mtid_status", "realtime_mtid_status", predict::get_realtime_mtid_status);
    FEEDAS_REG_EXTRACTOR("realtime_cmatch_status", "realtime_cmatch_status", predict::get_realtime_cmatch_status);
    FEEDAS_REG_EXTRACTOR("realtime_rank_status", "realtime_rank_status", predict::get_realtime_rank_status);
    FEEDAS_REG_EXTRACTOR("realtime_cmatch_rank_status", "realtime_cmatch_rank_status", predict::get_realtime_cmatch_rank_status);
    FEEDAS_REG_EXTRACTOR("realtime_word_status", "realtime_word_status", predict::get_realtime_word_status);
    FEEDAS_REG_EXTRACTOR("realtime_trade1_status", "realtime_trade1_status", predict::get_realtime_trade1_status);
    FEEDAS_REG_EXTRACTOR("realtime_trade2_status", "realtime_trade2_status", predict::get_realtime_trade2_status);
    FEEDAS_REG_EXTRACTOR("realtime_trade3_status", "realtime_trade3_status", predict::get_realtime_trade3_status);
    FEEDAS_REG_EXTRACTOR("realtime_brand_status", "realtime_brand_status", predict::get_realtime_brand_status);
    FEEDAS_REG_EXTRACTOR("realtime_title_term_status", "realtime_title_term_status", predict::get_realtime_title_term_status);
    FEEDAS_REG_EXTRACTOR("realtime_negative_title_term", "realtime_negative_title_term", predict::get_realtime_negative_title_term);
    FEEDAS_REG_EXTRACTOR("realtime_new_trade1_status", "realtime_new_trade1_status", predict::get_realtime_new_trade1_status);
    FEEDAS_REG_EXTRACTOR("realtime_new_trade2_status", "realtime_new_trade2_status", predict::get_realtime_new_trade2_status);

    // realtime feature added by zouguozhi for xq
    FEEDAS_REG_EXTRACTOR("realtime_total_status_xq", "realtime_total_status_xq", predict::get_realtime_total_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_ideaid_status_xq", "realtime_ideaid_status_xq", predict::get_realtime_ideaid_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_mtid_status_xq", "realtime_mtid_status_xq", predict::get_realtime_mtid_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_cmatch_status_xq", "realtime_cmatch_status_xq", predict::get_realtime_cmatch_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_rank_status_xq", "realtime_rank_status_xq", predict::get_realtime_rank_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_cmatch_rank_status_xq", "realtime_cmatch_rank_status_xq", predict::get_realtime_cmatch_rank_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_word_status_xq", "realtime_word_status_xq", predict::get_realtime_word_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_trade1_status_xq", "realtime_trade1_status_xq", predict::get_realtime_trade1_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_trade2_status_xq", "realtime_trade2_status_xq", predict::get_realtime_trade2_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_trade3_status_xq", "realtime_trade3_status_xq", predict::get_realtime_trade3_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_brand_status_xq", "realtime_brand_status_xq", predict::get_realtime_brand_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_title_term_status_xq", "realtime_title_term_status_xq", predict::get_realtime_title_term_status_xq);
    FEEDAS_REG_EXTRACTOR("realtime_negative_title_term_xq", "realtime_negative_title_term_xq", predict::get_realtime_negative_title_term_xq);

    // video realtime profile added by hejie08
    FEEDAS_REG_EXTRACTOR("video_rt_total", "video_rt_total", predict::get_video_rt_total);
    FEEDAS_REG_EXTRACTOR("video_rt_cmatch", "video_rt_cmatch", predict::get_video_rt_cmatch);
    FEEDAS_REG_EXTRACTOR("video_rt_rank", "video_rt_rank", predict::get_video_rt_rank);
    FEEDAS_REG_EXTRACTOR("video_rt_ideaid", "video_rt_ideaid", predict::get_video_rt_ideaid);
    FEEDAS_REG_EXTRACTOR("video_rt_mtid", "video_rt_mtid", predict::get_video_rt_mtid);
    FEEDAS_REG_EXTRACTOR("video_rt_brand", "video_rt_brand", predict::get_video_rt_brand);
    FEEDAS_REG_EXTRACTOR("video_rt_word", "video_rt_word", predict::get_video_rt_word);
    FEEDAS_REG_EXTRACTOR("video_rt_trade2", "video_rt_trade2", predict::get_video_rt_trade2);
    FEEDAS_REG_EXTRACTOR("video_rt_trade3", "video_rt_trade3", predict::get_video_rt_trade3);

    FEEDAS_REG_EXTRACTOR("realtime_cmatch_eplay", "realtime_cmatch_eplay", predict::get_realtime_cmatch_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_mtid_eplay", "realtime_mtid_eplay", predict::get_realtime_mtid_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_word_eplay", "realtime_word_eplay", predict::get_realtime_word_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_userid_eplay", "realtime_userid_eplay", predict::get_realtime_userid_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_brand_eplay", "realtime_brand_eplay", predict::get_realtime_brand_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_unitid_eplay", "realtime_unitid_eplay", predict::get_realtime_unitid_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_trade1_eplay", "realtime_trade1_eplay", predict::get_realtime_trade1_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_trade2_eplay", "realtime_trade2_eplay", predict::get_realtime_trade2_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_adv_nst_info_eplay", "realtime_adv_nst_info_eplay", predict::get_realtime_adv_nst_info_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_title_term_eplay", "realtime_title_term_eplay", predict::get_realtime_title_term_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_wnettype_eplay", "realtime_wnettype_eplay", predict::get_realtime_wnettype_eplay);
    FEEDAS_REG_EXTRACTOR("realtime_program_adv_flag_eplay", "realtime_program_adv_flag_eplay", predict::get_realtime_program_adv_flag_eplay);

    // cvt profile added by lilu19
    FEEDAS_REG_EXTRACTOR("mtid_cvt_profile", "mtid_cvt_profile", predict::get_mtid_cvt_profile);
    FEEDAS_REG_EXTRACTOR("cmatch_cvt_profile", "cmatch_cvt_profile", predict::get_cmatch_cvt_profile);
    FEEDAS_REG_EXTRACTOR("rank_cvt_profile", "rank_cvt_profile", predict::get_rank_cvt_profile);
    FEEDAS_REG_EXTRACTOR("title_term_cvt_profile", "title_term_cvt_profile", predict::get_title_term_cvt_profile);
    FEEDAS_REG_EXTRACTOR("word_cvt_profile", "word_cvt_profile", predict::get_word_cvt_profile);
    FEEDAS_REG_EXTRACTOR("atid_cvt_profile", "atid_cvt_profile", predict::get_atid_cvt_profile);
    FEEDAS_REG_EXTRACTOR("brand_cvt_profile", "brand_cvt_profile", predict::get_brand_cvt_profile);
    FEEDAS_REG_EXTRACTOR("trade2_cvt_profile", "trade2_cvt_profile", predict::get_trade2_cvt_profile);
    FEEDAS_REG_EXTRACTOR("transtype_cvt_profile", "transtype_cvt_profile", predict::get_transtype_cvt_profile);
    FEEDAS_REG_EXTRACTOR("wnettype_cvt_profile", "wnettype_cvt_profile", predict::get_wnettype_cvt_profile);
    FEEDAS_REG_EXTRACTOR("mining_type_cvt_profile", "mining_type_cvt_profile", predict::get_mining_type_cvt_profile);
    FEEDAS_REG_EXTRACTOR("total_cvt_profile", "total_cvt_profile", predict::get_total_cvt_profile);
    
    // cvt mouth profile added by tanggang01
    FEEDAS_REG_EXTRACTOR("mtid_cvt_profile_onemonth", "mtid_cvt_profile_onemonth", predict::get_mtid_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("cmatch_cvt_profile_onemonth", "cmatch_cvt_profile_onemonth", predict::get_cmatch_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("atid_cvt_profile_onemonth", "atid_cvt_profile_onemonth", predict::get_atid_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("brand_cvt_profile_onemonth", "brand_cvt_profile_onemonth", predict::get_brand_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("transtype_cvt_profile_onemonth", "transtype_cvt_profile_onemonth", predict::get_transtype_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("mining_type_cvt_profile_onemonth", "mining_type_cvt_profile_onemonth", predict::get_mining_type_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("wnettype_cvt_profile_onemonth", "wnettype_cvt_profile_onemonth", predict::get_wnettype_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("title_term_cvt_profile_onemonth", "title_term_cvt_profile_onemonth", predict::get_title_term_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("userid_cvt_profile_onemonth", "userid_cvt_profile_onemonth", predict::get_userid_cvt_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("unitid_cvt_profile_onemonth", "unitid_cvt_profile_onemonth", predict::get_unitid_cvt_profile_onemonth);

        // generalization profile added by panruidong
    FEEDAS_REG_EXTRACTOR("total_show_clk_profile_oneweek", "total_show_clk_profile_oneweek", predict::get_total_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("cmatch_show_clk_profile_oneweek", "cmatch_show_clk_profile_oneweek", predict::get_cmatch_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("csid_show_clk_profile_oneweek", "csid_show_clk_profile_oneweek", predict::get_csid_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("videoid_show_clk_profile_oneweek", "videoid_show_clk_profile_oneweek", predict::get_videoid_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("host2_show_clk_profile_oneweek", "host2_show_clk_profile_oneweek", predict::get_host2_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("host3_show_clk_profile_oneweek", "host3_show_clk_profile_oneweek", predict::get_host3_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("userid_show_clk_profile_oneweek", "userid_show_clk_profile_oneweek", predict::get_userid_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("atid_show_clk_profile_oneweek", "atid_show_clk_profile_oneweek", predict::get_atid_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("program_adv_flag_show_clk_profile_oneweek", "program_adv_flag_show_clk_profile_oneweek", predict::get_program_adv_flag_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("trans_type_show_clk_profile_oneweek", "trans_type_show_clk_profile_oneweek", predict::get_trans_type_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("feed_virtual_mt_ids_show_clk_profile_oneweek", "feed_virtual_mt_ids_show_clk_profile_oneweek", predict::get_feed_virtual_mt_ids_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("feed_ad_entity_tag_show_clk_profile_oneweek", "feed_ad_entity_tag_show_clk_profile_oneweek", predict::get_feed_ad_entity_tag_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("at_flag_show_clk_profile_oneweek", "at_flag_show_clk_profile_oneweek", predict::get_at_flag_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("adv_nst_info_show_clk_profile_oneweek", "adv_nst_info_show_clk_profile_oneweek", predict::get_adv_nst_info_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("company_show_clk_profile_oneweek", "company_show_clk_profile_oneweek", predict::get_company_show_clk_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("csid_clk_cvt_profile_oneweek", "csid_clk_cvt_profile_oneweek", predict::get_csid_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("videoid_clk_cvt_profile_oneweek", "videoid_clk_cvt_profile_oneweek", predict::get_videoid_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("company_clk_cvt_profile_oneweek", "company_clk_cvt_profile_oneweek", predict::get_company_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("at_flag_clk_cvt_profile_oneweek", "at_flag_clk_cvt_profile_oneweek", predict::get_at_flag_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("feed_ad_entity_tag_clk_cvt_profile_oneweek", "feed_ad_entity_tag_clk_cvt_profile_oneweek", predict::get_feed_ad_entity_tag_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("program_adv_flag_clk_cvt_profile_oneweek", "program_adv_flag_clk_cvt_profile_oneweek", predict::get_program_adv_flag_clk_cvt_profile_oneweek);
    FEEDAS_REG_EXTRACTOR("atid_clk_cvt_profile_oneweek", "atid_clk_cvt_profile_oneweek", predict::get_atid_clk_cvt_profile_oneweek);

    // cvt halfyear added by wangjianyong01
    FEEDAS_REG_EXTRACTOR("total_cvt_profile_halfyear", "total_cvt_profile_halfyear", predict::get_total_cvt_profile_halfyear);
    FEEDAS_REG_EXTRACTOR("brand_cvt_profile_halfyear", "brand_cvt_profile_halfyear", predict::get_brand_cvt_profile_halfyear);
    FEEDAS_REG_EXTRACTOR("transtype_cvt_profile_halfyear", "transtype_cvt_profile_halfyear", predict::get_transtype_cvt_profile_halfyear);
     
    // duration profile added by lilu19
    FEEDAS_REG_EXTRACTOR("brand_duration_profile_onemonth", "brand_duration_profile_onemonth", predict::get_brand_duration_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("cmatch_duration_profile_onemonth", "cmatch_duration_profile_onemonth", predict::get_cmatch_duration_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("userid_duration_profile_onemonth", "userid_duration_profile_onemonth", predict::get_userid_duration_profile_onemonth);
    FEEDAS_REG_EXTRACTOR("company_duration_profile_onemonth", "company_duration_profile_onemonth", predict::get_company_duration_profile_onemonth);
    
    // us interest added by huojunyi
    FEEDAS_REG_EXTRACTOR("us_interest_180days_conv", "us_interest_180days_conv", predict::get_us_interest_180days_conv);
    FEEDAS_REG_EXTRACTOR("us_interest_180days_clk", "us_interest_180days_clk", predict::get_us_interest_180days_clk);
    FEEDAS_REG_EXTRACTOR("us_interest_30days_conv", "us_interest_30days_conv", predict::get_us_interest_30days_conv);
    FEEDAS_REG_EXTRACTOR("us_interest_30days_clk", "us_interest_30days_clk", predict::get_us_interest_30days_clk);
    FEEDAS_REG_EXTRACTOR("us_interest_7days_conv", "us_interest_7days_conv", predict::get_us_interest_7days_conv);
    FEEDAS_REG_EXTRACTOR("us_interest_7days_clk", "us_interest_7days_clk", predict::get_us_interest_7days_clk);
    
    // us clk 14days 
    FEEDAS_REG_EXTRACTOR("us_clk_14days", "us_clk_14days", predict::get_us_clk_14days);

    // add feed_ad_interest_tag by huojunyi
    FEEDAS_REG_EXTRACTOR("feed_ad_interest_tag", "feed_ad_interest_tag", predict::get_feed_ad_interest_tag);
    
    // global session cat tag
    FEEDAS_REG_EXTRACTOR("cat_list", "cat_list", predict::get_cat_list);
    FEEDAS_REG_EXTRACTOR("cat_list7", "cat_list7", predict::get_cat_list7);
    FEEDAS_REG_EXTRACTOR("sub_cat_list", "sub_cat_list", predict::get_sub_cat_list);
    FEEDAS_REG_EXTRACTOR("sub_cat_list7", "sub_cat_list7", predict::get_sub_cat_list7);
    FEEDAS_REG_EXTRACTOR("tag_list", "tag_list", predict::get_tag_list);
    FEEDAS_REG_EXTRACTOR("tag_list7", "tag_list7", predict::get_tag_list7);

    // rfm behavior weight added by zhangxuepei
    FEEDAS_REG_EXTRACTOR("video_cate_behw", "video_cate_behw", predict::get_video_cate_behw);
    FEEDAS_REG_EXTRACTOR("video_subcate_behw", "video_subcate_behw", predict::get_video_subcate_behw);
    FEEDAS_REG_EXTRACTOR("video_tag_behw", "video_tag_behw", predict::get_video_tag_behw);
    FEEDAS_REG_EXTRACTOR("news_cate_behw", "news_cate_behw", predict::get_news_cate_behw);
    FEEDAS_REG_EXTRACTOR("news_subcate_behw", "news_subcate_behw", predict::get_news_subcate_behw);
    FEEDAS_REG_EXTRACTOR("news_tag_behw", "news_tag_behw", predict::get_news_tag_behw);





    
    FEEDAS_REG_EXTRACTOR("bes_total_profile", "bes_total_profile", predict::get_bes_total_profile);
    FEEDAS_REG_EXTRACTOR("bes_ideaid_profile", "bes_ideaid_profile", predict::get_bes_ideaid_profile);
    FEEDAS_REG_EXTRACTOR("bes_cmatch_profile", "bes_cmatch_profile", predict::get_bes_cmatch_profile);
    FEEDAS_REG_EXTRACTOR("bes_title_profile", "bes_title_profile", predict::get_bes_title_profile);
    FEEDAS_REG_EXTRACTOR("bes_mt_profile", "bes_mt_profile", predict::get_bes_mt_profile);
    FEEDAS_REG_EXTRACTOR("bes_media_id_profile", "bes_media_id_profile", predict::get_bes_media_id_profile);
    FEEDAS_REG_EXTRACTOR("bes_media_category_profile", "bes_media_category_profile", predict::get_bes_media_category_profile);
    FEEDAS_REG_EXTRACTOR("bes_tu_profile", "bes_tu_profile", predict::get_bes_tu_profile);
    FEEDAS_REG_EXTRACTOR("bes_cn_profile", "bes_cn_profile", predict::get_bes_cn_profile);
    FEEDAS_REG_EXTRACTOR("bes_bidword_profile", "bes_bidword_profile", predict::get_bes_bidword_profile);
    FEEDAS_REG_EXTRACTOR("subject", "subject", predict::get_subject);
    FEEDAS_REG_EXTRACTOR("qleft_cate", "qleft_cate", predict::get_qleft_cate);
    FEEDAS_REG_EXTRACTOR("orig_roiq_upstream", "orig_roiq_upstream", predict::get_orig_roiq_upstream);
    FEEDAS_REG_EXTRACTOR("ori_title", "ori_title", predict::get_ori_title);
    FEEDAS_REG_EXTRACTOR("ad_type", "ad_type", predict::get_ad_type);
    FEEDAS_REG_EXTRACTOR("qleft_cate_v2", "qleft_cate_v2", predict::get_qleft_cate_v2);
    FEEDAS_REG_EXTRACTOR("csid64", "csid64", predict::get_csid64);
    FEEDAS_REG_EXTRACTOR("liveroom", "liveroom", predict::get_liveroom);
    FEEDAS_REG_EXTRACTOR("clk_mmdict", "clk_mmdict", predict::get_clk_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_mmdict", "eplay_mmdict", predict::get_eplay_mmdict);
    FEEDAS_REG_EXTRACTOR("video_mmdict", "video_mmdict", predict::get_video_mmdict);
    FEEDAS_REG_EXTRACTOR("title_mmdict", "title_mmdict", predict::get_title_mmdict);
    FEEDAS_REG_EXTRACTOR("match_type_top_common", "match_type_top_common", predict::get_match_type_top_common);
    FEEDAS_REG_EXTRACTOR("match_type_up_common", "match_type_up_common", predict::get_match_type_up_common);
    FEEDAS_REG_EXTRACTOR("ori_title_top_common", "ori_title_top_common", predict::get_ori_title_top_common);
    FEEDAS_REG_EXTRACTOR("ori_title_up_common", "ori_title_up_common", predict::get_ori_title_up_common);

    FEEDAS_REG_EXTRACTOR("rec24h_quant_cluster_list", "rec24h_quant_cluster_list", predict::get_rec24h_quant_cluster_list);
    FEEDAS_REG_EXTRACTOR("rec24h_quant_category", "rec24h_quant_category", predict::get_rec24h_quant_category);
    FEEDAS_REG_EXTRACTOR("rec24h_quant_cluster1", "rec24h_quant_cluster1", predict::get_rec24h_quant_cluster1);
    FEEDAS_REG_EXTRACTOR("rec24h_quant_cluster2", "rec24h_quant_cluster2", predict::get_rec24h_quant_cluster2);
    FEEDAS_REG_EXTRACTOR("rec24h_quant_cluster3", "rec24h_quant_cluster3", predict::get_rec24h_quant_cluster3);
    FEEDAS_REG_EXTRACTOR("rec24h_quant_cluster4", "rec24h_quant_cluster4", predict::get_rec24h_quant_cluster4);

    FEEDAS_REG_EXTRACTOR("eplay_30d_title_coa_mmdict", "eplay_30d_title_coa_mmdict", predict::get_eplay_30d_title_coa_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_title_fine_mmdict", "eplay_30d_title_fine_mmdict", predict::get_eplay_30d_title_fine_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_title_coa_wcnt_mmdict", "eplay_30d_title_coa_wcnt_mmdict", predict::get_eplay_30d_title_coa_wcnt_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_title_fine_wcnt_mmdict", "eplay_30d_title_fine_wcnt_mmdict", predict::get_eplay_30d_title_fine_wcnt_mmdict);

    FEEDAS_REG_EXTRACTOR("eplay_30d_url_coa_mmdict", "eplay_30d_url_coa_mmdict", predict::get_eplay_30d_url_coa_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_url_fine_mmdict", "eplay_30d_url_fine_mmdict", predict::get_eplay_30d_url_fine_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_url_coa_wcnt_mmdict", "eplay_30d_url_coa_wcnt_mmdict", predict::get_eplay_30d_url_coa_wcnt_mmdict);
    FEEDAS_REG_EXTRACTOR("eplay_30d_url_fine_wcnt_mmdict", "eplay_30d_url_fine_wcnt_mmdict", predict::get_eplay_30d_url_fine_wcnt_mmdict);

    FEEDAS_REG_EXTRACTOR("dasq", "dasq", predict::get_dasq);
    FEEDAS_REG_EXTRACTOR("dbsq", "dbsq", predict::get_dbsq);
    FEEDAS_REG_EXTRACTOR("dctrq", "dctrq", predict::get_dctrq);
    FEEDAS_REG_EXTRACTOR("bsq", "bsq", predict::get_bsq);
    FEEDAS_REG_EXTRACTOR("bucket_bsq", "bucket_bsq", predict::get_bucket_bsq);
    FEEDAS_REG_EXTRACTOR("is_new_adv", "is_new_adv", predict::get_is_new_ideaid);
    FEEDAS_REG_EXTRACTOR("sortq_tower_idx", "sortq_tower_idx", predict::get_sortq_tower_idx);
    FEEDAS_REG_EXTRACTOR("roiq_transtype_tower_idx", "roiq_transtype_tower_idx", predict::get_roiq_transtype_tower_idx);
    FEEDAS_REG_EXTRACTOR("roiq_cmatch_transtype_tower_idx", "roiq_cmatch_transtype_tower_idx", predict::get_roiq_cmatch_transtype_tower_idx);
    FEEDAS_REG_EXTRACTOR("userid_cmatch_transtype_tower_idx", "userid_cmatch_transtype_tower_idx", predict::get_userid_cmatch_transtype_tower_idx);
    FEEDAS_REG_EXTRACTOR("roiq_paytype_tower_idx", "roiq_paytype_tower_idx", predict::get_roiq_paytype_tower_idx);
    
    //videoq secession fea add by zhuxiaojin
    FEEDAS_REG_EXTRACTOR("play_time_list", "play_time_list", predict::get_play_time_list);
    FEEDAS_REG_EXTRACTOR("play_ratio_list", "play_ratio_list", predict::get_play_ratio_list);
    FEEDAS_REG_EXTRACTOR("expose_tonow_list", "expose_tonow_list", predict::get_expose_tonow_list);
    FEEDAS_REG_EXTRACTOR("time_tonow_list", "time_tonow_list", predict::get_time_tonow_list);
    FEEDAS_REG_EXTRACTOR("nums_tonow_list", "nums_tonow_list", predict::get_nums_tonow_list);
    FEEDAS_REG_EXTRACTOR("full_stat_list", "full_stat_list", predict::get_full_stat_list);
    FEEDAS_REG_EXTRACTOR("clk_userid_list", "clk_userid_list", predict::get_clk_userid_list);
    //videofeedasq feas
    FEEDAS_REG_EXTRACTOR("feed_attention_short_recent_click_video2", "feed_attention_short_recent_click_video2",
        predict::get_feed_attention_short_recent_click_video2);
    FEEDAS_REG_EXTRACTOR("video_reads", "video_reads", predict::get_video_reads);
    FEEDAS_REG_EXTRACTOR("use_duration", "use_duration", predict::get_use_duration);
    // ideaid sample time
    FEEDAS_REG_EXTRACTOR("ideaid_created_time", "ideaid_created_time", predict::get_ideaid_created_time);
    FEEDAS_REG_EXTRACTOR("ideaid_created_time_diff", "ideaid_created_time_diff", predict::get_ideaid_created_time_diff);
    FEEDAS_REG_EXTRACTOR("ideaid_created_time_log_diff", "ideaid_created_time_log_diff", predict::get_ideaid_created_time_log_diff);

    FEEDAS_REG_EXTRACTOR("ideaid_created_time_hour_diff", "ideaid_created_time_hour_diff", predict::get_ideaid_created_time_hour_diff);
    FEEDAS_REG_EXTRACTOR("ideaid_created_time_hour_log_diff", "ideaid_created_time_hour_log_diff", predict::get_ideaid_created_time_hour_log_diff);
    
    FEEDAS_REG_EXTRACTOR("ideaid_created_time_day_cut_diff", "ideaid_created_time_day_cut_diff", predict::get_ideaid_created_time_day_cut_diff);
    FEEDAS_REG_EXTRACTOR("ideaid_created_time_hour_cut_diff", "ideaid_created_time_hour_cut_diff", predict::get_ideaid_created_time_hour_cut_diff);
    
    // pass three parameters to feedbesroiq by hengleike
    FEEDAS_REG_EXTRACTOR("bes_dev_md5", "bes_dev_md5", predict::get_bes_dev_md5);
    FEEDAS_REG_EXTRACTOR("adclass", "adclass", predict::get_adclass);
    FEEDAS_REG_EXTRACTOR("screen_direction", "screen_direction", predict::get_screen_direction);

    // 激励视频广告给观星传递参数V2，add by hengleike , 2019-01-14
    FEEDAS_REG_EXTRACTOR("reward_video_poster_url", "reward_video_poster_url", predict::get_reward_video_poster_url);
    FEEDAS_REG_EXTRACTOR("reward_video_poster_csid", "reward_video_poster_csid", predict::get_reward_video_poster_csid);
    FEEDAS_REG_EXTRACTOR("reward_video_poster_layout", "reward_video_poster_layout", predict::get_reward_video_poster_layout);
    FEEDAS_REG_EXTRACTOR("reward_video_layout", "reward_video_layout", predict::get_reward_video_layout);
    FEEDAS_REG_EXTRACTOR("reward_video_comments", "reward_video_comments", predict::get_reward_video_comments);
    FEEDAS_REG_EXTRACTOR("reward_video_downloads", "reward_video_downloads", predict::get_reward_video_downloads);
    FEEDAS_REG_EXTRACTOR("reward_video_score", "reward_video_score", predict::get_reward_video_score);
    FEEDAS_REG_EXTRACTOR("reward_video_file_size", "reward_video_file_size", predict::get_reward_video_file_size);
    FEEDAS_REG_EXTRACTOR("reward_video_duration", "reward_video_duration", predict::get_reward_video_duration);
    // 激励视频广告给观星传递参数V3,add by hengleike, 2019-03-14
    FEEDAS_REG_EXTRACTOR("reward_video_id", "reward_video_id", predict::get_reward_video_id);
    
    // 小程序
    FEEDAS_REG_EXTRACTOR("sp_page_id", "sp_page_id", predict::get_sp_content_page_id);
    FEEDAS_REG_EXTRACTOR("sp_url", "sp_url", predict::get_sp_content_url);
    FEEDAS_REG_EXTRACTOR("sp_wd_title", "sp_wd_title", predict::get_sp_content_wd_title);
    FEEDAS_REG_EXTRACTOR("sp_keywords", "sp_keywords", predict::get_sp_content_keywords);
    FEEDAS_REG_EXTRACTOR("mini_program_scene", "mini_program_scene", predict::get_mini_program_scene);

    FEEDAS_REG_EXTRACTOR("place_id", "place_id", predict::get_place_id)
    FEEDAS_REG_EXTRACTOR("channel_id", "channel_id", predict::get_channel_id)

    FEEDAS_REG_EXTRACTOR("trade1_clk_seq", "trade1_clk_seq", predict::get_trade1_clk_seq);
    FEEDAS_REG_EXTRACTOR("trade2_clk_seq", "trade2_clk_seq", predict::get_trade2_clk_seq);
    FEEDAS_REG_EXTRACTOR("brand_clk_seq", "brand_clk_seq", predict::get_brand_clk_seq);
    FEEDAS_REG_EXTRACTOR("word_clk_seq", "word_clk_seq", predict::get_word_clk_seq);
    
    //splay_profile
    FEEDAS_REG_EXTRACTOR("splay_mt_id_profile_8hour", "splay_mt_id_profile_8hour", predict::get_splay_mt_id_profile_8hour);
    FEEDAS_REG_EXTRACTOR("splay_total_profile_8hour", "splay_total_profile_8hour", predict::get_splay_total_profile_8hour);
    FEEDAS_REG_EXTRACTOR("splay_trade2_profile_8hour", "splay_trade2_profile_8hour", predict::get_splay_trade2_profile_8hour);
    FEEDAS_REG_EXTRACTOR("splay_bucket_nums", "splay_bucket_nums", predict::get_splay_bucket_nums);
    FEEDAS_REG_EXTRACTOR("trade2_playtime_list", "trade2_playtime_list", predict::get_trade2_playtime_list);
    FEEDAS_REG_EXTRACTOR("brand_playtime_list", "brand_playtime_list", predict::get_brand_playtime_list);

    FEEDAS_REG_EXTRACTOR("news_show_clk", "news_show_clk", predict::get_news_show_clk);
    FEEDAS_REG_EXTRACTOR("news_type_show_clk", "news_type_show_clk", predict::get_news_type_show_clk);
    FEEDAS_REG_EXTRACTOR("news_cate_show_clk", "news_cate_show_clk", predict::get_news_cate_show_clk);
    FEEDAS_REG_EXTRACTOR("news_subcate_show_clk", "news_subcate_show_clk", predict::get_news_subcate_show_clk);

    FEEDAS_REG_EXTRACTOR("async_news_show_clk", "async_news_show_clk", predict::get_async_news_show_clk);
    FEEDAS_REG_EXTRACTOR("async_news_type_show_clk", "async_news_type_show_clk", predict::get_async_news_type_show_clk);
    FEEDAS_REG_EXTRACTOR("async_news_cate_show_clk", "async_news_cate_show_clk", predict::get_async_news_cate_show_clk);
    FEEDAS_REG_EXTRACTOR("async_news_subcate_show_clk", "async_news_subcate_show_clk", predict::get_async_news_subcate_show_clk);

    FEEDAS_REG_EXTRACTOR("news_type_clked", "news_type_clked", predict::get_news_type_clked);
    FEEDAS_REG_EXTRACTOR("news_cate_clked", "news_cate_clked", predict::get_news_cate_clked);
    FEEDAS_REG_EXTRACTOR("news_subcate_clked", "news_subcate_clked", predict::get_news_subcate_clked);
    FEEDAS_REG_EXTRACTOR("async_news_type_clked", "async_news_type_clked", predict::get_async_news_type_clked);
    FEEDAS_REG_EXTRACTOR("async_news_cate_clked", "async_news_cate_clked", predict::get_async_news_cate_clked);
    FEEDAS_REG_EXTRACTOR("async_news_subcate_clked", "async_news_subcate_clked", predict::get_async_news_subcate_clked);
    FEEDAS_REG_EXTRACTOR("is_feed_async", "is_feed_async", predict::get_is_feed_async);
    FEEDAS_REG_EXTRACTOR("last_refresh_interval", "last_refresh_interval", predict::get_last_refresh_interval);
    FEEDAS_REG_EXTRACTOR("last_refresh_interval_cate", "last_refresh_interval_cate", predict::get_last_refresh_interval_cate);

    FEEDAS_REG_EXTRACTOR("bid_type", "bid_type", predict::get_bid_type);
    FEEDAS_REG_EXTRACTOR("pay_type", "pay_type", predict::get_pay_type);
    FEEDAS_REG_EXTRACTOR("pricing_type", "pricing_type", predict::get_pricing_type);
    FEEDAS_REG_EXTRACTOR("ocpc_lp_title", "ocpc_lp_title", predict::get_ocpc_lp_title); 
    FEEDAS_REG_EXTRACTOR("ocpc_lp_query_profile", "ocpc_lp_query_profile", 
                         predict::get_ocpc_lp_query_profile);
    FEEDAS_REG_EXTRACTOR("ocpc_lp_query_profile2", "ocpc_lp_query_profile2", 
                         predict::get_ocpc_lp_query_profile2);
    FEEDAS_REG_EXTRACTOR("target_url_sign", "target_url_sign", predict::get_target_url_sign); 
    FEEDAS_REG_EXTRACTOR("session_id", "session_id", predict::get_session_id); 

    FEEDAS_REG_EXTRACTOR("iad_applist", "iad_applist", predict::get_iad_applist);

    FEEDAS_REG_EXTRACTOR("is_power_saving", "is_power_saving", predict::get_is_power_saving);
    FEEDAS_REG_EXTRACTOR("cur_power", "cur_power", predict::get_cur_power);
    FEEDAS_REG_EXTRACTOR("is_power_charging", "is_power_charging", predict::get_is_power_charging);
    FEEDAS_REG_EXTRACTOR("is_link_earphone", "is_link_earphone", predict::get_is_link_earphone);
    FEEDAS_REG_EXTRACTOR("is_music_playing", "is_music_playing", predict::get_is_music_playing);
    FEEDAS_REG_EXTRACTOR("is_night_mode", "is_night_mode", predict::get_is_night_mode);

    FEEDAS_REG_EXTRACTOR("tot_scroll_num", "tot_scroll_num", predict::get_tot_scroll_num);
    FEEDAS_REG_EXTRACTOR("scroll_avg_v", "scroll_avg_v", predict::get_scroll_avg_v);
    FEEDAS_REG_EXTRACTOR("scroll_max_v", "scroll_max_v", predict::get_scroll_max_v);
    FEEDAS_REG_EXTRACTOR("scroll_min_v", "scroll_min_v", predict::get_scroll_min_v);
    FEEDAS_REG_EXTRACTOR("scroll_avg_gap", "scroll_avg_gap", predict::get_scroll_avg_gap);
    FEEDAS_REG_EXTRACTOR("scroll_max_gap", "scroll_max_gap", predict::get_scroll_max_gap);
    FEEDAS_REG_EXTRACTOR("scroll_min_gap", "scroll_min_gap", predict::get_scroll_min_gap);
    FEEDAS_REG_EXTRACTOR("scroll_down_num", "scroll_down_num", predict::get_scroll_down_num);
    FEEDAS_REG_EXTRACTOR("scroll_up_num", "scroll_up_num", predict::get_scroll_up_num);

    FEEDAS_REG_EXTRACTOR("feed_eshow_level", "feed_eshow_level", predict::get_feed_eshow_level);
    FEEDAS_REG_EXTRACTOR("feed_charge_level", "feed_charge_level", predict::get_feed_charge_level);
    FEEDAS_REG_EXTRACTOR("fau", "fau", predict::get_fau);
    FEEDAS_REG_EXTRACTOR("is_new_user", "is_new_user", predict::get_is_new_user);
    FEEDAS_REG_EXTRACTOR("feed_ctr_last_pv", "feed_ctr_last_pv", predict::get_feed_ctr_last_pv);
    FEEDAS_REG_EXTRACTOR("feed_browsing_time_last_pv", "feed_browsing_time_last_pv", predict::get_feed_browsing_time_last_pv);
    FEEDAS_REG_EXTRACTOR("rank", "rank", predict::get_rank);
    FEEDAS_REG_EXTRACTOR("position_step", "position_step", predict::get_position_step);

    FEEDAS_REG_EXTRACTOR("feed_upload_news_id", "feed_upload_news_id", predict::get_feed_upload_news_id);
    FEEDAS_REG_EXTRACTOR("feed_upload_category", "feed_upload_category", predict::get_feed_upload_category);
    FEEDAS_REG_EXTRACTOR("feed_upload_category_2", "feed_upload_category_2", predict::get_feed_upload_category_2);
    FEEDAS_REG_EXTRACTOR("feed_upload_clk", "feed_upload_clk", predict::get_feed_upload_clk);
    FEEDAS_REG_EXTRACTOR("feed_upload_refresh_count", "feed_upload_refresh_count", predict::get_feed_upload_refresh_count);
    FEEDAS_REG_EXTRACTOR("feed_upload_tag", "feed_upload_tag", predict::get_feed_upload_tag);
    FEEDAS_REG_EXTRACTOR("feed_upload_clk_ts", "feed_upload_clk_ts", predict::get_feed_upload_clk_ts);
    FEEDAS_REG_EXTRACTOR("feed_upload_src", "feed_upload_src", predict::get_feed_upload_src);

    FEEDAS_REG_EXTRACTOR("ctr_unitid", "ctr_unitid", predict::get_scvrq_coec_ctr_unitid);
    FEEDAS_REG_EXTRACTOR("cvr_unitid", "cvr_unitid", predict::get_scvrq_coec_cvr_unitid);
    FEEDAS_REG_EXTRACTOR("ctcvr_unitid", "ctcvr_unitid", predict::get_scvrq_coec_ctcvr_unitid);
    FEEDAS_REG_EXTRACTOR("show_unitid", "show_unitid", predict::get_scvrq_coec_show_unitid);
    FEEDAS_REG_EXTRACTOR("clk_unitid", "clk_unitid", predict::get_scvrq_coec_clk_unitid);
    FEEDAS_REG_EXTRACTOR("conv_unitid", "conv_unitid", predict::get_scvrq_coec_conv_unitid); 
    FEEDAS_REG_EXTRACTOR("ctr_userid", "ctr_userid", predict::get_scvrq_coec_ctr_userid);
    FEEDAS_REG_EXTRACTOR("cvr_userid", "cvr_userid", predict::get_scvrq_coec_cvr_userid);
    FEEDAS_REG_EXTRACTOR("ctcvr_userid", "ctcvr_userid", predict::get_scvrq_coec_ctcvr_userid);
    FEEDAS_REG_EXTRACTOR("show_userid", "show_userid", predict::get_scvrq_coec_show_userid);
    FEEDAS_REG_EXTRACTOR("clk_userid", "clk_userid", predict::get_scvrq_coec_clk_userid);
    FEEDAS_REG_EXTRACTOR("conv_userid", "conv_userid", predict::get_scvrq_coec_conv_userid);

    FEEDAS_REG_EXTRACTOR("iqiyi_user_tag1", "iqiyi_user_tag1", predict::get_iqiyi_user_tag1);
    FEEDAS_REG_EXTRACTOR("iqiyi_user_tag2", "iqiyi_user_tag2", predict::get_iqiyi_user_tag2);
    FEEDAS_REG_EXTRACTOR("iqiyi_user_tag3", "iqiyi_user_tag3", predict::get_iqiyi_user_tag3);
    FEEDAS_REG_EXTRACTOR("iqiyi_user_tag4", "iqiyi_user_tag4", predict::get_iqiyi_user_tag4);

    FEEDAS_REG_EXTRACTOR("ns_gid", "ns_gid", predict::get_ns_gid);
    FEEDAS_REG_EXTRACTOR("ns_penname", "ns_penname", predict::get_ns_penname);
    FEEDAS_REG_EXTRACTOR("ns_site", "ns_site", predict::get_ns_site);
    FEEDAS_REG_EXTRACTOR("ns_description", "ns_description", predict::get_ns_description);
    FEEDAS_REG_EXTRACTOR("ns_chaptercount", "ns_chaptercount", predict::get_ns_chaptercount);
    FEEDAS_REG_EXTRACTOR("ns_category", "ns_category", predict::get_ns_category);
    FEEDAS_REG_EXTRACTOR("ns_tagname", "ns_tagname", predict::get_ns_tagname);
    FEEDAS_REG_EXTRACTOR("ns_bookstatus", "ns_bookstatus", predict::get_ns_bookstatus);
    FEEDAS_REG_EXTRACTOR("ns_word_sum", "ns_word_sum", predict::get_ns_word_sum);
    FEEDAS_REG_EXTRACTOR("ns_price_status", "ns_price_status", predict::get_ns_price_status);
    FEEDAS_REG_EXTRACTOR("ns_book_type", "ns_book_type", predict::get_ns_book_type);
    FEEDAS_REG_EXTRACTOR("ns_bookemb", "ns_bookemb", predict::get_ns_bookemb);
    FEEDAS_REG_EXTRACTOR("ns_pretrain_emb1", "ns_pretrain_emb1", predict::get_ns_pretrain_emb1);
    FEEDAS_REG_EXTRACTOR("ns_pretrain_emb2", "ns_pretrain_emb2", predict::get_ns_pretrain_emb2);
    FEEDAS_REG_EXTRACTOR("ns_placeholder1", "ns_placeholder1", predict::get_ns_placeholder1);
    FEEDAS_REG_EXTRACTOR("ns_placeholder2", "ns_placeholder2", predict::get_ns_placeholder2);
    
    FEEDAS_REG_EXTRACTOR("pagespeed", "pagespeed", predict::get_novel_pagespeed);
    FEEDAS_REG_EXTRACTOR("fontsize", "fontsize", predict::get_novel_fontsize);
    FEEDAS_REG_EXTRACTOR("chapter_title", "chapter_title", predict::get_novel_chapttitle);
    FEEDAS_REG_EXTRACTOR("fontsize_level", "fontsize_level", predict::get_fontsize_level);
    FEEDAS_REG_EXTRACTOR("novel_readBg", "novel_readBg", predict::get_novel_readBg);
    FEEDAS_REG_EXTRACTOR("bright_level", "bright_level", predict::get_bright_level);
    FEEDAS_REG_EXTRACTOR("linespace", "linespace", predict::get_novel_linespace);
    FEEDAS_REG_EXTRACTOR("flip_style", "flip_style", predict::get_flip_style);
    FEEDAS_REG_EXTRACTOR("is_banner", "is_banner", predict::get_is_banner);
    FEEDAS_REG_EXTRACTOR("is_program", "is_program", predict::get_is_program);
    FEEDAS_REG_EXTRACTOR("pa_device_id", "pa_device_id", predict::get_pa_device_id);


    FEEDAS_REG_EXTRACTOR("bes_refresh_state", "bes_refresh_state", predict::get_bes_refresh_state);
    FEEDAS_REG_EXTRACTOR("bes_refresh_count", "bes_refresh_count", predict::get_bes_refresh_count);
    FEEDAS_REG_EXTRACTOR("bes_category_profile", "bes_category_profile", predict::get_bes_category_profile);
    FEEDAS_REG_EXTRACTOR("bes_site_profile", "bes_site_profile", predict::get_bes_site_profile);
    FEEDAS_REG_EXTRACTOR("bes_feed_attention_video", "bes_feed_attention_video", predict::get_bes_feed_attention_video);
    FEEDAS_REG_EXTRACTOR("bes_feed_attention_short_attentions", "bes_feed_attention_short_attentions", predict::get_bes_feed_attention_short_attentions);
    FEEDAS_REG_EXTRACTOR("bes_realtime_total_status", "bes_realtime_total_status", predict::get_bes_realtime_total_status);
    FEEDAS_REG_EXTRACTOR("bes_realtime_ideaid_status", "bes_realtime_ideaid_status", predict::get_bes_realtime_ideaid_status);
    FEEDAS_REG_EXTRACTOR("bes_realtime_mtid_status", "bes_realtime_mtid_status", predict::get_bes_realtime_mtid_status);

    FEEDAS_REG_EXTRACTOR("bes_clk_conv_total_profile_day30", "bes_clk_conv_total_profile_day30", predict::get_bes_clk_conv_total_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_cmatch_profile_day30", "bes_clk_conv_cmatch_profile_day30", predict::get_bes_clk_conv_cmatch_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_userid_profile_day30", "bes_clk_conv_userid_profile_day30", predict::get_bes_clk_conv_userid_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_ideaid_profile_day30", "bes_clk_conv_ideaid_profile_day30", predict::get_bes_clk_conv_ideaid_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_title_profile_day30", "bes_clk_conv_title_profile_day30", predict::get_bes_clk_conv_title_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mtid_profile_day30", "bes_clk_conv_mtid_profile_day30", predict::get_bes_clk_conv_mtid_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_tu_profile_day30", "bes_clk_conv_tu_profile_day30", predict::get_bes_clk_conv_tu_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_cn_profile_day30", "bes_clk_conv_cn_profile_day30", predict::get_bes_clk_conv_cn_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mediaid_profile_day30", "bes_clk_conv_mediaid_profile_day30", predict::get_bes_clk_conv_mediaid_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mediacategory_profile_day30", "bes_clk_conv_mediacategory_profile_day30", predict::get_bes_clk_conv_mediacategory_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_appsid_profile_day30", "bes_clk_conv_appsid_profile_day30", predict::get_bes_clk_conv_appsid_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_transtype_profile_day30", "bes_clk_conv_transtype_profile_day30", predict::get_bes_clk_conv_transtype_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_subject_profile_day30", "bes_clk_conv_subject_profile_day30", predict::get_bes_clk_conv_subject_profile_day30);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_megtrade_profile_day30", "bes_clk_conv_megtrade_profile_day30", predict::get_bes_clk_conv_megtrade_profile_day30);

    FEEDAS_REG_EXTRACTOR("history_shows_7day", "history_shows_7day", predict::get_history_shows_7day);
    FEEDAS_REG_EXTRACTOR("history_fplays_7day", "history_fplays_7day", predict::get_history_fplays_7day);
    FEEDAS_REG_EXTRACTOR("history_clks_7day", "history_clks_7day", predict::get_history_clks_7day);
    FEEDAS_REG_EXTRACTOR("seqs_time_bucket_clk_7day", "seqs_time_bucket_clk_7day", predict::get_seqs_time_bucket_clk_7day);
    FEEDAS_REG_EXTRACTOR("history_splays_7day", "history_splays_7day", predict::get_history_splays_7day);
    FEEDAS_REG_EXTRACTOR("profile_hour_show_splay_7day", "profile_hour_show_splay_7day", predict::get_profile_hour_show_splay_7day);
    FEEDAS_REG_EXTRACTOR("profile_time_bucket_show_clk_3day", "profile_time_bucket_show_clk_3day", predict::get_profile_time_bucket_show_clk_3day);
    FEEDAS_REG_EXTRACTOR("profile_video_url_sign_show_clk_7day", "profile_video_url_sign_show_clk_7day", predict::get_profile_video_url_sign_show_clk_7day);
    FEEDAS_REG_EXTRACTOR("profile_trade2_kuaihua_clk_7day", "profile_trade2_kuaihua_clk_7day", predict::get_profile_trade2_kuaihua_clk_7day);
    FEEDAS_REG_EXTRACTOR("profile_mt_id_kuaihua_clk_7day", "profile_mt_id_kuaihua_clk_7day", predict::get_profile_mt_id_kuaihua_clk_7day);
    FEEDAS_REG_EXTRACTOR("profile_brand_kuaihua_clk_7day", "profile_brand_kuaihua_clk_7day", predict::get_profile_brand_kuaihua_clk_7day);
    FEEDAS_REG_EXTRACTOR("profile_hour_show_clk_7day", "profile_hour_show_clk_7day", predict::get_profile_hour_show_clk_7day);

    FEEDAS_REG_EXTRACTOR("bes_clk_conv_total_profile_day7", "bes_clk_conv_total_profile_day7", predict::get_bes_clk_conv_total_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_cmatch_profile_day7", "bes_clk_conv_cmatch_profile_day7", predict::get_bes_clk_conv_cmatch_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_userid_profile_day7", "bes_clk_conv_userid_profile_day7", predict::get_bes_clk_conv_userid_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_ideaid_profile_day7", "bes_clk_conv_ideaid_profile_day7", predict::get_bes_clk_conv_ideaid_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_title_profile_day7", "bes_clk_conv_title_profile_day7", predict::get_bes_clk_conv_title_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mtid_profile_day7", "bes_clk_conv_mtid_profile_day7", predict::get_bes_clk_conv_mtid_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_tu_profile_day7", "bes_clk_conv_tu_profile_day7", predict::get_bes_clk_conv_tu_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_cn_profile_day7", "bes_clk_conv_cn_profile_day7", predict::get_bes_clk_conv_cn_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mediaid_profile_day7", "bes_clk_conv_mediaid_profile_day7", predict::get_bes_clk_conv_mediaid_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_mediacategory_profile_day7", "bes_clk_conv_mediacategory_profile_day7", predict::get_bes_clk_conv_mediacategory_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_appsid_profile_day7", "bes_clk_conv_appsid_profile_day7", predict::get_bes_clk_conv_appsid_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_transtype_profile_day7", "bes_clk_conv_transtype_profile_day7", predict::get_bes_clk_conv_transtype_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_subject_profile_day7", "bes_clk_conv_subject_profile_day7", predict::get_bes_clk_conv_subject_profile_day7);
    FEEDAS_REG_EXTRACTOR("bes_clk_conv_megtrade_profile_day7", "bes_clk_conv_megtrade_profile_day7", predict::get_bes_clk_conv_megtrade_profile_day7);
    
    FEEDAS_REG_EXTRACTOR("bes_shop_bundle_id", "bes_shop_bundle_id", predict::get_bes_shop_bundle_id);
    FEEDAS_REG_EXTRACTOR("bes_shop_market_id", "bes_shop_market_id", predict::get_bes_shop_market_id);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_name", "bes_shop_app_name", predict::get_bes_shop_app_name);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_base_category", "bes_shop_app_base_category", predict::get_bes_shop_app_base_category);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_download_num", "bes_shop_app_download_num", predict::get_bes_shop_app_download_num);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_comment_score", "bes_shop_app_comment_score", predict::get_bes_shop_app_comment_score);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_comment_count", "bes_shop_app_comment_count", predict::get_bes_shop_app_comment_count);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_dev_name", "bes_shop_app_dev_name", predict::get_bes_shop_app_dev_name);
    FEEDAS_REG_EXTRACTOR("bes_shop_app_size", "bes_shop_app_size", predict::get_bes_shop_app_size);
    FEEDAS_REG_EXTRACTOR("bes_shop_is_sale", "bes_shop_is_sale", predict::get_bes_shop_is_sale);

    FEEDAS_REG_EXTRACTOR("pa_nid", "pa_nid", predict::get_pa_nid);
    FEEDAS_REG_EXTRACTOR("long_term_fea_browse", "long_term_fea_browse", predict::get_long_term_fea_browse);
    FEEDAS_REG_EXTRACTOR("long_term_fea_ad", "long_term_fea_ad", predict::get_long_term_fea_ad);
    FEEDAS_REG_EXTRACTOR("long_term_fea_search", "long_term_fea_search", predict::get_long_term_fea_search);

    FEEDAS_REG_EXTRACTOR("user_intention_query_list", "user_intention_query_list", predict::get_user_intention_query_list);
    FEEDAS_REG_EXTRACTOR("user_intention_ad_list", "user_intention_ad_list", predict::get_user_intention_ad_list);

    FEEDAS_REG_EXTRACTOR("bes_cmatch_total_info_fix", "bes_cmatch_total_info_fix", predict::get_bes_cmatch_total_info_fix);
    FEEDAS_REG_EXTRACTOR("bes_appsid_total_info_fix", "bes_appsid_total_info_fix", predict::get_bes_appsid_total_info_fix);
    FEEDAS_REG_EXTRACTOR("bes_tu_total_info_fix", "bes_tu_total_info_fix", predict::get_bes_tu_total_info_fix);

    FEEDAS_REG_EXTRACTOR("uas_offline_interest_tag2", "uas_offline_interest_tag2", predict::get_uas_offline_interest_tag2);
    FEEDAS_REG_EXTRACTOR("uas_offline_interest_tag3", "uas_offline_interest_tag3", predict::get_uas_offline_interest_tag3);
    FEEDAS_REG_EXTRACTOR("uas_social_relation_adj1", "uas_social_relation_adj1", predict::get_uas_social_relation_adj1);

    FEEDAS_REG_EXTRACTOR("bes_novel_book_id", "bes_novel_book_id", predict::get_bes_novel_book_id);
    FEEDAS_REG_EXTRACTOR("bes_novel_book_cate", "bes_novel_book_cate", predict::get_bes_novel_book_cate);
    FEEDAS_REG_EXTRACTOR("bes_novel_book_words", "bes_novel_book_words", predict::get_bes_novel_book_words);

    FEEDAS_REG_EXTRACTOR("bes_tu_group", "bes_tu_group", predict::get_bes_tu_group);

    FEEDAS_REG_EXTRACTOR("age_gender_convprofile", "age_gender_convprofile", predict::get_age_gender_convprofile);
    FEEDAS_REG_EXTRACTOR("refresh_convprofile", "refresh_convprofile", predict::get_refresh_convprofile);
    FEEDAS_REG_EXTRACTOR("attention_video_convprofile", "attention_video_convprofile", predict::get_attention_video_convprofile);
    FEEDAS_REG_EXTRACTOR("short_attentions_convprofile", "short_attentions_convprofile", predict::get_short_attentions_convprofile);
    FEEDAS_REG_EXTRACTOR("attention_statics_convprofile", "attention_statics_convprofile", predict::get_attention_statics_convprofile);
    FEEDAS_REG_EXTRACTOR("secondary_cate_convprofile", "secondary_cate_convprofile", predict::get_secondary_cate_convprofile);
    FEEDAS_REG_EXTRACTOR("video_subcate_convprofile", "video_subcate_convprofile", predict::get_video_subcate_convprofile);
    FEEDAS_REG_EXTRACTOR("news_style_convprofile", "news_style_convprofile", predict::get_news_style_convprofile);
    FEEDAS_REG_EXTRACTOR("short_recent_convprofile", "short_recent_convprofile", predict::get_short_recent_convprofile);

    FEEDAS_REG_EXTRACTOR("age_gender_convprofile_new", "age_gender_convprofile_new", predict::get_age_gender_convprofile_new);
    FEEDAS_REG_EXTRACTOR("refresh_convprofile_new", "refresh_convprofile_new", predict::get_refresh_convprofile_new);
    FEEDAS_REG_EXTRACTOR("attention_video_convprofile_new", "attention_video_convprofile_new", predict::get_attention_video_convprofile_new);
    FEEDAS_REG_EXTRACTOR("short_attentions_convprofile_new", "short_attentions_convprofile_new", predict::get_short_attentions_convprofile_new);
    FEEDAS_REG_EXTRACTOR("attention_statics_convprofile_new", "attention_statics_convprofile_new", predict::get_attention_statics_convprofile_new);
    FEEDAS_REG_EXTRACTOR("secondary_cate_convprofile_new", "secondary_cate_convprofile_new", predict::get_secondary_cate_convprofile_new);
    FEEDAS_REG_EXTRACTOR("video_subcate_convprofile_new", "video_subcate_convprofile_new", predict::get_video_subcate_convprofile_new);
    FEEDAS_REG_EXTRACTOR("news_style_convprofile_new", "news_style_convprofile_new", predict::get_news_style_convprofile_new);
    FEEDAS_REG_EXTRACTOR("short_recent_convprofile_new", "short_recent_convprofile_new", predict::get_short_recent_convprofile_new);
    
    FEEDAS_REG_EXTRACTOR("unit_oneday_coec_info", "unit_oneday_coec_info", predict::get_unit_oneday_coec_info);
    FEEDAS_REG_EXTRACTOR("unit_threeday_coec_info", "unit_threeday_coec_info", predict::get_unit_threeday_coec_info);
    FEEDAS_REG_EXTRACTOR("unit_hour_coec_info", "unit_hour_coec_info", predict::get_unit_hour_coec_info);
    FEEDAS_REG_EXTRACTOR("user_oneday_coec_info", "user_oneday_coec_info", predict::get_user_oneday_coec_info);
    FEEDAS_REG_EXTRACTOR("user_threeday_coec_info", "user_threeday_coec_info", predict::get_user_threeday_coec_info);
    FEEDAS_REG_EXTRACTOR("user_hour_coec_info", "user_hour_coec_info", predict::get_user_hour_coec_info);
    FEEDAS_REG_EXTRACTOR("brand_oneday_coec_info", "brand_oneday_coec_info", predict::get_brand_oneday_coec_info);
    FEEDAS_REG_EXTRACTOR("brand_threeday_coec_info", "brand_threeday_coec_info", predict::get_brand_threeday_coec_info);
    FEEDAS_REG_EXTRACTOR("brand_hour_coec_info", "brand_hour_coec_info", predict::get_brand_hour_coec_info);
    
    FEEDAS_REG_EXTRACTOR("program_video_id", "program_video_id", predict::get_program_video_id);
    FEEDAS_REG_EXTRACTOR("program_video_sign", "program_video_sign", predict::get_program_video_sign);

    FEEDAS_REG_EXTRACTOR("is_video_mt", "is_video_mt", predict::get_is_video_mt);

    FEEDAS_REG_EXTRACTOR("bes_rec_query", "bes_rec_query", predict::get_bes_rec_query);
    FEEDAS_REG_EXTRACTOR("bes_dt_fc_interests_id", "bes_dt_fc_interests_id", predict::get_bes_dt_fc_interest_id);
    
    // appstore search query for annq
    FEEDAS_REG_EXTRACTOR("bes_appstore_search_query_short", "bes_appstore_search_query_short", predict::get_bes_appstore_search_query_short);
    FEEDAS_REG_EXTRACTOR("bes_appstore_search_query_long", "bes_appstore_search_query_long", predict::get_bes_appstore_search_query_long);
    
    // ge tui for annq
    FEEDAS_REG_EXTRACTOR("getui_consume_level", "getui_consume_level", predict::get_getui_consume_level);
    FEEDAS_REG_EXTRACTOR("getui_consume_behavior", "getui_consume_behavior", predict::get_getui_consume_behavior);
    FEEDAS_REG_EXTRACTOR("getui_mobile_brand", "getui_mobile_brand", predict::get_getui_mobile_brand);
    FEEDAS_REG_EXTRACTOR("getui_mobile_language", "getui_mobile_language", predict::get_getui_mobile_language);
    FEEDAS_REG_EXTRACTOR("getui_life_stage", "getui_life_stage", predict::get_getui_life_stage);
    FEEDAS_REG_EXTRACTOR("getui_interest", "getui_interest", predict::get_getui_interest);
    FEEDAS_REG_EXTRACTOR("getui_interest_weight", "getui_interest_weight", predict::get_getui_interest_weight);
    FEEDAS_REG_EXTRACTOR("getui_applist", "getui_applist", predict::get_getui_applist);
    FEEDAS_REG_EXTRACTOR("getui_applist_install", "getui_applist_install", predict::get_getui_applist_install);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level0", "getui_applist_active_level0", predict::get_getui_applist_active_level0);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level1", "getui_applist_active_level1", predict::get_getui_applist_active_level1);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level2", "getui_applist_active_level2", predict::get_getui_applist_active_level2);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level3", "getui_applist_active_level3", predict::get_getui_applist_active_level3);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level4", "getui_applist_active_level4", predict::get_getui_applist_active_level4);
    FEEDAS_REG_EXTRACTOR("getui_applist_install_class", "getui_applist_install_class", predict::get_getui_applist_install_class);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level0_class", "getui_applist_active_level0_class", predict::get_getui_applist_active_level0_class);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level1_class", "getui_applist_active_level1_class", predict::get_getui_applist_active_level1_class);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level2_class", "getui_applist_active_level2_class", predict::get_getui_applist_active_level2_class);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level3_class", "getui_applist_active_level3_class", predict::get_getui_applist_active_level3_class);
    FEEDAS_REG_EXTRACTOR("getui_applist_active_level4_class", "getui_applist_active_level4_class", predict::get_getui_applist_active_level4_class);
    FEEDAS_REG_EXTRACTOR("clique_graph_uservec_128d", "clique_graph_uservec_128d", predict::get_clique_graph_uservec_128d);
    FEEDAS_REG_EXTRACTOR("sortq_clique_graph_uservec_128d", "sortq_clique_graph_uservec_128d", predict::get_sortq_clique_graph_uservec_128d);

    FEEDAS_REG_EXTRACTOR("getui_uservec", "getui_uservec", predict::get_getui_uservec);
    FEEDAS_REG_EXTRACTOR("brand_mapid", "brand_mapid", predict::get_brand_mapping_id);
    FEEDAS_REG_EXTRACTOR("model_id", "model_id", predict::get_model_id);
    FEEDAS_REG_EXTRACTOR("model_version", "model_version", predict::get_model_version);

    FEEDAS_REG_EXTRACTOR("bes_media_group_new", "bes_media_group_new", predict::get_bes_media_group_new);
    FEEDAS_REG_EXTRACTOR("bes_scene_group_new", "bes_scene_group_new", predict::get_bes_scene_group_new);
    FEEDAS_REG_EXTRACTOR("mobile_info_price_id", "mobile_info_price_id", predict::get_mobile_info_price_id);
   
    FEEDAS_REG_EXTRACTOR("remain_deep_trans_type", "remain_deep_trans_type", predict::get_remain_deep_trans_type);

    // cooperation datas for roiq
    FEEDAS_REG_EXTRACTOR("gt_consume_level", "gt_consume_level", predict::get_gt_consume_level);
    FEEDAS_REG_EXTRACTOR("gt_consume_behavior", "gt_consume_behavior", predict::get_gt_consume_behavior);
    FEEDAS_REG_EXTRACTOR("gt_mobile_brand", "gt_mobile_brand", predict::get_gt_mobile_brand);
    FEEDAS_REG_EXTRACTOR("gt_mobile_language", "gt_mobile_language", predict::get_gt_mobile_language);
    FEEDAS_REG_EXTRACTOR("gt_snd_level_interest", "gt_snd_level_interest", predict::get_gt_snd_level_interest);
    FEEDAS_REG_EXTRACTOR("gt_trd_level_interest", "gt_trd_level_interest", predict::get_gt_trd_level_interest);
    FEEDAS_REG_EXTRACTOR("gt_interest", "gt_interest", predict::get_gt_interest);
    FEEDAS_REG_EXTRACTOR("gt_applist", "gt_applist", predict::get_gt_applist);

    FEEDAS_REG_EXTRACTOR("bes_conv_profile_cmatch_cvr", "bes_conv_profile_cmatch_cvr", predict::get_bes_conv_profile_cmatch_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_tu_cvr", "bes_conv_profile_tu_cvr", predict::get_bes_conv_profile_tu_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_userid_cvr", "bes_conv_profile_userid_cvr", predict::get_bes_conv_profile_userid_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_unitid_cvr", "bes_conv_profile_unitid_cvr", predict::get_bes_conv_profile_unitid_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_planid_cvr", "bes_conv_profile_planid_cvr", predict::get_bes_conv_profile_planid_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_transtype_cvr", "bes_conv_profile_transtype_cvr", predict::get_bes_conv_profile_transtype_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_gt_snd_level_interest_cvr", "bes_conv_profile_gt_snd_level_interest_cvr", predict::get_bes_conv_profile_gt_snd_level_interest_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_gt_trd_level_interest_cvr", "bes_conv_profile_gt_trd_level_interest_cvr", predict::get_bes_conv_profile_gt_trd_level_interest_cvr);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_cmatch", "bes_conv_profile_cmatch", predict::get_bes_conv_profile_cmatch);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_tu", "bes_conv_profile_tu", predict::get_bes_conv_profile_tu);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_userid", "bes_conv_profile_userid", predict::get_bes_conv_profile_userid);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_unitid", "bes_conv_profile_unitid", predict::get_bes_conv_profile_unitid);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_planid", "bes_conv_profile_planid", predict::get_bes_conv_profile_planid);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_transtype", "bes_conv_profile_transtype", predict::get_bes_conv_profile_transtype);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_gt_snd_level_interest", "bes_conv_profile_gt_snd_level_interest", predict::get_bes_conv_profile_gt_snd_level_interest);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_gt_trd_level_interest", "bes_conv_profile_gt_trd_level_interest", predict::get_bes_conv_profile_gt_trd_level_interest);
    FEEDAS_REG_EXTRACTOR("bes_conv_profile_ad_cvr", "bes_conv_profile_ad_cvr", predict::get_bes_conv_profile_ad_cvr);
    
    // style
    FEEDAS_REG_EXTRACTOR("style_template_id","style_template_id",predict::get_style_template_id);
    FEEDAS_REG_EXTRACTOR("style_legal_plugin","style_legal_plugin",predict::get_style_legal_plugin);
    FEEDAS_REG_EXTRACTOR("style_slot_id","style_slot_id",predict::get_style_slot_id);
    FEEDAS_REG_EXTRACTOR("style_plugin_id","style_plugin_id",predict::get_style_plugin_id);
    FEEDAS_REG_EXTRACTOR("style_plugin_param","style_plugin_param",predict::get_style_plugin_param);
    FEEDAS_REG_EXTRACTOR("style_legal_param","style_legal_param",predict::get_style_legal_param);

    // clk tags
    FEEDAS_REG_EXTRACTOR("clk_csid_as_tags", "clk_csid_as_tags", predict::get_clk_csid_as_tags);
    FEEDAS_REG_EXTRACTOR("clk_csid_vs_tags", "clk_csid_vs_tags", predict::get_clk_csid_vs_tags);
    FEEDAS_REG_EXTRACTOR("clk_vid_as_tags", "clk_vid_as_tags", predict::get_clk_vid_as_tags);
    FEEDAS_REG_EXTRACTOR("clk_vid_vs_tags", "clk_vid_vs_tags", predict::get_clk_vid_vs_tags);

    // clk profiles
    FEEDAS_REG_EXTRACTOR("clk_as_csid_prof", "clk_as_csid_prof", predict::get_clk_as_csid_prof);
    FEEDAS_REG_EXTRACTOR("clk_as_vid_prof", "clk_as_vid_prof", predict::get_clk_as_vid_prof);
    FEEDAS_REG_EXTRACTOR("clk_as_4w1_prof", "clk_as_4w1_prof", predict::get_clk_as_4w1_prof);
    FEEDAS_REG_EXTRACTOR("clk_vs_csid_prof", "clk_vs_csid_prof", predict::get_clk_vs_csid_prof);
    FEEDAS_REG_EXTRACTOR("clk_vs_vid_prof", "clk_vs_vid_prof", predict::get_clk_vs_vid_prof);
    FEEDAS_REG_EXTRACTOR("clk_vs_4w1_prof", "clk_vs_4w1_prof", predict::get_clk_vs_4w1_prof);

    // eplay coec
    FEEDAS_REG_EXTRACTOR("eplay_ideaid_coec", "eplay_ideaid_coec", predict::get_eplay_ideaid_coec);
    FEEDAS_REG_EXTRACTOR("eplay_unitid_coec", "eplay_unitid_coec", predict::get_eplay_unitid_coec);
    FEEDAS_REG_EXTRACTOR("eplay_vs_coec", "eplay_vs_coec", predict::get_eplay_vs_coec);

    // conv tags
    FEEDAS_REG_EXTRACTOR("conv_csid_as_tags", "conv_csid_as_tags", predict::get_conv_csid_as_tags);
    FEEDAS_REG_EXTRACTOR("conv_csid_vs_tags", "conv_csid_vs_tags", predict::get_conv_csid_vs_tags);
    FEEDAS_REG_EXTRACTOR("conv_vid_as_tags", "conv_vid_as_tags", predict::get_conv_vid_as_tags);
    FEEDAS_REG_EXTRACTOR("conv_vid_vs_tags", "conv_vid_vs_tags", predict::get_conv_vid_vs_tags);

    // conv coec
    FEEDAS_REG_EXTRACTOR("conv_csid_as_coec", "conv_csid_as_coec", predict::get_conv_csid_as_coec);
    FEEDAS_REG_EXTRACTOR("conv_csid_vs_coec", "conv_csid_vs_coec", predict::get_conv_csid_vs_coec);
    FEEDAS_REG_EXTRACTOR("conv_vid_as_coec", "conv_vid_as_coec", predict::get_conv_vid_as_coec);
    FEEDAS_REG_EXTRACTOR("conv_vid_vs_coec", "conv_vid_vs_coec", predict::get_conv_vid_vs_coec);

    FEEDAS_REG_EXTRACTOR("common_videoid", "videoid", predict::get_common_videoid);


    FEEDAS_REG_EXTRACTOR("roiq_unitid_coec", "roiq_unitid_coec", predict::get_roiq_unitid_coec);
    FEEDAS_REG_EXTRACTOR("roiq_userid_coec", "roiq_userid_coec", predict::get_roiq_userid_coec);
    FEEDAS_REG_EXTRACTOR("roiq_brand_coec", "roiq_brand_coec", predict::get_roiq_brand_coec);


    FEEDAS_REG_EXTRACTOR("roiq_spu_id", "roiq_spu_id", predict::get_roiq_spu_id);
    FEEDAS_REG_EXTRACTOR("roiq_spu_price", "roiq_spu_price", predict::get_roiq_spu_price);
    FEEDAS_REG_EXTRACTOR("roiq_spu_product_name", "roiq_spu_product_name", predict::get_roiq_spu_product_name);
    
    FEEDAS_REG_EXTRACTOR("rep_planid", "planid", predict::get_rep_planid);
    FEEDAS_REG_EXTRACTOR("rep_unitid", "unitid", predict::get_rep_unitid);
    FEEDAS_REG_EXTRACTOR("rep_ideaid", "ideaid", predict::get_rep_ideaid);
    FEEDAS_REG_EXTRACTOR("rep_transid", "trans_id", predict::get_rep_transid);
    FEEDAS_REG_EXTRACTOR("rep_ocpc_trans_id", "ocpc_trans_id", predict::get_rep_ocpc_trans_id);
    FEEDAS_REG_EXTRACTOR("rep_title", "title", predict::get_rep_title);
    
    // id mapping
    FEEDAS_REG_EXTRACTOR("mp_userid", "mp_userid", predict::get_mp_userid);
    FEEDAS_REG_EXTRACTOR("mp_planid", "mp_planid", predict::get_mp_planid);
    FEEDAS_REG_EXTRACTOR("mp_unitid", "mp_unitid", predict::get_mp_unitid);
    FEEDAS_REG_EXTRACTOR("mp_ideaid", "mp_ideaid", predict::get_mp_ideaid);
    FEEDAS_REG_EXTRACTOR("mp_transid", "mp_transid", predict::get_mp_transid);
    FEEDAS_REG_EXTRACTOR("mp_mtid", "mp_mtid", predict::get_mp_mtid);
    FEEDAS_REG_EXTRACTOR("mp_brand", "mp_brand", predict::get_mp_brand);
    FEEDAS_REG_EXTRACTOR("mp_title", "mp_title", predict::get_mp_title);
    FEEDAS_REG_EXTRACTOR("mp_transtype", "mp_transtype", predict::get_mp_transtype);
    FEEDAS_REG_EXTRACTOR("mp_deeptranstype", "mp_deeptranstype", predict::get_mp_deeptranstype);
    
    //image info
    FEEDAS_REG_EXTRACTOR("text_score", "text_score", predict::get_text_score);
    FEEDAS_REG_EXTRACTOR("table_score", "table_score", predict::get_table_score);
    FEEDAS_REG_EXTRACTOR("screen_score", "screen_score", predict::get_screen_score);
    FEEDAS_REG_EXTRACTOR("card_score", "card_score", predict::get_card_score);
    FEEDAS_REG_EXTRACTOR("doctor_score", "doctor_score", predict::get_doctor_score);
    FEEDAS_REG_EXTRACTOR("board_score", "board_score", predict::get_board_score);
    FEEDAS_REG_EXTRACTOR("disgust_score", "disgust_score", predict::get_disgust_score);
    FEEDAS_REG_EXTRACTOR("qr_score", "qr_score", predict::get_qr_score);
    FEEDAS_REG_EXTRACTOR("pure_score", "pure_score", predict::get_pure_score);
    FEEDAS_REG_EXTRACTOR("college_score", "college_score", predict::get_college_score);
    FEEDAS_REG_EXTRACTOR("face_number", "face_number", predict::get_face_number);
    FEEDAS_REG_EXTRACTOR("ocr_content", "ocr_content", predict::get_ocr_content);
    FEEDAS_REG_EXTRACTOR("ocr_ratio", "ocr_ratio", predict::get_ocr_ratio);
    FEEDAS_REG_EXTRACTOR("ocr_filter", "ocr_filter", predict::get_ocr_filter);
    FEEDAS_REG_EXTRACTOR("aesthetic_score", "aesthetic_score", predict::get_aesthetic_score);
    FEEDAS_REG_EXTRACTOR("sharpness_score", "sharpness_score", predict::get_sharpness_score);
    FEEDAS_REG_EXTRACTOR("class_4wtop1", "class_4wtop1", predict::get_class_4wtop1);
    FEEDAS_REG_EXTRACTOR("class_4wtop2", "class_4wtop2", predict::get_class_4wtop2);
    FEEDAS_REG_EXTRACTOR("class_4wtop3", "class_4wtop3", predict::get_class_4wtop3);
    FEEDAS_REG_EXTRACTOR("class_970top1", "class_970top1", predict::get_class_970top1);
    FEEDAS_REG_EXTRACTOR("class_970top2", "class_970top2", predict::get_class_970top2);
    FEEDAS_REG_EXTRACTOR("class_970top3", "class_970top3", predict::get_class_970top3);
    FEEDAS_REG_EXTRACTOR("class_4wtop1_id", "class_4wtop1_id", predict::get_class_4wtop1_id);
    FEEDAS_REG_EXTRACTOR("class_4wtop2_id", "class_4wtop2_id", predict::get_class_4wtop2_id);
    FEEDAS_REG_EXTRACTOR("class_4wtop3_id", "class_4wtop3_id", predict::get_class_4wtop3_id);
    FEEDAS_REG_EXTRACTOR("class_970top1_id", "class_970top1_id", predict::get_class_970top1_id);
    FEEDAS_REG_EXTRACTOR("class_970top2_id", "class_970top2_id", predict::get_class_970top2_id);
    FEEDAS_REG_EXTRACTOR("class_970top3_id", "class_970top3_id", predict::get_class_970top3_id);
    FEEDAS_REG_EXTRACTOR("examq_rank", "examq_rank", predict::get_examq_rank);
    FEEDAS_REG_EXTRACTOR("triggered_query", "triggered_query", predict::get_triggered_query);
    FEEDAS_REG_EXTRACTOR("triggered_strategy", "triggered_strategy", predict::get_triggered_strategy);
    
    //video_profile_info
    FEEDAS_REG_EXTRACTOR("video_profile_weekday_clks", "video_profile_weekday_clks", predict::get_video_profile_weekday_clks);
    FEEDAS_REG_EXTRACTOR("video_profile_daytime_clks", "video_profile_daytime_clks", predict::get_video_profile_daytime_clks);
    FEEDAS_REG_EXTRACTOR("video_profile_gapday_clks", "video_profile_gapday_clks", predict::get_video_profile_gapday_clks);
    FEEDAS_REG_EXTRACTOR("video_profile_truncate_tag", "video_profile_truncate_tag", predict::get_video_profile_truncate_tag);

    FEEDAS_REG_EXTRACTOR("title_quant_cluster_list", "title_quant_cluster_list", predict::get_title_quant_cluster_list);

    FEEDAS_REG_EXTRACTOR("dt_interest_1", "dt_interest_1", predict::get_dt_interest_1);
    FEEDAS_REG_EXTRACTOR("dt_interest_2", "dt_interest_2", predict::get_dt_interest_2);
    FEEDAS_REG_EXTRACTOR("iad_id", "iad_id", predict::get_iad_id);
    FEEDAS_REG_EXTRACTOR("dt_consum_intent", "dt_consum_intent", predict::get_dt_consum_intent);
    FEEDAS_REG_EXTRACTOR("feed_ad_entity_tag", "feed_ad_entity_tag", predict::get_feed_ad_entity_tag);
    
    FEEDAS_REG_EXTRACTOR("befor_minning_original_query", "befor_minning_original_query", predict::get_befor_minning_original_query);
    FEEDAS_REG_EXTRACTOR("befor_minning_original_query_v2", "befor_minning_original_query_v2", predict::get_befor_minning_original_query_v2);
  
    FEEDAS_REG_EXTRACTOR("xiutan_app_name", "xiutan_app_name", predict::get_xiutan_app_name);
    FEEDAS_REG_EXTRACTOR("xiutan_app_trade", "xiutan_app_trade", predict::get_xiutan_app_trade);
    // TODO
    FEEDAS_REG_EXTRACTOR("k12_price", "k12_price", predict::get_k12_price);
    FEEDAS_REG_EXTRACTOR("k12_price_bucket", "k12_price_bucket", predict::get_k12_price_bucket);
   
    FEEDAS_REG_EXTRACTOR("roiq_cmatch_tower_idx", "roiq_cmatch_tower_idx", predict::get_roiq_cmatch_tower_idx);
    FEEDAS_REG_EXTRACTOR("cmatch_tower_idx", "cmatch_tower_idx", predict::get_cmatch_tower_idx);
    FEEDAS_REG_EXTRACTOR("deeptranstype_tower_idx", "deeptranstype_tower_idx", predict::get_deeptranstype_tower_idx);

    FEEDAS_REG_EXTRACTOR("showurl", "showurl", predict::get_showurl);
    FEEDAS_REG_EXTRACTOR("pic_ids", "pic_ids", predict::get_pic_ids);
    FEEDAS_REG_EXTRACTOR("atid", "atid", predict::get_atid);
    FEEDAS_REG_EXTRACTOR("feed_clk_stay_time", "feed_clk_stay_time", predict::get_feed_clk_stay_time);
    // added by zhangweidong04 
    FEEDAS_REG_EXTRACTOR("bes_media_group", "bes_media_group", predict::get_bes_media_group);
    FEEDAS_REG_EXTRACTOR("bes_scene_group", "bes_scene_group", predict::get_bes_scene_group);

    // mt_id_comp
    FEEDAS_REG_EXTRACTOR("mt_id_comp", "mt_id", predict::get_mt_id_comp);

    FEEDAS_REG_EXTRACTOR("acg_person_credit", "acg_person_credit", predict::get_acg_person_credit);
    FEEDAS_REG_EXTRACTOR("acg_job_stable", "acg_job_stable", predict::get_acg_job_stable);
    FEEDAS_REG_EXTRACTOR("acg_high_consumer", "acg_high_consumer", predict::get_acg_high_consumer);
    FEEDAS_REG_EXTRACTOR("acg_bx_score_13", "acg_bx_score_13", predict::get_acg_bx_score_13);
    FEEDAS_REG_EXTRACTOR("acg_bx_score_10", "acg_bx_score_10", predict::get_acg_bx_score_10);
    FEEDAS_REG_EXTRACTOR("acg_wx_model_694", "acg_wx_model_694", predict::get_acg_wx_model_694);
    FEEDAS_REG_EXTRACTOR("acg_newuser", "acg_newuser", predict::get_acg_newuser);
    FEEDAS_REG_EXTRACTOR("acg_za_fraud", "acg_za_fraud", predict::get_acg_za_fraud);
    FEEDAS_REG_EXTRACTOR("acg_jiexin_score", "acg_jiexin_score", predict::get_acg_jiexin_score);
    
    FEEDAS_REG_EXTRACTOR("acg_v2_baixin_r0_raw", "acg_v2_baixin_r0_raw", predict::get_acg_v2_baixin_r0_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_baixin_r1_raw", "acg_v2_baixin_r1_raw", predict::get_acg_v2_baixin_r1_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv1_r0_raw", "acg_v2_an_fraudv1_r0_raw", predict::get_acg_v2_an_fraudv1_r0_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv1_r1_raw", "acg_v2_an_fraudv1_r1_raw", predict::get_acg_v2_an_fraudv1_r1_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r0_raw", "acg_v2_an_fraudv2_r0_raw", predict::get_acg_v2_an_fraudv2_r0_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r1_raw", "acg_v2_an_fraudv2_r1_raw", predict::get_acg_v2_an_fraudv2_r1_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r2_raw", "acg_v2_an_fraudv2_r2_raw", predict::get_acg_v2_an_fraudv2_r2_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_jiexin_score_raw", "acg_v2_jiexin_score_raw", predict::get_acg_v2_jiexin_score_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_paipaidai_score_raw", "acg_v2_paipaidai_score_raw", predict::get_acg_v2_paipaidai_score_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_wx_score_raw", "acg_v2_wx_score_raw", predict::get_acg_v2_wx_score_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_za_score_raw", "acg_v2_za_score_raw", predict::get_acg_v2_za_score_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_person_credit_raw", "acg_v2_person_credit_raw", predict::get_acg_v2_person_credit_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_high_consumer_raw", "acg_v2_high_consumer_raw", predict::get_acg_v2_high_consumer_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_job_stable_raw", "acg_v2_job_stable_raw", predict::get_acg_v2_job_stable_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_za_fraud_raw", "acg_v2_za_fraud_raw", predict::get_acg_v2_za_fraud_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_small_break_raw", "acg_v2_small_break_raw", predict::get_acg_v2_small_break_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_after_mid_break_raw", "acg_v2_after_mid_break_raw", predict::get_acg_v2_after_mid_break_raw);
    FEEDAS_REG_EXTRACTOR("acg_v2_mid_break_raw", "acg_v2_mid_break_raw", predict::get_acg_v2_mid_break_raw);

    FEEDAS_REG_EXTRACTOR("acg_v2_baixin_r0", "acg_v2_baixin_r0", predict::get_acg_v2_baixin_r0);
    FEEDAS_REG_EXTRACTOR("acg_v2_baixin_r1", "acg_v2_baixin_r1", predict::get_acg_v2_baixin_r1);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv1_r0", "acg_v2_an_fraudv1_r0", predict::get_acg_v2_an_fraudv1_r0);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv1_r1", "acg_v2_an_fraudv1_r1", predict::get_acg_v2_an_fraudv1_r1);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r0", "acg_v2_an_fraudv2_r0", predict::get_acg_v2_an_fraudv2_r0);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r1", "acg_v2_an_fraudv2_r1", predict::get_acg_v2_an_fraudv2_r1);
    FEEDAS_REG_EXTRACTOR("acg_v2_an_fraudv2_r2", "acg_v2_an_fraudv2_r2", predict::get_acg_v2_an_fraudv2_r2);
    FEEDAS_REG_EXTRACTOR("acg_v2_jiexin_score", "acg_v2_jiexin_score", predict::get_acg_v2_jiexin_score);
    FEEDAS_REG_EXTRACTOR("acg_v2_paipaidai_score", "acg_v2_paipaidai_score", predict::get_acg_v2_paipaidai_score);
    FEEDAS_REG_EXTRACTOR("acg_v2_wx_score", "acg_v2_wx_score", predict::get_acg_v2_wx_score);
    FEEDAS_REG_EXTRACTOR("acg_v2_za_score", "acg_v2_za_score", predict::get_acg_v2_za_score);
    FEEDAS_REG_EXTRACTOR("acg_v2_person_credit", "acg_v2_person_credit", predict::get_acg_v2_person_credit);
    FEEDAS_REG_EXTRACTOR("acg_v2_high_consumer", "acg_v2_high_consumer", predict::get_acg_v2_high_consumer);
    FEEDAS_REG_EXTRACTOR("acg_v2_job_stable", "acg_v2_job_stable", predict::get_acg_v2_job_stable);
    FEEDAS_REG_EXTRACTOR("acg_v2_za_fraud", "acg_v2_za_fraud", predict::get_acg_v2_za_fraud);
    FEEDAS_REG_EXTRACTOR("acg_v2_small_break", "acg_v2_small_break", predict::get_acg_v2_small_break);
    FEEDAS_REG_EXTRACTOR("acg_v2_after_mid_break", "acg_v2_after_mid_break", predict::get_acg_v2_after_mid_break);
    FEEDAS_REG_EXTRACTOR("acg_v2_mid_break", "acg_v2_mid_break", predict::get_acg_v2_mid_break);
    
    FEEDAS_REG_EXTRACTOR("show_sequence", "show_sequence", predict::get_show_sequence);
    FEEDAS_REG_EXTRACTOR("click_sequence", "click_sequence", predict::get_click_sequence);
    FEEDAS_REG_EXTRACTOR("conv_sequence", "conv_sequence", predict::get_conv_sequence);
    FEEDAS_REG_EXTRACTOR("entity_eshow_sequence", "entity_eshow_sequence", predict::get_entity_eshow_sequence);
    FEEDAS_REG_EXTRACTOR("entity_click_sequence", "entity_click_sequence", predict::get_entity_click_sequence);
    FEEDAS_REG_EXTRACTOR("entity_conv_sequence", "entity_conv_sequence", predict::get_entity_conv_sequence);
    FEEDAS_REG_EXTRACTOR("brand_eshow_sequence", "brand_eshow_sequence", predict::get_brand_eshow_sequence);
    FEEDAS_REG_EXTRACTOR("brand_click_sequence", "brand_click_sequence", predict::get_brand_click_sequence);
    FEEDAS_REG_EXTRACTOR("brand_conv_sequence", "brand_conv_sequence", predict::get_brand_conv_sequence);
    
    FEEDAS_REG_EXTRACTOR("realtime_subject_eshow_sequence", "realtime_subject_eshow_sequence", predict::get_realtime_subject_eshow_sequence);
    FEEDAS_REG_EXTRACTOR("realtime_subject_click_sequence", "realtime_subject_click_sequence", predict::get_realtime_subject_click_sequence);
    FEEDAS_REG_EXTRACTOR("realtime_entity_eshow_sequence", "realtime_entity_eshow_sequence", predict::get_realtime_entity_eshow_sequence);
    FEEDAS_REG_EXTRACTOR("realtime_entity_click_sequence", "realtime_entity_click_sequence", predict::get_realtime_entity_click_sequence);
    FEEDAS_REG_EXTRACTOR("realtime_brand_eshow_sequence", "realtime_brand_eshow_sequence", predict::get_realtime_brand_eshow_sequence);
    FEEDAS_REG_EXTRACTOR("realtime_brand_click_sequence", "realtime_brand_click_sequence", predict::get_realtime_brand_click_sequence);

    FEEDAS_REG_EXTRACTOR("clk_mmdict_subid_all", "clk_mmdict_subid_all", predict::get_clk_mmdict_subid_all);
    FEEDAS_REG_EXTRACTOR("clk_format", "clk_format", predict::get_clk_format);
    FEEDAS_REG_EXTRACTOR("clk_mmdict_rootid", "clk_mmdict_rootid", predict::get_clk_mmdict_rootid);
    FEEDAS_REG_EXTRACTOR("clk_brightness", "clk_brightness", predict::get_clk_brightness);
    FEEDAS_REG_EXTRACTOR("clk_content_type", "clk_content_type", predict::get_clk_content_type);
    FEEDAS_REG_EXTRACTOR("clk_marketing_cls", "clk_marketing_cls", predict::get_clk_marketing_cls);
    FEEDAS_REG_EXTRACTOR("clk_subtitle_position", "clk_subtitle_position", predict::get_clk_subtitle_position);
    FEEDAS_REG_EXTRACTOR("eplay_price_advantage", "eplay_price_advantage", predict::get_eplay_price_advantage);
    FEEDAS_REG_EXTRACTOR("eplay_format", "eplay_format", predict::get_eplay_format);
    FEEDAS_REG_EXTRACTOR("eplay_marketing_cls", "eplay_marketing_cls", predict::get_eplay_marketing_cls);

    FEEDAS_REG_EXTRACTOR("mmdict_subid_all", "mmdict_subid_all", predict::get_mmdict_subid_all);
    FEEDAS_REG_EXTRACTOR("format", "format", predict::get_format);
    FEEDAS_REG_EXTRACTOR("content_type", "content_type", predict::get_content_type);

    FEEDAS_REG_EXTRACTOR("is_video_coldboot_support", "is_video_coldboot_support", predict::get_is_video_coldboot_support);
    FEEDAS_REG_EXTRACTOR("subject_recent_show_click_event", "subject_recent_show_click_event", predict::get_subject_recent_show_click_event);
    FEEDAS_REG_EXTRACTOR("subject_recent_click_event", "subject_recent_click_event", predict::get_subject_recent_click_event);
    FEEDAS_REG_EXTRACTOR("subject_recent_click_conv_event", "subject_recent_click_conv_event", predict::get_subject_recent_click_conv_event);
    FEEDAS_REG_EXTRACTOR("subject_recent_conv_event", "subject_recent_conv_event", predict::get_subject_recent_conv_event);
    FEEDAS_REG_EXTRACTOR("entity_recent_show_click_event", "entity_recent_show_click_event", predict::get_entity_recent_show_click_event);
    FEEDAS_REG_EXTRACTOR("entity_recent_click_event", "entity_recent_click_event", predict::get_entity_recent_click_event);
    FEEDAS_REG_EXTRACTOR("entity_recent_click_conv_event", "entity_recent_click_conv_event", predict::get_entity_recent_click_conv_event);
    FEEDAS_REG_EXTRACTOR("entity_recent_conv_event", "entity_recent_conv_event", predict::get_entity_recent_conv_event);
    FEEDAS_REG_EXTRACTOR("brand_recent_show_click_event", "brand_recent_show_click_event", predict::get_brand_recent_show_click_event);
    FEEDAS_REG_EXTRACTOR("brand_recent_click_event", "brand_recent_click_event", predict::get_brand_recent_click_event);
    FEEDAS_REG_EXTRACTOR("brand_recent_click_conv_event", "brand_recent_click_conv_event", predict::get_brand_recent_click_conv_event);
    FEEDAS_REG_EXTRACTOR("brand_recent_conv_event", "brand_recent_conv_event", predict::get_brand_recent_conv_event);

    FEEDAS_REG_EXTRACTOR("title_mmdict_cluster_session", "title_mmdict_cluster_session", predict::get_title_mmdict_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_mmdict_first_cluster_session", "title_mmdict_first_cluster_session", predict::get_title_mmdict_first_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_mmdict_second_cluster_session", "title_mmdict_second_cluster_session", predict::get_title_mmdict_second_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_mmdict_third_cluster_session", "title_mmdict_third_cluster_session", predict::get_title_mmdict_third_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_mmdict_fourth_cluster_session", "title_mmdict_fourth_cluster_session", predict::get_title_mmdict_fourth_cluster_session);
    FEEDAS_REG_EXTRACTOR("url_mmdict_cluster_session", "url_mmdict_cluster_session", predict::get_url_mmdict_cluster_session);
    FEEDAS_REG_EXTRACTOR("url_mmdict_first_cluster_session", "url_mmdict_first_cluster_session", predict::get_url_mmdict_first_cluster_session);
    FEEDAS_REG_EXTRACTOR("url_mmdict_second_cluster_session", "url_mmdict_second_cluster_session", predict::get_url_mmdict_second_cluster_session);
    FEEDAS_REG_EXTRACTOR("url_mmdict_third_cluster_session", "url_mmdict_third_cluster_session", predict::get_url_mmdict_third_cluster_session);
    FEEDAS_REG_EXTRACTOR("url_mmdict_fourth_cluster_session", "url_mmdict_fourth_cluster_session", predict::get_url_mmdict_fourth_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_url_mmdict_cluster_session", "title_url_mmdict_cluster_session", predict::get_title_url_mmdict_cluster_session);
    FEEDAS_REG_EXTRACTOR("title_mmdict_cluster_profile", "title_mmdict_cluster_profile", predict::get_title_mmdict_cluster_profile);
    FEEDAS_REG_EXTRACTOR("url_mmdict_cluster_profile", "url_mmdict_cluster_profile", predict::get_url_mmdict_cluster_profile);
    FEEDAS_REG_EXTRACTOR("title_mmdict_cluster_stat", "title_mmdict_cluster_stat", predict::get_title_mmdict_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_mmdict_first_cluster_stat", "title_mmdict_first_cluster_stat", predict::get_title_mmdict_first_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_mmdict_second_cluster_stat", "title_mmdict_second_cluster_stat", predict::get_title_mmdict_second_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_mmdict_third_cluster_stat", "title_mmdict_third_cluster_stat", predict::get_title_mmdict_third_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_mmdict_fourth_cluster_stat", "title_mmdict_fourth_cluster_stat", predict::get_title_mmdict_fourth_cluster_stat);
    FEEDAS_REG_EXTRACTOR("url_mmdict_cluster_stat", "url_mmdict_cluster_stat", predict::get_url_mmdict_cluster_stat);
    FEEDAS_REG_EXTRACTOR("url_mmdict_first_cluster_stat", "url_mmdict_first_cluster_stat", predict::get_url_mmdict_first_cluster_stat);
    FEEDAS_REG_EXTRACTOR("url_mmdict_second_cluster_stat", "url_mmdict_second_cluster_stat", predict::get_url_mmdict_second_cluster_stat);
    FEEDAS_REG_EXTRACTOR("url_mmdict_third_cluster_stat", "url_mmdict_third_cluster_stat", predict::get_url_mmdict_third_cluster_stat);
    FEEDAS_REG_EXTRACTOR("url_mmdict_fourth_cluster_stat", "url_mmdict_fourth_cluster_stat", predict::get_url_mmdict_fourth_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_url_mmdict_cluster_stat", "title_url_mmdict_cluster_stat", predict::get_title_url_mmdict_cluster_stat);
    FEEDAS_REG_EXTRACTOR("title_mmdict_cluster", "title_mmdict_cluster", predict::get_title_mmdict_cluster);
    FEEDAS_REG_EXTRACTOR("url_mmdict_cluster", "url_mmdict_cluster", predict::get_url_mmdict_cluster);
    //term features added by wangwenjing05
    FEEDAS_REG_EXTRACTOR("clks_pattern_bes", "clks_pattern_bes", predict::get_clks_pattern_bes);
    FEEDAS_REG_EXTRACTOR("main_interest_2day_bes", "main_interest_2day_bes", predict::get_main_interest_2day_bes);
    FEEDAS_REG_EXTRACTOR("general_interest_2day_bes", "general_interest_2day_bes", predict::get_general_interest_2day_bes);
    FEEDAS_REG_EXTRACTOR("main_interest_7day_bes", "main_interest_7day_bes", predict::get_main_interest_7day_bes);
    FEEDAS_REG_EXTRACTOR("general_interest_7day_bes", "general_interest_7day_bes", predict::get_general_interest_7day_bes);
    FEEDAS_REG_EXTRACTOR("main_interest_14day_bes", "main_interest_14day_bes", predict::get_main_interest_14day_bes);
    FEEDAS_REG_EXTRACTOR("general_interest_14day_bes", "general_interest_14day_bes", predict::get_general_interest_14day_bes);
    FEEDAS_REG_EXTRACTOR("main_interest_30day_bes", "main_interest_30day_bes", predict::get_main_interest_30day_bes);
    FEEDAS_REG_EXTRACTOR("general_interest_30day_bes", "general_interest_30day_bes", predict::get_general_interest_30day_bes);

    FEEDAS_REG_EXTRACTOR("clks_pattern_mtj", "clks_pattern_mtj", predict::get_clks_pattern_mtj);
    FEEDAS_REG_EXTRACTOR("main_interest_2day_mtj", "main_interest_2day_mtj", predict::get_main_interest_2day_mtj);
    FEEDAS_REG_EXTRACTOR("general_interest_2day_mtj", "general_interest_2day_mtj", predict::get_general_interest_2day_mtj);
    FEEDAS_REG_EXTRACTOR("main_interest_7day_mtj", "main_interest_7day_mtj", predict::get_main_interest_7day_mtj);
    FEEDAS_REG_EXTRACTOR("general_interest_7day_mtj", "general_interest_7day_mtj", predict::get_general_interest_7day_mtj);
    FEEDAS_REG_EXTRACTOR("main_interest_14day_mtj", "main_interest_14day_mtj", predict::get_main_interest_14day_mtj);
    FEEDAS_REG_EXTRACTOR("general_interest_14day_mtj", "general_interest_14day_mtj", predict::get_general_interest_14day_mtj);
    FEEDAS_REG_EXTRACTOR("main_interest_30day_mtj", "main_interest_30day_mtj", predict::get_main_interest_30day_mtj);
    FEEDAS_REG_EXTRACTOR("general_interest_30day_mtj", "general_interest_30day_mtj", predict::get_general_interest_30day_mtj);

    FEEDAS_REG_EXTRACTOR("matched_term_2day_bes", "matched_term_2day_bes", predict::get_matched_term_2day_bes);
    FEEDAS_REG_EXTRACTOR("matched_term_7day_bes", "matched_term_7day_bes", predict::get_matched_term_7day_bes);
    FEEDAS_REG_EXTRACTOR("matched_term_14day_bes", "matched_term_14day_bes", predict::get_matched_term_14day_bes);
    FEEDAS_REG_EXTRACTOR("matched_term_30day_bes", "matched_term_30day_bes", predict::get_matched_term_30day_bes);

    FEEDAS_REG_EXTRACTOR("matched_term_2day_mtj", "matched_term_2day_mtj", predict::get_matched_term_2day_mtj);
    FEEDAS_REG_EXTRACTOR("matched_term_7day_mtj", "matched_term_7day_mtj", predict::get_matched_term_7day_mtj);
    FEEDAS_REG_EXTRACTOR("matched_term_14day_mtj", "matched_term_14day_mtj", predict::get_matched_term_14day_mtj);
    FEEDAS_REG_EXTRACTOR("matched_term_30day_mtj", "matched_term_30day_mtj", predict::get_matched_term_30day_mtj);

    FEEDAS_REG_EXTRACTOR("bes_game_query_profile", "bes_game_query_profile", predict::get_bes_game_query_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_title_profile", "bes_game_title_profile", predict::get_bes_game_title_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_gt_profile", "bes_game_gt_profile", predict::get_bes_game_gt_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_tag_profile", "bes_game_tag_profile", predict::get_bes_game_tag_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_mtj_title_profile", "bes_game_mtj_title_profile", predict::get_bes_game_mtj_title_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_entity_profile", "bes_game_entity_profile", predict::get_bes_game_entity_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_tieba_profile", "bes_game_tieba_profile", predict::get_bes_game_tieba_profile);
    FEEDAS_REG_EXTRACTOR("bes_game_attention", "bes_game_attention", predict::get_bes_game_attention);

    FEEDAS_REG_EXTRACTOR("bes_lptime_cmatch_profile", "bes_lptime_cmatch_profile", predict::get_bes_lptime_cmatch_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_mtid_profile", "bes_lptime_mtid_profile", predict::get_bes_lptime_mtid_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_userid_profile", "bes_lptime_userid_profile", predict::get_bes_lptime_userid_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_company_profile", "bes_lptime_company_profile", predict::get_bes_lptime_company_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_brand_profile", "bes_lptime_brand_profile", predict::get_bes_lptime_brand_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_transtype_profile", "bes_lptime_transtype_profile", predict::get_bes_lptime_transtype_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_title_profile", "bes_lptime_title_profile", predict::get_bes_lptime_title_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_wnettype_profile", "bes_lptime_wnettype_profile", predict::get_bes_lptime_wnettype_profile);
    FEEDAS_REG_EXTRACTOR("bes_lptime_atflag_profile", "bes_lptime_atflag_profile", predict::get_bes_lptime_atflag_profile);

    FEEDAS_REG_EXTRACTOR("bes_device_id_v2", "bes_device_id_v2", predict::get_bes_device_id_v2);
    FEEDAS_REG_EXTRACTOR("bes_cuid_v2", "bes_cuid_v2", predict::get_bes_cuid_v2);
    FEEDAS_REG_EXTRACTOR("bes_baidu_id_v2", "bes_baidu_id_v2", predict::get_bes_baidu_id_v2);

    FEEDAS_REG_EXTRACTOR("bes_device_id_v2_type", "bes_device_id_v2_type", predict::get_bes_device_id_v2_type);
    FEEDAS_REG_EXTRACTOR("media_idtype_info", "media_idtype_info", predict::get_media_idtype_info);
    FEEDAS_REG_EXTRACTOR("ad_idtype_num", "ad_idtype_num", predict::get_ad_idtype_num);
    FEEDAS_REG_EXTRACTOR("media_valid_idtype_info", "media_valid_idtype_info", predict::get_media_valid_idtype_info);
    FEEDAS_REG_EXTRACTOR("all_idtype_info", "all_idtype_info", predict::get_all_idtype_info);
    FEEDAS_REG_EXTRACTOR("ad_media_matched_idtype_info", "ad_media_matched_idtype_info", predict::get_ad_media_matched_idtype_info);
    FEEDAS_REG_EXTRACTOR("ad_media_matched_valid_idtype_info", "ad_media_matched_valid_idtype_info", predict::get_ad_media_matched_valid_idtype_info);
    FEEDAS_REG_EXTRACTOR("ad_media_matched_idtype_num", "ad_media_matched_idtype_num", predict::get_ad_media_matched_idtype_num);

    // cuidbook fea
    FEEDAS_REG_EXTRACTOR("game_pay_name", "game_pay_name", predict::get_game_pay_name);
    FEEDAS_REG_EXTRACTOR("game_pay_name_count", "game_pay_name_count", predict::get_game_pay_name_count);
    FEEDAS_REG_EXTRACTOR("game_pay_name_value", "game_pay_name_value", predict::get_game_pay_name_value);
    FEEDAS_REG_EXTRACTOR("game_pay_category", "game_pay_category", predict::get_game_pay_category);
    FEEDAS_REG_EXTRACTOR("game_clk_name", "game_clk_name", predict::get_game_clk_name);
    FEEDAS_REG_EXTRACTOR("game_clk_name_count", "game_clk_name_count", predict::get_game_clk_name_count);
    FEEDAS_REG_EXTRACTOR("game_clk_category", "game_clk_category", predict::get_game_clk_category);
    FEEDAS_REG_EXTRACTOR("game_activate_name", "game_activate_name", predict::get_game_activate_name);
    FEEDAS_REG_EXTRACTOR("game_activate_name_count", "game_activate_name_count", predict::get_game_activate_name_count);
    FEEDAS_REG_EXTRACTOR("game_activate_category", "game_activate_category", predict::get_game_activate_category);
    FEEDAS_REG_EXTRACTOR("game_query_name", "game_query_name", predict::get_game_query_name);
    FEEDAS_REG_EXTRACTOR("game_query_name_count", "game_query_name_count", predict::get_game_query_name_count);
    FEEDAS_REG_EXTRACTOR("game_query_category", "game_query_category", predict::get_game_query_category);
    FEEDAS_REG_EXTRACTOR("game_applist_name_install_longdays", "game_applist_name_install_longdays", predict::get_game_applist_name_install_longdays);
    FEEDAS_REG_EXTRACTOR("game_applist_name_install_longdays_count", "game_applist_name_install_longdays_count", predict::get_game_applist_name_install_longdays_count);
    FEEDAS_REG_EXTRACTOR("game_applist_category_install_longdays", "game_applist_category_install_longdays", predict::get_game_applist_category_install_longdays);
    FEEDAS_REG_EXTRACTOR("game_ry_fh_game_label_weight_longdays", "game_ry_fh_game_label_weight_longdays", predict::get_game_ry_fh_game_label_weight_longdays);
    FEEDAS_REG_EXTRACTOR("game_category", "game_category", predict::get_game_category);
    FEEDAS_REG_EXTRACTOR("game_gdt_result_pay_label_months", "game_gdt_result_pay_label_months", predict::get_game_gdt_result_pay_label_months);
    FEEDAS_REG_EXTRACTOR("game_gdt_result_pay_class_months", "game_gdt_result_pay_class_months", predict::get_game_gdt_result_pay_class_months);
    FEEDAS_REG_EXTRACTOR("game_name_app_stay_times", "game_name_app_stay_times", predict::get_game_name_app_stay_times);
    FEEDAS_REG_EXTRACTOR("game_name_app_stay_times_count", "game_name_app_stay_times_count", predict::get_game_name_app_stay_times_count);
    FEEDAS_REG_EXTRACTOR("game_cate_app_stay_times", "game_cate_app_stay_times", predict::get_game_cate_app_stay_times);
    FEEDAS_REG_EXTRACTOR("game_name_app_start_up", "game_name_app_start_up", predict::get_game_name_app_start_up);
    FEEDAS_REG_EXTRACTOR("game_name_app_start_up_count", "game_name_app_start_up_count", predict::get_game_name_app_start_up_count);
    FEEDAS_REG_EXTRACTOR("game_cate_app_start_up", "game_cate_app_start_up", predict::get_game_cate_app_start_up);
    FEEDAS_REG_EXTRACTOR("ad_entity_category", "ad_entity_category", predict::get_ad_entity_category);
    FEEDAS_REG_EXTRACTOR("commerce_pay_name", "commerce_pay_name", predict::get_commerce_pay_name);
    FEEDAS_REG_EXTRACTOR("commerce_pay_name_count", "commerce_pay_name_count", predict::get_commerce_pay_name_count);
    FEEDAS_REG_EXTRACTOR("commerce_pay_category", "commerce_pay_category", predict::get_commerce_pay_category);
    FEEDAS_REG_EXTRACTOR("commerce_add_name", "commerce_add_name", predict::get_commerce_add_name);
    FEEDAS_REG_EXTRACTOR("commerce_add_name_count", "commerce_add_name_count", predict::get_commerce_add_name_count);
    FEEDAS_REG_EXTRACTOR("commerce_add_category", "commerce_add_category", predict::get_commerce_add_category);
    FEEDAS_REG_EXTRACTOR("commerce_collect_name", "commerce_collect_name", predict::get_commerce_collect_name);
    FEEDAS_REG_EXTRACTOR("commerce_collect_name_count", "commerce_collect_name_count", predict::get_commerce_collect_name_count);
    FEEDAS_REG_EXTRACTOR("commerce_collect_category", "commerce_collect_category", predict::get_commerce_collect_category);
    FEEDAS_REG_EXTRACTOR("qimao_competitor_adcpm", "qimao_competitor_adcpm", predict::get_qimao_competitor_adcpm);
    FEEDAS_REG_EXTRACTOR("qimao_competitor_count", "qimao_competitor_count", predict::get_qimao_competitor_count);
    FEEDAS_REG_EXTRACTOR("qimao_competitor_brand_list", "qimao_competitor_brand_list", predict::get_qimao_competitor_brand_list);
    FEEDAS_REG_EXTRACTOR("qimao_competitor_term_list", "qimao_competitor_term_list", predict::get_qimao_competitor_term_list);
    FEEDAS_REG_EXTRACTOR("deep_level_transtype_flow_tag", "deep_level_transtype_flow_tag", predict::get_deep_level_transtype_flow_tag);
    FEEDAS_REG_EXTRACTOR("deep_level_longremain_retention_flow_tag", "deep_level_longremain_retention_flow_tag", predict::get_deep_level_longremain_retention_flow_tag);
    FEEDAS_REG_EXTRACTOR("deep_level_longremain_shop_nonshopciliu_flow_tag", "deep_level_longremain_shop_nonshopciliu_flow_tag", predict::get_deep_level_longremain_shop_nonshopciliu_flow_tag);
    FEEDAS_REG_EXTRACTOR("app_inst_num", "app_inst_num", predict::get_app_inst_num);
    FEEDAS_REG_EXTRACTOR("app_act_num_in30days", "app_act_num_in30days", predict::get_app_act_num_in30days);
    FEEDAS_REG_EXTRACTOR("app_act_days_in30days", "app_act_days_in30days", predict::get_app_act_days_in30days);
    FEEDAS_REG_EXTRACTOR("app_act_minutes_in30days_from_media_req", "app_act_minutes_in30days_from_media_req", predict::get_app_act_minutes_in30days_from_media_req);
    FEEDAS_REG_EXTRACTOR("app_act_hours_in30days_from_media_req", "app_act_hours_in30days_from_media_req", predict::get_app_act_hours_in30days_from_media_req);
    FEEDAS_REG_EXTRACTOR("first_pv_interval", "first_pv_interval", predict::get_first_pv_interval);
    FEEDAS_REG_EXTRACTOR("pkg_whitelist", "pkg_whitelist", predict::get_pkg_whitelist);
    FEEDAS_REG_EXTRACTOR("media_apk_name", "media_apk_name", predict::get_media_apk_name);
    FEEDAS_REG_EXTRACTOR("is_zhitou", "is_zhitou", predict::get_is_zhitou);
    
    FEEDAS_REG_EXTRACTOR("gt_active_applist_3", "gt_active_applist_3", predict::get_gt_active_applist_3);
    FEEDAS_REG_EXTRACTOR("gt_active_applist_90", "gt_active_applist_90", predict::get_gt_active_applist_90);
    FEEDAS_REG_EXTRACTOR("gt_applist_size", "gt_applist_size", predict::get_gt_applist_size);
    FEEDAS_REG_EXTRACTOR("sniff_applist_size", "sniff_applist_size", predict::get_sniff_applist_size);
    FEEDAS_REG_EXTRACTOR("dxd_catelist", "dxd_catelist", predict::get_dxd_catelist);
    FEEDAS_REG_EXTRACTOR("dxd_catelist_match", "dxd_catelist_match", predict::get_dxd_catelist_match);
    FEEDAS_REG_EXTRACTOR("dxd_prod_cate1", "dxd_prod_cate1", predict::get_dxd_prod_cate1);
    FEEDAS_REG_EXTRACTOR("dxd_prod_cate2", "dxd_prod_cate2", predict::get_dxd_prod_cate2);
    FEEDAS_REG_EXTRACTOR("dxd_prod_name", "dxd_prod_name", predict::get_dxd_prod_name);
    FEEDAS_REG_EXTRACTOR("dxd_prod_price", "dxd_prod_price", predict::get_dxd_prod_price);
    FEEDAS_REG_EXTRACTOR("dxd_has_discounts", "dxd_has_discounts", predict::get_dxd_has_discounts);
    FEEDAS_REG_EXTRACTOR("shop_name", "shop_name", predict::get_shop_name);
    FEEDAS_REG_EXTRACTOR("seller_name", "seller_name", predict::get_seller_name);
    FEEDAS_REG_EXTRACTOR("prod_brand", "prod_brand", predict::get_prod_brand);

    FEEDAS_REG_EXTRACTOR("app_pair_sniff_pos", "app_pair_sniff_pos", predict::get_app_pair_sniff_pos);
    FEEDAS_REG_EXTRACTOR("app_pair_sniff_neg", "app_pair_sniff_neg", predict::get_app_pair_sniff_neg);
    FEEDAS_REG_EXTRACTOR("app_pair_visit_pos", "app_pair_visit_pos", predict::get_app_pair_visit_pos);
    FEEDAS_REG_EXTRACTOR("app_pair_visit_neg", "app_pair_visit_neg", predict::get_app_pair_visit_neg);
    FEEDAS_REG_EXTRACTOR("app_pair_active_pos", "app_pair_active_pos", predict::get_app_pair_active_pos);
    FEEDAS_REG_EXTRACTOR("app_pair_active_neg", "app_pair_active_neg", predict::get_app_pair_active_neg);

    FEEDAS_REG_EXTRACTOR("ads_entity", "ads_entity", predict::get_ads_entity);
    FEEDAS_REG_EXTRACTOR("ads_cate", "ads_cate", predict::get_ads_cate);
    FEEDAS_REG_EXTRACTOR("isin_entity", "isin_entity", predict::get_isin_entity);
    FEEDAS_REG_EXTRACTOR("common_entity", "common_entity", predict::get_common_entity);
    FEEDAS_REG_EXTRACTOR("isin_entity_cate", "isin_entity_cate", predict::get_isin_entity_cate);
    FEEDAS_REG_EXTRACTOR("common_entity_cate", "common_entity_cate", predict::get_common_entity_cate);
    FEEDAS_REG_EXTRACTOR("mobile_brand", "mobile_brand", predict::get_mobile_brand);
    FEEDAS_REG_EXTRACTOR("os_version_new", "os_version_new", predict::get_os_version_new);
    FEEDAS_REG_EXTRACTOR("dev_entity_profile", "dev_entity_profile", predict::get_dev_entity_profile);
    FEEDAS_REG_EXTRACTOR("dev_entity_cate_profile", "dev_entity_cate_profile", predict::get_dev_entity_cate_profile);
    FEEDAS_REG_EXTRACTOR("appsid_medium_category", "appsid_medium_category", predict::get_appsid_medium_category);
    FEEDAS_REG_EXTRACTOR("appsid_sub_medium_category", "appsid_sub_medium_category", predict::get_appsid_sub_medium_category);
    FEEDAS_REG_EXTRACTOR("appsid_is_earning_online", "appsid_is_earning_online", predict::get_appsid_is_earning_online);
    FEEDAS_REG_EXTRACTOR("history_query", "history_query", predict::get_history_query);
    FEEDAS_REG_EXTRACTOR("history_query_applist", "history_query_applist", predict::get_history_query_applist);
    FEEDAS_REG_EXTRACTOR("history_query_isin", "history_query_isin", predict::get_history_query_isin);
    FEEDAS_REG_EXTRACTOR("is_shop", "is_shop", predict::get_is_shop);
    FEEDAS_REG_EXTRACTOR("cur_weekday", "cur_weekday", predict::get_cur_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_visit_days", "appsid_visit_days", predict::get_appsid_visit_days);
    FEEDAS_REG_EXTRACTOR("appsid_visit_hours", "appsid_visit_hours", predict::get_appsid_visit_hours);
    FEEDAS_REG_EXTRACTOR("appsid_visit_days_last_week", "appsid_visit_days_last_week", predict::get_appsid_visit_days_last_week);
    FEEDAS_REG_EXTRACTOR("appsid_visit_hours_last_week", "appsid_visit_hours_last_week", predict::get_appsid_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("appsid_visit_d1_hours_by_weekday", "appsid_visit_d1_hours_by_weekday", predict::get_appsid_visit_d1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_top_freq_visit_weekday", "appsid_top_freq_visit_weekday", predict::get_appsid_top_freq_visit_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_top_freq_visit_hour", "appsid_top_freq_visit_hour", predict::get_appsid_top_freq_visit_hour);
    FEEDAS_REG_EXTRACTOR("appsid_visit_seq_last_week_by_time", "appsid_visit_seq_last_week_by_time", predict::get_appsid_visit_seq_last_week_by_time);
    FEEDAS_REG_EXTRACTOR("appsid_visit_seq_last_week_by_weekday", "appsid_visit_seq_last_week_by_weekday", predict::get_appsid_visit_seq_last_week_by_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_visit_hours_holiday", "appsid_visit_hours_holiday", predict::get_appsid_visit_hours_holiday);

    FEEDAS_REG_EXTRACTOR("cur_weekday1", "cur_weekday1", predict::get_cur_weekday1);
    FEEDAS_REG_EXTRACTOR("cur_weekday2", "cur_weekday2", predict::get_cur_weekday2);
    FEEDAS_REG_EXTRACTOR("appsid_visit_count", "appsid_visit_count", predict::get_appsid_visit_count);
    FEEDAS_REG_EXTRACTOR("appsid_visit_days_last_week_new", "appsid_visit_days_last_week_new", predict::get_appsid_visit_days_last_week_new);
    FEEDAS_REG_EXTRACTOR("appsid_visit_hours_last_week_new", "appsid_visit_hours_last_week_new", predict::get_appsid_visit_hours_last_week_new);
    FEEDAS_REG_EXTRACTOR("appsid_top_freq_visit_hour_new", "appsid_top_freq_visit_hour_new", predict::get_appsid_top_freq_visit_hour_new);
    FEEDAS_REG_EXTRACTOR("appsid_visit_0_hours_by_weekday", "appsid_visit_0_hours_by_weekday", predict::get_appsid_visit_0_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_visit_a1_hours_by_weekday", "appsid_visit_a1_hours_by_weekday", predict::get_appsid_visit_a1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("appsid_visit_d1_hours_by_weekday_new", "appsid_visit_d1_hours_by_weekday_new", predict::get_appsid_visit_d1_hours_by_weekday_new);
    FEEDAS_REG_EXTRACTOR("appsid_visit_gap_last_days", "appsid_visit_gap_last_days", predict::get_appsid_visit_gap_last_days);
    FEEDAS_REG_EXTRACTOR("appsid_visit_gap_first_days", "appsid_visit_gap_first_days", predict::get_appsid_visit_gap_first_days);
    FEEDAS_REG_EXTRACTOR("novel_visit_days_last_week", "novel_visit_days_last_week", predict::get_novel_visit_days_last_week);
    FEEDAS_REG_EXTRACTOR("novel_visit_hours_last_week", "novel_visit_hours_last_week", predict::get_novel_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("novel_visit_seq_last_week_by_time", "novel_visit_seq_last_week_by_time", predict::get_novel_visit_seq_last_week_by_time);
    FEEDAS_REG_EXTRACTOR("novel_visit_d1_hours_by_weekday", "novel_visit_d1_hours_by_weekday", predict::get_novel_visit_d1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("novel_visit_gap_first_days", "novel_visit_gap_first_days", predict::get_novel_visit_gap_first_days);
    FEEDAS_REG_EXTRACTOR("video_visit_hours_last_week", "video_visit_hours_last_week", predict::get_video_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("online_earning_visit_hours_last_week", "online_earning_visit_hours_last_week", predict::get_online_earning_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("shop_visit_days", "shop_visit_days", predict::get_shop_visit_days);
    FEEDAS_REG_EXTRACTOR("shop_visit_hours", "shop_visit_hours", predict::get_shop_visit_hours);
    FEEDAS_REG_EXTRACTOR("shop_visit_hours_last_week", "shop_visit_hours_last_week", predict::get_shop_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("other_visit_d1_hours_by_weekday", "other_visit_d1_hours_by_weekday", predict::get_other_visit_d1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("other_top_freq_visit_hour", "other_top_freq_visit_hour", predict::get_other_top_freq_visit_hour);
    FEEDAS_REG_EXTRACTOR("other_visit_gap_first_days", "other_visit_gap_first_days", predict::get_other_visit_gap_first_days);
    FEEDAS_REG_EXTRACTOR("trade_visit_count", "trade_visit_count", predict::get_trade_visit_count);
    FEEDAS_REG_EXTRACTOR("visit_list", "visit_list", predict::get_visit_list);
 
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_count", "k_appsid_visit_count", predict::get_k_appsid_visit_count);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_days", "k_appsid_visit_days", predict::get_k_appsid_visit_days);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_days_last_week", "k_appsid_visit_days_last_week", predict::get_k_appsid_visit_days_last_week);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_hours", "k_appsid_visit_hours", predict::get_k_appsid_visit_hours);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_hours_last_week", "k_appsid_visit_hours_last_week", predict::get_k_appsid_visit_hours_last_week);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_0_hours_by_weekday", "k_appsid_visit_0_hours_by_weekday", predict::get_k_appsid_visit_0_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_a1_hours_by_weekday", "k_appsid_visit_a1_hours_by_weekday", predict::get_k_appsid_visit_a1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_d1_hours_by_weekday", "k_appsid_visit_d1_hours_by_weekday", predict::get_k_appsid_visit_d1_hours_by_weekday);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_gap_last_days", "k_appsid_visit_gap_last_days", predict::get_k_appsid_visit_gap_last_days);
    FEEDAS_REG_EXTRACTOR("k_appsid_visit_gap_first_days", "k_appsid_visit_gap_first_days", predict::get_k_appsid_visit_gap_first_days);
    FEEDAS_REG_EXTRACTOR("k_novel_visit_days", "k_novel_visit_days", predict::get_k_novel_visit_days);
    FEEDAS_REG_EXTRACTOR("k_novel_visit_hours", "k_novel_visit_hours", predict::get_k_novel_visit_hours);
    FEEDAS_REG_EXTRACTOR("k_shop_visit_days", "k_shop_visit_days", predict::get_k_shop_visit_days);
    FEEDAS_REG_EXTRACTOR("k_shop_visit_gap_last_days", "k_shop_visit_gap_last_days", predict::get_k_shop_visit_gap_last_days);
    FEEDAS_REG_EXTRACTOR("k_shop_visit_top_freq_hour", "k_shop_visit_top_freq_hour", predict::get_k_shop_visit_top_freq_hour);
    FEEDAS_REG_EXTRACTOR("sniff_minus_gt_applist", "sniff_minus_gt_applist", predict::get_sniff_minus_gt_applist);
    FEEDAS_REG_EXTRACTOR("gt_minus_sniff_applist", "gt_minus_sniff_applist", predict::get_gt_minus_sniff_applist);

    FEEDAS_REG_EXTRACTOR("watch_video_gap_first_day", "watch_video_gap_first_day", predict::get_watch_video_gap_first_day);
    FEEDAS_REG_EXTRACTOR("watch_pay_video_gap_first_day", "watch_pay_video_gap_first_day", predict::get_watch_pay_video_gap_first_day);
    FEEDAS_REG_EXTRACTOR("watch_video_gap_last_day", "watch_video_gap_last_day", predict::get_watch_video_gap_last_day);
    FEEDAS_REG_EXTRACTOR("watch_pay_video_gap_last_day", "watch_pay_video_gap_last_day", predict::get_watch_pay_video_gap_last_day);
    FEEDAS_REG_EXTRACTOR("watch_length_lw", "watch_length_lw", predict::get_watch_length_lw);
    FEEDAS_REG_EXTRACTOR("watch_pay_length_lw", "watch_pay_length_lw", predict::get_watch_pay_length_lw);
    FEEDAS_REG_EXTRACTOR("watch_length_lm", "watch_length_lm", predict::get_watch_length_lm);
    FEEDAS_REG_EXTRACTOR("watch_pay_length_lm", "watch_pay_length_lm", predict::get_watch_pay_length_lm);
    FEEDAS_REG_EXTRACTOR("watch_free_pay_days_lw", "watch_free_pay_days_lw", predict::get_watch_free_pay_days_lw);
    FEEDAS_REG_EXTRACTOR("watch_video_id_lm", "watch_video_id_lm", predict::get_watch_video_id_lm);
    FEEDAS_REG_EXTRACTOR("watch_video_id_lw", "watch_video_id_lw", predict::get_watch_video_id_lw);
    FEEDAS_REG_EXTRACTOR("watch_pay_video_days_lw", "watch_pay_video_days_lw", predict::get_watch_pay_video_days_lw);
    FEEDAS_REG_EXTRACTOR("watch_pay_video_days_lm", "watch_pay_video_days_lm", predict::get_watch_pay_video_days_lm);
    FEEDAS_REG_EXTRACTOR("gs_pay_userid_fea", "gs_pay_userid_fea", predict::get_gs_pay_userid_fea);
    FEEDAS_REG_EXTRACTOR("gs_pay_trade2_fea", "gs_pay_trade2_fea", predict::get_gs_pay_trade2_fea);
    FEEDAS_REG_EXTRACTOR("clk_session_cmatch", "clk_session_cmatch", predict::get_clk_session_cmatch);
    FEEDAS_REG_EXTRACTOR("clk_session_trade2", "clk_session_trade2", predict::get_clk_session_trade2);
    FEEDAS_REG_EXTRACTOR("clk_session_entity", "clk_session_entity", predict::get_clk_session_entity);
    FEEDAS_REG_EXTRACTOR("clk_session_brand", "clk_session_brand", predict::get_clk_session_brand);
    FEEDAS_REG_EXTRACTOR("clk_session_cate2", "clk_session_cate2", predict::get_clk_session_cate2);
    FEEDAS_REG_EXTRACTOR("clk_session_actor_seller", "clk_session_actor_seller", predict::get_clk_session_actor_seller);
    FEEDAS_REG_EXTRACTOR("cv_session_cmatch", "cv_session_cmatch", predict::get_cv_session_cmatch);
    FEEDAS_REG_EXTRACTOR("cv_session_trade2", "cv_session_trade2", predict::get_cv_session_trade2);
    FEEDAS_REG_EXTRACTOR("cv_session_entity", "cv_session_entity", predict::get_cv_session_entity);
    FEEDAS_REG_EXTRACTOR("cv_session_brand", "cv_session_brand", predict::get_cv_session_brand);
    FEEDAS_REG_EXTRACTOR("cv_session_cate2", "cv_session_cate2", predict::get_cv_session_cate2);
    FEEDAS_REG_EXTRACTOR("cv_session_actor_seller", "cv_session_actor_seller", predict::get_cv_session_actor_seller);
    FEEDAS_REG_EXTRACTOR("cv_session_cv_type", "cv_session_cv_type", predict::get_cv_session_cv_type);
 
    FEEDAS_REG_EXTRACTOR("device_selling_price", "device_selling_price", predict::get_device_selling_price);
    FEEDAS_REG_EXTRACTOR("device_current_price", "device_current_price", predict::get_device_current_price);
    FEEDAS_REG_EXTRACTOR("device_selling_timestamp", "device_selling_timestamp", predict::get_device_selling_timestamp);
    FEEDAS_REG_EXTRACTOR("active_applist_3day", "active_applist_3day", predict::get_active_applist_by_day_3_0);
    FEEDAS_REG_EXTRACTOR("active_applist_7day", "active_applist_7day", predict::get_active_applist_by_day_7_0);
    FEEDAS_REG_EXTRACTOR("active_applist_30day", "active_applist_30day", predict::get_active_applist_by_day_30_0);
    FEEDAS_REG_EXTRACTOR("active_applist_90day", "active_applist_90day", predict::get_active_applist_by_day_90_0);
    FEEDAS_REG_EXTRACTOR("active_applist_7day_freq", "active_applist_7day_freq", predict::get_active_applist_by_day_7_3);
    FEEDAS_REG_EXTRACTOR("active_applist_30day_freq", "active_applist_30day_freq", predict::get_active_applist_by_day_30_20);
    FEEDAS_REG_EXTRACTOR("active_applist_90day_freq", "active_applist_90day_freq", predict::get_active_applist_by_day_90_60);

#undef FEEDAS_REG_EXTRACTOR
    CDEBUG_LOG("SchemaExtractorManager::register_extractor done");
    return 0;
}

int SchemaExtractorManager::register_pair_reserved_extractor() {
#define FEEDAS_REG_EXTRACTOR(identifier, schema_key, extractor)\
    {\
        CHECK_STAT_FATAL((identifier) && (schema_key), -1, \
            "identifier[%p] or schema key[%p] is NULL", identifier, schema_key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(identifier, &sign), -1,\
            "failed to generate_key_sign for identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_pair_reserved_mapping.set(sign, extractor), -1,\
                "failed to set pair reserved extractor, identifier[%s]", identifier);\
        CHECK_FUNC_FATAL(_key_mapping.set(sign, schema_key), -1,\
                "failed to set extractor, identifier[%s]", identifier);\
    }\

    /// start
    FEEDAS_REG_EXTRACTOR("roiq_set_pair_reserved", "roiq_set_pair_reserved", predict::roiq_set_pair_reserved);
    FEEDAS_REG_EXTRACTOR("orig_roiq_reserved", "orig_roiq_reserved", predict::orig_roiq_reserved);


#undef FEEDAS_REG_EXTRACTOR
    return 0;
}

// 注册 extra schema extractor
int SchemaExtractorManager::register_extra_extractor() {
#define FEEDAS_REG_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_handler_mapping.set(sign, extractor), -1,\
                "failed to set extractor, key[%s]", key);\
    }\

#define NEW_FEEDAS_REG_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_handler_mapping_new.set(sign, extractor), -1,\
                "failed to set extractor, key[%s]", key);\
    }\

    /// start
    FEEDAS_REG_EXTRACTOR("userinfo", predict::get_userinfo);
    FEEDAS_REG_EXTRACTOR("imageuserq_get_userinfo", predict::get_userinfo);
    FEEDAS_REG_EXTRACTOR("simq_get_query", predict::simq_get_query);
    FEEDAS_REG_EXTRACTOR("intentxq_get_intent_type", predict::intentxq_get_intent_type);
    FEEDAS_REG_EXTRACTOR("feedinterestq_interest", predict::feedinterestq_interest);
    FEEDAS_REG_EXTRACTOR("feedimageq_info", predict::feedimageq_info);
    FEEDAS_REG_EXTRACTOR("proq_info", predict::proq_info);
    NEW_FEEDAS_REG_EXTRACTOR("feedusq_get_pair_schema", predict::feedusq_get_pair_schema);
    NEW_FEEDAS_REG_EXTRACTOR("feedasq_set_query_reserved", predict::new_feedasq_set_query_reserved);
    NEW_FEEDAS_REG_EXTRACTOR("simq_get_query", predict::new_simq_get_query);
    NEW_FEEDAS_REG_EXTRACTOR("feedasq_user_model_set_query_reserved", predict::new_feedasq_user_model_set_query_reserved);
    NEW_FEEDAS_REG_EXTRACTOR("set_dnn_vector", predict::set_dnn_vector);
    NEW_FEEDAS_REG_EXTRACTOR("set_haokandnn_vector", predict::set_haokandnn_vector);
    FEEDAS_REG_EXTRACTOR("feedasq_set_query_reserved", predict::feedasq_set_query_reserved);
    FEEDAS_REG_EXTRACTOR("feedasq_user_model_set_query_reserved", predict::feedasq_user_model_set_query_reserved);
    NEW_FEEDAS_REG_EXTRACTOR("videoq_set_title_emb", predict::videoq_set_title_emb);
    NEW_FEEDAS_REG_EXTRACTOR("uid_title_emb", predict::uid_title_emb);


#undef FEEDAS_REG_EXTRACTOR
#undef NEW_FEEDAS_REG_EXTRACTOR
    return 0;
}

// 查找sign对应的schema-key
const char* SchemaExtractorManager::find_schema_key(const uint64_t& sign) {
    const char* schema_key = NULL;
    CHECK_FUNC_FATAL(_key_mapping.get(sign, &schema_key) == bsl::HASH_EXIST && schema_key != NULL,
        NULL, "failed find schema_key for sign[%lu]", sign);
    return schema_key;
}

// 查找对应的schame extractor_idx
int SchemaExtractorManager::find_extractor_idx(const uint64_t& sign) {
    int extractor_idx = -1;
    CHECK_FUNC_FATAL(_idx_mapping.get(sign, &extractor_idx) == bsl::HASH_EXIST && extractor_idx != -1,
        -1, "failed find extractor for key[%lu]", sign);
    return extractor_idx;
}

int SchemaExtractorManager::register_extractor(const std::string & schema_key, auto_query_schema_extractor extractor) {
    uint64_t sign = 0;
    const std::string & identifier = schema_key;
    CHECK_FUNC_FATAL(generate_key_sign(identifier.c_str(), &sign), -1,
            "failed to generate_key_sign for identifier[%s]", identifier.c_str());
    CHECK_FUNC_FATAL(_mapping.set(sign, new SchemaExtractor(extractor)), -1,
                "failed to set extractor, identifier[%s]", identifier.c_str());
    CHECK_FUNC_FATAL(_key_mapping.set(sign, schema_key.c_str()), -1,
                "failed to set extractor, identifier[%s]", identifier.c_str());
    CHECK_FUNC_FATAL(_idx_mapping.set(sign, _key_mapping.size() - 1), -1,
                "failed to set extractor, identifier[%s]", identifier.c_str());
    CDEBUG_LOG("register_extractor schema_key[%s] auto_query_schema_extractor[%x] succ", schema_key.c_str(), extractor);
    return 0;
}

bool SchemaExtractorManager::exist_extractor(const uint64_t& sign) {
    SchemaExtractor* ext = nullptr;
    return _mapping.get(sign, &ext) == bsl::HASH_EXIST && ext != nullptr;
}

int SchemaExtractorManager::find_extractor(const uint64_t& sign, auto_query_schema_extractor& extractor) {
    extractor = nullptr;
    SchemaExtractor* ext = nullptr;
    CHECK_FUNC_FATAL(_mapping.get(sign, &ext) == bsl::HASH_EXIST && ext != nullptr,
        -1, "failed find extractor for key[%lu]", sign);
    ext->fetch_schema_extractor(extractor);
    return 0;
}

// 查找对应的schame extractor
int SchemaExtractorManager::find_extractor(const uint64_t& sign, query_schema_extractor& extractor) {
    extractor = nullptr;
    SchemaExtractor* ext = nullptr;
    CHECK_FUNC_FATAL(_mapping.get(sign, &ext) == bsl::HASH_EXIST && ext != nullptr,
        -1, "failed find extractor for key[%lu]", sign);
    ext->fetch_schema_extractor(extractor);
    return 0;
}
int SchemaExtractorManager::find_extractor(const uint64_t& sign, pair_schema_extractor& extractor) {
    extractor = nullptr;
    SchemaExtractor* ext = nullptr;
    CHECK_FUNC_FATAL(_mapping.get(sign, &ext) == bsl::HASH_EXIST && ext != nullptr,
        -1, "failed find extractor for key[%lu]", sign);
    ext->fetch_schema_extractor(extractor);
    return 0;
}

// 查找对应的pair reserved extractor
pair_reserved_extractor SchemaExtractorManager::find_pair_reserved_extractor(const uint64_t& sign) {
    pair_reserved_extractor extractor = NULL;
    CHECK_FUNC_FATAL(_pair_reserved_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        NULL, "failed find pair_reserved_extractor for key[%lu]", sign);
    return extractor;
}

// 查找对应的schame extractor
extra_schema_handler SchemaExtractorManager::find_extra_extractor(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));
    extra_schema_handler extractor = NULL;
    CHECK_FUNC_FATAL(_handler_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        NULL, "failed find extra extractor for key[%s]", key);
    return extractor;
}

// 查找对应的schame extractor
new_extra_schema_handler SchemaExtractorManager::find_extra_extractor_new(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));
    new_extra_schema_handler extractor = NULL;
    CHECK_FUNC_FATAL(_handler_mapping_new.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        NULL, "failed find extra extractor for key[%s]", key);
    return extractor;
}

// 生成64位签名
int SchemaExtractorManager::generate_key_sign(const char* key, uint64_t* sign) {
    CHECK_STAT_FATAL(key && sign, -1, " key[%p] or sign[%p] is NULL", key, sign);
    int key_len = strlen(key);
    unsigned int sign1 = 0;
    unsigned int sign2 = 0;
    CHECK_FUNC_FATAL(creat_sign_fs64(const_cast<char*>(key), key_len, &sign1, &sign2), -1,
        "failed to creat_sign_fs64 for key[%s]", key);

    *sign= (((uint64_t)(sign1) << 32) | sign2);
    return 0;
}

// 注册处理结果的回调
int SchemaExtractorManager::register_response_handler() {
#define FEEDAS_REG_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_res_handler_mapping.set(sign, extractor), -1,\
                "failed to set response handler, key[%s]", key);\
    }\

    /// start
    FEEDAS_REG_EXTRACTOR("feedctrq_parse_response", predict::feedctrq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedxq_parse_response", predict::feedxq_parse_response);
    FEEDAS_REG_EXTRACTOR("feednnq_parse_response", predict::feednnq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedasq_parse_response", predict::feedasq_parse_response);
    FEEDAS_REG_EXTRACTOR("wtiebaq_parse_response", predict::wtiebaq_parse_response);
    FEEDAS_REG_EXTRACTOR("roiq_parse_response", predict::roiq_parse_response);
    FEEDAS_REG_EXTRACTOR("roiq_general_parse_response", predict::roiq_general_parse_response);
    FEEDAS_REG_EXTRACTOR("roiq_form_parse_response", predict::roiq_form_parse_response);
    FEEDAS_REG_EXTRACTOR("roiq_activate_parse_response", predict::roiq_activate_parse_response);

    FEEDAS_REG_EXTRACTOR("feedroiq_general_parse_response", predict::feedroiq_general_parse_response);
    FEEDAS_REG_EXTRACTOR("feedroiq_form_parse_response", predict::feedroiq_form_parse_response);
    FEEDAS_REG_EXTRACTOR("feedroiq_activate_parse_response", predict::feedroiq_activate_parse_response);
    FEEDAS_REG_EXTRACTOR("feeduserq_parse_response", predict::feeduserq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedasq_user_parse_response", predict::feedasq_user_parse_response);
    FEEDAS_REG_EXTRACTOR("feeduserqx_parse_response", predict::feeduserqx_parse_response);
    FEEDAS_REG_EXTRACTOR("feeduserqhc_parse_response", predict::feeduserqhc_parse_response);
    FEEDAS_REG_EXTRACTOR("feeduserqtb_parse_response", predict::feeduserqtb_parse_response);
    FEEDAS_REG_EXTRACTOR("feeduserqtbexp_parse_response", predict::feeduserqtbexp_parse_response);
    FEEDAS_REG_EXTRACTOR("feedannq_parse_response", predict::feedannq_parse_response);
    FEEDAS_REG_EXTRACTOR("ocpcuserq_parse_response", predict::ocpcuserq_parse_response);
    FEEDAS_REG_EXTRACTOR("roiuserq_parse_response", predict::roiuserq_parse_response);
    FEEDAS_REG_EXTRACTOR("ctcvruserq_parse_response", predict::ctcvruserq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedwconvq_parse_response", predict::feedwconvq_parse_response);
    FEEDAS_REG_EXTRACTOR("clkq_parse_response", predict::clkq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedtbq_parse_response", predict::feedtbq_parse_response);
    FEEDAS_REG_EXTRACTOR("gxyfeedtbappq_parse_response", predict::gxyfeedtbappq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedhcq_parse_response", predict::feedhcq_parse_response);
    FEEDAS_REG_EXTRACTOR("simq_parse_response", predict::simq_parse_response);
    FEEDAS_REG_EXTRACTOR("intent_xq_parse_response", predict::intent_xq_parse_response);
    FEEDAS_REG_EXTRACTOR("videofeedctrq_parse_response", predict::videofeedctrq_parse_response);
    FEEDAS_REG_EXTRACTOR("videofeedasq_parse_response", predict::videofeedasq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedcloseq_parse_response", predict::feedcloseq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedbesroiq_parse_response", predict::feedbesroiq_parse_response);
    FEEDAS_REG_EXTRACTOR("besroideepq_parse_response", predict::besroideepq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedinterestq_parse_response", predict::feedinterestq_parse_response);
    FEEDAS_REG_EXTRACTOR("rewardvideoq_parse_response", predict::rewardvideoq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedbesq_parse_response", predict::feedbesq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedbeslq_parse_response", predict::feedbeslq_parse_response);
    FEEDAS_REG_EXTRACTOR("feeddnnbesq_parse_response", predict::feeddnnbesq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedimageq_parse_response", predict::feedimageq_parse_response);
    FEEDAS_REG_EXTRACTOR("imageuserq_parse_response", predict::imageuserq_parse_response);
    FEEDAS_REG_EXTRACTOR("imageuserqx_parse_response", predict::imageuserqx_parse_response);
    FEEDAS_REG_EXTRACTOR("imageuserqv_parse_response", predict::imageuserqv_parse_response);
    FEEDAS_REG_EXTRACTOR("imageuserq_small_parse_response", predict::imageuserq_small_parse_response);
    FEEDAS_REG_EXTRACTOR("credit_imageuserq_parse_response", predict::credit_imageuserq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedunifysortq_parse_response", predict::feedunifysortq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedeplayq_parse_response", predict::feedeplayq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedscvrq_parse_response", predict::feedscvrq_parse_response);
    FEEDAS_REG_EXTRACTOR("proq_parse_response", predict::proq_parse_response);
    FEEDAS_REG_EXTRACTOR("feedroiq_ocpm_parse_response", predict::feedroiq_ocpm_parse_response);
    FEEDAS_REG_EXTRACTOR("feedrichq_rl_parse_response", predict::feedrichq_rl_parse_response);
    FEEDAS_REG_EXTRACTOR("feednsq_parse_response", predict::feednsq_parse_response);
    FEEDAS_REG_EXTRACTOR("deepcfq_parse_response", predict::deepcfq_parse_response);
    FEEDAS_REG_EXTRACTOR("videoannq_parse_response", predict::videoannq_parse_response);
    FEEDAS_REG_EXTRACTOR("novelannq_parse_response", predict::novelannq_parse_response);

#undef FEEDAS_REG_EXTRACTOR

#define FEEDAS_REG_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_adv_response_handler_mapping.set(sign, extractor), -1,\
                "failed to set adv_response handler, key[%s]", key);\
    }\

    FEEDAS_REG_EXTRACTOR("besroihq_handler", predict::besroihq_handler);
    FEEDAS_REG_EXTRACTOR("besroiq_handler", predict::besroiq_handler);
    FEEDAS_REG_EXTRACTOR("feedbesroihq_coldboost_handler", predict::feedbesroihq_coldboost_handler);
    FEEDAS_REG_EXTRACTOR("feeddnnbesq_handler", predict::feeddnnbesq_handler);
    FEEDAS_REG_EXTRACTOR("feedwconvq_handler", predict::feedwconvq_handler);
    FEEDAS_REG_EXTRACTOR("bes_deeproiq_handler", predict::bes_deeproiq_handler);
    FEEDAS_REG_EXTRACTOR("bes_remain_deeproiq_handler", predict::bes_remain_deeproiq_handler);
    FEEDAS_REG_EXTRACTOR("bes_winq_handler", predict::bes_winq_handler);
    FEEDAS_REG_EXTRACTOR("bes_winq_new_handler", predict::bes_winq_new_handler);
    FEEDAS_REG_EXTRACTOR("bes_remarketq_handler", predict::bes_remarketq_handler);
    FEEDAS_REG_EXTRACTOR("feedpayq_handler", predict::feedpayq_handler);

#undef FEEDAS_REG_EXTRACTOR

    return 0;
}

// 查找对应处理结果的回调
model_response_handler SchemaExtractorManager::find_response_handler(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));
    model_response_handler extractor = NULL;
    CHECK_FUNC_FATAL(_res_handler_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        NULL, "failed find extra extractor for key[%s]", key);
    return extractor;
}

adv_response_handler SchemaExtractorManager::find_adv_response_handler(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));
    adv_response_handler extractor = NULL;
    CHECK_FUNC_FATAL(_adv_response_handler_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        NULL, "failed find extra extractor for key[%s]", key);
    return extractor;
}

bool feedbesroihq_condition(im::remix::QueryContext*);
bool feedbesroihq_coldboost_condition(im::remix::QueryContext*);
// 注册请求Q的条件判断
int SchemaExtractorManager::register_condition_handler() {
#define FEEDAS_REG_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_condition_handler_mapping.set(sign, extractor), -1,\
                "failed to set response handler, key[%s]", key);\
    }\

    /// start
    FEEDAS_REG_EXTRACTOR("default_no_condition", predict::default_no_condition);
    FEEDAS_REG_EXTRACTOR("not_empty_original_advlist", predict::not_empty_original_advlist);
    FEEDAS_REG_EXTRACTOR("feedctrq_condition", predict::feedctrq_condition);
    FEEDAS_REG_EXTRACTOR("feedxq_condition", predict::feedxq_condition);
    FEEDAS_REG_EXTRACTOR("intentq_condition", predict::intentq_condition);
    FEEDAS_REG_EXTRACTOR("feedasq_condition", predict::feedasq_condition);
    FEEDAS_REG_EXTRACTOR("feedasq_user_condition", predict::feedasq_user_condition);
    FEEDAS_REG_EXTRACTOR("feedasq_ad_condition", predict::feedasq_ad_condition);
    FEEDAS_REG_EXTRACTOR("feedqueryasq_ad_condition", predict::feedqueryasq_ad_condition);
    FEEDAS_REG_EXTRACTOR("feedqueryasq_user_condition", predict::feedqueryasq_user_condition);
    FEEDAS_REG_EXTRACTOR("wtiebaq_condition", predict::wtiebaq_condition);
    FEEDAS_REG_EXTRACTOR("feedtbq_condition", predict::feedtbq_condition);
    FEEDAS_REG_EXTRACTOR("gxyfeedtbappq_condition", predict::gxyfeedtbappq_condition);
    FEEDAS_REG_EXTRACTOR("feedhcq_condition", predict::feedhcq_condition);
    FEEDAS_REG_EXTRACTOR("roiq_condition", predict::roiq_condition);
    FEEDAS_REG_EXTRACTOR("feedepvq_condition", predict::feedepvq_condition);
    FEEDAS_REG_EXTRACTOR("feeduserq_condition", predict::feeduserq_condition);
    FEEDAS_REG_EXTRACTOR("feeduserqx_condition", predict::feeduserqx_condition);
    FEEDAS_REG_EXTRACTOR("feeduserqhc_condition", predict::feeduserqhc_condition);
    FEEDAS_REG_EXTRACTOR("feeduserqtb_condition", predict::feeduserqtb_condition);
    FEEDAS_REG_EXTRACTOR("feeduserqtbexp_condition", predict::feeduserqtbexp_condition);
    FEEDAS_REG_EXTRACTOR("feeduserqrewardvideo_condition", predict::feeduserqrewardvideo_condition);
    FEEDAS_REG_EXTRACTOR("feedannq_condition", predict::feedannq_condition);
    FEEDAS_REG_EXTRACTOR("ocpcuserq_condition", predict::ocpcuserq_condition);
    FEEDAS_REG_EXTRACTOR("roiuserq_condition", predict::roiuserq_condition);
    FEEDAS_REG_EXTRACTOR("ctcvruserq_condition", predict::ctcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("deeproiuserq_condition", predict::deeproiuserq_condition);
    FEEDAS_REG_EXTRACTOR("dislikeuserq_condition", predict::dislikeuserq_condition);
    FEEDAS_REG_EXTRACTOR("infor_titleq_condition", predict::infor_titleq_condition);
    FEEDAS_REG_EXTRACTOR("ctcvruserqx_condition", predict::ctcvruserqx_condition);
    FEEDAS_REG_EXTRACTOR("ctcvruserqx_exp_condition", predict::ctcvruserqx_exp_condition);
    FEEDAS_REG_EXTRACTOR("tbctcvruserq_condition", predict::tbctcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("verctcvruserq_condition", predict::verctcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("abacus_verctcvruserq_condition", predict::abacus_verctcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("verroinnq_condition", predict::verroinnq_condition);
    FEEDAS_REG_EXTRACTOR("feedwconvq_condition", predict::feedwconvq_condition);
    FEEDAS_REG_EXTRACTOR("feedwconvlq_condition", predict::feedwconvlq_condition);
    FEEDAS_REG_EXTRACTOR("clkq_condition", predict::clkq_condition);
    FEEDAS_REG_EXTRACTOR("dssm_query_condition", predict::dssm_query_condition);
    FEEDAS_REG_EXTRACTOR("examq_condition", predict::examq_condition);
    FEEDAS_REG_EXTRACTOR("dislikeq_condition", predict::dislikeq_condition);
    FEEDAS_REG_EXTRACTOR("positionq_condition", predict::positionq_condition);
    FEEDAS_REG_EXTRACTOR("positionq_ue_condition", predict::positionq_ue_condition);
    FEEDAS_REG_EXTRACTOR("positionq_eshow_condition", predict::positionq_eshow_condition);
    FEEDAS_REG_EXTRACTOR("usq_condition", predict::usq_condition);
    FEEDAS_REG_EXTRACTOR("simq_condition", predict::simq_condition);
    FEEDAS_REG_EXTRACTOR("intent_xq_condition", predict::intent_xq_condition);
    FEEDAS_REG_EXTRACTOR("videofeedctrq_condition", predict::videofeedctrq_condition);
    FEEDAS_REG_EXTRACTOR("videofeedasq_condition", predict::videofeedasq_condition);
    FEEDAS_REG_EXTRACTOR("smallvideoasq_condition", predict::smallvideoasq_condition);
    FEEDAS_REG_EXTRACTOR("feedcloseq_condition", predict::feedcloseq_condition);
    FEEDAS_REG_EXTRACTOR("videoasq_ctrq_eplayq_condition", predict::videoasq_ctrq_eplayq_condition);
    FEEDAS_REG_EXTRACTOR("videoasq_smallctrq_eplayq_condition", predict::videoasq_smallctrq_eplayq_condition);
    FEEDAS_REG_EXTRACTOR("videoasq_only_ctrq_condition", predict::videoasq_only_ctrq_condition);
    FEEDAS_REG_EXTRACTOR("feedbesroiq_condition", predict::feedbesroiq_condition);
    FEEDAS_REG_EXTRACTOR("besroideepq_condition", predict::besroideepq_condition);
    FEEDAS_REG_EXTRACTOR("feedstoreroiq_condition", predict::feedstoreroiq_condition);
    FEEDAS_REG_EXTRACTOR("feedinterestq_condition", predict::feedinterestq_condition);
    FEEDAS_REG_EXTRACTOR("rewardvideoq_condition", predict::rewardvideoq_condition);
    FEEDAS_REG_EXTRACTOR("rewardvideoroiq_condition", predict::rewardvideoroiq_condition);
    FEEDAS_REG_EXTRACTOR("rewardvideoctrq_condition", predict::rewardvideoctrq_condition);
    FEEDAS_REG_EXTRACTOR("rewardvideocvrq_condition", predict::rewardvideocvrq_condition);
    FEEDAS_REG_EXTRACTOR("feedbesq_condition", predict::feedbesq_condition);
    FEEDAS_REG_EXTRACTOR("feedbeslq_condition", predict::feedbeslq_condition);
    FEEDAS_REG_EXTRACTOR("bes_winq_condition", predict::bes_winq_condition);
    FEEDAS_REG_EXTRACTOR("bes_winq_adx_condition", predict::bes_winq_adx_condition);
    FEEDAS_REG_EXTRACTOR("bes_remarketq_condition", predict::bes_remarketq_condition);
    FEEDAS_REG_EXTRACTOR("feeddnnbesq_gpu_condition", predict::feeddnnbesq_gpu_condition);
    FEEDAS_REG_EXTRACTOR("feeddnnbesq_condition", predict::feeddnnbesq_condition);
    FEEDAS_REG_EXTRACTOR("feeddnnbeslq_condition", predict::feeddnnbeslq_condition);
    FEEDAS_REG_EXTRACTOR("feedimageq_condition", predict::feedimageq_condition);
    FEEDAS_REG_EXTRACTOR("imageuserq_condition", predict::imageuserq_condition);
    FEEDAS_REG_EXTRACTOR("imageuserqx_condition", predict::imageuserqx_condition);
    FEEDAS_REG_EXTRACTOR("imageuserqv_condition", predict::imageuserqv_condition);
    FEEDAS_REG_EXTRACTOR("imageuserq_small_condition", predict::imageuserq_small_condition);
    FEEDAS_REG_EXTRACTOR("credit_imageuserq_condition", predict::credit_imageuserq_condition);
    FEEDAS_REG_EXTRACTOR("feedunifysortq_condition", predict::feedunifysortq_condition);
    FEEDAS_REG_EXTRACTOR("feedbs_deeproiuserq_condition", predict::feedbs_deeproiuserq_condition);
    FEEDAS_REG_EXTRACTOR("mtq_eplay_condition", predict::mtq_eplay_condition);
    FEEDAS_REG_EXTRACTOR("feedeplayq_condition", predict::feedeplayq_condition);
    FEEDAS_REG_EXTRACTOR("feed_e2eq_condition", predict::feed_e2eq_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_labelmodel_condition", predict::feedroiq_labelmodel_condition);
    FEEDAS_REG_EXTRACTOR("feedscvrq_condition", predict::feedscvrq_condition);
    FEEDAS_REG_EXTRACTOR("mixcmd_asq_and_roiq_condition", predict::mixcmd_asq_and_roiq_condition);
    FEEDAS_REG_EXTRACTOR("feedscvrq_xq_condition", predict::feedscvrq_xq_condition);
    FEEDAS_REG_EXTRACTOR("feedroi_sortq_condition", predict::feedroi_sortq_condition);
    FEEDAS_REG_EXTRACTOR("unified_feedroiq_activate_condition", predict::unified_feedroiq_activate_condition);
    FEEDAS_REG_EXTRACTOR("unified_feedroiq_form_condition", predict::unified_feedroiq_form_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_dnn_ecommerce_condition", predict::feedroiq_dnn_ecommerce_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_dnn_paytype_condition", predict::feedroiq_dnn_paytype_condition);
    FEEDAS_REG_EXTRACTOR("proq_condition", predict::proq_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_ocpm_condition", predict::feedroiq_ocpm_condition);
    FEEDAS_REG_EXTRACTOR("feedrichq_rl_condition", predict::feedrichq_rl_condition);
    FEEDAS_REG_EXTRACTOR("feednsq_condition", predict::feednsq_condition);
    FEEDAS_REG_EXTRACTOR("feeddnnnsq_condition", predict::feeddnnnsq_condition);
    FEEDAS_REG_EXTRACTOR("deepcfq_condition", predict::deepcfq_condition);
    FEEDAS_REG_EXTRACTOR("videoannq_condition", predict::videoannq_condition);
    FEEDAS_REG_EXTRACTOR("videofeedannq_condition", predict::videofeedannq_condition);
    FEEDAS_REG_EXTRACTOR("novelannq_condition", predict::novelannq_condition);
    FEEDAS_REG_EXTRACTOR("tiebaannq_condition", predict::tiebaannq_condition);
    FEEDAS_REG_EXTRACTOR("besannq_condition", predict::besannq_condition);
    FEEDAS_REG_EXTRACTOR("besdeepannq_condition", predict::besdeepannq_condition);
    FEEDAS_REG_EXTRACTOR("besu2i_condition", predict::besu2i_condition);
    FEEDAS_REG_EXTRACTOR("appstore_condition", predict::appstore_condition);
    FEEDAS_REG_EXTRACTOR("besnovelannq_condition", predict::besnovelannq_condition);
    FEEDAS_REG_EXTRACTOR("vernovelannq_condition", predict::vernovelannq_condition);
    FEEDAS_REG_EXTRACTOR("shoubai_bes_overlap_annq_condition", predict::shoubai_bes_overlap_annq_condition);
    FEEDAS_REG_EXTRACTOR("besintentq_condition", predict::besintentq_condition);
    FEEDAS_REG_EXTRACTOR("besscvrannq_condition", predict::besscvrannq_condition);
    FEEDAS_REG_EXTRACTOR("besctcvruserq_condition", predict::besctcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("bescvruserq_condition", predict::bescvruserq_condition);
    FEEDAS_REG_EXTRACTOR("besdeepcvruserq_condition", predict::besdeepcvruserq_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_deep_condition", predict::feedroiq_deep_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_game_condition", predict::feedroiq_game_condition);
    FEEDAS_REG_EXTRACTOR("feedroiq_deep_general_condition", predict::feedroiq_deep_general_condition);
    FEEDAS_REG_EXTRACTOR("videoroiq_condition", predict::videoroiq_condition);
    FEEDAS_REG_EXTRACTOR("feedbesroihq_condition", feedbesroihq_condition);
    FEEDAS_REG_EXTRACTOR("feedbesroihq_coldboost_condition", feedbesroihq_coldboost_condition);
    FEEDAS_REG_EXTRACTOR("preconvq_condition", predict::preconvq_condition);
    FEEDAS_REG_EXTRACTOR("reachq_condition", predict::reachq_condition);
    FEEDAS_REG_EXTRACTOR("bes_deeproiq_condition", predict::bes_deeproiq_condition);
    FEEDAS_REG_EXTRACTOR("bes_deeproilq_condition", predict::bes_deeproilq_condition);
    FEEDAS_REG_EXTRACTOR("dislikeasnnq_condition", predict::dislikeasnnq_condition);
    FEEDAS_REG_EXTRACTOR("feedpayq_condition", predict::feedpayq_condition);
    FEEDAS_REG_EXTRACTOR("feedpaylq_condition", predict::feedpaylq_condition);
    FEEDAS_REG_EXTRACTOR("k12flq_condition", predict::k12flq_condition);
    FEEDAS_REG_EXTRACTOR("feedpayroiq_condition", predict::feedpayroiq_condition);
    FEEDAS_REG_EXTRACTOR("ltvq_condition", predict::ltvq_condition);
    FEEDAS_REG_EXTRACTOR("ltvq_multi_class_condition", predict::ltvq_multi_class_condition);
    FEEDAS_REG_EXTRACTOR("bes_paydeeproiq_condition", predict::bes_paydeeproiq_condition);
    FEEDAS_REG_EXTRACTOR("bes_rawdeeproiq_condition", predict::bes_rawdeeproiq_condition);
    FEEDAS_REG_EXTRACTOR("bes_rawdeeproilq_condition", predict::bes_rawdeeproilq_condition);
    FEEDAS_REG_EXTRACTOR("bes_remaindeeproiq_condition", predict::bes_remaindeeproiq_condition);
    FEEDAS_REG_EXTRACTOR("bes_assistq_condition", predict::bes_assistq_condition);
    FEEDAS_REG_EXTRACTOR("assistq_condition_pv", predict::assistq_condition_pv);
    FEEDAS_REG_EXTRACTOR("vc_novelcvrq_condition", predict::vc_novelcvrq_condition);
    FEEDAS_REG_EXTRACTOR("vc_rewardcvrq_condition", predict::vc_rewardcvrq_condition);
    FEEDAS_REG_EXTRACTOR("vc_tbcvrq_condition", predict::vc_tbcvrq_condition);
    FEEDAS_REG_EXTRACTOR("new_pv_besassistq_condition", predict::new_pv_besassistq_condition);
    FEEDAS_REG_EXTRACTOR("feedcpc_pv_assistq_condition", predict::feedcpc_pv_assistq_condition);

#undef FEEDAS_REG_EXTRACTOR

#define FEEDAS_REG_AD_EXTRACTOR(key, extractor)\
    {\
        CHECK_STAT_FATAL((key != NULL), -1, \
            "schema key[%p] is NULL", key);\
        uint64_t sign = 0;\
        CHECK_FUNC_FATAL(generate_key_sign(key, &sign), -1,\
            "failed to generate_key_sign for key[%s]", key);\
        CHECK_FUNC_FATAL(_ad_condition_handler_mapping.set(sign, extractor), -1,\
                "failed to set ad_condition handler, key[%s]", key);\
    }\

    FEEDAS_REG_AD_EXTRACTOR("default_no_ad_condition", predict::default_no_ad_condition);
    FEEDAS_REG_AD_EXTRACTOR("assistq_condition_adv", predict::assistq_condition_adv);
    FEEDAS_REG_AD_EXTRACTOR("new_pv_besassistq_condition_adv", predict::new_pv_besassistq_condition_adv);
    FEEDAS_REG_AD_EXTRACTOR("feedcpc_pv_assistq_condition_adv", predict::feedcpc_pv_assistq_condition_adv);

#undef FEEDAS_REG_AD_EXTRACTOR

    return 0;
}

// 查找请求Q的条件判断
request_condition_handler SchemaExtractorManager::find_condition_handler(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));
    request_condition_handler extractor = NULL;
    CHECK_STAT_FATAL(_condition_handler_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        predict::default_no_condition, 
        "failed find extra extractor for key[%s], use default", key);
    CDEBUG_LOG("condition handler founded for key[%s]", key);
    return extractor;
}

// 查找请求Q的ad条件判断
ad_condition_handler SchemaExtractorManager::find_ad_condition_handler(const char* key) {
    uint64_t sign = 0;
    CHECK_FUNC_FATAL(generate_key_sign(key, &sign), NULL,
        "failed to generate_key_sign for extra key[%p][%s]", 
        key, STR_DEFAULT(key, ""));

    ad_condition_handler extractor = NULL;
    CHECK_STAT_FATAL(_ad_condition_handler_mapping.get(sign, &extractor) == bsl::HASH_EXIST && extractor != NULL,
        predict::default_no_ad_condition, 
        "failed find extra extractor for key[%s], use default", key);
    CDEBUG_LOG("ad condition handler founded for key[%s]", key);
    return extractor;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
