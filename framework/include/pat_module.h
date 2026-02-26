#pragma once
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "feedpat.pb.h"
#include "pat_client.h"

namespace feed {
namespace feedas {

class PatProcessProcData : public im::remix::ModBaseProcData {
public:
    PatProcessProcData() {}
    ~PatProcessProcData() {}

    int initialize(const im::remix::RemixConfUnit* module_conf_unit);

private:

};

class PatProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    PatProcessQueryCtx() : _pat_request(nullptr) {
        for (int i = 0; i < MAX_PAT_SHARD_NUM; ++i) {
            _pat_response[i] = nullptr;
            _pat_cntl[i] = nullptr;
        }
    }
    ~PatProcessQueryCtx() {}
    int init_context();
    int clear();
    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* q_ctx);

    im::feedpat::interface::FeedpatRequest* _pat_request;
    im::feedpat::interface::FeedpatResponse* _pat_response[MAX_PAT_SHARD_NUM];
    im::rpc::GSTRpcController* _pat_cntl[MAX_PAT_SHARD_NUM];
    
    friend class PatProcessModule;
};

class PatProcessModule : public im::remix::PbrpcBaseModule {
public:
    explicit PatProcessModule(const std::string& identifier)
        : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PatProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PatProcessQueryCtx)

    int initialize_service(const im::remix::RemixConfUnit* module_conf_unit);
    int enable_transport();
    
    im::remix::remix_ret_t prepare_request(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

    im::remix::remix_ret_t handle_response(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    virtual int expect_run_time();
    
    virtual im::remix::remix_ret_t init_monitor_item();

    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(im::feedpat::interface::FeedpatService_Stub, 
            search, im::feedpat::interface::FeedpatRequest, 
            im::feedpat::interface::FeedpatResponse);


private:

    // Module 禁止成员变量
};

} // namespace feedas
} // namespace feed
