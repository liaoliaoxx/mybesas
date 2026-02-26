// Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved

#ifndef BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_RTASERVER_PROCESS_MODULE_H
#define BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_RTASERVER_PROCESS_MODULE_H

#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "data_manager_module.h"
#include "feedas_gflags.h"
#include "rtaserver-interface.pb.h"

namespace feed {
namespace feedas {

uint32_t get_os_major_version(const char* android_version);
class RtaserverProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("rtaserver process proc data initialize");
        return 0;
    }
};

class RtaserverProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    RtaserverProcessQueryCtx() :
        _is_rtaserver_valid(false), 
        _rtaserver_ip(""), 
        _rtaserver_req(nullptr), 
        _rtaserver_res(nullptr),
        _rtaserver_cntl(nullptr) {}
    ~RtaserverProcessQueryCtx() {}

    virtual int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _is_rtaserver_valid = false;
        _rtaserver_ip.clear();
        if (FLAGS_besas_enable_main_sf) {
            PROTOBUF_CLEAR_PTR(feed::rtaserver::RtaServerRequest, _rtaserver_req);
            PROTOBUF_CLEAR_PTR(feed::rtaserver::RtaServerResponse, _rtaserver_res);
        } else {
            _rtaserver_res = NULL;
            _rtaserver_req = NULL;
        }
        if (_rtaserver_cntl) {
            delete _rtaserver_cntl;
            _rtaserver_cntl = nullptr;
        }
        return 0;
    }

    bool is_rtaserver_valid() const {
        return _is_rtaserver_valid;
    }

    feed::rtaserver::RtaServerRequest* get_rtaserver_req() {
        return _rtaserver_req;
    }

    feed::rtaserver::RtaServerResponse* get_rtaserver_res() {
        return _rtaserver_res;
    }

    void record_notice_log(im::remix::QueryContext* q_ctx);

    friend class RtaserverProcessModule;
private:
    bool _is_rtaserver_valid;
    std::string _rtaserver_ip;
    feed::rtaserver::RtaServerRequest* _rtaserver_req;
    feed::rtaserver::RtaServerResponse* _rtaserver_res;
    im::rpc::GSTRpcController* _rtaserver_cntl;
};

class RtaserverProcessModule : public im::remix::PbrpcBaseModule {
public:
    RtaserverProcessModule(const std::string& identifier) : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(RtaserverProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(RtaserverProcessQueryCtx)

    virtual bool should_ignore(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t prepare_request(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(feed::rtaserver::RtaServerService_Stub, RtaServerRpc,
            feed::rtaserver::RtaServerRequest, feed::rtaserver::RtaServerResponse);
    virtual int enable_transport();
    int initialize_service(const im::remix::RemixConfUnit* module_conf_unit);
private:
    char _service_name_new[PATH_SIZE];
    int make_rtaserver_request(
            im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request);
    int make_rtaserver_interact_info(
            im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request);
    bool should_interact_rta_server(
            im::remix::QueryContext* q_ctx, const char* api_url, uint32_t rand_num, const bool& is_iad_credible);
    void set_rtaserver_ovlexp(
        im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);
    int set_extra_device_id(
        im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request, bool& is_update_device_id);
    int generate_ios_nodeviceid_key(im::remix::QueryContext* q_ctx, std::string& rta_ios_deviceid);
};

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_RTASERVER_PROCESS_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
