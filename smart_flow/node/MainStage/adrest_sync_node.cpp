//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file adrest_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "adrest_process_module.h"

namespace feed {
namespace feedas {

bool AdrestSyncNode::skip(im::smart_flow::CFView<QryView> qry) {
    return false;
}

void AdrestSyncNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec AdrestSyncNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    auto* adrest_ctx = dynamic_cast<AdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, AdrestProcessModule));
    if (adrest_ctx == nullptr) {
        CFATAL_LOG("AdrestProcessModule ctx is null");
        return;
    }
    if (adrest_ctx->is_node_ignored() == false) {
        exec_module_recv("AdrestProcessModule", q_ctx);
    }
    return;
}

void AdrestSyncNode::end() {
    return;
}

}
}