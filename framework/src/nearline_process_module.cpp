/***************************************************************************
 * 
 * Copyright (c) 2023 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
#include "nearline_process_module.h"
#include "feedproxy_interface.pb.h"
#include "feedas_gflags.h"
#include "feedas_fengsui.h"
#include "common_data_struct.h"
#include "feedas_process_data.h"
#include "cache_redis_client_manager.h"
/**
 * @file nearline_process_module.cpp
 * @author zhiyicheng@baidu.com
 * @date 2023/11/09 10:56:50
 * @brief 
 *  
 **/

namespace feed {
namespace feedas {
MODULE_REGISTER(NearLineProcessModule);
int NearLineProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int NearLineProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int NearLineProcessQueryCtx::init_context() {
    clear();
    return 0;
}

int NearLineProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int NearLineProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    _is_nearline_flow = 0;
    _res_advs_num = 0;
    return 0;
}

void NearLineProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("nl=[%u|%u] ", _is_nearline_flow, _res_advs_num);
    return;
}

void NearLineProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    return;
}

im::remix::remix_ret_t NearLineProcessModule::init_monitor_item() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t NearLineProcessModule::handle_data(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("start NearLineProcessModule");
    if (parse_adv_response_package(q_ctx) != 0){
        CWARNING_LOG("parse_adv_response_package failed");
        return im::remix::REMIX_GO_ON;
    }

    if (::bes::proxy::set_nearline_info_ptr(td.besproxy_nanosvr_qctx.context(), &td.nearline_adv_items) < 0) {
        CWARNING_LOG("set_nearline_info_ptr failed");
        return im::remix::REMIX_GO_ON;
    }
    CDEBUG_LOG("end NearLineProcessModule");
    
    return im::remix::REMIX_GO_ON;
}

bool NearLineProcessModule::should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    NearLineProcessQueryCtx* curr_ctx = dynamic_cast<NearLineProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    if (asp_ui_req->has_cache_package() && g_switches_on(fix_has_package)) {
        auto& pack = asp_ui_req->cache_package();
        CDEBUG_LOG("fix_has_package");
        if (g_switches_on(enable_nearline_module) && pack.has_nearline_type() && check_nearline(pack.nearline_type())) {
            // 只有近线才走 nearline_process_module
            CDEBUG_LOG("nearline flow, use nearline process module");
            curr_ctx->_is_nearline_flow = 1;
            return false;
        }
    }

    CDEBUG_LOG("not a nearline flow, ignore nearline process module, use session_cache");
    return true;
}

int NearLineProcessModule::parse_adv_response_package(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL");
        return -1;
    }
    NearLineProcessQueryCtx* curr_ctx = dynamic_cast<NearLineProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("start NearLineProcessModule::parse_adv_response_package");
    auto& cache_package = td.aspreq_data.bes_stra.cache_package;
    auto& cache_res_str = cache_package.cache_res_str;
    auto& cache_res_size = cache_package.cache_res_size;

    CDEBUG_LOG("cache cache_res_str size %d", cache_res_str.size());
    CDEBUG_LOG("cache cache_res_size size %d", cache_res_size.size());

    if (cache_res_str.size() != cache_res_size.size()) {
        CFATAL_LOG("nearline mismatch cache res size %d and %d",
                cache_res_str.size(), cache_res_size.size());
        return -1;
    }

    size_t pack_size = cache_res_str.size();
    for (size_t i = 0; i < pack_size; ++i) {
        if (cache_res_str[i].empty()) {
            CWARNING_LOG("get zero size string");
            return -1;
        }
        bes::nearline::NearlineStorage nearline_redis_advs;
        if (!nearline_redis_advs.ParseFromArray(cache_res_str[i].c_str(), cache_res_size[i])) {
            CWARNING_LOG("fail to parse nearline redis result");
            return -1;
        }

        CDEBUG_LOG("parse nearline redis result, size %d", nearline_redis_advs.items_size());

        for (size_t adv_index = 0; adv_index < nearline_redis_advs.items_size(); ++adv_index) {
            const FeedBsInfoItem& advItem = nearline_redis_advs.items(adv_index);
            td.nearline_adv_items.emplace_back(advItem);
        }
    }
    curr_ctx->_res_advs_num = td.nearline_adv_items.size();
    return 0;
}

} // feedas
} // feed
