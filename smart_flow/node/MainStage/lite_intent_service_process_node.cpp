//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file lite_intent_service_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "liteintentservice_send_process_module.h"
#include "liteintentservice_recv_process_module.h"

namespace feed {
namespace feedas {

bool LiteIntentServiceSendProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore LiteIntentServiceProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(LiteIntentServiceSendProcessModule, LiteIntentServiceSendProcessQueryCtx, q_ctx);
}

void LiteIntentServiceSendProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec LiteIntentServiceProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    exec_module("LiteIntentServiceSendProcessModule", q_ctx);
    return;
}

void LiteIntentServiceSendProcessNode::end() {
    return;
}

bool LiteIntentServiceRecvProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore LiteIntentServiceRecvProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(LiteIntentServiceSendProcessModule, LiteIntentServiceSendProcessQueryCtx, q_ctx);
}

void LiteIntentServiceRecvProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec LiteIntentServiceRecvProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    exec_module("LiteIntentServiceRecvProcessModule", q_ctx);
    return;
}

void LiteIntentServiceRecvProcessNode::end() {
    return;
}

}
}