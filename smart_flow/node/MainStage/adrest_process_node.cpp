//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file adrest_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "adrest_process_module.h"

namespace feed {
namespace feedas {

bool AdrestProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore AdrestProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(AdrestProcessModule, AdrestProcessQueryCtx, q_ctx);
}

void AdrestProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec AdrestProcessNode");
    // SFTaskInitializer initializer;
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module_send("AdrestProcessModule", q_ctx);
    // exec_module("AdrestProcessModule", q_ctx);
    return;
}

void AdrestProcessNode::end() {
    return;
}

}
}