//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file pa_adrest_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "pa_adrest_process_module.h"

namespace feed {
namespace feedas {

bool PaAdrestProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PaAdrestProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PaAdrestProcessModule, PaAdrestProcessQueryCtx, q_ctx);
}

void PaAdrestProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    SFTaskInitializer initializer;
    CDEBUG_LOG("exec PaAdrestProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    //exec_module_send("PaAdrestProcessModule", q_ctx);
    
    exec_module("PaAdrestProcessModule", q_ctx);
    return;
}

void PaAdrestProcessNode::end() {
    return;
}

}
}