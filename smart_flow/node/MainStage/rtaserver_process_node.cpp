//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file rtaserver_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "rtaserver_process_module.h"

namespace feed {
namespace feedas {

bool RtaserverProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore RtaserverProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(RtaserverProcessModule, RtaserverProcessQueryCtx, q_ctx);
}

void RtaserverProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec RtaserverProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("RtaserverProcessModule", q_ctx);
    return;
}

void RtaserverProcessNode::end() {
    return;
}

}
}