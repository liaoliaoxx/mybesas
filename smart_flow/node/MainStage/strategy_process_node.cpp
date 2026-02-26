//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file strategy_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "strategy_process_module.h"

namespace feed {
namespace feedas {

bool StrategyProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore StrategyProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(StrategyProcessModule, StrategyProcessQueryCtx, q_ctx);
}

void StrategyProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec StrategyProcessNode");
    // SFTaskInitializer initializer;
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);
    exec_module("StrategyProcessModule", q_ctx);
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);
    return;
}

void StrategyProcessNode::end() {
    return;
}

}
}