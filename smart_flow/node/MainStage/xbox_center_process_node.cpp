//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file xbox_center_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "xboxcenter_process_module.h"

namespace feed {
namespace feedas {

bool XboxCenterProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore XboxCenterProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(XboxCenterProcessModule, XboxCenterProcessQueryCtx, q_ctx);
}

void XboxCenterProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec XboxCenterProcessNode");
    SFTaskInitializer initializer;
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("XboxCenterProcessModule", q_ctx);
    return;
}

void XboxCenterProcessNode::end() {
    return;
}

}
}