//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file post_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "post_process_module.h"

namespace feed {
namespace feedas {

bool PostProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PostProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PostProcessModule, PostProcessQueryCtx, q_ctx);
}

void PostProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec PostProcessNode");
    // SFTaskInitializer initializer;
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("PostProcessModule", q_ctx);
    return;
}

void PostProcessNode::end() {
    return;
}

}
}