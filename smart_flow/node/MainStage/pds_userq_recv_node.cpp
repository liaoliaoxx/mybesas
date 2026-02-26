//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file pds_userq_recv_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "pdsuserq_recv_module.h"

namespace feed {
namespace feedas {

bool PdsUserqRecvNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PdsUserqRecvNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PdsUserqRecvModule, PdsUserqRecvQueryCtx, q_ctx);
}

void PdsUserqRecvNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec PdsUserqRecvNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("PdsUserqRecvModule", q_ctx);
    return;
}

void PdsUserqRecvNode::end() {
    return;
}

}
}