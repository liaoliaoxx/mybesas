//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file user_embedding_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "user_embedding_process_module.h"

namespace feed {
namespace feedas {

bool UserEmbeddingProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore UserEmbeddingProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(UserEmbeddingProcessModule, UserEmbeddingProcessQueryCtx, q_ctx);
}

void UserEmbeddingProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec UserEmbeddingProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("UserEmbeddingProcessModule", q_ctx);
    return;
}

void UserEmbeddingProcessNode::end() {
    return;
}

}
}