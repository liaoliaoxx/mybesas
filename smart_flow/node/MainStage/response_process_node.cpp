//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file response_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "response_process_module.h"

namespace feed {
namespace feedas {

bool ResponseProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore ResponseProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(ResponseProcessModule, ResponseProcessQueryCtx, q_ctx);
}

void ResponseProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec ResponseProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("ResponseProcessModule", q_ctx);
    return;
}

void ResponseProcessNode::end() {
    return;
}

}
}