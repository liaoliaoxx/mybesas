/***************************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/

/**
 * @file lite_intentservice_client.h
 * @author keshuai(keshuai@baidu.com)
 * @date 2021/03/16 10:00:00
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_LITE_INTENTSERVICE_CLIENT_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_LITE_INTENTSERVICE_CLIENT_H

#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "pbrpc_module_data.h"
#include "intent_service.pb.h"
#include "kaiwu4nad_service.pb.h"
#include "common_data_struct.h"

namespace feed {
namespace feedas {

class LiteIntentServiceClientCtx : public im::remix::PbrpcModQueryContext {
public:
    LiteIntentServiceClientCtx() :
         _liteintentservice_request(nullptr), 
         _liteintentservice_response(nullptr), 
         _liteintentservice_cntl(nullptr) {}
    ~LiteIntentServiceClientCtx() {}
    virtual int init_context() {
        clear();
        return 0;
    }

    int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _intentservice_ip.clear();
        _is_intentservice_valid = false;
        if (FLAGS_besas_enable_main_sf) {
            PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllRequest, _liteintentservice_request);
            PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllResponse, _liteintentservice_response);
        } else {
            _liteintentservice_response = nullptr;
            _liteintentservice_request = nullptr;
        }
        if (_liteintentservice_cntl) {
            delete _liteintentservice_cntl;
            _liteintentservice_cntl = nullptr;
        }
        return 0;
    }

    bool is_intentservice_valid() const {
        return _is_intentservice_valid;
    }

    void record_notice_log(im::remix::QueryContext* q_ctx);

    std::string _intentservice_ip;
    bool _is_intentservice_valid;
    im::goldengate::intent::IntentAllResponse* _liteintentservice_response;
    im::goldengate::intent::IntentAllRequest* _liteintentservice_request;
    im::rpc::GSTRpcController* _liteintentservice_cntl;
};

class LiteIntentServiceClient : public im::remix::PbrpcBaseModule {
public:
    LiteIntentServiceClient(const std::string& identifier): PbrpcBaseModule(identifier) {
        snprintf(_request_message_name, sizeof(_request_message_name), "im.goldengate.intent.IntentAllRequest");
        snprintf(_response_message_name, sizeof(_response_message_name), "im.goldengate.intent.IntentAllResponse");
        snprintf(_service_name, sizeof(_service_name), "%s", FLAGS_lite_intent_service_name.c_str());
    }

    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx);

    LiteIntentServiceClientCtx* get_self_context(im::remix::QueryContext *q_ctx){
        return &_lite_intentservice_client_ctx;
    }

    void clear() {
        _lite_intentservice_client_ctx.clear();
    }

    im::remix::remix_ret_t async_send_request(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    im::remix::remix_ret_t async_recv_response(im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    DECLARE_RPC_SEND_REQUEST_METHOD(im::goldengate::intent::IntentService_Stub, get_intent_all,
            im::goldengate::intent::IntentAllRequest, im::goldengate::intent::IntentAllResponse);

private:
    int set_lookalike_item(const uap::proto::interface::UserBusinessTagItem& tag_item,
            int source, kaiwu::kaiwu4nad::UserProfile* lal_crowd);
    int fill_flow_info(im::remix::QueryContext* q_ctx, im::goldengate::intent::FlowInfo* flow_info);
    int fill_dmp_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::DMPRequest* dmp_request);
    int fill_idm_request(
            im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* intentservice_request);

    int make_lite_intentservice_request(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::IntentAllRequest* intentservice_request);
    int parse_lite_intentservice_response(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::IntentAllResponse* intentservice_response);
    void set_intentservice_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);
    void make_user_intention_item(const im::goldengate::intent::IntentEntityItem&, UserIntentionItem&);
    bool need_parse_feature_with_levelinfo(im::remix::QueryContext *q_ctx);

    LiteIntentServiceClientCtx _lite_intentservice_client_ctx;
};

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_LITE_INTENTSERVICE_CLIENT_H
