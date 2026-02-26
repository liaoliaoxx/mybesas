//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file feed_user_xbox_center_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "feedas_user_xbox_center_module.h"

namespace feed {
namespace feedas {

bool FeedUserXboxCenterNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore FeedUserXboxCenterNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(FeedUserXboxCenterModule, FeedUserXboxCenterQueryCtx, q_ctx);
}

void FeedUserXboxCenterNode::process(im::smart_flow::CFView<QryView> qry) {
    SFTaskInitializer initializer;
    CDEBUG_LOG("exec FeedUserXboxCenterNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);
    exec_module("FeedUserXboxCenterModule", q_ctx);
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);
    return;
}

void FeedUserXboxCenterNode::end() {
    return;
}

}
}