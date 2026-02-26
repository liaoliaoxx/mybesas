//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file redis_cluster_post_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "redis_cluster_post_process_module.h"

namespace feed {
namespace feedas {

bool RedisClusterPostProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore RedisClusterPostProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(RedisClusterPostProcessModule, RedisClusterPostProcessQueryCtx, q_ctx);
}

void RedisClusterPostProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec RedisClusterPostProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("RedisClusterPostProcessModule", q_ctx);
    return;
}

void RedisClusterPostProcessNode::end() {
    return;
}

}
}