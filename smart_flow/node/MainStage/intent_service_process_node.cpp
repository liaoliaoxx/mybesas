//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file intent_service_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "intentservice_process_module.h"

namespace feed {
namespace feedas {

bool IntentServiceProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore IntentServiceProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(IntentServiceProcessModule, IntentServiceProcessQueryCtx, q_ctx);
}

void IntentServiceProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec IntentServiceProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    // exec_module("IntentServiceProcessModule", q_ctx);
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);
    exec_module_send("IntentServiceProcessModule", q_ctx);
    return;
}

void IntentServiceProcessNode::end() {
    return;
}

}
}