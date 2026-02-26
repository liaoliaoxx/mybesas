#pragma once

#include <openssl/evp.h>
#include "remix_pub.h"
#include "upstream_base_module.h"
#include "data_manager_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "pa_bdrp_context.h"
#include "pa_common_types.pb.h"
#include "pa_dict.pb.h"

namespace feed {
namespace feedas {

class PaBdrpProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("pa_bdrp_process proc data initialize");
        return 0;
    }

}; // class PaBdrpProcessProcData

class PaBdrpProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    virtual int init_context() {
        if (FLAGS_move_pa_bdrp_to_upin_phase) {
            ex_rt.init();
            evp_ctx = EVP_MD_CTX_create();
            clear();
        }

        CDEBUG_LOG("pa_bdrp_process query ctx init context succ");
        return 0;
    }

    virtual int clear();
    
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    bool valid_pa_flow() const {
        return pa_adslot_item != NULL && is_valid_pa_flow;
    }
    
public:
    int build_request_ctx(im::remix::QueryContext* q_ctx);

    const PaAdSlotItem* pa_adslot_item = nullptr;
    bool is_valid_pa_flow = false;

    // bdrp 相关
    ExRtContext ex_rt;
    EVP_MD_CTX* evp_ctx = nullptr; // 加密用
    std::string normalized_device_id;
    std::string md5_device_id;
    std::string base64_device_id;

}; // class PaBdrpProcessQueryCtx

class PaBdrpProcessModule : public im::remix::UpstreamBaseModule {
public:
    PaBdrpProcessModule(const std::string& identifier): UpstreamBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PaBdrpProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PaBdrpProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf() { return im::remix::REMIX_GO_ON; }
    virtual im::remix::remix_ret_t register_dict() { return im::remix::REMIX_GO_ON; }
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);

public:
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx);
    virtual int expect_run_time();

// not use
public:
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

private:
    int _encrypt_device_id(im::remix::QueryContext* q_ctx);
    void _normalize_device_id(im::remix::QueryContext* q_ctx);
    bool _parse_bes_device_id_type(im::remix::QueryContext* q_ctx);
    void _parse_device_id(im::remix::QueryContext* q_ctx);
    int _parse_md5_str_to_uint8(const std::string& device_id, int buf_len, unsigned char* buf);

}; 

} // namespace feedas
} // namespace feed
