#include "remix_transport.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "redis_cluster_post_process_module.h"
#include "redis_cluster_process_module.h"
#include "redis_cluster_manager.h"
#include "feedas_adv_data.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_debugpf_api.h"
#include "pb_to_json.h"
#include "feedas_fengsui.h"
#include "feed_traffic.pb.h"

namespace feed {
namespace feedas {

#define MOD_NAME "RedisClusterPostProcessModule"

MODULE_REGISTER(RedisClusterPostProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;

void RedisClusterPostProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    return;
}

// 添加监控项
void RedisClusterPostProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::REDIS_CLUSTER_POST_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

int RedisClusterPostProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();
    return 0;
}

remix_ret_t RedisClusterPostProcessModule::register_conf() {
    RedisClusterPostProcessProcData* proc_data = get_proc_data();
    
    CWARNING_LOG("succ register redis_cluster_post_process_module conf");

    return REMIX_GO_ON;
}

remix_ret_t RedisClusterPostProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t RedisClusterPostProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::redis_cluster_post_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for redis_cluster_post_process");
    return REMIX_GO_ON;
}
remix_ret_t parse_bes_pv_response(int& bes_deviceid_pv,
        const std::string& redis_key, const baidu::rpc::RedisResponse& redis_response) {
    if (redis_response.reply_size() != 2) {
        CWARNING_LOG("wrong redis_response size");
        return REMIX_ERROR;
    }
    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response.reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key[%s] isn't in redis", redis_key.c_str());
        return REMIX_ERROR;
    }
    if (!first_reply.is_integer()) {
        CWARNING_LOG("expect key[%s] resply type integer, actual[%d]",  redis_key.c_str(), first_reply.type());
        return REMIX_ERROR;
    }
    CDEBUG_LOG("bes pv bdrp res type[%d] redis_key[%ld]", first_reply.type(), first_reply.integer());
    bes_deviceid_pv = first_reply.integer();
    CDEBUG_LOG("bes_deviceid_pv get ok!");

    return REMIX_GO_ON;
}
remix_ret_t cal_bes_pv_group(im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    if (!td.bes_deviceid_pv) {
        CWARNING_LOG("td bes_deviceid_pv error");
        return REMIX_ERROR;
    }
    int bes_deviceid_pv = td.bes_deviceid_pv;
    if (bes_deviceid_pv > 600) {
        td.bes_deviceid_pv_group10 = 60;
        td.bes_deviceid_pv_group100 = 6;
    }
    if (bes_deviceid_pv <= 600 && bes_deviceid_pv >= 0) {
        td.bes_deviceid_pv_group10 = bes_deviceid_pv / 10;
        td.bes_deviceid_pv_group100 = bes_deviceid_pv / 100;
    }
    CDEBUG_LOG("redis_cluster_post_process_module bes_deviceid_pv:[%d], bes_deviceid_pv_group10:[%d], bes_deviceid_pv_group100:[%d]",
            td.bes_deviceid_pv, td.bes_deviceid_pv_group10, td.bes_deviceid_pv_group100);
    return REMIX_GO_ON;
}
remix_ret_t cancel_bes_pv_response(im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    //发送失败，或者已经获取到了不需要再次获取
    if (td.bes_deviceid_pv_acquired) {
        CDEBUG_LOG("no need to execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        return REMIX_GO_ON;
    }
    CDEBUG_LOG("cancel recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());

    auto& controller = curr_ctx->_redis_cluster_controller;
    //丢弃请求结果
    baidu::rpc::StartCancel(controller.call_id());
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(controller.call_id());
    }
    td.bes_deviceid_pv_acquired = true;
    return REMIX_GO_ON;
}

remix_ret_t handle_bes_pv_response(im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
 
    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    //发送失败，或者已经获取到了不需要再次获取
    if (td.bes_deviceid_pv_acquired) {
        CDEBUG_LOG("no need to execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        return REMIX_ERROR;
    }
    try {
        bool ret = feed::feedbs::RedisClusterManager::instance()->recv_response(
        &curr_ctx->_redis_request, &curr_ctx->_redis_response, &curr_ctx->_redis_cluster_controller,
        &curr_ctx->_redis_cluster_elapse);
        if (ret) {
            parse_bes_pv_response(td.bes_deviceid_pv, curr_ctx->_pv_key, curr_ctx->_redis_response);
        } else {
            CWARNING_LOG("failed execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        }
        td.bes_deviceid_pv_acquired = true;
        if (g_switches_on(enable_bes_deviceid_pv_group)) {
            cal_bes_pv_group(q_ctx);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }
    return REMIX_GO_ON;
}

remix_ret_t RedisClusterPostProcessModule::handle_data(Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&MRI_REDIS_CLUSTER_POST_PROCESS);
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    if (!g_switches_on(enable_redis_cluster_async)) {
        CDEBUG_LOG("enable_redis_cluster_async is off, not enabled");
        return REMIX_GO_ON;
    }
    CDEBUG_LOG("enable_redis_cluster_async is on, need parse redis res");

    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    if (curr_ctx == nullptr) {
        CWARNING_LOG("RedisClusterProcessModule not find, skip");
        return REMIX_GO_ON;
    }
    if (!curr_ctx->_bes_pv_cache_send_succ) {
        CDEBUG_LOG("_bes_pv_cache_send_succ is not send, skip");
        return REMIX_GO_ON;
    }

    RedisClusterPostProcessProcData* proc_data = get_proc_data();
    RedisClusterPostProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (proc_data == nullptr || self_ctx == nullptr) {
        CFATAL_LOG("proc_data or self_ctx is NULL!");
        return REMIX_ERROR;
    }

    if (!g_switches_on(enable_empty_advlist_parse_bes_pv_response)) {
        ThreadData& td = TD(q_ctx);
        adv_list_t& advlist = td.original_advlist;

        if (advlist.empty()) {
            CDEBUG_LOG("advlist is empty or switch is off");
            cancel_bes_pv_response(q_ctx);
        } else {
            handle_bes_pv_response(q_ctx);
        }
    } else {
        handle_bes_pv_response(q_ctx);
    }

    CDEBUG_LOG("end redis_cluster_post_process_module handle data");

    return REMIX_GO_ON;
}

im::remix::remix_ret_t RedisClusterPostProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    UNUSED(env);
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    RedisClusterPostProcessQueryCtx* self_ctx = get_self_context(q_ctx);

    return im::remix::REMIX_GO_ON;
}

bool RedisClusterPostProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    if (!g_switches_on(enable_redis_cluster_async)) {
        CDEBUG_LOG("enable_redis_cluster_async is off, not enabled");
        return true;
    }
 
    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    if (curr_ctx == nullptr) {
        CWARNING_LOG("RedisClusterProcessModule not find, skip");
        return true;
    }
    if (!curr_ctx->_bes_pv_cache_send_succ) {
        CDEBUG_LOG("_bes_pv_cache_send_succ is not send, skip");
        return true;
    }

    CDEBUG_LOG("ignore check false, redis_cluster_post_process execute");

    return false;
}

#undef MOD_NAME

} // namespace feedas
} // namespace feed
