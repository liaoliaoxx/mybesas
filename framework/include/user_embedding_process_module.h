// Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_USER_EMBEDDING_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_USER_EMBEDDING_PROCESS_MODULE_H

#include <cmath>
#include <vector>
#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_defines.h"
#include "feedas_adv_data.h"
#include "feedas_gflags.h"
#include "predictor_api.h"
#include "predictor_if.idl.h"
#include "control_header.idl.h"
#include "ums_process_module.h"
#include "feeduserq_if.pb.h"
#include "eureka_user_session_interface.pb.h"
#include "data_manager_module.h"
#include "xbox_parallel_request_manager.h"

namespace baidu {
namespace paddle_serving {
namespace sdk_cpp {

class Predictor;

}
}
}

namespace feed {
namespace feedas {

struct ann_search_query {
    std::string query;
    int32_t branch;
    feeduserq_if::FeedUserqRes query_emb;
};
    
struct ann_search_item {
    std::string query;
    int32_t branch;
};

enum ann_key_type {
    ANN_CONTENT_TITLE  = 1,
    ANN_SEARCH_SESSION = 2,
    ANN_FEED_SESSION   = 3,
    ANN_NUM
};

class UserEmbeddingProcessProcData : public im::remix::ModBaseProcData {
public:
    int initialize(const im::remix::RemixConfUnit *module_conf_unit);

    const char * get_conf_item_to_item_advec() {
        return _conf_item_to_item_advec;
    }

private:
    friend class UserEmbeddingProcessModule;
    char _conf_item_to_item_advec[50];
};

class UserEmbeddingProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    UserEmbeddingProcessQueryCtx();
    ~UserEmbeddingProcessQueryCtx();

    int init_context();
    int clear();
    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* qctx);
    // 添加指标测试
    void record_index_log(im::remix::QueryContext* qctx);

    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    std::vector<ann_search_query> _ann_search_query;
    im::remix::timer_t _predictor_wait_time;
    im::remix::remix_ret_t _sess_embd_prep_ret;
    baidu::paddle_serving::sdk_cpp::Predictor* _predictor;

    friend class UserEmbeddingProcessModule;

private:
    baidu::paddle_serving::predictor::dnn::RequestData _sess_embd_req;
    baidu::paddle_serving::predictor::dnn::ResponseData _sess_embd_res;
    bool _is_sess_embed_effected;
    char _predictor_itp_header_buff[PREDICTOR_OVLEXP_MAX_LEN];
};

class UserEmbeddingProcessModule : public im::remix::UpstreamBaseModule {
public:
    explicit UserEmbeddingProcessModule(const std::string& identifier)
        : UpstreamBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UserEmbeddingProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UserEmbeddingProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();

    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual int expect_run_time();
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t send_request(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t wait_response(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual void close_rpc_channel(im::remix::QueryContext *q_ctx) {}

    bool need_ann_search_process(
            im::remix::QueryContext *q_ctx,
            const conf::AnnSrcConfig* &ann_src_config);
    int fill_emb_query(im::remix::QueryContext *q_ctx, const conf::AnnSrcConfig* src_config);
    int get_ann_data(im::remix::QueryContext *q_ctx);
    int get_query_list(im::remix::QueryContext *q_ctx, 
            const conf::SearchSelector* search_selector_conf);
    int get_content_title_keys(im::remix::QueryContext *q_ctx,
            const conf::SearchSelector* search_selector_conf,
            std::vector<std::string>& key_list);
    int get_session_query_keys(im::remix::QueryContext *q_ctx,
            const conf::SearchSelector* search_selector_conf,
            std::vector<std::string>& key_list);
    bool check_query_str(std::string query);


    virtual im::remix::remix_ret_t init_monitor_item();
    
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

        if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
            if (TD(q_ctx).elastic_manager.skip_module(feedas_feed::IGNORE_EMBEDDING)) {
                CDEBUG_LOG("elastic_ignore_downstream is [%lu], ignore userembedding module",
                        TD(q_ctx).elastic_manager.elastic_ignore_downstream());
                return true;
            }
        } else if (g_switches_on(tu_ignore_feedas_module)) {
            if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_USEREMBEDDING) {
                CDEBUG_LOG("ignore_feedas_module is [%u], ignore userembedding module",
                        TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
                return true;
            }
        }

        if (g_switches_on(enable_skip_user_embedding) && TD(q_ctx).adv_cache_type != 0) {
            CDEBUG_LOG("use cache results, ignore userembedding module");
            return true;
        }

        if (FLAGS_use_user_embedding) {
            CDEBUG_LOG("use_user_embedding is on, request user embedding");
            return false;
        }
        if (FLAGS_use_session_embedding && g_switches_on(use_session_embedding)) {
            CDEBUG_LOG("use_session_embedding is on, request user embedding");
            return false;
        }
        CDEBUG_LOG("use_user_embedding is off, not request user embedding");
        return true;
    }

public:
    // Module 禁止成员变量

private:
    // predictor API

    bool is_valid_sess_embd_request(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx) {
        if (env == NULL || q_ctx == NULL) {
            CFATAL_LOG("env or q_ctx is NULL, will return invalid.");
            return false;
        }
        if (FLAGS_use_session_embedding && g_switches_on(use_session_embedding)) {
            if (is_src_in_config(PD()->global_params_conf->print_asq_ed_srcids(),
                                 TD(q_ctx).aspreq_data.src_id[0])) {
                return true;
            }
        }
        return false;
    }

    im::remix::remix_ret_t prepare_session_embed_req(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx,
                baidu::paddle_serving::sdk_cpp::Predictor* predictor);
    im::remix::remix_ret_t handle_session_embed_res(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx,
                baidu::paddle_serving::sdk_cpp::Predictor* predictor);
    
    im::remix::remix_ret_t pack_itp_header(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

    im::remix::remix_ret_t pack_sess_request_data(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);
    im::remix::remix_ret_t unpack_sess_response_data(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

};

} // namespace as
} // namespace feed

#endif // APPDEMO_RD_CODE_INCLUDE_USER_EMBEDDING_PROCESS_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */

