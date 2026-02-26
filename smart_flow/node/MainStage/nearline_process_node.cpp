//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file nearline_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "nearline_process_module.h"

namespace feed {
namespace feedas {

bool NearLineProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore NearLineProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(NearLineProcessModule, NearLineProcessQueryCtx, q_ctx);
}

void NearLineProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec NearLineProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    exec_module("NearLineProcessModule", q_ctx);
    return;
}

void NearLineProcessNode::end() {
    return;
}

}
}