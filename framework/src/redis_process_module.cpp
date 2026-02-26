/***************************************************************************
 *
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file src/redis_process_module.cpp
 * @author hewu(com@baidu.com)
 * @date 2018-11-15 11:55:40
 * @brief interact with redis cache service
 *
 **/

#include "predict_schema_extractor.h"
#include "redis_process_module.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "cache_redis_client_manager.h"
#include <baidu/rpc/policy/gzip_compress.h>

namespace feed {
namespace feedas {

MODULE_REGISTER(RedisProcessModule);

//===================RedisProcessProcData 区域================
int RedisProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int RedisProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

//===================RedisProcessQueryContext 区域================
int RedisProcessQueryCtx::init_context() {
    CDEBUG_LOG("redis process query ctx init context");

    clear();
    return 0;
}

int RedisProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int RedisProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    _is_adv_cache = true;
    _is_qcache = false;
    _is_filter_cache = false;
    _is_ums_cache = false;
    _is_detail_page_title_cache = false;
    _is_metainfo_cache = false;
    _is_zhuida_cache = false;
    _is_predictor_cache = false;
    _no_metainfo_id_vec.clear();
    CDEBUG_LOG("redis process query ctx clear");
    return 0;
}

void RedisProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    ReqProcessQueryCtx* req_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_ctx == NULL) {
        CWARNING_LOG("req_ctx is null");
        return;
    }
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("redis=%u|%d|%u|%u|%u ",
            td.cache_info.size(), td.need_redis_update, td._cache_quality_advs.size(),
            req_ctx->get_metainfo_id_vec().size(), _no_metainfo_id_vec.size());
    return;
}

void RedisProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::REDIS_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

//===================RedisProcess区域================
im::remix::remix_ret_t RedisProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RedisProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RedisProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::redis_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for redis_process");
    return im::remix::REMIX_GO_ON;
}

bool RedisProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    if (!FLAGS_enable_redis) {
        td.need_redis_update = false;
        CDEBUG_LOG("enable_redis is off, not request redis");
        return true;
    }
    if (!PD()->is_redis_inited()) {
        td.need_redis_update = false;
        CDEBUG_LOG("skip redis process, redis not inited");
        return true;
    }

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_REDIS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore redis module",
                    TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    RedisProcessQueryCtx* curr_ctx = dynamic_cast<RedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    CHECK_STAT(td.aspreq_data.src_num >= 1, true, "src_num is invalid");
    int src_id = td.aspreq_data.src_id[0];
    std::string redis_srcids = PD()->global_params_conf->redis_srcids();
    if (!is_src_in_config(redis_srcids, src_id)) {
        CDEBUG_LOG("src_id[%d] not in redis_srcids[%s], skip",
                src_id, redis_srcids.c_str());
        td.need_redis_update = false;
        curr_ctx->_is_adv_cache = false;
    }

    if (g_switches_on(qcache_info)) {
        std::string qcache_srcids = PD()->global_params_conf->qcache_srcids();
        CDEBUG_LOG("qcache_srcids:[%s]", qcache_srcids.c_str());
        if (is_src_in_config(qcache_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in qcache_srcids[%s]",
                    src_id, qcache_srcids.c_str());
            curr_ctx->_is_qcache = true;
            td.filter_q_cache_need_update = true;
        }
    }

    if (g_switches_on(filter_cache_info)) {
        std::string filter_cache_srcids = PD()->global_params_conf->filter_cache_srcids();
        CDEBUG_LOG("filter_cache_srcids:[%s]", filter_cache_srcids.c_str());
        if (is_src_in_config(filter_cache_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in filter_cache_srcids[%s]",
                    src_id, filter_cache_srcids.c_str());
            curr_ctx->_is_filter_cache = true;
            td.filter_q_cache_need_update = true;
        }
    }

    if (FLAGS_enable_predictor_cache && g_switches_on(enable_predictor_cache)) {
        std::string predictor_cache_src_ids = PD()->global_params_conf->predictor_cache_src_ids();
        CDEBUG_LOG("predictor_cache_src_ids:[%s]", predictor_cache_src_ids.c_str());
        if (is_src_in_config(predictor_cache_src_ids, src_id)) {
            CDEBUG_LOG("src_id[%d] in predictor_cache_src_ids[%s]",
                    src_id, predictor_cache_src_ids.c_str());
            curr_ctx->_is_predictor_cache = true;
            td.pcache_info.update_predictor_cache_redis = true;
        }
    }

    std::string ums_srcids = PD()->global_params_conf->ums_read_cache_srcids();
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        int src_id = td.aspreq_data.src_id[i];
        if (is_src_in_config(ums_srcids, src_id) ||  
                td.aspreq_data.is_feed_async_ad) {
            CDEBUG_LOG("src_id[%d] not in redis_srcids[%s], skip",
                       src_id, redis_srcids.c_str());
            curr_ctx->_is_ums_cache = true;
            break;
        }
    }

    if (g_switches_on(entity_zhuida_state)) {
        std::string entity_zhuida_srcids = PD()->global_params_conf->zhuida_cache_srcids();
        for (int i = 0; i < td.aspreq_data.src_num; i++) {
            int src_id = td.aspreq_data.src_id[i];
            if (is_src_in_config(entity_zhuida_srcids, src_id)) {
                CDEBUG_LOG("src_id[%d] in entity_zhuida_srcids[%s]",
                        src_id, entity_zhuida_srcids.c_str());
                curr_ctx->_is_zhuida_cache = true;
                break;
            }
        }
    }

    std::string redis_metainfo_srcids = PD()->global_params_conf->redis_metainfo_srcids();
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        int src_id = td.aspreq_data.src_id[i];
        if (is_src_in_config(redis_metainfo_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in redis_metainfo_srcids[%s]",
                    src_id, redis_metainfo_srcids.c_str());
            curr_ctx->_is_metainfo_cache = true;
            break;
        }
    }
    if (g_switches_on(cache_info)) {
        if (!curr_ctx->_is_filter_cache && !curr_ctx->_is_qcache && !curr_ctx->_is_adv_cache && !curr_ctx->_is_ums_cache
            && !curr_ctx->_is_detail_page_title_cache && !curr_ctx->_is_metainfo_cache
            && !curr_ctx->_is_zhuida_cache){
            return true;
        }
    } else {
        if (!curr_ctx->_is_adv_cache && !curr_ctx->_is_ums_cache
            && !curr_ctx->_is_detail_page_title_cache && !curr_ctx->_is_metainfo_cache
            && !curr_ctx->_is_zhuida_cache){
            return true;
        }
    }

    CDEBUG_LOG("enable_redis is on, request redis");
    return false;
}

im::remix::remix_ret_t RedisProcessModule::handle_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&REDIS);

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    BEGIN_FUNC_TIME_TRACKER(q_ctx, "redis_handle_data_time");
    if (td.aspreq_data.mob_cuid == NULL || td.aspreq_data.mob_cuid[0] == '\0') {
        CDEBUG_LOG("cuid empty, skip redis process");
        return im::remix::REMIX_GO_ON;
    }
    RedisProcessQueryCtx* curr_ctx = dynamic_cast<RedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    try {
        if (FLAGS_enable_predictor_cache && g_switches_on(enable_predictor_cache)) {
            if (curr_ctx->_is_predictor_cache) {
                bsl::string redis_key;
                redis_key.appendf("pc_%d_%s", src_id, td.aspreq_data.mob_cuid);
                baidu::rpc::RedisResponse redis_response;
                CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                CHECK_STAT_FATAL(cache_redis_client_manager != NULL,
                        im::remix::REMIX_ERROR, "fail to get cache_redis_client_manager");

                const std::string& redis_client_name = td.src_info->predictor_cache_redis_client_name();
                CHECK_STAT_FATAL(redis_client_name != "",
                        im::remix::REMIX_ERROR, "redis_client_name is none");
                CDEBUG_LOG("[Predictor Cache] try to get redis client[%s], key[%s]",
                        redis_client_name.c_str(), redis_key.c_str());

                NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(redis_client_name);
                CHECK_STAT_FATAL(p_redis_client != NULL,
                        im::remix::REMIX_ERROR, "fail to get redis client instance");
                CDEBUG_LOG("success to get redis client instance, redis_key[%s]",
                        redis_key.c_str());

                if (!p_redis_client->get(redis_key, redis_response) || redis_response.reply_size() == 0) {
                    CWARNING_LOG("get redis by key[%s] fail", redis_key.c_str());
                } else {
                    if (parse_predictor_cache_info(q_ctx, redis_key, redis_response) != 0) {
                        CWARNING_LOG("parse predictor cache info failed, key[%s]", redis_key.c_str());
                    }
                }
            }
        }

        if (g_switches_on(cache_info)) {
            if (curr_ctx->_is_filter_cache || curr_ctx->_is_qcache) {
                bsl::string redis_key;
                if (g_switches_on(cache_support_cmatch)) {
                    redis_key.appendf("qc_%d_%s", src_id, td.aspreq_data.mob_cuid);
                } else {
                    redis_key.appendf("qc_%s", td.aspreq_data.mob_cuid);
                }
                baidu::rpc::RedisResponse redis_response;
                CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                CHECK_STAT_FATAL(cache_redis_client_manager != NULL,
                        im::remix::REMIX_ERROR, "fail to get cache_redis_client_manager");
                NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(NL_REDIS_CLIENT);
                CHECK_STAT_FATAL(p_redis_client != NULL,
                        im::remix::REMIX_ERROR, "fail to get redis client instance");
                CDEBUG_LOG("success to get redis client instance, redis_key[%s]",
                        redis_key.c_str());
                if (!p_redis_client->get(redis_key, redis_response) ||  redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
                parse_cache_info(q_ctx, redis_key, &redis_response);
            }
        }

        CacheRedisClient* p_redis_client = CacheRedisClient::instance();
        CHECK_STAT_FATAL(p_redis_client != NULL,
                im::remix::REMIX_ERROR, "fail to get redis client instance");
        CDEBUG_LOG("success to get redis client instance");

        if (!g_switches_on(close_refresh_cache)) {
            bsl::string redis_key;
            redis_key.appendf("%s", td.aspreq_data.mob_cuid);
            baidu::rpc::RedisResponse redis_response;
            if (curr_ctx->_is_adv_cache) {
                if (!p_redis_client->get(redis_key, redis_response) ||
                        redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
                parse_adv_response(q_ctx, td.aspreq_data.mob_cuid, &redis_response);
            }
        }

        if (curr_ctx->_is_ums_cache) {
            bsl::string ums_redis_key;
            std::string ums_read_update_redis_key_kan_srcids = PD()->global_params_conf->ums_read_update_redis_key_kan_srcids();
            if (is_src_in_config(ums_read_update_redis_key_kan_srcids, src_id)) {
                CDEBUG_LOG("ums_read_update_redis_key ums_info_kan_%s", td.aspreq_data.mob_cuid);
                ums_redis_key.appendf("ums_info_kan_%s", td.aspreq_data.mob_cuid);
            } else {
                ums_redis_key.appendf("ums_info_%s", td.aspreq_data.mob_cuid);
            }
            baidu::rpc::RedisResponse ums_redis_response;
            if (g_switches_on(change_ums_redis)) {
                CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
                CHECK_STAT_FATAL(cache_redis_client_manager != NULL, im::remix::REMIX_ERROR,
                        "cache_redis_client_manager is null");
                NewCacheRedisClient* p_new_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
                CHECK_STAT_FATAL(p_new_redis_client != NULL, im::remix::REMIX_ERROR,
                        "p_new_redis_client is null");
                if (!p_new_redis_client->get(ums_redis_key, ums_redis_response) ||
                    ums_redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", ums_redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
                int ret = parse_ums_redis_response(q_ctx, &ums_redis_response);
                if (!g_switches_on(close_old_ums_redis) && ret != 0) {
                    if (!p_redis_client->get(ums_redis_key, ums_redis_response) ||
                        ums_redis_response.reply_size() == 0) {
                        CDEBUG_LOG("get redis by key[%s] fail", ums_redis_key.c_str());
                        return im::remix::REMIX_GO_ON;
                    }
                    parse_ums_redis_response(q_ctx, &ums_redis_response);
                }
            } else {
                if (!p_redis_client->get(ums_redis_key, ums_redis_response) ||
                    ums_redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", ums_redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
                parse_ums_redis_response(q_ctx, &ums_redis_response);
            }
        }

        if (curr_ctx->_is_detail_page_title_cache) {
            std::string detail_page_source_srcids = PD()->global_params_conf->detail_page_source_srcids();
            std::vector<std::string> src_vector;
            boost::split(src_vector, detail_page_source_srcids, boost::is_any_of(","));
            td._cache_quality_advs.clear();
            for (size_t i = 0; i < src_vector.size(); ++i) {
                std::string src_id = src_vector[i];
                CDEBUG_LOG("index[%d], element[%s]", (int)i, src_vector[i].c_str());
                bsl::string detail_page_title_redis_key;
                detail_page_title_redis_key.appendf("detail_page_title_branch_%s_%s", src_id.c_str(), td.aspreq_data.mob_cuid);
                baidu::rpc::RedisResponse detail_page_title_redis_response;
                if (!p_redis_client->get(detail_page_title_redis_key, detail_page_title_redis_response) ||
                    detail_page_title_redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", detail_page_title_redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
                parse_detail_page_title_redis_response(q_ctx, &detail_page_title_redis_response);
            }
        }

        if (curr_ctx->_is_zhuida_cache) {
            bsl::string zhuida_redis_key;
            zhuida_redis_key.appendf("zd_%s", td.aspreq_data.mob_cuid);
            baidu::rpc::RedisResponse zhuida_redis_response;
            if (!p_redis_client->get(zhuida_redis_key, zhuida_redis_response) ||
                zhuida_redis_response.reply_size() == 0) {
                CDEBUG_LOG("get zhuida redis by key[%s] fail", zhuida_redis_key.c_str());
                return im::remix::REMIX_GO_ON;
            }
            parse_zhuida_redis_response(q_ctx, &zhuida_redis_response);
        }

        if (curr_ctx->_is_metainfo_cache) {
            fetch_metainfo_with_upload_list(q_ctx);
        }

    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }
    END_FUNC_TIME_TRACKER(q_ctx, "redis_handle_data_time");

    return im::remix::REMIX_GO_ON;
}
    
int RedisProcessModule::parse_cache_info(im::remix::QueryContext* q_ctx,
        const bsl::string& redis_key, baidu::rpc::RedisResponse* redis_response) {
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("parse_cache_info q_ctx or uas_response is NULL");
        return -1;
    }

    RedisProcessQueryCtx* curr_ctx = dynamic_cast<RedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("parse_cache_info redis_key[%s]", redis_key.c_str());
    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response->reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("parse_cache_info key[%s] isn't in redis", redis_key.c_str());
        return -1;
    }
    if (!first_reply.is_string()) {
        CDEBUG_LOG("parse_cache_info expect reply type string, actual[%d]", first_reply.type());
        return -1;
    }
    CDEBUG_LOG("parse_cache_info redis reply type[%d] redis_key[%s]",
            first_reply.type(), redis_key.c_str());

    // 返回数据进行反序列化
    const base::StringPiece& reply_str = first_reply.data();
    redis::QRedisInfo q_redis_info;
    if (!q_redis_info.ParseFromArray(reply_str.data(), reply_str.size())) {
        CWARNING_LOG("parse_cache_info fail to parse redis result");
        return -1;
    }
    CDEBUG_LOG("parse_cache_info parse redis result success, redis_key[%s] ret[%s]",
            redis_key.c_str(), q_redis_info.ShortDebugString().c_str());

    uint32_t src_id = td.aspreq_data.src_id[0];
    if (td.src_info == NULL) {
        CWARNING_LOG("src_id[%d] not in src_info_conf", src_id);
        return -1;
    }

    uint32_t filter_ad_ttl = 
        td.src_info->src_params().has_filter_ad_ttl() ? td.src_info->src_params().filter_ad_ttl() : 0;
    uint32_t filter_limit = 
        td.src_info->src_params().has_filter_limit() ? td.src_info->src_params().filter_limit() : 0;
    CDEBUG_LOG("parse_cache_info filter_ad_ttl[%d], filter_limit[%d]",
            filter_ad_ttl, filter_limit);
    uint32_t qcache_ad_ttl = 
        td.src_info->src_params().has_qcache_ad_ttl() ? td.src_info->src_params().qcache_ad_ttl() : 0;
    uint32_t qcache_limit = 
        td.src_info->src_params().has_qcache_limit() ? td.src_info->src_params().qcache_limit() : 0;
    CDEBUG_LOG("parse_cache_info qcache_ad_ttl[%d], qcache_limit[%d]",
            qcache_ad_ttl, qcache_limit);

    td.filter_ori_len = q_redis_info.filter_redis_item_size();
    td.qcache_ori_len = q_redis_info.qcache_redis_item_size();
    CDEBUG_LOG("parse_cache_info filter_ori_len[%d], qcache_ori_len[%d]",
            td.filter_ori_len, td.qcache_ori_len);
    if (td.filter_ori_len > 0) {
        td.hit_filter_cache = 1;
    }

    if (td.qcache_ori_len > 0) {
        td.hit_qcache = 1;
    }

    if (filter_limit > td.filter_ori_len) {
        filter_limit = td.filter_ori_len;
    }

    if (qcache_limit > td.qcache_ori_len) {
        qcache_limit = td.qcache_ori_len;
    }
    CDEBUG_LOG("parse_cache_info filter_limit[%d], qcache_limit[%d]",
            filter_limit, qcache_limit);

    uint64_t now_time = get_us_time();
    if (curr_ctx->_is_filter_cache) {
        for (uint32_t idx = 0; idx < filter_limit; ++idx) {
            const redis::QRedisItem& item = q_redis_info.filter_redis_item(idx);
            QCacheItem q_cache_item;
            q_cache_item.timestamp = item.timestamp();
            q_cache_item.unit_id = item.unit_id();
            q_cache_item.idea_id = item.idea_id();
            if (g_switches_on(fc_cache_q)) {
                if (g_switches_on(use_cache_ctrq)) {
                    q_cache_item.orig_ctrq = item.orig_ctrq();
                }
                q_cache_item.deeproiq = item.deeproiq();
                q_cache_item.orig_roiq = item.orig_roiq();
                if (g_switches_on(use_cache_eplayq)) {
                    q_cache_item.eplayq = item.eplayq();
                }
            }

            uint32_t minutes_interval = (now_time - q_cache_item.timestamp) / US_TRANS_MINUTES;
            CDEBUG_LOG("qcache_info now_time[%ld], cache_time[%ld], minutes_interval[%d]", 
                    now_time, q_cache_item.timestamp, minutes_interval);
            if (!FLAGS_bda_test) {
                if (minutes_interval > filter_ad_ttl) {
                    td.invalid_filter_len++;
                    CDEBUG_LOG("filter cache ad timeout, invalid_filter_len[%d]", td.invalid_filter_len);
                    continue;
                }
            }

            td.filter_cache_read.emplace_back(q_cache_item);
            td.valid_filter_len++;
            CDEBUG_LOG("valid_filter_len[%d]", td.valid_filter_len);
        }
    }

    if (curr_ctx->_is_qcache) {
        for (uint32_t idx = 0; idx < qcache_limit; ++idx) {
            const redis::QRedisItem& item = q_redis_info.qcache_redis_item(idx);
            QCacheItem q_cache_item;
            q_cache_item.timestamp = item.timestamp();
            q_cache_item.unit_id = item.unit_id();
            q_cache_item.idea_id = item.idea_id();
            if (g_switches_on(use_cache_ctrq)) {
                q_cache_item.orig_ctrq = item.orig_ctrq();
            }
            q_cache_item.deeproiq = item.deeproiq();
            q_cache_item.orig_roiq = item.orig_roiq();
            if (g_switches_on(use_cache_eplayq)) {
                q_cache_item.eplayq = item.eplayq();
            }
            uint32_t minutes_interval = (now_time - q_cache_item.timestamp) / US_TRANS_SECONDS;
            CDEBUG_LOG("qcache_info now_time[%ld], cache_time[%ld], minutes_interval[%d]", 
                    now_time, q_cache_item.timestamp, minutes_interval);
            if (!FLAGS_bda_test) {
                if (minutes_interval > qcache_ad_ttl) {
                    td.invalid_qcache_len++;
                    CDEBUG_LOG("qcache ad timeout, invalid_qcache_len[%d]", td.invalid_qcache_len);
                    continue;
                }
            }
            td.qcache_read.emplace_back(q_cache_item);
            td.q_cache_map[q_cache_item.idea_id] = q_cache_item;
            CDEBUG_LOG("parse_cache_info idea_id[%ld], deeproiq[%ld], orig_roiq[%ld], eplayq[%ld]",
                    q_cache_item.idea_id, q_cache_item.deeproiq, q_cache_item.orig_roiq, q_cache_item.eplayq);
            td.valid_qcache_len++;
            CDEBUG_LOG("valid_qcache_len[%d]", td.valid_qcache_len);
        }
    }
    return 0;
}

static int fill_predictor_cache_model_map(redis::PredictorCacheModelItem* model_item,
        PCacheReadMap* model_map, uint32_t predictor_cache_ad_ttl,
        bool* is_hit_predictor_cache, uint64_t delta_time) {

    for (uint32_t adv_idx = 0; adv_idx < model_item->adv_items_size(); ++adv_idx) {
        auto adv_item = model_item->mutable_adv_items(adv_idx);
        if (!adv_item) {
            CFATAL_LOG("adv_item is null");
            return -1;
        }
        uint64_t com_idea_id = adv_item->com_idea_id();
        uint64_t timestamp_delay = adv_item->timestamp_delay();
        uint64_t seconds_interval = delta_time + timestamp_delay;
        if (seconds_interval > predictor_cache_ad_ttl) {
            CDEBUG_LOG("predictor_cache adv[%lu] timeout", com_idea_id);
            continue;
        }
        (*model_map)[com_idea_id] = adv_item;
        //至少有一条广告未过期, 标记本次pv命中predictor_cache
        *is_hit_predictor_cache = true;
        CDEBUG_LOG("parse_cache_info idea_id[%lu]", com_idea_id);
    }
    return 0;
}

static int fill_predictor_cache_phase_map(redis::PredictorCachePhaseItem* phase_item,
        const NewPredictPhase* phase_conf,
        std::map<std::string, PCacheReadMap>* phase_map,
        bool* is_hit_predictor_cache, uint32_t src_id, uint64_t delta_time) {

    for (uint32_t m_idx = 0; m_idx < phase_item->model_items_size(); ++m_idx) {
        auto model_item = phase_item->mutable_model_items(m_idx);
        if (!model_item) {
            CFATAL_LOG("model_item is null");
            return -1;
        }
        const std::string& model_name = model_item->model_name();
        // 从模型配置中找ttl
        auto model_conf = phase_conf->get_models_by_key(model_name);
        if (!model_conf) {
            CWARNING_LOG("model_conf is null");
            continue;
        }
        auto predictor_cache_model_src_conf =
                model_conf->get_predictor_cache_model_src_conf_by_key(src_id);
        if (!predictor_cache_model_src_conf) {
            continue;
        }
        uint32_t predictor_cache_ad_ttl = predictor_cache_model_src_conf->ttl_sec();
        if (phase_map->find(model_name) != phase_map->end()) {
            CFATAL_LOG("model[%s] already exist!", model_name.c_str());
            return -1;
        }
        auto model_map = &(*phase_map)[model_name];
        if (fill_predictor_cache_model_map(model_item, model_map, predictor_cache_ad_ttl,
                is_hit_predictor_cache, delta_time) != 0) {
            CWARNING_LOG("fill_predictor_cache_model_map failed, model_name[%s]", model_name.c_str());
            return -1;
        }
        CDEBUG_LOG("fill_predictor_cache_model_map, model_name[%s], size[%d]",
                model_name.c_str(), model_map->size());
    }
    return 0;
}

// 填充td的predictor cache read map
int RedisProcessModule::fill_predictor_cache_read_map(
        im::remix::QueryContext* q_ctx,
        redis::PredictorCacheRedisItem& predictor_cache_redis_item) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    CDEBUG_LOG("start fill_predictor_cache_read_map");
    uint64_t now_time = get_us_time() / US_TRANS_SECONDS;
    uint64_t delta_time = now_time - predictor_cache_redis_item.last_update_timestamp_sec();
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    for (uint32_t ph_idx = 0; ph_idx < predictor_cache_redis_item.phase_items_size(); ++ph_idx) {
        auto phase_item = predictor_cache_redis_item.mutable_phase_items(ph_idx);
        if (!phase_item) {
            CFATAL_LOG("phase_item is null");
            return -1;
        }
        const std::string& phase_name = phase_item->phase_name();

        auto phase_map = &td.pcache_info.predictor_cache_read_map[phase_name];
        auto phase_conf = PD()->new_predictor_conf->get_new_predict_phases_by_key(phase_name);
        if (!phase_conf) {
            CFATAL_LOG("phase_conf is null, phase_name[%s]", phase_name.c_str());
            return -1;
        }

        if (fill_predictor_cache_phase_map(phase_item, phase_conf, phase_map,
                &td.pcache_info.is_hit_predictor_cache, src_id, delta_time) != 0) {
            CWARNING_LOG("fill_predictor_cache_phase_map failed, phase_name[%s]", phase_name.c_str());
            return -1;
        }
        CDEBUG_LOG("fill_predictor_cache_phase_map, phase_name[%s], size[%u]", phase_name.c_str(),
                phase_map->size());
    }
    return 0;
}

int RedisProcessModule::parse_predictor_cache_info(im::remix::QueryContext* q_ctx,
        const bsl::string& redis_key, const baidu::rpc::RedisResponse& redis_response) {
    // 1.解析返回，
    // 2.填充td中的predictor_cache_read_map
    if (q_ctx == NULL) {
        CWARNING_LOG("parse_predictor_cache_info q_ctx is NULL");
        return -1;
    }

    RedisProcessQueryCtx* curr_ctx = dynamic_cast<RedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("parse_predictor_cache_info redis_key[%s]", redis_key.c_str());
    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response.reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("parse_predictor_cache_info key[%s] isn't in redis", redis_key.c_str());
        return 0;
    }
    if (!first_reply.is_string()) {
        CDEBUG_LOG("parse_predictor_cache_info expect reply type string, actual[%d]", first_reply.type());
        return -1;
    }
    CDEBUG_LOG("parse_predictor_cache_info redis reply type[%d] redis_key[%s]",
            first_reply.type(), redis_key.c_str());

    // 返回数据进行反序列化
    const base::StringPiece& reply_str = first_reply.data();

    std::string redis_value = reply_str.as_string();
    base::IOBuf zlib_res_buf;
    zlib_res_buf.append(redis_value);
    base::IOBuf uncompressed_user_data;
    if (!baidu::rpc::policy::ZlibDecompress(zlib_res_buf, &uncompressed_user_data)) {
        CWARNING_LOG("Fail to decompress with ZLIB, redis_key[%s]", redis_key.c_str());
        return -1;
    }
    std::string un_zlib_str = uncompressed_user_data.to_string();
    redis::PredictorCacheRedisItem& predictor_cache_redis_item = td.pcache_info.predictor_cache_redis_item;
    if (!predictor_cache_redis_item.ParseFromString(un_zlib_str)) {
        CWARNING_LOG("parse_predictor_cache_info fail to parse redis result, redis_key[%s]", redis_key.c_str());
        PROTOBUF_CLEAR(redis::PredictorCacheRedisItem, predictor_cache_redis_item);
        return -1;
    }
    CDEBUG_LOG("parse_predictor_cache_info parse redis result success, redis_key[%s] ret[%s]",
            redis_key.c_str(), predictor_cache_redis_item.ShortDebugString().c_str());

    if (fill_predictor_cache_read_map(q_ctx, predictor_cache_redis_item) != 0) {
        CWARNING_LOG("fill_predictor_cache_read_map failed, redis_key[%s] ret[%s]",
                redis_key.c_str(), predictor_cache_redis_item.ShortDebugString().c_str());
        return -1;
    }
    return 0;
}

int RedisProcessModule::parse_adv_response(im::remix::QueryContext* q_ctx,
        const std::string& redis_key, baidu::rpc::RedisResponse* redis_response){
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response->reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key[%s] isn't in redis", redis_key.c_str());
        return -1;
    }
    if (!first_reply.is_string()) {
        CDEBUG_LOG("expect reply type string, actual[%d]", first_reply.type());
        return -1;
    }
    CDEBUG_LOG("redis reply type[%d] redis_key[%s]",
            first_reply.type(), redis_key.c_str());

    // 返回数据进行反序列化
    const base::StringPiece& reply_str = first_reply.data();
    redis::RedisInfo redis_info;
    if (!redis_info.ParseFromArray(reply_str.data(), reply_str.size())) {
        CWARNING_LOG("fail to parse redis result");
        return -1;
    }
    CDEBUG_LOG("parse redis result success, redis_key[%s] ret[%s]",
            redis_key.c_str(), redis_info.ShortDebugString().c_str());

    td.cache_info.clear();
    for (uint32_t idx = 0; idx < redis_info.redis_item_size(); ++idx) {
        const redis::RedisItem& item = redis_info.redis_item(idx);
        CacheItem cache_item;
        cache_item.timestamp = item.timestamp();

        //idea_id
        for (uint32_t i = 0; i < item.idea_id_size(); ++i) {
            uint64_t idea_id = item.idea_id(i);
            cache_item.ideaid_list.push_back(idea_id);
            CDEBUG_LOG("get idea_id[%lu] from redis", idea_id);
        }

        //unit_id
        for (uint32_t i = 0; i < item.unit_id_size(); ++i) {
            uint64_t unit_id = item.unit_id(i);
            cache_item.unitid_list.push_back(unit_id);
            CDEBUG_LOG("get unit_id[%lu] from redis", unit_id);
        }
        td.cache_info.push_back(cache_item);
    }
    return 0;
}

int RedisProcessModule::parse_detail_page_title_redis_response(im::remix::QueryContext* q_ctx,
        baidu::rpc::RedisResponse* redis_response){
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response->reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key isn't in redis");
        return -1;
    }
    if (!first_reply.is_string()) {
        CDEBUG_LOG("expect reply type string, actual[%d]", first_reply.type());
        return -1;
    }
    CDEBUG_LOG("redis reply type[%d] redis_key",
            first_reply.type());

    // 返回数据进行反序列化
    const base::StringPiece& reply_str = first_reply.data();
    redis::RedisDetailPageTitleList redis_detail_page_title_list;
    if (!redis_detail_page_title_list.ParseFromArray(reply_str.data(), reply_str.size())) {
        CWARNING_LOG("fail to parse redis result");
        return -1;
    }
    CDEBUG_LOG("parse redis result success, ret[%s]",
            redis_detail_page_title_list.ShortDebugString().c_str());
    for (uint32_t idx = 0; idx < redis_detail_page_title_list.redis_detail_page_title_size(); ++idx) {
        const redis::RedisDetailPageTitle& redis_item = redis_detail_page_title_list.redis_detail_page_title(idx);
        td._cache_quality_advs.push_back(HighQualityAdvItem(redis_item.ideaid(), redis_item.matchtype(), redis_item.winfoid(), redis_item.bucket(), 0));
    }
    return 0;
}

int RedisProcessModule::parse_zhuida_redis_response(im::remix::QueryContext* q_ctx,
        baidu::rpc::RedisResponse* redis_response){
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response->reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key isn't in redis");
        return -1;
    }
    if (!first_reply.is_string()) {
        CDEBUG_LOG("expect reply type string, actual[%d]", first_reply.type());
        return -1;
    }
    CDEBUG_LOG("zhuida redis reply type[%d] redis_key",
            first_reply.type());

    // 返回数据进行反序列化
    const base::StringPiece& reply_str = first_reply.data();
    redis::EntityZhuidaStateList entity_zhuida_state_list;
    CDEBUG_LOG("zhuida cache , reply data[%s] size [%d]", reply_str.data(),reply_str.size());
    if (!entity_zhuida_state_list.ParseFromArray(reply_str.data(), reply_str.size())) {
        CWARNING_LOG("fail to parse zhuida redis result");
        return -1;
    }
    CDEBUG_LOG("parse zhuida redis result success, ret[%s]",
            entity_zhuida_state_list.ShortDebugString().c_str());
    for (uint32_t idx = 0; idx < entity_zhuida_state_list.zhuida_state_size(); ++idx) {
        const redis::EntityZhuidaState& redis_item = entity_zhuida_state_list.zhuida_state(idx);
        CDEBUG_LOG("redis zhuida item, entity [%s] timestamp [%lu]",redis_item.entity().c_str(), redis_item.timestamp());

        uint64_t cur_time = TD(q_ctx).feedas_cur_time;
        if (g_switches_on(entity_zhuida_state) && cur_time < redis_item.timestamp()){
            if (td.ue_related_filt_info_table.find(ENTITY_EXPLORE_AND_EXIT_TYPE) == 
                        td.ue_related_filt_info_table.end()) {
                std::vector<std::string> filter_tags;
                td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE] = filter_tags;
            } 
            uint64_t entity_sign = get_creat_sign64(redis_item.entity().c_str());
            td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
            uint64_t zhuida_end_time = redis_item.timestamp();
            if (td._zhuida_state_map.find(redis_item.entity()) != td._zhuida_state_map.end()){
                zhuida_end_time = std::max(zhuida_end_time, td._zhuida_state_map[redis_item.entity()]);
            }
            td._zhuida_state_map[redis_item.entity()] = zhuida_end_time;
            CDEBUG_LOG("redis add zhuida_state to cache entity [%s] timestamp [%lu]", 
                       redis_item.entity().c_str(), zhuida_end_time);
        }
    }
    return 0;
}

int RedisProcessModule::parse_ums_redis_response(im::remix::QueryContext* q_ctx,
        baidu::rpc::RedisResponse* redis_response){
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }
    // parse cache ums info
    UmsProcessQueryCtx* ums_ctx = dynamic_cast<UmsProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    if (ums_ctx == NULL) {
        CWARNING_LOG("UmsProcessQueryCtx is null");
        return -1;
    }
    ums_attr_t* ums_attr = &(ums_ctx->get_ums_attr_t());
    if (ums_attr == NULL) {
        CWARNING_LOG("ums_attr is null");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    try {
        // check return data
        const baidu::rpc::RedisReply& first_reply = redis_response->reply(0);
        if (first_reply.is_nil()) {
            CDEBUG_LOG("key isn't in redis");
            return -1;
        }
        if (!first_reply.is_string()) {
            CDEBUG_LOG("expect reply type string, actual[%d]", first_reply.type());
            return -1;
        }
        CDEBUG_LOG("redis reply type[%d]", first_reply.type());

        // cache data resiz
        const base::StringPiece& reply_str = first_reply.data();
        redis::UmsInfo ums_info;
        if (!ums_info.ParseFromArray(reply_str.data(), reply_str.size())) {
            CWARNING_LOG("fail to parse redis result");
            return -1;
        }
        CDEBUG_LOG("parse redis result success, redis_key ret[%s]",
                 ums_info.ShortDebugString().c_str());

        std::vector<std::string> term_list;
        term_list.clear();
        multichar_split(ums_info.feed_attention_short_attentions(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_short_attentions_list);

        term_list.clear();
        multichar_split(ums_info.feed_attention_short_attentions2(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_short_attentions2_list);

        term_list.clear();
        multichar_split(ums_info.feed_attention_statics(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_statics_click_show_list);

        term_list.clear();
        multichar_split(ums_info.feed_primary_category(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_primary_category_list);

        term_list.clear();
        multichar_split(ums_info.feed_secondary_category(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_secondary_category_list);

        term_list.clear();
        multichar_split(ums_info.feed_news_style_super(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_news_style_super_list);

        term_list.clear();
        multichar_split(ums_info.feed_attention_dislike(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_dislike_list);

        term_list.clear();
        multichar_split(ums_info.feed_attention_video(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_video_list);

        term_list.clear();
        multichar_split(ums_info.feed_attention_video2(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_video2_list);

        term_list.clear();
        multichar_split(ums_info.feed_video_category(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_video_category_list);

        term_list.clear();
        multichar_split(ums_info.feed_video_sub_category(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_video_sub_category_list);
        
        term_list.clear();
        multichar_split(ums_info.feed_attention_short_attentions_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_short_attentions_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_attention_short_dislike_attention_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_short_attentions2_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_attention_statics_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_statics_click_show_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_primary_category_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_primary_category_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_secondary_category_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_secondary_category_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_news_style_super_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_news_style_super_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_attention_video_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_video_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_attention_short_recent_click_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_attention_video2_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_video_category_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_video_category_list_new);
        
        term_list.clear();
        multichar_split(ums_info.feed_video_sub_category_new(), "%02", &term_list);
        parse_ums_info(term_list, ums_attr->ums_video_sub_category_list_new);
        CDEBUG_LOG("parse ums_new_attention in redis.");
        // ums_advanced_user
        td._ums_advanced_user = ums_info.ums_advanced_user();
        CDEBUG_LOG("parse ums_advanced_user[%u] from redis", td._ums_advanced_user);
        if (g_switches_on(enable_lite_taskuser_redis)) {
            ums_attr->lite_taskuser_is_active_df = ums_info.lite_taskuser_is_active_df();
            CDEBUG_LOG("parse lite_taskuser_is_active_df[%s] from redis.", ums_attr->lite_taskuser_is_active_df.c_str());

            ums_attr->lite_taskuser_is_new = ums_info.lite_taskuser_is_new();
            CDEBUG_LOG("parse lite_taskuser_is_new[%d] from redis.", ums_attr->lite_taskuser_is_new);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

int RedisProcessModule::parse_ums_info(const std::vector<std::string> & ums_term_vec,
        vector<ums_common_item>& ums_common_item_list) {
    for (size_t index = 0; index < ums_term_vec.size(); index++) {
        ums_common_item ums_array_item;
        int ret = snprintf(ums_array_item.term, sizeof(ums_array_item.term), "%s",
            ums_term_vec[index].c_str());
        if (ret < 0 || (unsigned int)ret >= sizeof(ums_array_item.term)) {
            CWARNING_LOG("snprintf ums_array_item term error");
            continue;
        }
        ums_common_item_list.emplace_back(ums_array_item);
        CDEBUG_LOG("parse cache info ums term [%s]",  ums_array_item.term);
    }
    return 0;
}

int RedisProcessModule::fetch_metainfo_with_upload_list(im::remix::QueryContext* q_ctx) {
    // 根据资讯id从redis获取其他字段 对应req阶段的parse_feed_upload_list 和 parse_feed_upload_list_async
    parse_feed_upload_list(q_ctx);
    //将解析后的资讯信息按照相应维度进行show_clk汇总
    if (g_switches_on(parse_news_show_clk)) {
        parse_news_show_clk(q_ctx);
    }

    if (g_switches_on(parse_async_news_show_clk)) {
        parse_async_news_show_clk(q_ctx);
    }
    return 0;
}

int RedisProcessModule::parse_feed_upload_list(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    RedisProcessQueryCtx* curr_ctx = dynamic_cast<RedisProcessQueryCtx*>(get_self_context(q_ctx));
    ReqProcessQueryCtx* req_ctx =
            dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    CHECK_WARNING_RETURN(req_ctx != NULL && curr_ctx != NULL);
    const std::vector<bsl::string>& metainfo_id_vec = req_ctx->get_metainfo_id_vec();
    std::vector<bsl::string>& no_metainfo_id_vec = curr_ctx->get_no_metainfo_id_vec();
    CDEBUG_LOG("metainfo_id_vec size[%u]", metainfo_id_vec.size());

    CacheRedisClient* p_redis_client = CacheRedisClient::instance();
    CHECK_STAT_FATAL(p_redis_client != NULL, -1, "fail to get redis client instance");
    baidu::rpc::RedisResponse redis_response;
    std::vector<bsl::string> redis_key_list;
    std::vector<bsl::string> metainfo_id_list;
    bsl::string redis_key;
    bsl::string metainfo_id;
    for (size_t i = 0; i < metainfo_id_vec.size(); ++i) {
        size_t pos = metainfo_id_vec[i].find('_');
        if (pos == bsl::string::npos) {
            CWARNING_LOG("bad metainfo_id[%s]", metainfo_id_vec[i].c_str());
            continue;
        }
        metainfo_id = metainfo_id_vec[i].substr(pos + 1);
        redis_key.clear();
        redis_key.appendf("meta_info_%s", metainfo_id.c_str());
        metainfo_id_list.push_back(metainfo_id);
        redis_key_list.push_back(redis_key);
    }
    try {
        if (!p_redis_client->mget(redis_key_list, redis_response)) {
            CWARNING_LOG("redis mget fail");
            return -1;
        }
        CDEBUG_LOG("redis mget metainfo_id_size[%u] reply_size[%u]",
                metainfo_id_list.size(), redis_response.reply_size());
        for (uint32_t i = 0; i < metainfo_id_list.size() && i < redis_key_list.size(); ++i) {
            // redis 返回成功
            if (0 < i) {
                aspreq_data.feed_upload_title.appendf("#");
                aspreq_data.feed_upload_category.appendf("#");
                aspreq_data.feed_upload_category_2.appendf("#");
                aspreq_data.feed_upload_src.appendf("#");
                aspreq_data.feed_upload_author_id.appendf("#");
                aspreq_data.feed_upload_tag.appendf("#");
            }
            if (redis_response.reply_size() <= i || redis_response.reply(i).is_nil()) {
                CDEBUG_LOG("redis has no metainfo_id[%s]", redis_key_list[i].c_str());
                no_metainfo_id_vec.push_back(metainfo_id_list[i]);
                continue;
            }
            const baidu::rpc::RedisReply& reply = redis_response.reply(i);
            if (!reply.is_string()) {
                CDEBUG_LOG("expect reply type string, actual[%d]", reply.type());
                continue;
            }
            // 解析json
            const base::StringPiece& reply_str = reply.data();
            CDEBUG_LOG("fetch metainfo key[%s] metainfo[%s]", redis_key_list[i].c_str(), reply_str.data());
            rapidjson::Document json_dict;
            json_dict.Parse<0>(reply_str.data());
            if (json_dict.HasParseError() || !json_dict.IsObject()) {
                CWARNING_LOG("metainfo json[%s] parse failed", reply_str.data());
                continue;
            }
            if (json_dict.HasMember("title") && json_dict["title"].IsString()) {
                aspreq_data.feed_upload_title.appendf("%s",json_dict["title"].GetString());
            }
            if (json_dict.HasMember("category") && json_dict["category"].IsString()) {
                aspreq_data.feed_upload_category.appendf("%s", json_dict["category"].GetString());
            }
            if (json_dict.HasMember("sub_category") && json_dict["sub_category"].IsString()) {
                aspreq_data.feed_upload_category_2.appendf("%s", json_dict["sub_category"].GetString());
            }
            if (json_dict.HasMember("src") && json_dict["src"].IsString()) {
                aspreq_data.feed_upload_src.appendf("%s", json_dict["src"].GetString());
            }
            if (json_dict.HasMember("author") && json_dict["author"].IsString()) {
                aspreq_data.feed_upload_author_id.appendf("%s", json_dict["author"].GetString());
            }
            if (json_dict.HasMember("tag") && json_dict["tag"].IsString()) {
                aspreq_data.feed_upload_tag.appendf("%s", json_dict["tag"].GetString());
            }
        }
        CDEBUG_LOG("feed_upload_news_id[%s] feed_upload_title[%s] feed_upload_category[%s] feed_upload_category_2[%s] "\
                "feed_upload_src[%s] feed_upload_author_id[%s] feed_upload_tag[%s] feed_upload_clk[%s] "\
                "feed_upload_news_mt[%s] feed_upload_show_ts[%s] feed_upload_clk_ts[%s]", 
                aspreq_data.feed_upload_news_id.c_str(), aspreq_data.feed_upload_title.c_str(),
                aspreq_data.feed_upload_category.c_str(), aspreq_data.feed_upload_category_2.c_str(),
                aspreq_data.feed_upload_src.c_str(), aspreq_data.feed_upload_author_id.c_str(),
                aspreq_data.feed_upload_tag.c_str(), aspreq_data.feed_upload_clk.c_str(),
                aspreq_data.feed_upload_news_mt.c_str(), aspreq_data.feed_upload_show_ts.c_str(),
                aspreq_data.feed_upload_clk_ts.c_str());
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process redias parse_feed_upload_list fail");
        return -1;
    } catch (...) {
        CWARNING_LOG("process redias parse_feed_upload_list fail  for sth except happened");
        return -1;
    }
    return 0;
}

int RedisProcessModule::parse_news_show_clk(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (g_switches_on(flt_wise_news_show_clk) && aspreq_data.src_id[0] == 1093) {
        CDEBUG_LOG("parse_news_show_clk flt src_id[1093]");
        return 0;
    }
    try {
        if (aspreq_data.feed_upload_news_id.empty()) {
            CDEBUG_LOG("feed_upload_list empty");
            return 0;
        }
        char value_buf[FEEDAS_LINE_SIZE] = {'\0'};
        int value_cnt = 0;
        std::vector<std::string> news_id_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_news_id.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_news_id size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_id_vec, value_buf, '#', 1);
        std::vector<std::string> news_cate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_cate_vec, value_buf, '#', 1);
        std::vector<std::string> news_subcate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category_2.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category_2 size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_subcate_vec, value_buf, '#', 1);
        std::vector<std::string> news_clk_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_clk.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_clk_vec, value_buf, '#', 1);
        std::vector<std::string> news_refresh_count_vec;
        if (g_switches_on(flt_async_news_show_clk)) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_refresh_count.c_str());
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("aspreq_data.feed_upload_refresh_count size more than[%d]", FEEDAS_LINE_SIZE);
            }
            string_split(news_refresh_count_vec, value_buf, '#', 1);
        }
        uint32_t last_refresh_count_num = 0;
        char last_refresh_count[NORMAL_BUFFER_LEN] = {'\0'};
        sscanf(aspreq_data.refresh_count, "%u", &last_refresh_count_num);
        last_refresh_count_num -= 1;
        value_cnt = snprintf(last_refresh_count, NORMAL_BUFFER_LEN, "%u", last_refresh_count_num);
        if (value_cnt >= NORMAL_BUFFER_LEN || value_cnt < 0) {
            CWARNING_LOG("refresh_count size more than[%d]", NORMAL_BUFFER_LEN);
        }
        uint32_t news_len = news_clk_vec.size();
        CDEBUG_LOG("news_len news_clk_vec[%u] news_id_vec[%zu] news_cate_vec[%zu] news_subcate_vec[%zu]",
                news_len, news_id_vec.size(), news_cate_vec.size(), news_subcate_vec.size());
        if ((news_len != news_id_vec.size() ||
                    news_len < news_cate_vec.size() || news_cate_vec.size() < news_len - 1 ||
                    news_len < news_subcate_vec.size() || news_subcate_vec.size() < news_len - 1)) {
            CDEBUG_LOG("news_len diff");
            return 0;
        }
        std::map<std::string, uint32_t> news_type_show_map;
        std::map<std::string, uint32_t> news_type_clk_map;
        std::map<std::string, uint32_t> news_cate_show_map;
        std::map<std::string, uint32_t> news_cate_clk_map;
        std::map<std::string, uint32_t> news_subcate_show_map;
        std::map<std::string, uint32_t> news_subcate_clk_map;
        uint32_t news_show_len = 0;
        uint32_t news_clk_len = 0;
        for (size_t i = 0; i < news_len; ++i) {
            if (g_switches_on(flt_async_news_show_clk) && aspreq_data.is_feed_async_ad == 2 
                    && news_refresh_count_vec.size() == news_len && news_refresh_count_vec[i] != last_refresh_count) {
                continue;
            }
            uint32_t news_clk_sign = 0;
            if (news_clk_vec[i] == "1") {
                news_clk_sign = 1;
            } else if (news_clk_vec[i] == "0") {
                news_clk_sign = 0;
            } else {
                continue;
            }
            news_show_len += 1;
            news_clk_len += news_clk_sign;

            size_t pos = news_id_vec[i].find('_');
            if (pos != std::string::npos) {
                std::string news_type = news_id_vec[i].substr(0, pos);
                if (news_type_show_map.find(news_type) != news_type_show_map.end()) {
                    news_type_show_map[news_type] += 1;
                    news_type_clk_map[news_type] += news_clk_sign;
                } else {
                    news_type_show_map[news_type] = 1;
                    news_type_clk_map[news_type] = news_clk_sign;
                }
            }
            if (i < news_cate_vec.size() && !news_cate_vec[i].empty()) {
                if (news_cate_show_map.find(news_cate_vec[i]) != news_cate_show_map.end()) {
                    news_cate_show_map[news_cate_vec[i]] += 1;
                    news_cate_clk_map[news_cate_vec[i]] += news_clk_sign;
                } else {
                    news_cate_show_map[news_cate_vec[i]] = 1;
                    news_cate_clk_map[news_cate_vec[i]] = news_clk_sign;
                }
            }
            if (i < news_subcate_vec.size() && !news_subcate_vec[i].empty()) {
                if (news_subcate_show_map.find(news_subcate_vec[i]) != news_subcate_show_map.end()) {
                    news_subcate_show_map[news_subcate_vec[i]] += 1;
                    news_subcate_clk_map[news_subcate_vec[i]] += news_clk_sign;
                } else {
                    news_subcate_show_map[news_subcate_vec[i]] = 1;
                    news_subcate_clk_map[news_subcate_vec[i]] = news_clk_sign;
                }
            }
        }

        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%u_%u", news_show_len, news_clk_len);
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("news_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        aspreq_data.news_show_clk = value_buf;

        for (std::map<std::string, uint32_t>::iterator iter = news_type_show_map.begin(); iter != news_type_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_type_show_map[iter->first], news_type_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_type_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_type_show_clk.empty()) {
                aspreq_data.news_type_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_type_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_type_clk_map[iter->first] > 0) {
                if (aspreq_data.news_type_clked.empty()) {
                    aspreq_data.news_type_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_type_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_cate_show_map.begin(); iter != news_cate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_cate_show_map[iter->first], news_cate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_cate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_cate_show_clk.empty()) {
                aspreq_data.news_cate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_cate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_cate_clk_map[iter->first] > 0) {
                if (aspreq_data.news_cate_clked.empty()) {
                    aspreq_data.news_cate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_cate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_subcate_show_map.begin(); iter != news_subcate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_subcate_show_map[iter->first], news_subcate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("news_subcate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.news_subcate_show_clk.empty()) {
                aspreq_data.news_subcate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.news_subcate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_news_clked) && news_subcate_clk_map[iter->first] > 0) {
                if (aspreq_data.news_subcate_clked.empty()) {
                    aspreq_data.news_subcate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.news_subcate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }
        CDEBUG_LOG("news_show_clk[%s] news_type_show_clk[%s] news_cate_show_clk[%s] news_subcate_show_clk[%s]", aspreq_data.news_show_clk.c_str(), 
                aspreq_data.news_type_show_clk.c_str(), aspreq_data.news_cate_show_clk.c_str(), aspreq_data.news_subcate_show_clk.c_str());
        CDEBUG_LOG("news_type_clked[%s] news_cate_clked[%s] news_subcate_clked[%s]", aspreq_data.news_type_clked.c_str(), 
                aspreq_data.news_cate_clked.c_str(), aspreq_data.news_subcate_clked.c_str()); 
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process news_show_clk fail.");
        return -1;
    } catch (...) {
        CWARNING_LOG("process news_show_clk fail for sth except happened");
        return -1;
    }
    return 0;
}

int RedisProcessModule::parse_async_news_show_clk(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (aspreq_data.is_feed_async_ad != 2) {
        CDEBUG_LOG("parse_async_news_show_clk flt sync pv");
        return 0;
    }
    try {
        if (aspreq_data.feed_upload_news_id.empty()) {
            CDEBUG_LOG("feed_upload_list empty");
            return 0;
        }
        char value_buf[FEEDAS_LINE_SIZE] = {'\0'};
        int value_cnt = 0;
        std::vector<std::string> news_id_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_news_id.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_news_id size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_id_vec, value_buf, '#', 1); 
        std::vector<std::string> news_cate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_cate_vec, value_buf, '#', 1); 
        std::vector<std::string> news_subcate_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_category_2.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_category_2 size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_subcate_vec, value_buf, '#', 1); 
        std::vector<std::string> news_clk_vec;
        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_clk.c_str());
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("aspreq_data.feed_upload_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        string_split(news_clk_vec, value_buf, '#', 1); 
        std::vector<std::string> news_refresh_count_vec;
        if (g_switches_on(flt_sync_news_show_clk)) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s", aspreq_data.feed_upload_refresh_count.c_str());
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("aspreq_data.feed_upload_refresh_count size more than[%d]", FEEDAS_LINE_SIZE);
            }
            string_split(news_refresh_count_vec, value_buf, '#', 1); 
        }
        uint32_t last_refresh_count_num = 0;
        char last_refresh_count[NORMAL_BUFFER_LEN] = {'\0'};
        sscanf(aspreq_data.refresh_count, "%u", &last_refresh_count_num);
        last_refresh_count_num -= 1;
        value_cnt = snprintf(last_refresh_count, NORMAL_BUFFER_LEN, "%u", last_refresh_count_num);
        if (value_cnt >= NORMAL_BUFFER_LEN || value_cnt < 0) {
            CWARNING_LOG("refresh_count size more than[%d]", NORMAL_BUFFER_LEN);
        }
        uint32_t news_len = news_clk_vec.size();
        CDEBUG_LOG("news_len news_clk_vec[%u] news_id_vec[%zu] news_cate_vec[%zu] news_subcate_vec[%zu]",
                news_len, news_id_vec.size(), news_cate_vec.size(), news_subcate_vec.size());
        if ((news_len != news_id_vec.size() ||
                    news_len < news_cate_vec.size() || news_cate_vec.size() < news_len - 1 ||
                    news_len < news_subcate_vec.size() || news_subcate_vec.size() < news_len - 1)) {
            CDEBUG_LOG("news_len diff");
            return 0;
        }
        std::map<std::string, uint32_t> news_type_show_map;
        std::map<std::string, uint32_t> news_type_clk_map;
        std::map<std::string, uint32_t> news_cate_show_map;
        std::map<std::string, uint32_t> news_cate_clk_map;
        std::map<std::string, uint32_t> news_subcate_show_map;
        std::map<std::string, uint32_t> news_subcate_clk_map;
        uint32_t news_show_len = 0;
        uint32_t news_clk_len = 0;
        for (size_t i = 0; i < news_len; ++i) {
            if (g_switches_on(flt_sync_news_show_clk) && news_refresh_count_vec.size() == news_len 
                    && news_refresh_count_vec[i] == last_refresh_count) {
                continue;
            }
            uint32_t news_clk_sign = 0;
            if (news_clk_vec[i] == "1") {
                news_clk_sign = 1;
            } else if (news_clk_vec[i] == "0") {
                news_clk_sign = 0;
            } else {
                continue;
            }
            news_show_len += 1;
            news_clk_len += news_clk_sign;

            size_t pos = news_id_vec[i].find('_');
            if (pos != std::string::npos) {
                std::string news_type = news_id_vec[i].substr(0, pos);
                if (news_type_show_map.find(news_type) != news_type_show_map.end()) {
                    news_type_show_map[news_type] += 1;
                    news_type_clk_map[news_type] += news_clk_sign;
                } else {
                    news_type_show_map[news_type] = 1;
                    news_type_clk_map[news_type] = news_clk_sign;
                }
            }
            if (i < news_cate_vec.size() && !news_cate_vec[i].empty()) {
                if (news_cate_show_map.find(news_cate_vec[i]) != news_cate_show_map.end()) {
                    news_cate_show_map[news_cate_vec[i]] += 1;
                    news_cate_clk_map[news_cate_vec[i]] += news_clk_sign;
                } else {
                    news_cate_show_map[news_cate_vec[i]] = 1;
                    news_cate_clk_map[news_cate_vec[i]] = news_clk_sign;
                }
            }
            if (i < news_subcate_vec.size() && !news_subcate_vec[i].empty()) {
                if (news_subcate_show_map.find(news_subcate_vec[i]) != news_subcate_show_map.end()) {
                    news_subcate_show_map[news_subcate_vec[i]] += 1;
                    news_subcate_clk_map[news_subcate_vec[i]] += news_clk_sign;
                } else {
                    news_subcate_show_map[news_subcate_vec[i]] = 1;
                    news_subcate_clk_map[news_subcate_vec[i]] = news_clk_sign;
                }
            }
        }

        value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%u_%u", news_show_len, news_clk_len);
        if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
            CWARNING_LOG("async_news_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
        }
        aspreq_data.async_news_show_clk = value_buf;

        for (std::map<std::string, uint32_t>::iterator iter = news_type_show_map.begin(); iter != news_type_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_type_show_map[iter->first], news_type_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("async_news_type_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.async_news_type_show_clk.empty()) {
                aspreq_data.async_news_type_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.async_news_type_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_async_news_clked) && news_type_clk_map[iter->first] > 0) {
                if (aspreq_data.async_news_type_clked.empty()) {
                    aspreq_data.async_news_type_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.async_news_type_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_cate_show_map.begin(); iter != news_cate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_cate_show_map[iter->first], news_cate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("async_news_cate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.async_news_cate_show_clk.empty()) {
                aspreq_data.async_news_cate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.async_news_cate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_async_news_clked) && news_cate_clk_map[iter->first] > 0) {
                if (aspreq_data.async_news_cate_clked.empty()) {
                    aspreq_data.async_news_cate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.async_news_cate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }

        for (std::map<std::string, uint32_t>::iterator iter = news_subcate_show_map.begin(); iter != news_subcate_show_map.end(); ++iter) {
            value_cnt = snprintf(value_buf, FEEDAS_LINE_SIZE, "%s_%u_%u", iter->first.c_str(), news_subcate_show_map[iter->first], news_subcate_clk_map[iter->first]);
            if (value_cnt >= FEEDAS_LINE_SIZE || value_cnt < 0) {
                CWARNING_LOG("async_news_subcate_show_clk size more than[%d]", FEEDAS_LINE_SIZE);
            }
            if (aspreq_data.async_news_subcate_show_clk.empty()) {
                aspreq_data.async_news_subcate_show_clk.appendf("%s", value_buf);
            } else {
                aspreq_data.async_news_subcate_show_clk.appendf("#%s", value_buf);
            }
            if (g_switches_on(parse_async_news_clked) && news_subcate_clk_map[iter->first] > 0) {
                if (aspreq_data.async_news_subcate_clked.empty()) {
                    aspreq_data.async_news_subcate_clked.appendf("%s", iter->first.c_str());
                } else {
                    aspreq_data.async_news_subcate_clked.appendf("#%s", iter->first.c_str());
                }
            }
        }
        CDEBUG_LOG("async_news_show_clk[%s] async_news_type_show_clk[%s] async_news_cate_show_clk[%s] async_news_subcate_show_clk[%s]", 
                aspreq_data.async_news_show_clk.c_str(), aspreq_data.async_news_type_show_clk.c_str(), 
                aspreq_data.async_news_cate_show_clk.c_str(), aspreq_data.async_news_subcate_show_clk.c_str());
        CDEBUG_LOG("async_news_type_clked[%s] async_news_cate_clked[%s] async_news_subcate_clked[%s]", aspreq_data.async_news_type_clked.c_str(), 
                aspreq_data.async_news_cate_clked.c_str(), aspreq_data.async_news_subcate_clked.c_str());
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process async_news_show_clk fail.");
        return -1;
    } catch (...) {
        CWARNING_LOG("process async_news_show_clk fail for sth except happened");
        return -1;
    }
    return 0;
}

}
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
