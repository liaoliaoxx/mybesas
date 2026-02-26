/***************************************************************************
 *
 * Copyright (c) 2023 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/

/**
 * Filename: smart_flow_util.h 
 * Author: baisichen@baidu.com
 * Date: 2023-08-28 16:20
 * Description: 
 **/

#pragma once

#include <bftl.h>
#include <query_env.h>
#include <mempool.h>
#include <xbox_client.h>
#include <smart_flow.h>
#include "data_manager_module.h"
#include "feedas_thread_data.h"
#include "feedas_defines.h"

namespace feed {
namespace feedas {

class SFTaskInitializer {
public:
    SFTaskInitializer() {
        initialize();
    }

    ~SFTaskInitializer() {
        release();
    }

private:
    void initialize() {
        _saved = im::gst::g_tls_query_env;
        im::gst::g_tls_query_env = &_query_env;
        _saved_xbox_context = xbox::xbox_client::query_context();
        _saved_xbox_region = im::RegionBasedMempool<xbox::QueryContext>::_s_mempool->get_region();
        _xbox_query_context.create();
        _query_env.fork(*static_cast<QueryEnv *>(_saved), &_xbox_query_context, &_region);
    }

    void release() {
        im::gst::g_tls_query_env = _saved;
        xbox::xbox_client::set_query_context(_saved_xbox_context);
        _xbox_query_context.reset();
        im::RegionBasedMempool<xbox::QueryContext>::instance()->reset_region(_saved_xbox_region);
        CDEBUG_LOG("q_env:%p has been destory", &_query_env);
    }

    im::fugue::memory::Region _region;
    xbox::QueryContext _xbox_query_context;
    xbox::QueryContext* _saved_xbox_context;
    im::fugue::memory::Region* _saved_xbox_region;
    void* _saved;
    QueryEnv _query_env;
};

static int exec_module(const std::string& module_name, im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("in module[%s] q_ctx is nullptr", module_name.c_str());
        return -1;
    }
    CDEBUG_LOG("exec_module[%s]", module_name.c_str());
    im::remix::Environment* env = im::remix::Environment::get_instance();
    if (env == nullptr) {
        CFATAL_LOG("in module[%s] enviroment ptr is null", module_name.c_str());
        return -1;
    }
    im::remix::ModuleMgr* module_mgr = env->_module_mgr;
    if (module_mgr == nullptr) {
        CFATAL_LOG("in module[%s] enviroment ptr is null", module_name.c_str());
        return -1;
    }

    if (module_mgr->run_module_by_name(env, q_ctx, module_name) == im::remix::REMIX_ERROR) {
        CWARNING_LOG("run_module_by_name failed, module name:%s", module_name.c_str());
        return -1;
    }
    return 0;
}

class ScopedTimer {
public:
    ScopedTimer(im::remix::timer_t& timer) : _timer(timer) {
        _timer.start();
    }

    ~ScopedTimer() {
        _timer.end();
    }

private:
    im::remix::timer_t& _timer;
};

static int exec_module_send(const std::string& module_name, im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is nullptr");
        return -1;
    }

    im::remix::Environment* env = im::remix::Environment::get_instance();
    if (env == nullptr) {
        CFATAL_LOG("enviroment ptr is null");
        return -1;
    }

    im::remix::BaseModule* module = env->_module_mgr->get_module_by_id(module_name);
    if (module == NULL) {
        CFATAL_LOG("module[%s] ptr is null", module_name.c_str());
        return -1;
    }

    if (module->get_module_type() != im::remix::MODULE_TYPE_UPSTREAM) {
        CFATAL_LOG("module[%s] is not upstream module", module_name.c_str());
        return -1;
    }

    std::string mri_name = "MRI_" + module->get_module_identifier() + "_send";
    im::remix::ScopedMriTracer mri_tracer(mri_name);

    im::remix::ModBaseQueryContext* query_context = module->get_self_context(q_ctx);
    if (query_context == NULL) {
        CFATAL_LOG("[%s] get context failed", module_name.c_str());
        return -1;
    }

    query_context->_mod_query_time.start();

    // 1. prepare context
    {
        ScopedTimer scoped_timer(query_context->_ctx_prepare_time);
        if (query_context->prepare_context(q_ctx->get_mem_pool()) < 0) {
            CWARNING_LOG("[%s] prepare_context fail", module_name.c_str());
            query_context->_status = im::remix::CONTEXT_UNAVAILABLE;
            return -1;
        }
    }

    // 2. create rpc channel
    auto* upstream_module = dynamic_cast<im::remix::UpstreamBaseModule*>(module);
    {
        ScopedTimer scoped_timer(query_context->_create_channel_time);
        if (upstream_module->create_rpc_channel(env, q_ctx) == im::remix::REMIX_ERROR) {
            CWARNING_LOG("upstream[%s] create rpc channel failed", module_name.c_str());
            query_context->_status = im::remix::CONTEXT_UNAVAILABLE;
            return -1;
        }
    }

    // 3. prepare request
    {
        ScopedTimer scoped_timer(query_context->_prepare_request_time);
        if (upstream_module->prepare_request(env, q_ctx) == im::remix::REMIX_ERROR) {
            CWARNING_LOG("upstream[%s] prepare request failed", module_name.c_str());
            query_context->_status = im::remix::CONTEXT_UNAVAILABLE;
            return -1;
        }
    }

    CDEBUG_LOG("run[%s] send_request", module_name.c_str());

    // 4. send request
    {
        ScopedTimer scoped_timer(query_context->_send_request_time);
        if (upstream_module->send_request(q_ctx) == im::remix::REMIX_ERROR) {
            CWARNING_LOG("run[%s] send_request fail", module_name.c_str());
            query_context->_status = im::remix::CONTEXT_UNAVAILABLE;
            return -1;
        }
    }

    // 5. wait response
    {
        ScopedTimer scoped_timer(query_context->_wait_response_time);
        upstream_module->wait_response(q_ctx);
    }

    return 0;
}

static int exec_module_recv(const std::string& module_name, im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is nullptr");
        return -1;
    }

    im::remix::Environment* env = im::remix::Environment::get_instance();
    if (env == nullptr) {
        CFATAL_LOG("enviroment ptr is null");
        return -1;
    }

    im::remix::BaseModule* module = env->_module_mgr->get_module_by_id(module_name);
    if (module == NULL) {
        CFATAL_LOG("module[%s] ptr is null", module_name.c_str());
        return -1;
    }

    if (module->get_module_type() != im::remix::MODULE_TYPE_UPSTREAM) {
        CFATAL_LOG("module[%s] is not upstream module", module_name.c_str());
        return -1;
    }

    std::string mri_name = "MRI_" + module->get_module_identifier() + "_recv";
    im::remix::ScopedMriTracer mri_tracer(mri_name);

    im::remix::ModBaseQueryContext* query_context = module->get_self_context(q_ctx);
    if (query_context == NULL) {
        CFATAL_LOG("query_context is nullptr");
        return -1;
    }

    auto* upstream_module = dynamic_cast<im::remix::UpstreamBaseModule*>(module);
    if (upstream_module->get_self_context(q_ctx)->_status == im::remix::CONTEXT_UNAVAILABLE) {
        goto PROCESS_END;
    }

    // 1. handle response
    {
        ScopedTimer scoped_timer(query_context->_handle_response_time);
        if (upstream_module->handle_response(env, q_ctx) == im::remix::REMIX_ERROR) {
            CWARNING_LOG("upstream[%s] handle response failed", module_name.c_str());
            query_context->_status = im::remix::CONTEXT_UNAVAILABLE;
            goto PROCESS_END;
        }
    }

    // 2. close rpc channel
PROCESS_END : {
    ScopedTimer scoped_timer(query_context->_close_channel_time);
    upstream_module->close_rpc_channel(q_ctx);
}

    query_context->_mod_query_time.end();

    return 0;
}

} // feedas
} // feed
