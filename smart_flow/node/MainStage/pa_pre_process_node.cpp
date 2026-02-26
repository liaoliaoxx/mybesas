//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file redis_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "pa_pre_process_module.h"

namespace feed {
namespace feedas {

bool PaPreProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PaPreProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PaPreProcessModule, PaPreProcessQueryCtx, q_ctx);
}

void PaPreProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec PaPreProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("PaPreProcessModule", q_ctx);
    return;
}

void PaPreProcessNode::end() {
    return;
}

}
}