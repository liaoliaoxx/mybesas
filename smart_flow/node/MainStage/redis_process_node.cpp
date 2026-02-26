//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file redis_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "redis_process_module.h"

namespace feed {
namespace feedas {

bool RedisProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore RedisProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(RedisProcessModule, RedisProcessQueryCtx, q_ctx);
}

void RedisProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec RedisProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("RedisProcessModule", q_ctx);
    return;
}

void RedisProcessNode::end() {
    return;
}

}
}