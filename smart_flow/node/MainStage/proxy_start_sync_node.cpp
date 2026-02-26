//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file feed_proxy_start_node.cpp
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/04/15
//  @brief

#include "main_stage_node.h"

namespace feed {
namespace feedas {

bool ProxyStartSyncNode::skip(im::smart_flow::CFView<QryView> qry) {
    return false;
}

void ProxyStartSyncNode::process(im::smart_flow::CFView<QryView> qry) {
    CDEBUG_LOG("exec ProxyStartSyncNode");
    return;
}

void ProxyStartSyncNode::end() {
    return;
}

}
}