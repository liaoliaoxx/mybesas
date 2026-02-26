//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file data_manager_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/20
//  @brief

#include "main_stage_node.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {

bool DataManagerNode::skip(im::smart_flow::CFView<QryView> qry) {
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();
    NODE_SKIP(DataManagerModule, DataManagerQueryCtx, q_ctx);
}

void DataManagerNode::process(im::smart_flow::CFView<QryView> qry) {
    im::remix::QueryContext *q_ctx = qry->get_q_ctx();

    exec_module("DataManagerModule", q_ctx);
    return;
}

void DataManagerNode::end() {
    return;
}

}
}