//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file req_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "req_process_module.h"

namespace feed {
namespace feedas {

bool ReqProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore ReqProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(ReqProcessModule, ReqProcessQueryCtx, q_ctx);
}

void ReqProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec ReqProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("ReqProcessModule", q_ctx);
    return;
}

void ReqProcessNode::end() {
    return;
}

}
}