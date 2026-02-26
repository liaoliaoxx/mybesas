// //  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
// //  @file sync_process_node.cpp
// //  @author zhiyicheng(zhiyicheng@baidu.com)
// //  @date 2024/04/11
// //  @brief

#include "main_stage_node.h"
#include "intentservice_process_module.h"
#include "xboxcenter_process_module.h"

namespace feed {
namespace feedas {

bool UserSyncProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
    return false;
}

void UserSyncProcessNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec UserSyncProcessNode");
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();


    auto* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == nullptr) {
        CFATAL_LOG("IntentServiceProcessModule ctx is null");
        return;
    }
    if (intent_ctx->is_node_ignored() == false) {
        exec_module_recv("IntentServiceProcessModule", q_ctx);
    }
    
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);

    return;
}

void UserSyncProcessNode::end() {
    return;
}

}
}
