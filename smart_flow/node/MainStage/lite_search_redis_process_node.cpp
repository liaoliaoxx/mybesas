//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file lite_search_redis_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "litesearch_redis_process_module.h"

namespace feed {
namespace feedas {

bool LiteSearchRedisProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore LiteSearchRedisProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(LiteSearchRedisProcessModule, LiteSearchRedisProcessQueryCtx, q_ctx);
}

void LiteSearchRedisProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec LiteSearchRedisProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    
    exec_module("LiteSearchRedisProcessModule", q_ctx);
    return;
}

void LiteSearchRedisProcessNode::end() {
    return;
}

}
}