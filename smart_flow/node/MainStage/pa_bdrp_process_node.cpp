//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file pa_bdrp_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "pa_bdrp_process_module.h"

namespace feed {
namespace feedas {

bool PaBdrpProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PaBdrpProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PaBdrpProcessModule, PaBdrpProcessQueryCtx, q_ctx);
}

void PaBdrpProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec PaBdrpProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    exec_module("PaBdrpProcessModule", q_ctx);
    return;
}

void PaBdrpProcessNode::end() {
    return;
}

}
}