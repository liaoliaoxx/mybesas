/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
#include "litesearch_redis_process_module.h"
#include "litesearch_redis_adv_info.pb.h"
#include "litesearch_nores_redis_adv_info.pb.h"
#include <xbuiltin/DictV2.h>
#include "feedproxy_interface.pb.h"
#include "feedas_gflags.h"
#include "feedas_fengsui.h"
#include "common_data_struct.h"
#include "feedas_process_data.h"
#include "cache_redis_client_manager.h"
/**
 * @file litesearch_redis_process_module.cpp
 * @author work(com@baidu.com)
 * @date 2019/11/30 09:05:36
 * @brief 
 *  
 **/
namespace feed {
namespace feedas {
MODULE_REGISTER(LiteSearchRedisProcessModule);
int LiteSearchRedisProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int LiteSearchRedisProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int LiteSearchRedisProcessQueryCtx::init_context() {
    clear();
    return 0;
}

int LiteSearchRedisProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int LiteSearchRedisProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    _is_request_redis_status = 0;
    _res_advs_num = 0;
    _proxy_res_advs_num = 0;
    _tu_group.clear();
    _is_bes_nores = false;
    _idea_map.clear();
    _is_multi_level = false;
    _level_res_num.clear();
    _req_suuc = false;
    return 0;
}

void LiteSearchRedisProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf(
            "ls_redis=%u|%u|%u|%u|%s ",
            _is_request_redis_status,
            _res_advs_num,
            _proxy_res_advs_num,
            td.adv_cache_type,
            _tu_group.c_str());
    if (g_switches_on(bes_feedas_log_update_cache)) {
        notice_log.appendf("ch_tp=%u ", td._ls_cache_info.cache_type);
    }
    if (td.hit_tu_level) {
        notice_log.appendf("lres=");
        for (auto i = 0; i < _level_res_num.size(); i++) {
            if (i != _level_res_num.size() - 1) {
                notice_log.appendf("%u|", _level_res_num[i]);
                continue;
            }
            notice_log.appendf("%u", _level_res_num[i]);
        }
        notice_log.appendf(" ");
    }
    if (g_switches_on(req_redis_success)) {
        notice_log.appendf("ls_req=%u ", _req_suuc);
    }

    return;
}
char TU_MAPPING_DICT[] = "tu_mapping_dict";
bool LiteSearchRedisProcessModule::generate_redis_key(ThreadData &td) {
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t priority = PD()->redis_conf->key_priority(); 
    char tu[MAX_CHARGELOG_FIELD_LEN] = {0};
    snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s", td.aspreq_data.chargelog[0].tu);
    if (g_switches_on(cache_tu_assemble)) {
        TuMapping res;
        td._ls_cache_info.bes_mapping_tu = td.aspreq_data.chargelog[0].tu;
        string& tu_tmp = td._ls_cache_info.bes_mapping_tu;
        if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_DICT>(tu_tmp.c_str(), &res)) { 
            CDEBUG_LOG("cache tu[%s] assemble to[%s]", tu_tmp.c_str(), res.mapping_tu().c_str()); 
            tu_tmp = res.mapping_tu();
            snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s", tu_tmp.c_str());
        }
    }

    if (g_switches_on(enable_cache_feed)) {
        const char* device_id_cache = td.aspreq_data.device_id;
        if ((td.aspreq_data.device_id[0] == '\0' && g_switches_on(supply_device_id))
                || (g_switches_on(check_device_id) && td.invalid_deviceid)) {
            device_id_cache = td.device_id_cache;
        }

        if (device_id_cache[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", device_id_cache, tu);
            CDEBUG_LOG("redis key device_id[%s] tu[%s]", device_id_cache, tu);
            return true;
        } else {
            CDEBUG_LOG("lack of device_id");
            return false;
        } 
    }  
    
    if (priority == DEVICEID_CUID_BAIDUID) {
        if (aspreq_data.device_id[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.device_id, tu);
            CDEBUG_LOG("redis key device_id[%s] tu[%s]", aspreq_data.device_id, tu);
            return true;
        } else if (aspreq_data.mob_cuid[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.mob_cuid, tu);
            CDEBUG_LOG("redis key mob_cuid[%s] tu[%s]", aspreq_data.mob_cuid, tu);
            return true;
        } else if (aspreq_data.baidu_id[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.baidu_id, tu);
            CDEBUG_LOG("redis key baidu_id[%s] tu[%s]", aspreq_data.baidu_id, tu); 
            return true;
        } else {
            CDEBUG_LOG("aspreq_data lack of key");
            return false;
        }
    } else if (priority == CUID_BAIDUID_DEVICEID) {
        if (aspreq_data.mob_cuid[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.mob_cuid, tu);
            CDEBUG_LOG("redis key mob_cuid[%s] tu[%s]", aspreq_data.mob_cuid, tu);
            return true;
        } else if (aspreq_data.baidu_id[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.baidu_id, tu);
            CDEBUG_LOG("redis key baidu_id[%s] tu[%s]", aspreq_data.baidu_id, tu);
            return true;
        } else if (aspreq_data.device_id[0] != '\0') {
            td._ls_cache_info.redis_key.appendf("%s_%s", aspreq_data.device_id, tu);
            CDEBUG_LOG("redis key device_id[%s] tu[%s]", aspreq_data.device_id, tu);
            return true;
        } else {
            CDEBUG_LOG("aspreq_data lack of key");
            return false;
        } 
    }

    CWARNING_LOG("redis lack of key priority");
    return false;
}

char TU_MAPPING_LEVEL_DICT[] = "tu_mapping_level_dict";
bool LiteSearchRedisProcessModule::generate_mget_redis_key(ThreadData &td) {
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t priority = PD()->redis_conf->key_priority();

    TuMappingLevel res;
    td._ls_cache_info.bes_mapping_tu = td.aspreq_data.chargelog[0].tu;
    string& tu_tmp = td._ls_cache_info.bes_mapping_tu;
    uint32_t tu_level = 0;
    string next_tu;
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

    if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_LEVEL_DICT>(tu_tmp.c_str(), &res)) { 
        CDEBUG_LOG("cache tu[%s] assemble to[%s], level is[%d]",
                tu_tmp.c_str(), res.mapping_tu().c_str(), res.level()); 
        tu_tmp = res.mapping_tu();
        tu_level = res.level();
        next_tu = res.next_tu();
        td.hit_tu_level = true;
    } else {
        char tu[MAX_CHARGELOG_FIELD_LEN] = {0};
        snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s", td.aspreq_data.chargelog[0].tu);
        td._ls_cache_info.redis_key.appendf("%s_%s", device_id_cache, tu);
        CDEBUG_LOG("redis key device_id[%s] tu[%s]", device_id_cache, tu);
        return true;
    }
    if (tu_level <= 0) {
        CWARNING_LOG("error tu_level[%d]",tu_level);
        return false;
    }

    auto& key_list = td._ls_cache_info.redis_keys;
    key_list.clear();
    key_list.resize(tu_level);
    for (int i = 1; i <= tu_level; ++i) {
        auto& key = key_list[i - 1];
        char tu[MAX_CHARGELOG_FIELD_LEN] = {0};
        snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s_%d", tu_tmp.c_str(), i);

        CDEBUG_LOG("redis key device_id[%s] tu[%s]", device_id_cache, tu);
        key.appendf("%s_%s", device_id_cache, tu);
    }
    if (key_list[tu_level - 1].size() != 0) {
        td._ls_cache_info.redis_key.append(key_list[tu_level - 1]);
    } else {
        CDEBUG_LOG("error redis key of this level");
        return false;
    }
    
    std::vector<std::string> tu_list;
    tu_list.emplace_back(td.aspreq_data.chargelog[0].tu);
    parse_string_into_string_vector(next_tu, tu_list);
    auto& tu_cpm_list = td._ls_cache_info.tu_cpm_list;
    const feed::feedas::new_dict::z::BesTuToMinCpmDict::V* bes_tu_to_min_cpm_dict_ptr = NULL;
    for (size_t i = 0; i < tu_list.size(); ++i) {
        uint32_t level = 0;
        if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_LEVEL_DICT>(tu_list[i].c_str(), &res)) { 
            CDEBUG_LOG("cache tu[%s] assemble to[%s], level is[%d]",
                    tu_list[i].c_str(), res.mapping_tu().c_str(), res.level()); 
            level = res.level();
        } else {
            CDEBUG_LOG("cache info loss for tu[%s]", tu_list[i].c_str()); 
            continue;
        }
        bsl::string tu_level;
        tu_level.appendf("%s_%d", res.mapping_tu().c_str(), level);
        if ((bes_tu_to_min_cpm_dict_ptr = BesTuToMinCpmDict::seek(tu_list[i].c_str())) != NULL) {
            tu_cpm_list.emplace_back(std::make_pair(tu_level, bes_tu_to_min_cpm_dict_ptr->min_cpm()));
            CDEBUG_LOG("bes_tu_to_min_cpm_dict->min_cpm[%lu]", aspreq_data.min_cpm);
        } else {
            tu_cpm_list.emplace_back(std::make_pair(tu_level, 0));
            CDEBUG_LOG("bes_tu_to_min_cpm_dict loss min cpm info for tu[%s]", tu_list[i].c_str());
        }
    }

    return true;
}

#define INSERT_FORCE_ATTRIBUTION_KEY_TO_SET(device_id) \
    do { \
        if (strlen(device_id) > 0) { \
            bsl::string tmp; \
            tmp.appendf("BES_MTJ_BRAND_NEW_%s", device_id); \
            force_attribution_redis_keys.insert(tmp); \
            CDEBUG_LOG("force attribution redis key [%s]", tmp.c_str()); \
        } \
    } while(0)

bool LiteSearchRedisProcessModule::force_attribution_redis_async_call(ThreadData &td) {

    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::set<bsl::string> &force_attribution_redis_keys = td._ls_cache_info.force_attribution_redis_keys;

    if (g_switches_on(enable_force_attribution_update)) {
        if (aspreq_data.bes_device_id_info.has_cuid() && aspreq_data.bes_device_id_info.cuid().has_id()) {
            INSERT_FORCE_ATTRIBUTION_KEY_TO_SET(aspreq_data.bes_device_id_info.cuid().id().c_str());
        }

        if (aspreq_data.bes_device_id_info.has_oaid() && aspreq_data.bes_device_id_info.oaid().has_id()) {
            INSERT_FORCE_ATTRIBUTION_KEY_TO_SET(aspreq_data.bes_device_id_info.oaid().id().c_str());
        }
        
        if (aspreq_data.bes_device_id_info.has_imei() && aspreq_data.bes_device_id_info.imei().has_id()) {
            INSERT_FORCE_ATTRIBUTION_KEY_TO_SET(aspreq_data.bes_device_id_info.imei().id().c_str());
        }
        
        if (aspreq_data.bes_device_id_info.has_idfa() && aspreq_data.bes_device_id_info.idfa().has_id()) {
            INSERT_FORCE_ATTRIBUTION_KEY_TO_SET(aspreq_data.bes_device_id_info.idfa().id().c_str());
        }
        
    } else {
        if (aspreq_data.mob_ecrypted_cuid[0] != '\0') {
            bsl::string get_brand_key;
            get_brand_key.appendf("BES_MTJ_BRAND_%s", aspreq_data.mob_ecrypted_cuid);

            force_attribution_redis_keys.insert(get_brand_key);
        }
    }

    CDEBUG_LOG("enable_force_attribution_update redis key size[%lu]", force_attribution_redis_keys.size());
    if (force_attribution_redis_keys.size() > 0) {
        
        CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
        CHECK_STAT(cache_redis_client_manager != NULL, false, "cache_redis_client_manager is null");

        NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(FORCE_ATTRIBUTION_REDIS_CLIENT);
        CHECK_STAT_FATAL(p_redis_client != NULL, false, "fail to get redis client instance");
        if (g_switches_on(enable_force_attribution_update)) {
            if (p_redis_client->async_mget_force_attribution_redis_new(force_attribution_redis_keys,
                                                                   &td._ls_cache_info.force_attribution_redis_request,
                                                                   &td._ls_cache_info.force_attribution_redis_response,
                                                                   &td._ls_cache_info.force_attribution_redis_controller,
                                                                   &td._ls_cache_info.force_attribution_brand_set,
                                                                   &td._ls_cache_info.force_attribution_value_string,
                                                                   &td._ls_cache_info.force_attribution_redis_recv))
            {
                td._ls_cache_info.force_attribution_redis_send = true;
            }
        } else {
            if (p_redis_client->async_mget_force_attribution_redis(force_attribution_redis_keys,
                                                                   &td._ls_cache_info.force_attribution_redis_request,
                                                                   &td._ls_cache_info.force_attribution_redis_response,
                                                                   &td._ls_cache_info.force_attribution_redis_controller,
                                                                   &td._ls_cache_info.force_attribution_brand,
                                                                   &td._ls_cache_info.force_attribution_redis_recv))
            {
                td._ls_cache_info.force_attribution_redis_send = true;
            }
        }
        
    }

    return true;
} 
#undef INSERT_FORCE_ATTRIBUTION_KEY_TO_SET

char TU_MAPPING_LEVEL_NEW_DICT[] = "tu_mapping_level_new_dict";
bool LiteSearchRedisProcessModule::generate_mget_redis_key_new(ThreadData &td) {
    aspreq_data_t& aspreq_data = td.aspreq_data;

    TuMappingLevelNew res;
    td._ls_cache_info.bes_mapping_tu = td.aspreq_data.chargelog[0].tu;
    string& tu_tmp = td._ls_cache_info.bes_mapping_tu;
    string group_tu;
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

    if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_LEVEL_NEW_DICT>(tu_tmp.c_str(), &res)) { 
        CDEBUG_LOG("cache tu[%s] all tu in same group[%s]",
                tu_tmp.c_str(), res.group_tu().c_str()); 
        group_tu = res.group_tu();
        td.hit_tu_level = true;
    } else {
        char tu[MAX_CHARGELOG_FIELD_LEN] = {0};
        snprintf(tu, MAX_CHARGELOG_FIELD_LEN, "%s", td.aspreq_data.chargelog[0].tu);
        td._ls_cache_info.redis_key.appendf("%s_%s", device_id_cache, tu);
        CDEBUG_LOG("redis key device_id[%s] tu[%s]", device_id_cache, tu);
        if (g_switches_on(enable_besctrq_cache_stat)) {
            td._ls_cache_info.besctrq_cache_stat_key.appendf("%s_%s_besctrq_cache_stat", device_id_cache, tu);
            CDEBUG_LOG("besctrq_cache_stat_key not hit_tu_level value[%s]", td._ls_cache_info.besctrq_cache_stat_key.c_str());
        }        
        return true;
    }
    if (group_tu.size() == 0) {
        CWARNING_LOG("empty tu in %s group", tu_tmp.c_str());
        return false;
    }

    auto& key_list = td._ls_cache_info.redis_keys;
    std::vector<std::string> tu_list;
    parse_string_into_string_vector(group_tu, tu_list);
    key_list.clear();
    key_list.resize(tu_list.size());
    uint32_t exp_id = PD()->global_params_conf->tu_mapping_dict_exp();
    for (size_t i = 0; i < tu_list.size(); ++i) {
        auto& key = key_list[i];
        CDEBUG_LOG("read redis key device_id[%s] tu[%s_%s]", device_id_cache, tu_list[i].c_str(), tu_tmp.c_str());
        key.appendf("%s_%s_%s", device_id_cache, tu_list[i].c_str(), tu_tmp.c_str());
        if (exp_id != 0) {
            key.appendf("_%u", exp_id);
        }
    }

    if (g_switches_on(enable_besctrq_cache_stat)) {
        td._ls_cache_info.besctrq_cache_stat_key.appendf("%s", device_id_cache);
        for (size_t i = 0; i < tu_list.size(); ++i) {
           td._ls_cache_info.besctrq_cache_stat_key.appendf("_%s", tu_list[i].c_str()); 
        }
        td._ls_cache_info.besctrq_cache_stat_key.appendf("_besctrq_cache_stat");
        CDEBUG_LOG("besctrq_cache_stat_key hit_tu_level value[%s] ", td._ls_cache_info.besctrq_cache_stat_key.c_str());
    }
    return true;
}

uint32_t LiteSearchRedisProcessModule::get_redis_ttl_by_src(im::remix::QueryContext *q_ctx) {
    uint32_t key_ttl = PD()->redis_conf->bes_cache_key_ttl();
    if (q_ctx == NULL) {
        return key_ttl;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    auto redis_src_info = PD()->redis_conf->get_redis_src_infos_by_key(src_id);
    if (redis_src_info == NULL) {
        return key_ttl;
    }
    
    if (!g_switches_on(enable_tu_appsid_ttl)) {
        key_ttl = redis_src_info->key_ttl();
        return key_ttl;
    }
    
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        
    if (redis_src_info->has_appsid_cache_ttl_black_list() && redis_src_info->appsid_cache_ttl_black_list()[0] != '\0'
            && is_string_in_config(redis_src_info->appsid_cache_ttl_black_list(), app_sid)) {
        CDEBUG_LOG("hit appsid_cache_ttl_black_list, not set"); 
        return key_ttl; 
    }
    
    if (redis_src_info->has_appsid_cache_ttl_white_list() && redis_src_info->appsid_cache_ttl_white_list()[0] != '\0'
            && !is_string_in_config(redis_src_info->appsid_cache_ttl_white_list(), app_sid)) {
        CDEBUG_LOG("not hit appsid_cache_ttl_white_list, not set"); 
        return key_ttl;
    }
    
    if (redis_src_info->has_tu_cache_ttl_black_list() && redis_src_info->tu_cache_ttl_black_list()[0] != '\0'
            && is_string_in_config(redis_src_info->tu_cache_ttl_black_list(), tu)) {
        CDEBUG_LOG("hit tu_cache_ttl_black_list, not set");
        return key_ttl;
    }
    
    if (redis_src_info->has_tu_cache_ttl_white_list() && redis_src_info->tu_cache_ttl_white_list()[0] != '\0'
            && !is_string_in_config(redis_src_info->tu_cache_ttl_white_list(), tu)) {
        CDEBUG_LOG("not hit tu_cache_ttl_white_list, not set");
        return key_ttl;
    }
    
    CDEBUG_LOG("set key_ttl as %d", key_ttl);
    key_ttl = redis_src_info->key_ttl();
         
    return key_ttl;
}

void LiteSearchRedisProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::REDIS_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

im::remix::remix_ret_t LiteSearchRedisProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::litesearch_redis_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for litesearch_redis_process");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteSearchRedisProcessModule::handle_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    MriLatencyTracer mri_tracer(&LITE_SEARCH);
    
    curr_ctx->_is_request_redis_status = 1;
    if (td._ls_cache_info.cache_priority == 0){
        return im::remix::REMIX_ERROR;
    }
    
    if (g_switches_on(pre_generate_redis_key) && g_switches_on(add_bes_cache)
            && td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
        if (g_switches_on(cache_tu_assemble) && g_switches_on(enable_bes_mget_redis_new)) {
            if (generate_mget_redis_key_new(td)) {
                CDEBUG_LOG("generate mget redis key new success"); 
            } else {
                CDEBUG_LOG("redis key is empty, skip redis process");
                return im::remix::REMIX_ERROR; 
            }
        } else if (g_switches_on(cache_tu_assemble) && g_switches_on(enable_bes_mget_redis)) {
            if (generate_mget_redis_key(td)) {
                CDEBUG_LOG("generate mget redis key success"); 
            } else {
                CDEBUG_LOG("redis key is empty, skip redis process");
                return im::remix::REMIX_ERROR; 
            }
        } else {
            if (generate_redis_key(td)) {
                CDEBUG_LOG("generate redis key success"); 
            } else {
                CDEBUG_LOG("redis key is empty, skip redis process");
                return im::remix::REMIX_ERROR; 
            }
        }
    } 
    
    if (td.aspreq_data.device_id[0] == '\0' && !g_switches_on(pre_generate_redis_key)) {
        CWARNING_LOG("device_id empty, skip redis process");
        return im::remix::REMIX_ERROR;
    }

    try {
        bsl::string redis_key;
        std::vector<bsl::string>& redis_keys = td._ls_cache_info.redis_keys;
        baidu::rpc::RedisResponse redis_response;        
 
        if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
            if (g_switches_on(pre_generate_redis_key)) {
                redis_key.append(td._ls_cache_info.redis_key);
            } else if (g_switches_on(cache_tu_assemble)) {
                td._ls_cache_info.bes_mapping_tu = td.aspreq_data.chargelog[0].tu;
                string& tu = td._ls_cache_info.bes_mapping_tu;
                CDEBUG_LOG("original tu[%s]", tu.c_str());
                TuMapping res;
                if (xbuiltin::RESULT_FOUND == MDict::seek<TU_MAPPING_DICT>(tu.c_str(), &res)) { 
                    CDEBUG_LOG("cache tu[%s] assemble to[%s]", tu.c_str(), res.mapping_tu().c_str()); 
                    tu = res.mapping_tu();
                }
                redis_key.appendf("%s_%s", td.aspreq_data.device_id, tu.c_str());
            } else {
                redis_key.appendf("%s_%s", td.aspreq_data.device_id, td.aspreq_data.chargelog[0].tu);
            }
            
            CDEBUG_LOG("bes cache format redis_key[%s]", redis_key.c_str());
        } else {
            curr_ctx->_tu_group = td._ls_cache_info.tu_group.c_str();
            if (td._ls_cache_info.prefix.size() == 0 || td._ls_cache_info.tu_group.size() == 0) {
                CWARNING_LOG("prefix or tu_group is null");
                return im::remix::REMIX_ERROR;
            }
            redis_key.appendf("%s_%s_%s", td._ls_cache_info.prefix.c_str(), 
                td.aspreq_data.device_id, td._ls_cache_info.tu_group.c_str());
        }
        if (FLAGS_qa_redis_key_seperate) {
            const std::string& qa_redis_key_suffix = PD()->global_params_conf->qa_redis_key_suffix();
            if (!redis_key.empty()) {
                redis_key.appendf("_%s", qa_redis_key_suffix.c_str());
            }
            CDEBUG_LOG("qa_redis_key_suffix change key [%s]", redis_key.c_str());
            for (auto& key: redis_keys) {
                if (!key.empty()) {
                    key.appendf("_%s", qa_redis_key_suffix.c_str());
                }
                CDEBUG_LOG("qa_redis_key_suffix change multi key [%s]", key.c_str());
            }
        }
        CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
        if (cache_redis_client_manager == NULL) {
            CWARNING_LOG("cache_redis_client_manager is null");
            return im::remix::REMIX_ERROR;
        }
        if (!g_switches_on(enable_cache_from_afd)) {
            NewCacheRedisClient* p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
            CHECK_STAT_FATAL(p_redis_client != NULL,
                    im::remix::REMIX_ERROR, "fail to get redis client instance");

            if (td.hit_tu_level) {
                if (!p_redis_client->mget(redis_keys, redis_response) ||
                        redis_response.reply_size() == 0) {
                    CDEBUG_LOG("mget redis by key[%s] fail", redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }

                curr_ctx->_is_multi_level = true;
            } else {
                if (!p_redis_client->get(redis_key, redis_response) ||
                        redis_response.reply_size() == 0) {
                    CDEBUG_LOG("get redis by key[%s] fail", redis_key.c_str());
                    return im::remix::REMIX_GO_ON;
                }
            }
            curr_ctx->_req_suuc = true;
            CDEBUG_LOG("send get redis request by key[%s] success", redis_key.c_str());
        } else {
            CDEBUG_LOG("get cache res from afd-bes, don't req redis");
        }

        if (g_switches_on(enable_cache_from_afd)) {
            curr_ctx->_is_multi_level = td.aspreq_data.bes_stra.cache_package.multi_tu;
            if (parse_adv_response_package(q_ctx) != 0){
                CWARNING_LOG("parse_adv_response_package failed");
                return im::remix::REMIX_GO_ON;
            }

        } else if (curr_ctx->_is_multi_level) {
            if (parse_multi_level_adv_response(q_ctx, redis_keys, &redis_response) != 0){
                CWARNING_LOG("parse_multi_level_adv_response failed");
                return im::remix::REMIX_GO_ON;
            }
        } else {
            if (parse_adv_response(q_ctx, redis_key, &redis_response) != 0){
                CWARNING_LOG("parse_adv_response failed");
                return im::remix::REMIX_GO_ON;
            }
        }
       
        if (g_switches_on(enable_besctrq_cache_stat) && !(g_switches_on(fix_besctrq_cache_stat) && td.get_empty_cache)) {
            CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
            if (cache_redis_client_manager == NULL) {
                CWARNING_LOG("for besctrq_cache_stat, cache_redis_client_manager is null");
                td.besctrq_cache_stat = -1;
            } else {
                NewCacheRedisClient* p_redis_client = NULL;
                p_redis_client = cache_redis_client_manager->get_redis_client(BES_REDIS_CLIENT);
                if (p_redis_client == NULL) {
                    CWARNING_LOG("for besctrq_cache_stat, p_redis_client is null");
                    td.besctrq_cache_stat = -1;
                } else {
                    if (FLAGS_qa_redis_key_seperate && !td._ls_cache_info.besctrq_cache_stat_key.empty()) {
                        const std::string& qa_redis_key_suffix = PD()->global_params_conf->qa_redis_key_suffix();
                        td._ls_cache_info.besctrq_cache_stat_key.appendf("_%s", qa_redis_key_suffix.c_str());
                        CDEBUG_LOG("qa_redis_key_suffix change key [%s]", 
                                td._ls_cache_info.besctrq_cache_stat_key.c_str());
                    }
                    uint32 key_ttl = get_redis_ttl_by_src(q_ctx);
                    if (!p_redis_client->async_incr_and_expire_send(td._ls_cache_info.besctrq_cache_stat_key, 
                            td._ls_cache_info.besctrq_cache_stat_request, td._ls_cache_info.besctrq_cache_stat_response,
                            td._ls_cache_info.besctrq_cache_stat_controller, key_ttl)) {
                        CWARNING_LOG("besctrq_cache_stat incr redis by key[%s] failed", td._ls_cache_info.besctrq_cache_stat_key.c_str());
                        td.besctrq_cache_stat = -1;
                    } else {
                        td._ls_cache_info.besctrq_cache_stat_send = true;
                    }
                }
            }
        }
        post_process(q_ctx);

    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    // for mri source_type
    td.is_request_redis_status = curr_ctx->_is_request_redis_status;
    return im::remix::REMIX_GO_ON;
}

void LiteSearchRedisProcessModule::post_process(im::remix::QueryContext *q_ctx){
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    if (curr_ctx == NULL) {
        return;
    }
    ThreadData& td = TD(q_ctx);

    curr_ctx->_is_request_redis_status = 2;
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (g_switches_on(add_bes_cache)) {
        if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
            td._ls_cache_info.cache_type = BES_CACHE_TYPE;
        } else if (td._ls_cache_info.cache_priority == SECOND_PRIORITY || td._ls_cache_info.cache_priority == THIRD_PRIORITY) {
            td._ls_cache_info.cache_type = FIRST_CACHE_TYPE;
        }
    } else {
        td._ls_cache_info.cache_type = FIRST_CACHE_TYPE;
    }
    uint32_t cache_type_stra_desc_size = PD()->cache_type_strategy_conf->cache_type_stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < cache_type_stra_desc_size; stra_index++) {
        const StrategyItem& cache_type_stra = PD()->cache_type_strategy_conf->cache_type_stra_desc(stra_index);
        if (cache_type_stra.cache_type() == td._ls_cache_info.cache_type) {
            // session cache情况, 跳过的module需要综合考虑cache的产品线
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                if (td._ls_cache_info.cache_type == BES_CACHE_TYPE) {
                    if (cache_type_stra.cache_product() != td._ls_cache_info.cache_product) {
                        continue;
                    }
                }
            }
            if (cache_type_stra.has_ignore_feedas_module()){
                aspreq_data.bes_stra.ignore_feedas_module |= cache_type_stra.ignore_feedas_module();
            }
            if (cache_type_stra.has_ignore_proxy_module()){
                aspreq_data.bes_stra.ignore_proxy_module |= cache_type_stra.ignore_proxy_module();
            }
            if (cache_type_stra.has_ignore_downstream()){
                aspreq_data.bes_stra.ignore_downstream |= cache_type_stra.ignore_downstream();
            }
            break;
        }
    }

    do {
        if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
            if (!bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
                break;
            }
        }
        aspreq_data.bes_stra.ignore_proxy_module &= (~feed::feedproxy::IGNORE_MODULE_FEEDADPLUS);
    } while (false);

    if (g_switches_on(elastic_with_cache_flow) && td.elastic_manager.elastic_id()) {
        td.elastic_manager.set_cache_flow_ignore_downstream(
                td._ls_cache_info.cache_type, td._ls_cache_info.cache_product);
    }
    if (g_switches_on(rta_nores_skip_process)) {
        if (td._ls_cache_info.cache_type != 0 && td._ls_cache_info._rta_advs_from_redis.empty()) {
            aspreq_data.bes_stra.ignore_feedas_module |= TU_IGNORE_RTA;
            CDEBUG_LOG("LiteSearch cache type[%u] rta adv is empty, skip rta module", td._ls_cache_info.cache_type);
        }
    }
}

char EMPTY_CACHE_TU_BLACKLIST[] = "empty_cache_tu_black_list";
int LiteSearchRedisProcessModule::parse_adv_response(im::remix::QueryContext* q_ctx,
        const bsl::string& redis_key, baidu::rpc::RedisResponse* redis_response){
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or redis_response is NULL");
        return -1;
    }
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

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

    const base::StringPiece& reply_str = first_reply.data();
    LiteSearchRedisCache redis_advs;
    if (!redis_advs.ParseFromArray(reply_str.data(), reply_str.size())) {
        CWARNING_LOG("fail to parse redis result");
        return -1;
    }
    CDEBUG_LOG("parse redis result success, redis_key[%s] ret[%s]",
            redis_key.c_str(), redis_advs.ShortDebugString().c_str());
    if (redis_advs.cache_adv_list_size() == 0) {
        CWARNING_LOG("get adv_size=0 from redis");
        td.get_empty_cache = true;
        if (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0) {
            return -1;
        } else if (g_switches_on(use_empty_cache_tu_blacklist)) {
            if (EmptyCacheTuBlacklist::seek(td.aspreq_data.chargelog[0].tu) != NULL) {
                td.tu_in_empty_blacklist = true;
                CDEBUG_LOG("tu[%s] in enpty_cache_tu_blacklist", td.aspreq_data.chargelog[0].tu);
                return -1;
            }
        }
    }
    curr_ctx->_res_advs_num = redis_advs.cache_adv_list_size();
    td.adv_cache_type = redis_advs.cache_type();
    CDEBUG_LOG("adv_cache_type is [%u]", redis_advs.cache_type());

    bool is_bes_ceplayq_req = false;
    if (g_switches_on(bes_ceplayq_to_cache)
            && is_src_in_config(PD()->global_params_conf->eplay_convq_srcids(), td.aspreq_data.src_id[0])) {
        is_bes_ceplayq_req = true;
    }

    std::vector<HighQualityAdvItem> &advs_from_redis = td._ls_cache_info._advs_from_redis;
    std::vector<HighQualityAdvItem> &rta_advs_from_redis = td._ls_cache_info._rta_advs_from_redis;
    advs_from_redis.clear();
    rta_advs_from_redis.clear();
    uint32_t add_cache_place = 0;
    for (size_t adv_index = 0; adv_index < redis_advs.cache_adv_list_size(); ++adv_index) {
        const CacheAdvItem& advItem = redis_advs.cache_adv_list(adv_index);
        add_cache_place = 0;
        if (g_switches_on(rta_session_cache)) {
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                CDEBUG_LOG("parse redis, adv[%lu] ad_type[%u]", advItem.ideaid(), advItem.ad_type());
                if (advItem.ad_type() == AD_TYPE_DEFAULT && 
                        bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
                    advs_from_redis.emplace_back(
                            advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                            advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                            advItem.unitid(), advItem.planid());
                    add_cache_place = 1;
                } else if (FLAGS_enable_cache_pa && g_switches_on(enable_cache_pa) && advItem.ad_type() == AD_TYPE_PA
                        && bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA)) {
                    advs_from_redis.emplace_back(
                            advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                            advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                            advItem.unitid(), advItem.planid(), advItem);
                    add_cache_place = 1;
                } else if (FLAGS_enable_cache_pa_common && g_switches_on(enable_cache_pa_common) && advItem.ad_type() == AD_TYPE_PA
                        && bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                    advs_from_redis.emplace_back(
                            advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                            advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                            advItem.unitid(), advItem.planid(), advItem);
                    add_cache_place = 1;
                } else if (advItem.ad_type() == AD_TYPE_RTA
                        && bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
                    rta_advs_from_redis.emplace_back(
                            advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                            advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                            advItem.unitid(), advItem.planid());
                    add_cache_place = 2;
                }
            } else {
                if (advItem.ad_type() == AD_TYPE_DEFAULT) {
                    advs_from_redis.emplace_back(advItem.ideaid(),
                            advItem.matchtype(), advItem.winfoid(), advItem.bucket(), 0, advItem.mining_type());
                    add_cache_place = 1;
                } else if (advItem.ad_type() == AD_TYPE_RTA) {
                    rta_advs_from_redis.emplace_back(advItem.ideaid(),
                            advItem.matchtype(), advItem.winfoid(), advItem.bucket(), 0, advItem.mining_type());
                    add_cache_place = 2;
                }
            }
        } else {
            if (g_switches_on(bes_cache_add_mining_type)) {
                advs_from_redis.push_back(HighQualityAdvItem(advItem.ideaid(),
                            advItem.matchtype(), advItem.winfoid(), advItem.bucket(), 0, advItem.mining_type()));
            } else {
                advs_from_redis.push_back(HighQualityAdvItem(advItem.ideaid(),
                            advItem.matchtype(), advItem.winfoid(), advItem.bucket(), 0));
            }
            add_cache_place = 1;
        }
        if (g_switches_on(enable_cache_multi_product) && FLAGS_enable_cache_multi_product) {
            switch (advItem.ad_type()) {
                case AD_TYPE_DEFAULT:
                case AD_TYPE_RTA:
                    ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_BES_OR_FEED];
                    break;
                case AD_TYPE_PA:
                    if (bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA)) {
                        ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_PA];
                    } else if (bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                        ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_PA_COMMON];
                    }
                    break;
            }
        }

        {
            if (g_switches_on(bes_assistq_into_cache) || g_switches_on(enable_cache_with_bs_roiq)) {
                td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(),
                        advItem.orig_roiq(), advItem.deeproiq(), advItem.eplayq(), advItem.bs_roiq(), advItem.bs_cali_roiq(), 
                        advItem.besassistq(), advItem.besassistq_model_id());
                CDEBUG_LOG("besassistq cache print: get cache adv[%lu], besassistq[%lu], besassistq_model_id[%lu]",
                        advItem.ideaid(), advItem.besassistq(), advItem.besassistq_model_id());
                CDEBUG_LOG("bs roiq cache print: get cache adv[%lu], bs roiq[%u], bs cali roiq[%u]",
                        advItem.ideaid(), advItem.bs_roiq(), advItem.bs_cali_roiq());
            } else if (g_switches_on(enable_cache_with_bs_roiq)) {
                td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(),
                        advItem.orig_roiq(), advItem.deeproiq(), 0, advItem.bs_roiq(), advItem.bs_cali_roiq());
                CDEBUG_LOG("bs roiq cache print: get cache adv[%lu], bs roiq[%u], bs cali roiq[%u]",
                    advItem.ideaid(), advItem.bs_roiq(), advItem.bs_cali_roiq());
            } else {
                if (g_switches_on(bes_cache_read_deeproiq) && g_switches_on(bes_cache_write_deeproiq)) {
                    td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(), 
                            advItem.orig_roiq(), advItem.deeproiq()); 
                } else {
                    td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(),
                            advItem.orig_roiq());
                }
            }
        }
        if (g_switches_on(enable_bes_remaindeeproiq_framework)) {
            if (td._ls_cache_info.cache_q_info_map.find(advItem.ideaid()) != td._ls_cache_info.cache_q_info_map.end()) {
                td._ls_cache_info.cache_q_info_map[advItem.ideaid()].remain_deeproiq = advItem.remain_deeproiq();
            } else {
                td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(0, 0, 0, 0, 0, 0, 0, 0, advItem.remain_deeproiq());
            }
            CDEBUG_LOG("get cache adv[%lu], remain deep roiq[%u]", advItem.ideaid(), advItem.remain_deeproiq());
        }

        if (is_bes_ceplayq_req) {
            auto& cache_adv = td._ls_cache_info.cache_q_info_map[advItem.ideaid()];
            cache_adv.ceplayq = advItem.ceplayq();
            cache_adv.eplay_convq = advItem.eplay_convq();

            CDEBUG_LOG("ceplayq cache print: get cache adv[%lu], ceplayq[%u], eplay_convq[%u]", 
                advItem.ideaid(), advItem.ceplayq(), advItem.eplay_convq());
        }
        if (g_switches_on(record_mining_type_list)) {
            if (add_cache_place == 2 && rta_advs_from_redis.size()) {
                auto& rta_ad = rta_advs_from_redis.back();
                for (int i = 0; i < advItem.mining_type_trigger_list_size(); i++) {
                    rta_ad.mining_type_trigger_list.emplace_back(advItem.mining_type_trigger_list(i));
                } 
            } else if (add_cache_place == 1 && advs_from_redis.size()) {
                auto& normal_ad = advs_from_redis.back();
                for (int i = 0; i < advItem.mining_type_trigger_list_size(); i++) {
                    normal_ad.mining_type_trigger_list.emplace_back(advItem.mining_type_trigger_list(i));
                }
            }
        }
    }
    CDEBUG_LOG("default adv size[%u] rta adv size[%u]", advs_from_redis.size(), rta_advs_from_redis.size());
    return 0;
}

int LiteSearchRedisProcessModule::parse_multi_level_adv_response(im::remix::QueryContext* q_ctx,
        const std::vector<bsl::string>& redis_keys, baidu::rpc::RedisResponse* redis_response) {
    if (q_ctx == NULL || redis_response == NULL) {
        CWARNING_LOG("q_ctx or redis_response is NULL");
        return -1;
    }
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    bool is_bes_ceplayq_req = false;
    if (g_switches_on(bes_ceplayq_to_cache)
            && is_src_in_config(PD()->global_params_conf->eplay_convq_srcids(), td.aspreq_data.src_id[0])) {
        is_bes_ceplayq_req = true;
    }

    std::vector<HighQualityAdvItem> &advs_from_redis = td._ls_cache_info._advs_from_redis;
    std::vector<HighQualityAdvItem> &rta_advs_from_redis = td._ls_cache_info._rta_advs_from_redis;
    advs_from_redis.clear();
    rta_advs_from_redis.clear();
    bool found_cache = false;
    for (int i = 0; i < redis_keys.size(); ++i) {
        const baidu::rpc::RedisReply& reply = redis_response->reply(i);
        if (reply.is_nil()) {
            CDEBUG_LOG("key[%s] isn't in redis", redis_keys[i].c_str());
            curr_ctx->_level_res_num.emplace_back(0);
            continue;
        }
        if (!reply.is_string()) {
            CDEBUG_LOG("expect reply type string, actual[%d]", reply.type());
            curr_ctx->_level_res_num.emplace_back(0);
            continue;
        }
        CDEBUG_LOG("redis reply type[%d] redis_key[%s]",
                reply.type(), redis_keys[i].c_str());

        const base::StringPiece& reply_str = reply.data();
        LiteSearchRedisCache redis_advs;
        if (!redis_advs.ParseFromArray(reply_str.data(), reply_str.size())) {
            CWARNING_LOG("fail to parse redis result");
            curr_ctx->_level_res_num.emplace_back(0);
            continue;
        }
        CDEBUG_LOG("parse redis result success, redis_key[%s] ret[%s]",
                redis_keys[i].c_str(), redis_advs.ShortDebugString().c_str());
        curr_ctx->_level_res_num.emplace_back(redis_advs.cache_adv_list_size());
        if (redis_advs.cache_adv_list_size() == 0 &&
                (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0)) {
            CWARNING_LOG("get adv_size=0 from redis");
            continue;
        }
        curr_ctx->_res_advs_num += redis_advs.cache_adv_list_size();
        td.adv_cache_type = redis_advs.cache_type();
        CDEBUG_LOG("adv_cache_type is [%u]", redis_advs.cache_type());

        if (redis_advs.cache_adv_list_size() == 0 &&
                g_switches_on(cache_empty_adv_list) && td.cache_empty_by_epvq != 0) {
            CDEBUG_LOG("get adv_size=0 from redis");
            td.get_empty_cache = true;
            continue;
        }

        parse_one_key(q_ctx, redis_advs, advs_from_redis, rta_advs_from_redis, is_bes_ceplayq_req);
        found_cache = true;
    }
    if (!found_cache) {
        CDEBUG_LOG("didn't get any redis adv from all tu");
        if (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0 || !td.get_empty_cache) {
            return -1;
        } else if (g_switches_on(use_empty_cache_tu_blacklist)) {
            if (EmptyCacheTuBlacklist::seek(td.aspreq_data.chargelog[0].tu) != NULL) {
                td.tu_in_empty_blacklist = true;
                CDEBUG_LOG("tu[%s] in enpty_cache_tu_blacklist", td.aspreq_data.chargelog[0].tu);
                return -1;
            }
        }
    }
    CDEBUG_LOG("default adv size[%u] rta adv size[%u]", advs_from_redis.size(), rta_advs_from_redis.size());
    return 0;
}

bool LiteSearchRedisProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);
    ThreadData& td = TD(q_ctx);

    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();

    if (asp_ui_req->has_cache_package() && g_switches_on(fix_has_package)) {
        auto& pack = asp_ui_req->cache_package();
        CDEBUG_LOG("fix_has_package");
        if (g_switches_on(enable_nearline_module) && pack.has_nearline_type() && check_nearline(pack.nearline_type())) {
            // 近线只走 nearline_process_module，不走 session cache
            CDEBUG_LOG("nearline flow, skip session cache");
            return true;
        }
    }

    CDEBUG_LOG("not nearline flow, use session cache");

    if (g_switches_on(enable_cache_from_afd)) {
        return !(td.aspreq_data.bes_stra.cache_package.req_succ);
    }
    if (g_switches_on(replace_with_bes_redis_process)) {
        return true;
    }

    if (!(FLAGS_enable_redis && g_switches_on(enable_redis))) {
        CDEBUG_LOG("redis is unable");
        return true;
    }
    if (g_switches_on(add_litesearch_redis_module) && FLAGS_enable_litesearch_redis){
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_LITESEARCH) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore litesearch module",
                TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
        if (g_switches_on(asynchronous_pv_session_cache)) {
            const std::string& session_cache_asynchronous_type = 
                PD()->global_params_conf->session_cache_asynchronous_type();
            //if src is 1092 and is normal sync pv, no need read cache.
            if (td.aspreq_data.src_id[0] == 1092 && 
                    !is_src_in_config(session_cache_asynchronous_type, td.aspreq_data.is_feed_async_ad)) {
                CDEBUG_LOG("hit 1092 sync pv[%s][%u], ignore litesearch module", 
                        session_cache_asynchronous_type.c_str(), td.aspreq_data.is_feed_async_ad);
                return true;
            }
        }
        CDEBUG_LOG("redis cache priority[%u]", td._ls_cache_info.cache_priority);
        if (td._ls_cache_info.cache_priority == SECOND_PRIORITY || 
                td._ls_cache_info.cache_priority == THIRD_PRIORITY) {
            return false;
        }
        if (g_switches_on(add_bes_cache)) {
            if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
                return false;
            }
        } 
    }

    return true;
}

void LiteSearchRedisProcessModule::parse_one_key(im::remix::QueryContext* q_ctx,
            const LiteSearchRedisCache& redis_advs,
            std::vector<HighQualityAdvItem> &advs_from_redis,
            std::vector<HighQualityAdvItem> &rta_advs_from_redis,
            bool is_bes_ceplayq_req) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return;
    }
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    if (curr_ctx == NULL) {
        return;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t add_cache_place = 0; 
    for (size_t adv_index = 0; adv_index < redis_advs.cache_adv_list_size(); ++adv_index) {
        add_cache_place = 0;
        const CacheAdvItem& advItem = redis_advs.cache_adv_list(adv_index);
        CDEBUG_LOG("parse redis, adv[%lu] ad_type[%u]", advItem.ideaid(), advItem.ad_type());
        if (curr_ctx->_idea_map.find(advItem.ideaid()) != curr_ctx->_idea_map.end()) {
            curr_ctx->_res_advs_num--;
            CDEBUG_LOG("delete repeated adv[%lu] ad_type[%u]", advItem.ideaid(), advItem.ad_type());
            continue;
        } else {
            curr_ctx->_idea_map.insert(advItem.ideaid());
        }
        if (advItem.ad_type() == AD_TYPE_DEFAULT && 
                bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
            advs_from_redis.emplace_back(
                    advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                    advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                    advItem.unitid(), advItem.planid());
            add_cache_place = 1;
        } else if (g_switches_on(enable_cache_from_afd) && advItem.ad_type() == AD_TYPE_PA
                && bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
            advs_from_redis.emplace_back(
                    advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                    advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                    advItem.unitid(), advItem.planid(), advItem);
            add_cache_place = 1;
        } else if (advItem.ad_type() == AD_TYPE_RTA
                && bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
            rta_advs_from_redis.emplace_back(
                    advItem.ideaid(), advItem.matchtype(), advItem.winfoid(),
                    advItem.bucket(), 0, advItem.mining_type(), advItem.ad_type(),
                    advItem.unitid(), advItem.planid());
            add_cache_place = 2;
        }
        if (g_switches_on(enable_cache_multi_product) && FLAGS_enable_cache_multi_product) {
            switch (advItem.ad_type()) {
                case AD_TYPE_DEFAULT:
                case AD_TYPE_RTA:
                    ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_BES_OR_FEED];
                    break;
                case AD_TYPE_PA:
                    if (bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA)) {
                        ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_PA];
                    } else if (bit_true(td._ls_cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                        ++td._ls_cache_info.product_cache_count[CACHE_PRODUCT_PA_COMMON];
                    }
                    break;
            }
        }

        if (g_switches_on(bes_cache_read_deeproiq) && g_switches_on(bes_cache_write_deeproiq)) {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(), 
                    advItem.orig_roiq(), advItem.deeproiq()); 
        } else {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()] = cache_q_info(advItem.orig_ctrq(),
                    advItem.orig_roiq());
        }

        if (g_switches_on(enable_bes_remaindeeproiq_framework)) {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()].remain_deeproiq = advItem.remain_deeproiq();
            CDEBUG_LOG("get cache adv[%lu], remain deep roiq[%u]", advItem.ideaid(), advItem.remain_deeproiq());
        }

        if (g_switches_on(enable_bes_delaydeeproiq)) {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()].delay_deeproiq = advItem.delay_deeproiq();
            CDEBUG_LOG("get cache adv[%lu], delay_deeproiq[%u]", advItem.ideaid(), advItem.delay_deeproiq());
        }

        if (g_switches_on(enable_bes_winq_param2)){
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()].winq_param2 = advItem.winq_param2();
            CDEBUG_LOG("get cache adv[%lu], winq_param2[%u]", advItem.ideaid(), advItem.winq_param2());
        }

        if (g_switches_on(enable_bes_winq_request)) {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()].winq = advItem.winq();
            CDEBUG_LOG("get cache adv[%lu], winq[%u]", advItem.ideaid(), advItem.winq());
        }

        if (g_switches_on(enable_bes_remarketq_framework)) {
            td._ls_cache_info.cache_q_info_map[advItem.ideaid()].remarketq = advItem.remarketq();
            CDEBUG_LOG("get cache adv[%lu], remarketq[%u]", advItem.ideaid(), advItem.remarketq());
        }

        if (g_switches_on(enable_cache_with_bs_roiq)) {
            auto& cache_adv = td._ls_cache_info.cache_q_info_map[advItem.ideaid()];
            cache_adv.bs_roiq = advItem.bs_roiq();
            cache_adv.bs_cali_roiq = advItem.bs_cali_roiq();

            CDEBUG_LOG("bs_roiq cache print: get cache adv[%lu], bs_roiq[%u], bs_cali_roiq[%u]", 
                advItem.ideaid(), advItem.bs_roiq(), advItem.bs_cali_roiq());
        }

        if (g_switches_on(enable_cache_with_bs_deeproiq)) {
            auto& cache_adv = td._ls_cache_info.cache_q_info_map[advItem.ideaid()];
            cache_adv.bs_deeproiq = advItem.bs_deeproiq();

            CDEBUG_LOG("bs_deeproiq cache print: get cache adv[%lu], bs_deeproiq[%u]", 
                advItem.ideaid(), advItem.bs_deeproiq());
        }

        if (is_bes_ceplayq_req) {
            auto& cache_adv = td._ls_cache_info.cache_q_info_map[advItem.ideaid()];
            cache_adv.ceplayq = advItem.ceplayq();
            cache_adv.eplay_convq = advItem.eplay_convq();

            CDEBUG_LOG("ceplayq cache: get cache adv[%lu], ceplayq[%u], eplay_convq[%u]", 
                advItem.ideaid(), advItem.ceplayq(), advItem.eplay_convq());
        }
        if (g_switches_on(record_mining_type_list)) {
            if (add_cache_place == 2 && rta_advs_from_redis.size()) {
                auto& rta_ad = rta_advs_from_redis.back();
                for (int i = 0; i < advItem.mining_type_trigger_list_size(); i++) {
                    rta_ad.mining_type_trigger_list.emplace_back(advItem.mining_type_trigger_list(i));
                } 
            } else if (add_cache_place == 1 && advs_from_redis.size()) {
                auto& normal_ad = advs_from_redis.back();
                for (int i = 0; i < advItem.mining_type_trigger_list_size(); i++) {
                    normal_ad.mining_type_trigger_list.emplace_back(advItem.mining_type_trigger_list(i));
                }
            }
        }
    }
}

int LiteSearchRedisProcessModule::parse_adv_response_package(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    LiteSearchRedisProcessQueryCtx* curr_ctx = dynamic_cast<LiteSearchRedisProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    bool is_bes_ceplayq_req = false;
    if (g_switches_on(bes_ceplayq_to_cache)
            && is_src_in_config(PD()->global_params_conf->eplay_convq_srcids(), td.aspreq_data.src_id[0])) {
        is_bes_ceplayq_req = true;
    }

    std::vector<HighQualityAdvItem> &advs_from_redis = td._ls_cache_info._advs_from_redis;
    std::vector<HighQualityAdvItem> &rta_advs_from_redis = td._ls_cache_info._rta_advs_from_redis;
    advs_from_redis.clear();
    rta_advs_from_redis.clear();
    bool found_cache = false;
    auto& cache_package = td.aspreq_data.bes_stra.cache_package;
    auto& cache_res_str = cache_package.cache_res_str;
    auto& cache_res_size = cache_package.cache_res_size;
    if (cache_res_str.size() != cache_res_size.size()) {
        CWARNING_LOG("mismatch cache res size %d and %d",
                cache_res_str.size(), cache_res_size.size());
        return -1;
    }
    size_t pack_size = cache_res_str.size();
    if (!cache_package.multi_tu && pack_size > 1) {
        CWARNING_LOG("wrong size[%lu] for single key", pack_size);
        return -1;
    }
    CDEBUG_LOG("cache reply size is %lu", pack_size);
    for (int i = 0; i < pack_size; ++i) {
        if (cache_res_str[i].empty()) {
            CDEBUG_LOG("get zero size string");
            continue;
        }
        LiteSearchRedisCache redis_advs;
        if (!redis_advs.ParseFromArray(cache_res_str[i].c_str(), cache_res_size[i])) {
            CWARNING_LOG("fail to parse redis result");
            if (cache_package.multi_tu) {
                curr_ctx->_level_res_num.emplace_back(0);
            }
            continue;
        }
        CDEBUG_LOG("parse [%u] redis result success, ret[%s]",
                i, redis_advs.ShortDebugString().c_str());
        if (cache_package.multi_tu) {
            curr_ctx->_level_res_num.emplace_back(redis_advs.cache_adv_list_size());
        }
        if (redis_advs.cache_adv_list_size() == 0 &&
                (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0)) {
            CWARNING_LOG("get adv_size=0 from redis");
            continue;
        }
        curr_ctx->_res_advs_num += redis_advs.cache_adv_list_size();
        td.adv_cache_type = redis_advs.cache_type();
        CDEBUG_LOG("adv_cache_type is [%u]", redis_advs.cache_type());

        if (redis_advs.cache_adv_list_size() == 0 &&
                g_switches_on(cache_empty_adv_list) && td.cache_empty_by_epvq != 0) {
            CDEBUG_LOG("get adv_size=0 from redis");
            td.get_empty_cache = true;
            continue;
        }

        parse_one_key(q_ctx, redis_advs, advs_from_redis, rta_advs_from_redis, is_bes_ceplayq_req);
        found_cache = true;
    }
    if (!found_cache) {
        CDEBUG_LOG("didn't get any redis adv from all tu");
        if (!g_switches_on(cache_empty_adv_list) || td.cache_empty_by_epvq == 0 || !td.get_empty_cache) {
            return -1;
        } else if (g_switches_on(use_empty_cache_tu_blacklist)) {
            if (EmptyCacheTuBlacklist::seek(td.aspreq_data.chargelog[0].tu) != NULL) {
                td.tu_in_empty_blacklist = true;
                CDEBUG_LOG("tu[%s] in enpty_cache_tu_blacklist", td.aspreq_data.chargelog[0].tu);
                return -1;
            }
        }
    }
    CDEBUG_LOG("default adv size[%u] rta adv size[%u]", advs_from_redis.size(), rta_advs_from_redis.size());
    return 0;
}

}
}






/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
