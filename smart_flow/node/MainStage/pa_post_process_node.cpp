//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file pa_post_process_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "pa_post_process_module.h"
#include "adrest_process_module.h"

namespace feed {
namespace feedas {

bool PaPostProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("judge ignore PaPostProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(PaPostProcessModule, PaPostProcessQueryCtx, q_ctx);
}

void PaPostProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    // SFTaskInitializer initializer;
    CDEBUG_LOG("exec PaPostProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    // auto* pa_adrest_ctx = dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    // if (pa_adrest_ctx == nullptr) {
    //     CFATAL_LOG("PaAdrestProcessModule ctx is null");
    //     return;
    // }
    // if (pa_adrest_ctx->is_node_ignored() == false) {
    //     exec_module_recv("PaAdrestProcessModule", q_ctx);
    // }

    // auto adrest_ctx = dynamic_cast<AdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, AdrestProcessModule));
    // if (adrest_ctx == nullptr) {
    //     CFATAL_LOG("AdrestProcessModule ctx is null");
    //     return;
    // }
    // if (adrest_ctx->is_node_ignored() == false) {
    //     exec_module_recv("AdrestProcessModule", q_ctx);
    // }

    exec_module("PaPostProcessModule", q_ctx);
    return;
}

void PaPostProcessNode::end() {
    return;
}

}
}