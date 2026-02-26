//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file smart_flow_nodes_common.h
//  @author panzeshi(panzeshi@baidu.com)
//  @date 2023/07/26
//  @brief

#pragma once

#include <smart_flow.h>

namespace feed {
namespace feedas {
    
    //！！nodeid的号不能随意更换，因为和trochi_index_xxx中的nodeid强相关
    enum NodeUserId
    {
        DATA_PREPARE_STRA_NOT_NODE = 0,
        DATA_PREPARE_STRA_PRE_PLUGIN_NODE = 1,
        DATA_PREPARE_STRA_PROCESS_BEFORE_PREDICTOR_NODE = 2,
        DATA_PREPARE_STRA_MID_PLUGIN_NODE = 3,
        DATA_PREPARE_STRA_PREDICTOR_HANDLE_RESP_NODE = 4,
        DATA_PREPARE_STRA_AFTER_PLUGIN_NODE = 5,
        DATA_PREPARE_STRA_END_NODE = 6,
        // besas主图
        DATA_MANAGER_NODE = 7,
        REQ_PROCESS_NODE = 8,
        RTASERVER_PROCESS_NODE = 9,
        FEED_USER_XBOX_CENTER_NODE = 10,
        PA_BDRP_PROCESS_NODE = 11,
        REDIS_CLUSTER_PROCESS_NODE = 12,
        INTENT_SERVICE_PROCESS_NODE = 13,
        LITE_SEARCH_REDIS_PROCESS_NODE = 14,
        NEAR_LINE_PROCESS_NODE = 15,
        LITE_INTENT_SERVICE_SEND_PROCESS_NODE = 16,
        LITE_INTENT_SERVICE_RECV_PROCESS_NODE = 17,
        USER_SYNC_PROCESS_NODE = 18,
        PDS_USERQ_RECV_NODE = 19,
        REDIS_PROCESS_NODE = 20,
        PA_PRE_PROCESS_NODE = 21,
        USER_EMBEDDING_PROCESS_NODE = 22,
        XBOX_CENTER_PROCESS_NODE = 23,
        PROXY_START_SYNC_NODE = 24,
        FEED_PROXY_PROCESS_NODE = 25,
        PAT_PROCESS_NODE = 26,
        PA_ADREST_PROCESS_NODE = 27,
        FEED_ADREST_XBOX_NODE = 28,
        ADREST_PROCESS_NODE = 29,
        ADREST_SYNC_NODE = 30,
        PA_POST_PROCESS_NODE = 31,
        REDIS_CLUSTER_POST_PROCESS_NODE = 32,
        STRATEGY_PROCESS_NODE = 33,
        POST_PROCESS_NODE = 34,
        RESPONSE_PROCESS_NODE = 35,
    };

    enum GraphBatchNodeOffset
    {
        DATA_PREPARE_STRA_PREDICTOR_NODE_OFFSET = 10000, //10000-10200数字段为策略阶段请求观星Q预留node_id段[data_prepare图]
    };

    enum SmartFlowGraphID
    {
        DATA_PREPARE_STRA = 1,
        BESAS_GRAPH = 2,
    };

    static const uint32_t MAX_PREDICOR_MODEL_NUMS = 195;

#define SF_ADD_NODE(node_class, node_uid) \
    sf->add<node_class>(node_uid);

#define SF_ADD_DUP_NODE(node_class, node_name, node_uid) \
    sf->add_dup<node_class>(node_name, node_uid);

} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
