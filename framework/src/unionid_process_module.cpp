/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
#include "unionid_process_module.h"
#include <xbuiltin/DictV2.h>
#include "feedproxy_interface.pb.h"
#include "feedas_gflags.h"
#include "feedas_fengsui.h"
#include "common_data_struct.h"
#include "feedas_process_data.h"
#include "get_unionid_client.h"
#include "feed_rta_read_module.h"
#include "rtaserver_client.h"
#include "rtaserver_utils.h"
/**
 * @file unionid_process_module.cpp
 * @author work(com@baidu.com)
 * @date 2020/10/30 09:05:36
 * @brief 
 *  
 **/
namespace feed {
namespace feedas {
MODULE_REGISTER(UnionidProcessModule);
int UnionidProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int UnionidProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int UnionidProcessQueryCtx::init_context() {
    clear();
    return 0;
}

int UnionidProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int UnionidProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    is_need_request = false;
    request_success = false;
    _feed_rta_req_user_size = 0;
    return 0;
}

void UnionidProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("union_st=%d|%d ", is_need_request, request_success);
    CDEBUG_LOG("set union_req=%d union_suc=%d to notice log",
            is_need_request, request_success);
    notice_log.appendf("frta_wr=%u ", _feed_rta_req_user_size);
    if (g_switches_on(feed_rta_write_decouple)) {
        CDEBUG_LOG("UnionidProcessModule set frta_wr=%u to notice log", _feed_rta_req_user_size);
    } else {
        CDEBUG_LOG("set frta_wr=%u to notice log", _feed_rta_req_user_size);
    }
    return;
}

void UnionidProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::UNIONID_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

im::remix::remix_ret_t UnionidProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::unionid_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for unionid_process");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UnionidProcessModule::handle_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    UnionidProcessQueryCtx* curr_ctx = dynamic_cast<UnionidProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    MriLatencyTracer mri_tracer(&UNIONID);
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("begin UnionidProcessModule handle_data");

    uint64_t& passport_userid = td.aspreq_data.passport_user_id;
    if (passport_userid == 0) {
        CDEBUG_LOG("passport_userid is empty, dont request unionid server");
        return im::remix::REMIX_GO_ON;
    }
    // 标记发过请求
    curr_ctx->is_need_request = true;
    std::string unionid;
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "interact_with_unionid_server");
    int ret = GetUnionIdClient::getInstance()->get_unionid(td.aspreq_data.qid_64, passport_userid, unionid);
    END_FUNC_TIME_TRACKER(q_ctx, "interact_with_unionid_server");
    if (ret != 0) {
        return im::remix::REMIX_ERROR;
    }
    // 标记请求成功
    curr_ctx->request_success = true;
    if (unionid.size() != 0) {
        td.union_id = unionid;
        CDEBUG_LOG("set td.union_id[%s]", td.union_id.c_str());
    }
    return im::remix::REMIX_GO_ON;

}

void UnionidProcessModule::post_process(im::remix::QueryContext *q_ctx) {
    UnionidProcessQueryCtx* curr_ctx = dynamic_cast<UnionidProcessQueryCtx*>(get_self_context(q_ctx));
    if (curr_ctx == NULL) {
        return;
    }
    return;
}

bool UnionidProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);
    ThreadData& td = TD(q_ctx);

    // 开关必须打开
    if (!(FLAGS_get_union_id && g_switches_on(get_union_id))) {
        return true;
    }

    if (g_switches_on(feed_rta_write_decouple)) {
        CDEBUG_LOG("unionid_process_module must execute!");
        return false;
    }

    // 没有passport,不需要请求
    if (td.aspreq_data.passport_user_id == 0) {
        CDEBUG_LOG("passport_user_id == 0, need ignore");
        return true;
    }

    // rta 流量白名单 (旧框架+新框架)
    const std::string& rta_nf_srcids = PD()->global_params_conf->rta_new_framework_src_list();
    int src_id = td.aspreq_data.src_id[0];
    // 如果命中rta新框架src 请求unionid
    if (is_src_in_config(rta_nf_srcids, src_id)) {
        CDEBUG_LOG("src[%d] is in rta src, need request unionid server", src_id);
        return false;
    }
    return true;
}

}
}


/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
