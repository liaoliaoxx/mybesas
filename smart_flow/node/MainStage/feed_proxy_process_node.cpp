//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file feed_proxy_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "feedproxy_process_module.h"

namespace feed {
namespace feedas {

bool FeedProxyProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore FeedProxyProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(FeedProxyProcessModule, FeedProxyProcessQueryCtx, q_ctx);
}

void FeedProxyProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec FeedProxyProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    CDEBUG_LOG("thread_ptr:%p, q_env:%p, proxy_td:%p", thread_data_ptr, im::gst::g_tls_query_env, (TD(q_ctx).besproxy_nanosvr_qctx.context()));
    exec_module("FeedProxyProcessModule", q_ctx);
    CDEBUG_LOG("thread_ptr:%p, q_env:%p, proxy_td:%p", thread_data_ptr, im::gst::g_tls_query_env, (TD(q_ctx).besproxy_nanosvr_qctx.context()));
    return;
}

void FeedProxyProcessNode::end() {
    return;
}

}
}