//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file main_stage_node.h
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/19
//  @brief

#pragma once

#include <com_log.h>
#include <smart_flow.h>

#include "base_message.h"
#include "smart_flow_view.h"
#include "smart_flow_defines.h"
#include "smart_flow_util.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {

// Node只调度remix框架中的业务逻辑，并添加一些sf需要的逻辑，尽量不要在这里迭代！！！
// 为了处理变量的写冲突，提供三个同步节点ProxyStartSyncNode

struct DataManagerNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct ReqProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct RtaserverProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct FeedUserXboxCenterNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct PaBdrpProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct RedisClusterProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct IntentServiceProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct LiteSearchRedisProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct NearLineProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct LiteIntentServiceSendProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct LiteIntentServiceRecvProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct PdsUserqRecvNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct UserSyncProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct RedisProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct PaPreProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct UserEmbeddingProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct XboxCenterProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct ProxyStartSyncNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct FeedProxyProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

// struct PatProcessNode {
//     static bool skip(im::smart_flow::CFView<QryView> qry);
//     static void process(im::smart_flow::CFView<QryView> qry);
//     static void end();
// };

struct PaAdrestProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct FeedAdrestXboxNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct AdrestProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct AdrestSyncNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct PaPostProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct RedisClusterPostProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct StrategyProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct PostProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

struct ResponseProcessNode {
    static bool skip(im::smart_flow::CFView<QryView> qry);
    static void process(im::smart_flow::CFView<QryView> qry);
    static void end();
};

} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
