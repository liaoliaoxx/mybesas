//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file redis_cluster_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "redis_cluster_process_module.h"

namespace feed {
namespace feedas {

bool RedisClusterProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore RedisClusterProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(RedisClusterProcessModule, RedisClusterProcessQueryCtx, q_ctx);
}

void RedisClusterProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec RedisClusterProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("RedisClusterProcessModule", q_ctx);
    return;
}

void RedisClusterProcessNode::end() {
    return;
}

}
}