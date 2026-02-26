// //  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
// //  @file pat_process_node.cpp
// //  @author zhiyicheng(zhiyicheng@baidu.com)
// //  @date 2024/03/20
// //  @brief

// #include "main_stage_node.h"
// #include "pat_module.h"

// namespace feed {
// namespace feedas {

// bool PatProcessNode::skip(im::smart_flow::CFView<QryView> qry) {
//     CDEBUG_LOG("judge ignore PatProcessNode");
//     im::remix::QueryContext *q_ctx = qry->get_q_ctx();
//     NODE_SKIP(PatProcessModule, PatProcessQueryCtx, q_ctx);
// }

// void PatProcessNode::process(im::smart_flow::CFView<QryView> qry) {
//     CDEBUG_LOG("exec PatProcessNode");
//     im::remix::QueryContext *q_ctx = qry->get_q_ctx();
//     exec_module("PatProcessModule", q_ctx);
//     return;
// }

// void PatProcessNode::end() {
//     return;
// }

// }
// }