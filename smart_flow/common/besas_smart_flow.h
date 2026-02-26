//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file besas_smart_flow.h
//  @author panzeshi(panzeshi@baidu.com)
//  @date 2023/07/26
//  @brief

#pragma once

#include <smart_flow.h>

#include "smart_flow_nodes_common.h"
#include "smart_flow_view.h"
#include "data_prepare_stra_node.h"
#include "main_stage_node.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include <environment.h>
#include "new_predictor_model_conf.yacl.h"
#include "yacl.h"

namespace feed {
namespace feedas {
#define DATA_PREPARE_PREDICT_PHASE_NAME "unified_predict_phase"
class DataPrepareStraSmartFlow {
public:
    static constexpr bool is_main_smart_flow = true;
    typedef im::smart_flow::SmartFlow<QueryContextMsg, AdMsg> SmartFlow;
    static constexpr char* SF_CONF_PATH = "./conf/smart_flow.conf";

    static int init_options(im::smart_flow::SmartFlowOptions* options) {
        if (options == nullptr) {
            CFATAL_LOG("options is nullptr");
            return -1;
        }
        options->name = "data_prepare_stra";
        options->user_graph_id = DATA_PREPARE_STRA;
        options->conf_path = SF_CONF_PATH;
        return 0;
    }

    static int register_lineage(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        sf->register_lineage<QueryContextMsg, AdMsg>();
        return 0;
    }

    static int register_point(SmartFlow* sf) {
        UNUSED(sf);
        // do nothing
        return 0;
    }

    static int add_node(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        
        SF_ADD_NODE(DataPrepareStraProcessBeforePredictorNode, DATA_PREPARE_STRA_PROCESS_BEFORE_PREDICTOR_NODE);
        // SF_ADD_NODE(DataPrepareStraMidPluginNode, DATA_PREPARE_STRA_MID_PLUGIN_NODE);
        // SF_ADD_NODE(DataPrepareStraAfterPluginNode, DATA_PREPARE_STRA_AFTER_PLUGIN_NODE);
        // SF_ADD_NODE(DataPrepareStraPredictorHandleRespNode, DATA_PREPARE_STRA_PREDICTOR_HANDLE_RESP_NODE);
        SF_ADD_NODE(DataPrepareStraEndNode, DATA_PREPARE_STRA_END_NODE);
        //读取配置循环增加q_node
        DataPrepareStraSmartFlow::add_predictor_q_node(sf);
        return 0;
    }

    static void add_predictor_q_node(SmartFlow* sf) {

        size_t phase_size = PD()->new_predictor_conf->new_predict_phases_size();
        const NewPredictPhase *_phases_conf = PD()->new_predictor_conf->get_new_predict_phases_by_key(DATA_PREPARE_PREDICT_PHASE_NAME);
        size_t model_size = _phases_conf->models_size();
        if (model_size > MAX_PREDICOR_MODEL_NUMS) {
            CFATAL_LOG("[sf_log] predictor_model_size %zu > %u max_num", model_size, MAX_PREDICOR_MODEL_NUMS);
        }
        CDEBUG_LOG("[sf_log] add_predoctor_in_sf phase size:%d", model_size);
        PD()->sf_data_prepare_predictor_models_name.resize(model_size);
        for (size_t m_idx = 0; m_idx < model_size; ++m_idx) {
            NewSeparateModelConf * model_conf = _phases_conf->mutable_models(m_idx);
            PD()->sf_data_prepare_predictor_models_name[m_idx].model_name = model_conf->model_name().c_str();
            PD()->sf_data_prepare_predictor_models_name[m_idx].m_idx = m_idx;

            //每个Q在图中的id为model在conf中配置的顺序加上一个offset
            const size_t predictor_node_id = m_idx + DATA_PREPARE_STRA_PREDICTOR_NODE_OFFSET;
            CDEBUG_LOG("[sf_log] predictor model run in sf, model_name:%s, predictor_node_id:%d", 
                    model_conf->model_name().c_str(), predictor_node_id);

            // if (model_conf->enabled() != 1) {
            //     continue;
            // }

            SF_ADD_DUP_NODE(DataPrepareStraPredictorNode, &(PD()->sf_data_prepare_predictor_models_name[m_idx]), predictor_node_id);
        }
        //TODO，将运行在sf中的model放在notice日志中
    }

    static int register_outviews(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        // 由工程控制的子图对外暴露接口
        // 推荐一个子图注册一个Out，整个子图作为一个完整的产出，将逻辑内敛
        // 如果有性能问题，可由工程调整子图的Out，smart flow也可支持多个Out
        sf->register_outviews<
            im::smart_flow::Out<DataPrepareStraProcessBeforePredictor>,
            im::smart_flow::Out<DataPrepareStraEnd>
            // TODO
            >();
        return 0;
    }
};

class BesasMainSmartFlow {
public:
    static constexpr bool is_main_smart_flow = true;
    typedef im::smart_flow::SmartFlow<QueryContextMsg, AdMsg> SmartFlow;
    static constexpr char* SF_CONF_PATH = "./conf/smart_flow.conf";

    static int init_options(im::smart_flow::SmartFlowOptions* options) {
        if (options == nullptr) {
            CFATAL_LOG("options is nullptr");
            return -1;
        }
        options->name = "besas_main_stage";
        options->user_graph_id = BESAS_GRAPH;
        options->conf_path = SF_CONF_PATH;
        options->smart_flow_type = im::smart_flow::SmartFlowType::ControlFlow;    //用controlflow调度
        return 0;
    }

    static int register_lineage(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        sf->register_lineage<QueryContextMsg, AdMsg>();
        return 0;
    }

    static int register_point(SmartFlow* sf) {
        UNUSED(sf);
        // do nothing
        return 0;
    }

    static int add_node(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        if (BesasMainSmartFlow::init_main_stage(sf) < 0) {
            CFATAL_LOG("init main stage failed");
            return -1;
        }

        // 注册结束节点
        sf->register_wait_node<ResponseProcessNode>();
        return 0;
    }

    // 在该函数中添加node，并设置node间依赖关系，besas的DAG调整可调整这个函数
    // 当前关键路径为：意图->UserEmbedding->proxy->strategy，在迭代关键路径的代码时一定要注意性能影响！！！
    static int init_main_stage(SmartFlow* sf) {
        // task声明
        // auto task_data_manager = SF_ADD_NODE(DataManagerNode, DATA_MANAGER_NODE);
        auto task_req_process = SF_ADD_NODE(ReqProcessNode, REQ_PROCESS_NODE);

        auto task_rtaserver_process = SF_ADD_NODE(RtaserverProcessNode, RTASERVER_PROCESS_NODE);
        auto task_feed_user_xbox_center = SF_ADD_NODE(FeedUserXboxCenterNode, FEED_USER_XBOX_CENTER_NODE);
        auto task_pa_bdrp_process = SF_ADD_NODE(PaBdrpProcessNode, PA_BDRP_PROCESS_NODE);
        auto task_redis_cluster_process = SF_ADD_NODE(RedisClusterProcessNode, REDIS_CLUSTER_PROCESS_NODE);
        auto task_intent_service_process = SF_ADD_NODE(IntentServiceProcessNode, INTENT_SERVICE_PROCESS_NODE);
        auto task_lite_search_redis_process = SF_ADD_NODE(LiteSearchRedisProcessNode, LITE_SEARCH_REDIS_PROCESS_NODE);
        auto task_near_line_process = SF_ADD_NODE(NearLineProcessNode, NEAR_LINE_PROCESS_NODE);
        auto task_lite_intent_service_send_process = SF_ADD_NODE(LiteIntentServiceSendProcessNode, LITE_INTENT_SERVICE_SEND_PROCESS_NODE);
        auto task_lite_intent_service_recv_process = SF_ADD_NODE(LiteIntentServiceRecvProcessNode, LITE_INTENT_SERVICE_RECV_PROCESS_NODE);

        auto task_sync_process = SF_ADD_NODE(UserSyncProcessNode, USER_SYNC_PROCESS_NODE);
        auto task_pds_userq_recv = SF_ADD_NODE(PdsUserqRecvNode, PDS_USERQ_RECV_NODE);

        auto task_redis_process = SF_ADD_NODE(RedisProcessNode, REDIS_PROCESS_NODE);
        auto task_pa_pre_process = SF_ADD_NODE(PaPreProcessNode, PA_PRE_PROCESS_NODE);
        auto task_user_embedding_process = SF_ADD_NODE(UserEmbeddingProcessNode, USER_EMBEDDING_PROCESS_NODE);
        auto task_xbox_center_process = SF_ADD_NODE(XboxCenterProcessNode, XBOX_CENTER_PROCESS_NODE);

        auto task_feed_proxy_start = SF_ADD_NODE(ProxyStartSyncNode, PROXY_START_SYNC_NODE);

        auto task_feed_proxy_process = SF_ADD_NODE(FeedProxyProcessNode, FEED_PROXY_PROCESS_NODE);
        // auto task_pat_process = SF_ADD_NODE(PatProcessNode, PAT_PROCESS_NODE);

        auto task_pa_adrest_process = SF_ADD_NODE(PaAdrestProcessNode, PA_ADREST_PROCESS_NODE);
        auto task_feed_adrest_xbox = SF_ADD_NODE(FeedAdrestXboxNode, FEED_ADREST_XBOX_NODE);
        auto task_adrest_process = SF_ADD_NODE(AdrestProcessNode, ADREST_PROCESS_NODE);

        auto task_adrest_sync = SF_ADD_NODE(AdrestSyncNode, ADREST_SYNC_NODE);

        auto task_pa_post_process = SF_ADD_NODE(PaPostProcessNode, PA_POST_PROCESS_NODE);
        auto task_redis_cluster_post_process = SF_ADD_NODE(RedisClusterPostProcessNode, REDIS_CLUSTER_POST_PROCESS_NODE);
        auto task_strategy_process = SF_ADD_NODE(StrategyProcessNode, STRATEGY_PROCESS_NODE);
        auto task_post_process = SF_ADD_NODE(PostProcessNode, POST_PROCESS_NODE);
        auto task_response_process = SF_ADD_NODE(ResponseProcessNode, RESPONSE_PROCESS_NODE);

        // 依赖关系
        // task_data_manager.precede(task_req_process);
        task_req_process.precede(task_rtaserver_process, task_lite_intent_service_send_process, task_feed_user_xbox_center, task_pa_bdrp_process,
                                 task_redis_cluster_process, task_intent_service_process, task_lite_search_redis_process, task_near_line_process);
        task_sync_process.succeed(task_feed_user_xbox_center, task_pa_bdrp_process, task_redis_cluster_process, task_intent_service_process, task_lite_search_redis_process, task_near_line_process);
        task_sync_process.precede(task_pds_userq_recv);
        task_pds_userq_recv.precede(task_redis_process, task_pa_pre_process, task_user_embedding_process, task_xbox_center_process);
        task_lite_intent_service_recv_process.succeed(task_lite_intent_service_send_process, task_pa_pre_process);
        task_feed_proxy_start.succeed(task_rtaserver_process, task_lite_intent_service_recv_process, task_redis_process, task_pa_pre_process, task_user_embedding_process, task_xbox_center_process);
        task_feed_proxy_start.precede(task_feed_proxy_process);
        task_feed_proxy_process.precede(task_pa_adrest_process, task_feed_adrest_xbox, task_adrest_process);
        // task_pat_process.precede(task_pa_adrest_process, task_feed_adrest_xbox, task_adrest_process);
        task_adrest_sync.succeed(task_pa_adrest_process, task_feed_adrest_xbox, task_adrest_process);
        task_adrest_sync.precede(task_pa_post_process);
        task_pa_post_process.precede(task_redis_cluster_post_process);
        task_redis_cluster_post_process.precede(task_strategy_process);
        task_strategy_process.precede(task_post_process);
        task_post_process.precede(task_response_process);
        return 0;
    }

    static int register_outviews(SmartFlow* sf) {
        if (sf == nullptr) {
            CFATAL_LOG("sf is nullptr");
            return -1;
        }
        // 未完待续
        // sf->register_outviews<>();
        return 0;
    }

    static int wait_sf_finish(std::shared_ptr<im::smart_flow::GraphInstance> graph_instance) {
        if (graph_instance) {
            if (!graph_instance->wait_node_finish<ResponseProcessNode>()) {
                CFATAL_LOG("wait main sf done failed");
                return -1;
            }
        } else {
            CFATAL_LOG("[sf_fatal] graph_instance is nullptr");
            return -1;
        }
        return 0;
    }
};

} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
