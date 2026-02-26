//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file feed_adrest_xbox_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "adrest_xbox_module.h"

namespace feed {
namespace feedas {

bool FeedAdrestXboxNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore FeedAdrestXboxNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(FeedAdrestXboxModule, FeedAdrestXboxQueryCtx, q_ctx);
}

void FeedAdrestXboxNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec FeedAdrestXboxNode");
    SFTaskInitializer initializer;
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    exec_module("FeedAdrestXboxModule", q_ctx);
    return;
}

void FeedAdrestXboxNode::end() {
    return;
}

}
}