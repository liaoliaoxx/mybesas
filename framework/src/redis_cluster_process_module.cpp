/***************************************************************************
 *
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file src/redis_cluster_process_module.cpp
 * @author songxiaoming(com@baidu.com)
 * @date 2021-01-30 10:47:52
 * @brief call redis cache cluster service
 *
 **/

#include "predict_schema_extractor.h"
#include "redis_cluster_process_module.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "redis_cluster_manager.h"

namespace feed {
namespace feedas {
static const uint32_t SECONDS_OF_ONE_DAY = 60*60*24;
MODULE_REGISTER(RedisClusterProcessModule);

//===================RedisProcessProcData 区域================
int RedisClusterProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int RedisClusterProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

//===================RedisProcessQueryContext 区域================
int RedisClusterProcessQueryCtx::init_context() {
    CDEBUG_LOG("redis cluster process query ctx init context");
    _bes_pv_redis_get_send_succ = false;
    _bes_pv_redis_parse_succ = false;
    clear();
    return 0;
}

int RedisClusterProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int RedisClusterProcessQueryCtx::clear() {
    if (_bes_pv_redis_get_send_succ && !_bes_pv_redis_parse_succ) {
        //丢弃请求结果
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            baidu::rpc::Join(_redis_get_cluster_controller.call_id());
        }
        CDEBUG_LOG("_redis_get_cluster_controller send one but not recv");
    }
    ModBaseQueryContext::clear();
    //PROTOBUF_CLEAR(baidu::rpc::RedisRequest, _redis_request);
    _redis_request.Clear();
    _redis_get_request.Clear();
    PROTOBUF_CLEAR(baidu::rpc::RedisResponse, _redis_response);
    PROTOBUF_CLEAR(baidu::rpc::RedisResponse, _redis_get_response);
    _redis_cluster_controller.Reset();
    _redis_get_cluster_controller.Reset();
    _is_bes_pv_cache = false;
    _bes_pv_cache_send_succ = false;
    _bes_pv_redis_get_send_succ = false;
    _bes_pv_redis_parse_succ = false;
    _time_of_day.clear();
    _redis_cluster_elapse = 0;
    _redis_get_cluster_elapse = 0;
    _pv_key.clear();
    CDEBUG_LOG("redis cluster process query ctx clear");
    return 0;
}

void RedisClusterProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    RedisClusterProcessQueryCtx* redis_cluster_ctx =
        dynamic_cast<RedisClusterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    if (redis_cluster_ctx == NULL) {
        CWARNING_LOG("redis_cluster_ctx is null");
        return;
    }
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("pv=%s|%d|%d|%ld ",
            redis_cluster_ctx->_time_of_day.c_str(), td.bes_deviceid_pv,
            redis_cluster_ctx->_redis_response.reply_size(), redis_cluster_ctx->_redis_cluster_elapse);
    return;
}

void RedisClusterProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::REDIS_CLUSTER_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

im::remix::remix_ret_t RedisClusterProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::redis_cluster_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for redis_cluster_process");
    return im::remix::REMIX_GO_ON;
}

bool RedisClusterProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    if (NULL == env || NULL == q_ctx) {
        CWARNING_LOG(" check env/q_ctx null failed");
        return true;
    }
    ThreadData& td = TD(q_ctx);
    if (!FLAGS_enable_redis_cluster) {
        td.need_redis_cluster_update = false;
        CDEBUG_LOG("enable_redis_cluster is off, not request redis cluster");
        return true;
    }
    //redis集群异步在strategy极端或者redis集群在module内处理都不开启的时候，跳过请求
    if (!g_switches_on(enable_redis_cluster_async) && !g_switches_on(enable_redis_cluster)) {
        CDEBUG_LOG("enable_redis_cluster is off, no need request redis cluster");
        td.need_redis_cluster_update = false;
        return true;
    }
    const aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.device_id == NULL || aspreq_data.device_id[0] == '\0') {
        CDEBUG_LOG("device_id empty, skip redis cluster process");
        td.need_redis_cluster_update = false;
        return true;
    }
    CDEBUG_LOG("need_redis_cluster_update is on, request redis cluster");
    return false;
}

im::remix::remix_ret_t RedisClusterProcessModule::prepare_request(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&MRI_REDIS_CLUSTER_REQ_PROCESS);
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    if (!td.need_redis_cluster_update) {
        CDEBUG_LOG("skip redis cluster process");
        return im::remix::REMIX_GO_ON;
    }

    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    try {
        struct tm _tm;
        time_t t = time(0);
        char tmp[32] = {0};
        strftime(tmp, sizeof(tmp), "%Y-%m-%d", (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t)));
        curr_ctx->_pv_key = std::string(td.aspreq_data.device_id) + "_" + tmp;
        if (FLAGS_qa_redis_key_seperate) {
            const std::string& qa_redis_key_suffix = PD()->global_params_conf->qa_redis_key_suffix();
            curr_ctx->_pv_key = curr_ctx->_pv_key + "_" + qa_redis_key_suffix;
            CDEBUG_LOG("qa_redis_key_suffix change key [%s]", curr_ctx->_pv_key.c_str());
        }
        curr_ctx->_time_of_day = tmp;
        curr_ctx->_is_bes_pv_cache = true;
        if (g_switches_on(enable_redis_get_device_pv)) {
            bool get_ret = feed::feedbs::RedisClusterManager::instance()->get_send(
                td.aspreq_data.device_id, curr_ctx->_pv_key.c_str(), 
                &curr_ctx->_redis_get_request,
                &curr_ctx->_redis_get_response, &curr_ctx->_redis_get_cluster_controller,
                true);
            if (get_ret) {
                curr_ctx->_bes_pv_redis_get_send_succ = true;
                CDEBUG_LOG("success execute get_send redis_pv_key[%s], time_of_day[%s]",
                curr_ctx->_pv_key.c_str(), curr_ctx->_time_of_day.c_str());
            } else {
                CWARNING_LOG("failed execute get_send redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
            }
        }
        bool ret = feed::feedbs::RedisClusterManager::instance()->incr_and_expire_send(
                td.aspreq_data.device_id, curr_ctx->_pv_key.c_str(), SECONDS_OF_ONE_DAY, 
                &curr_ctx->_redis_request,
                &curr_ctx->_redis_response, &curr_ctx->_redis_cluster_controller,
                true);
        if (ret) {
            curr_ctx->_bes_pv_cache_send_succ = true;
            CDEBUG_LOG("success execute incr_and_expire_send redis_pv_key[%s], time_of_day[%s]",
            curr_ctx->_pv_key.c_str(), curr_ctx->_time_of_day.c_str());
        } else {
            CWARNING_LOG("failed execute incr_and_expire_send redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::out_of_range& cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    }  catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RedisClusterProcessModule::handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    if (g_switches_on(enable_redis_cluster_async)) {
        CDEBUG_LOG("skip handle_response process");
        return im::remix::REMIX_GO_ON;
    } else if (g_switches_on(enable_redis_cluster)) {
        return handle_sync_response(env, q_ctx);
    }
    CDEBUG_LOG("skip redis cluster process");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RedisClusterProcessModule::handle_sync_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&MRI_REDIS_CLUSTER_RSP_PROCESS);

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    if (!td.need_redis_cluster_update) {
        CDEBUG_LOG("skip redis cluster process");
        return im::remix::REMIX_GO_ON;
    }
    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    CDEBUG_LOG("begin RedisClusterProcessModule handle_response");
    if (!curr_ctx->_bes_pv_cache_send_succ) {
        CDEBUG_LOG("no need to execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        return im::remix::REMIX_GO_ON;
    }
    try {
        bool ret = feed::feedbs::RedisClusterManager::instance()->recv_response(
        &curr_ctx->_redis_request, &curr_ctx->_redis_response, &curr_ctx->_redis_cluster_controller,
        &curr_ctx->_redis_cluster_elapse);
        if (ret) {
            ret = parse_bes_pv_response(q_ctx, curr_ctx->_pv_key, curr_ctx->_redis_response);
            if (ret) {
                CDEBUG_LOG("success execute parse_bes_pv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
            } else {
                CDEBUG_LOG("failed execute parse_bes_pv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
            }
        } else {
            CWARNING_LOG("failed execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        }
        if (g_switches_on(enable_bes_deviceid_pv_group)) {
            ret = cal_bes_pv_group(q_ctx);
            if (ret) {
                CDEBUG_LOG("success execute cal_bes_pv_group in redis_cluster_process_module: redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
            } else {
                CDEBUG_LOG("failed execute cal_bes_pv_group in redis_cluster_process_module: redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }
    CDEBUG_LOG("end RedisClusterProcessModule handle_response");

    return im::remix::REMIX_GO_ON;
}

bool RedisClusterProcessModule::parse_bes_pv_response(im::remix::QueryContext* q_ctx,
        const std::string& redis_key, const baidu::rpc::RedisResponse& redis_response) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return false;
    }
    ThreadData& td = TD(q_ctx);
    if (redis_response.reply_size() != 2) {
        CWARNING_LOG("wrong redis_response size");
        return false;
    }
    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response.reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key[%s] isn't in redis", redis_key.c_str());
        return false;
    }
    if (!first_reply.is_integer()) {
        CWARNING_LOG("expect key[%s] resply type integer, actual[%d]",  redis_key.c_str(), first_reply.type());
        return false;
    }
    CDEBUG_LOG("parse_bes_pv_response redis reply type[%d] redis_key[%ld]", first_reply.type(), first_reply.integer());
    td.bes_deviceid_pv = first_reply.integer();

    return true;
}

bool RedisClusterProcessModule::cal_bes_pv_group(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return false;
    }
    ThreadData& td = TD(q_ctx);
    if (!td.bes_deviceid_pv) {
        CWARNING_LOG("td bes_deviceid_pv error");
        return false;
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
    CDEBUG_LOG("redis_cluster_process_module bes_deviceid_pv:[%d], bes_deviceid_pv_group10:[%d], bes_deviceid_pv_group100:[%d]",
            td.bes_deviceid_pv, td.bes_deviceid_pv_group10, td.bes_deviceid_pv_group100);
    return true;
}

int RedisClusterProcessModule::expect_run_time() {
    uint32_t redis_cluster_process_expect_run_time = PD()->global_params_conf->redis_cluster_process_expect_run_time();
    CDEBUG_LOG("get redis_cluster_process_expect_run_time: %u ms", redis_cluster_process_expect_run_time);
    if (redis_cluster_process_expect_run_time > 0) {
        CDEBUG_LOG("return redis_cluster_process_expect_run_time[%u] by setting", redis_cluster_process_expect_run_time);
        return redis_cluster_process_expect_run_time;
    } else {
        CDEBUG_LOG("return redis_cluster_process_expect_run_time by default 0");
        return 0;
    }
}

}
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
