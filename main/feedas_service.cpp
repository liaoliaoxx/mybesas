// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: bes_main.cpp
// Create time: 2022-03-03
// Description: 

#include "bvar/bvar.h"
#include "bthread/task_group.h"
#include <bthread.h>
#include <remix_reloader.h>
#include <remix_signal.h>
#include <remix.h>
#include <remix_config_api.h>
#include <environment.h>
#include <query_context.h>
#include <base/comlog_sink.h>
#include <bes_proxy_nanoservice.h>
#include "comlog/comlog.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"
#include "request_dispatcher.h"
#include "feedas_process_data.h"
#include "req_process_module.h"
#include "sonar/libtrace/libtrace.h"
#include "feedas_flow_control_manager.h"
#include "nl_redis_writer.h"
#include "bes/nl/handler.h"
#include "bes/nl/manager.h"
#include "feedas_mri_trace.h"
#include "besas_smart_flow.h"

#include "GSTRpcChannel.h"
#include "GSTRpcController.h"
#include "GSTransport.h"
#include "GSTransportManager.h"

DECLARE_bool(use_baidu_rpc);
DECLARE_bool(yacl_dump);
DECLARE_bool(enable_nshead_service_bthread_timeout);
DECLARE_int32(nshead_service_bthread_timeout_us);
DECLARE_int32(modify_xbox_mempool_block_size);
DEFINE_string(dump_yacl_params_file, "./data/yacl_ovlexp_list", "dumping yacl params file name");

namespace feed::feedas {

extern void print_ovlexp_in_stack_trace(std::fstream*);

extern const char *app_name();
extern const char *version_id();
extern const char *server_built();

__thread im::remix::QueryContext* g_thrd_data = NULL;
__thread bool g_thrd_init_succ = false;

void start_fn();

static const size_t MAX_SEARCHID_LEN = 128;

struct QueryContextDeleter {
    void operator()(im::remix::QueryContext* q_ctx) {
        if (q_ctx) {    
            q_ctx->clear();
            SessionPool<im::remix::QueryContext>::instance()->return_session(q_ctx);
            g_thrd_data = NULL;
            _g_feedas_search_id = NULL;
            _g_feedas_search_id_uint64 = 0;
        }
    }
};

typedef std::unique_ptr<im::remix::QueryContext, QueryContextDeleter> ScopedSession;

int init_query_context_pool(im::remix::Environment *env) {
    std::vector<ScopedSession> sessions(FLAGS_query_context_num_in_pool);
    for (int i = 0; i < FLAGS_query_context_num_in_pool; ++i) {
        sessions[i].reset(
                SessionPool<im::remix::QueryContext>::instance()->get_session());
        if (!sessions[i]) {
            CFATAL_LOG("Failed to create QueryContext!");
            return -1;
        }
        im::remix::ModuleMgr *mod_mgr = env->_module_mgr;
        if (mod_mgr == NULL)  {
            CFATAL_LOG("mod_mgr null return directly");
            return -1;
        }
        
        yacl::YaclContext* thread_yacl_context = sessions[i]->get_yacl_context();
        yacl::YaclManager& ym = env->get_yacl_manager();
        auto data_manager_ctx = GET_MODULE_CONTEXT(sessions[i], DataManagerModule);
        if (!data_manager_ctx) { // module thrd data is null
            if (mod_mgr->init_mods_query_context(sessions[i].get()) != im::remix::REMIX_GO_ON) {
                CFATAL_LOG("init_mods_query_context fail");
                return -1; 
            }

            if (FLAGS_yacl && ym.context_initialize(*thread_yacl_context)) {
                CFATAL_LOG("failed to thread_init yacl");
                return -1;
            }
        }
    }
    return 0;
}

im::remix::QueryContext* borrow_thread_local_data() {
    ScopedSession session;
    im::remix::Environment *env = im::remix::Environment::get_instance();

    if (!g_thrd_data) {
        session.reset(SessionPool<im::remix::QueryContext>::instance()->get_session());
        if (!session) {
            CFATAL_LOG("Failed to create QueryContext!");
            return NULL;
        }
        im::remix::ModuleMgr *mod_mgr = env->_module_mgr;
        if (mod_mgr == NULL)  {
            CFATAL_LOG("mod_mgr null return directly");
            return NULL;
        }
        
        yacl::YaclContext* thread_yacl_context = session->get_yacl_context();
        yacl::YaclManager& ym = env->get_yacl_manager();
        auto data_manager_ctx = GET_MODULE_CONTEXT(session, DataManagerModule);
        if (!data_manager_ctx) { // module thrd data is null
            if (mod_mgr->init_mods_query_context(session.get()) != im::remix::REMIX_GO_ON) {
                CFATAL_LOG("init_mods_query_context fail");
                return NULL; 
            }

            if (FLAGS_yacl && ym.context_initialize(*thread_yacl_context)) {
                CFATAL_LOG("failed to thread_init yacl");
                return NULL;
            }
        }

        if (FLAGS_yacl && ym.set_thread_context(*thread_yacl_context)) {
            CFATAL_LOG("yacl set_thread_context failed");
            return NULL;
        }
    }

    if (!g_thrd_data && !g_thrd_init_succ) {
        // not thread_initialized
        if (FLAGS_xbox) {
            if (xbox::xbox_client::instance().thread_initialize() < 0) {
                CFATAL_LOG("failed to init xbox-client thread");
                return NULL;
            }
            CDEBUG_LOG("xbox thread_initialized");

            // if (FLAGS_besas_smart_flow_add_node) {
            //     if (!(im::RegionBasedMempool<xbox::QueryContext>::_s_mempool)) {
            //         im::RegionBasedMempool<xbox::QueryContext>::instance()->tls_initialize();
            //         CWARNING_LOG("initialize xbox instance suc in borrow_thread_local_data");
            //     }
            // }
        }

        g_thrd_init_succ = true; 
    }

    if (!g_thrd_data) {
        g_thrd_data = session.release();  // release query_context
    }

    return g_thrd_data;
}

#define CHECK_NULL_BREAK(ptr)\
    if (!(ptr)) {\
        CFATAL_LOG(#ptr" is NULL");\
        break;\
    }

int parse_search_id_before(im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is NULL");
        return -1;
    }
    auto& td = TD(q_ctx);
    if (td.asp_req_idl == nullptr || td.asp_req_idl->m_from_upper_ui() == nullptr) {
        CFATAL_LOG("req_idl or m_from_upper_ui is null");
        return -1;
    }
    aspreq_data_t& aspreq_data = td.aspreq_data;
    aspreq_data.qid[0] = td.asp_req_idl->m_from_upper_ui()->s1();
    aspreq_data.qid[1] = td.asp_req_idl->m_from_upper_ui()->s2();
    aspreq_data.qid_64 = (((uint64_t)aspreq_data.qid[0]) << 32) | (aspreq_data.qid[1]);
    aspreq_data.search_id = td.stringpool.snprintf(
            MAX_SEARCHID_LEN, "%08x%08x",
            aspreq_data.qid[0], aspreq_data.qid[1]);
    CHECK_STAT(aspreq_data.search_id != NULL, -1,
                "failed to malloc search_id");
    _g_feedas_search_id = aspreq_data.search_id;
    _g_feedas_search_id_uint64 = aspreq_data.qid_64;
    td.rand_seed = aspreq_data.qid[1];
    return 0;
}

int init_query_env_before(im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is NULL");
        return -1;
    }
    auto& td = TD(q_ctx);
    if (im::g_mempool == NULL) {
        im::g_mempool = new im::Mempool;
        CWARNING_LOG("g_mempool is NULL, create g_mempool");
    }

    if (!td._env_initializer) {
        // data manager reset, 此处不再重复
        (td._env_initializer).reset(new im::gst::QueryEnvInitializer<QueryEnv>());
    }

    (*(td._env_initializer))->init(td.aspreq_data.search_id, &td, q_ctx);
    td._env_initializer->reset();
    CDEBUG_LOG("reset query_env %p", (*td._env_initializer.get()).operator->());
    return 0;
}

int run_besas_in_sf(im::remix::QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is NULL");
        return -1;
    }
    auto& td = TD(q_ctx);
    CDEBUG_LOG("use SmartFlow run besas");
    auto dmm = dynamic_cast<DataManagerQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, DataManagerModule));
    if (dmm == nullptr) {
        CFATAL_LOG("dmm is NULL");
        return -1;
    }
    QueryContextMsg *sf_main_stage_msg = &dmm->sf_main_stage_msg;
    if (sf_main_stage_msg == nullptr) {
        CFATAL_LOG("sf_main_stage_msg is NULL");
        return -1;
    }
    sf_main_stage_msg->set_q_ctx(q_ctx);
    sf_main_stage_msg->set_msg_id(0);

    std::vector<QueryContextMsg*>& sf_main_stage_msg_vec = dmm->sf_main_stage_msg_vec;
    sf_main_stage_msg_vec.emplace_back(sf_main_stage_msg);

    CDEBUG_LOG("done all sf preapare work");
    if (td.besas_main_sf_instance.get() == nullptr) {
        CFATAL_LOG("[sf_fatal] td.besas_main_sf_instance is null");
        return -1;
    }
    if (im::GlobalMempool::instance()->get()->get_region() == nullptr) {
        CFATAL_LOG("_region is null");
        return -1;
    }
    if (td.besas_main_sf_instance->run(sf_main_stage_msg_vec) < 0) {
        CWARNING_LOG("[sf_warning] td.besas_main_sf_instance run failed");
        return -1;
    }
    if (BesasMainSmartFlow::wait_sf_finish(td.besas_main_sf_instance) < 0) {
        CWARNING_LOG("[sf_warning] td.besas_main_sf_instance wait failed");
        return -1;
    }
    CDEBUG_LOG("besas main sf run finished");
    return 0;
}

void FeedasNsheadService::ProcessNsheadRequest(const baidu::rpc::Server& server,
                          baidu::rpc::Controller* cntl,
                          const baidu::rpc::NsheadMessage& request,
                          baidu::rpc::NsheadMessage* response,
                          baidu::rpc::NsheadClosure* done) {
    // This object helps you to call done->Run() in RAII style. If you need
    // to process the request asynchronously, pass done_guard.release().
    baidu::rpc::ClosureGuard done_guard(done);

    if (cntl->Failed()) {
        // NOTE: You can send back a response containing error information
        // back to client instead of closing the connection.
        cntl->CloseConnection("Close connection due to previous error");
        CWARNING_LOG("Failed: [%d][%s]", cntl->ErrorCode(), cntl->ErrorText().c_str());
        return;
    }

    if (FLAGS_enable_nshead_service_bthread_timeout && _bthread_timeout()) {
        cntl->CloseConnection("Close connection due to previous error");
        return;
    }

    done_guard.release();

    if (FLAGS_use_request_dispatcher) {
        int ret = PD()->request_dispatcher()->push(
                std::bind(&FeedasNsheadService::ProcessNsheadRequestImpl, this, std::cref(server), cntl, std::cref(request), response, done),
                PD()->request_dispatcher_max_wait_num());
        if (ret != 0) {
            CWARNING_LOG("Fail to push request into dispatcher");
            cntl->CloseConnection("Close connection due to previous error");
            return;
        }
        CDEBUG_LOG("push task into request_dispatcher");
    } else {
        ProcessNsheadRequestImpl(server, cntl, request, response, done);
    }
}

void FeedasNsheadService::WriteAsyncResponse(baidu::rpc::ClosureGuard* done_guard,
                          baidu::rpc::NsheadMessage* response, im::remix::QueryContext* qc) {
    CHECK_NULL_VOID(done_guard);
    CHECK_NULL_VOID(response);

    im::remix::buffer response_buff;

    try {
        // write result to response
        char random[] = "nl response";
        auto *nshead_ptr = (baidu::rpc::nshead_t*) random;
        if (nshead_ptr) {
            response->head = *nshead_ptr;
            response->body.append(random, sizeof(random));
            CDEBUG_LOG("FeedasNsheadService::WriteAsyncResponse, write response with len[%u]", response->body.size());
        }
    } catch (...) {
        CWARNING_LOG("FeedasNsheadService, write response failed");
        return;
    }

    baidu::rpc::NsheadClosure* done = (baidu::rpc::NsheadClosure*)done_guard->release();
    if (FLAGS_open_online_warning_log) {
        CWARNING_LOG("qc[%p] done[%p] write response directly by FeedasNsheadService", qc, done);
    }

    done->Run();
}

void FeedasNsheadService::WriteEmptySyncResponse(baidu::rpc::ClosureGuard* done_guard,
                          baidu::rpc::NsheadMessage* response, im::remix::QueryContext* qc) {
    CHECK_NULL_VOID(done_guard);
    CHECK_NULL_VOID(response);

    ThreadData& td = TD(qc);
    feedas_feed::asp_res_t* asp_res_idl = td.asp_res_idl;
    bsl::mempool* mempool = qc->get_mem_pool();
    itp::res_writer_t<feedas_feed::asp_res_t>* asp_res_writer =
                            itp::res_writer_t<feedas_feed::asp_res_t>::create(mempool);

    char id_list_buf[OVLEXP_ID_BUF_SIZE];
    id_list_buf[0] = '\0';
    if (td.ovlexp_info != NULL) {
        if (cat_all_expids(td.ovlexp_info, id_list_buf, sizeof(id_list_buf), '#') < 0) {
            CWARNING_LOG("get expid list failed!");
        }
    }

    write_rpc_empty_response(done_guard, response, asp_res_idl, asp_res_writer,
                            td.time_stamp % 100 + 30, id_list_buf, td.aspreq_data.search_id);

    baidu::rpc::NsheadClosure* done = (baidu::rpc::NsheadClosure*)done_guard->release();
    CHECK_NULL_VOID(done);
    done->Run();
}

void FeedasNsheadService::ProcessNsheadRequestImpl(const baidu::rpc::Server& server,
                          baidu::rpc::Controller* cntl,
                          const baidu::rpc::NsheadMessage& request,
                          baidu::rpc::NsheadMessage* response,
                          baidu::rpc::NsheadClosure* done) {
    baidu::rpc::ClosureGuard done_guard(done);

    CDEBUG_LOG("begin to excute task");
    using namespace im::remix;
    Environment *env = Environment::get_instance();
    CHECK_NULL_VOID(env);
    CHECK_NULL_VOID(env->_module_mgr);
    ScopedSession scoped_ctx;
    im::remix::QueryContext* query_context = NULL;
    /* 获取一个检索环境 */
    if (FLAGS_borrow_query_context_in_pool) {
        scoped_ctx.reset(borrow_thread_local_data());
        query_context = scoped_ctx.get();
    }
    CHECK_NULL_VOID(query_context);

    do {

        query_context->_all_mods_query_time.start();

        // check magic number
        if (request.head.magic_num != NSHEAD_MAGICNUM) {
            CFATAL_LOG("wrong magic num %u", request.head.magic_num);
            break;
        }

        // read request
        UpstreamData *upstream = query_context->get_upstream_data();
        CHECK_NULL_BREAK(upstream);
        CHECK_NULL_BREAK(upstream->_request);
        CHECK_NULL_BREAK(upstream->_response);

        size_t request_size = sizeof(nshead_t) + request.head.body_len;
        if (request_size > (size_t)upstream->_request->capacity()) {
            upstream->_request->reserve(sizeof(nshead_t) + request.head.body_len);
        }
        *(baidu::rpc::nshead_t*)upstream->_request->c_str() = request.head;
        request.body.copy_to(upstream->_request->c_str() + sizeof(nshead_t));
        upstream->_request->set_used(sizeof(nshead_t) + request.head.body_len);

        auto ip_str = base::endpoint2str(cntl->remote_side());

        // response directly if nl platform request;
        if (FLAGS_new_nl_platform) {
            WriteAsyncResponse(&done_guard, response, query_context);
        }
        
        // 对于idl的解析提前解析，不正确时提前返回。
        bool idl_error = false;
        if (FLAGS_req_read_request_idl_before) {
            auto dmm = dynamic_cast<DataManagerQueryCtx*>(GET_MODULE_CONTEXT(query_context, DataManagerModule));
            CHECK_NULL_BREAK(dmm);
            dmm->prepare_context(NULL);
            BEGIN_FUNC_TIME_TRACKER(query_context, "req_read_request_idl");
            auto rpm = dynamic_cast<ReqProcessModule*>(env->_module_mgr->get_module_by_id("ReqProcessModule"));
            CHECK_NULL_BREAK(rpm);
            int ret = rpm->read_request_idl(query_context);
            CDEBUG_LOG("req_read_request_idl_before %p %p %p", dmm, rpm, &TD(query_context));

            if (ret != im::remix::REMIX_GO_ON) {
                CFATAL_LOG("failed to read_request idl before %s", ip_str.c_str());
                idl_error = true;
            }
        }

        ThreadData& td = TD(query_context);
        if (FLAGS_enforce_elastic_timeout && PD()->global_params_conf->has_elastic_tmo_threshold_lower() && td.asp_req_idl->has_from_router()) {
            uint32_t elastic_tmo_threshold_lower = PD()->global_params_conf->elastic_tmo_threshold_lower(); 
            const feedas_feed::_router_as_req_head_t& router_info = td.asp_req_idl->from_router();
            uint32_t dynamic_timeout_ms = router_info.has_elastic_timeout() ? router_info.elastic_timeout() : 0;
            if (dynamic_timeout_ms <= elastic_tmo_threshold_lower && router_info.has_elastic_timeout()) {
                CDEBUG_LOG("dynamic_timeout_ms[%u] is lower than elastic_tmo_threshold_lower[%u], return empty response",
                                                                    dynamic_timeout_ms, elastic_tmo_threshold_lower);
                WriteEmptySyncResponse(&done_guard, response, query_context);
                im::mri::trace(FEEDAS_END_refuse, im::mri::PV, 1);
                idl_error = true; 
                td.enforce_tmo_plan = 1;
            }
        }

        if (FLAGS_terminal_listener) {
            query_context->set_terminal_env(&done_guard, response);
        }

        // 提前 merge 实验参数
        if (FLAGS_besas_enable_main_sf) {
            auto rpm = dynamic_cast<ReqProcessModule*>(env->_module_mgr->get_module_by_id("ReqProcessModule"));
            CHECK_NULL_BREAK(rpm);
            int ret = rpm->parse_epvq(env, query_context);
            if (ret != 0) {
                CFATAL_LOG("parse epvq failed");
                break;
            }
            CDEBUG_LOG("merge exp_info");
            BEGIN_FUNC_TIME_TRACKER(query_context, "req_parse_exp_info");
            //FLAGS_bda_close_exp 只在线下测试屏蔽实验参数用，线上千万不要添加或者打开。也不要清理
            if (!FLAGS_bda_close_exp) {
                int ret = rpm->parse_exp_info(env, query_context);
                if (ret != 0) {
                    CWARNING_LOG("failed to merge exp_info");
                }
            }
            END_FUNC_TIME_TRACKER(query_context, "req_parse_exp_info");
        }

        if (!idl_error) {
            /* 运行所有的module */
            if (FLAGS_besas_enable_main_sf && g_switches_on(besas_enable_main_sf)) {
                auto& td = TD(query_context);
                if (exec_module("DataManagerModule", query_context) < 0) {
                    CWARNING_LOG("data_manager_module failed");
                    break;
                }
                if (parse_search_id_before(query_context) < 0) {
                    CFATAL_LOG("parse_search_id_before failed");
                    break;
                }
                if (init_query_env_before(query_context) < 0) {
                    CWARNING_LOG("init_query_env_before failed");
                    break;
                }
                CDEBUG_LOG("thread_ptr:%p, q_env:%p, proxy_td:%p", thread_data_ptr, im::gst::g_tls_query_env, td.besproxy_nanosvr_qctx.context());
                if (run_besas_in_sf(query_context) < 0) {
                    CFATAL_LOG("run_besas_in_sf failed");
                    break;
                }
                CDEBUG_LOG("thread_ptr:%p, q_env:%p, proxy_td:%p", thread_data_ptr, im::gst::g_tls_query_env, td.besproxy_nanosvr_qctx.context());
            } else {
                env->_module_mgr->run_all_phases(env, query_context);
            }
        }
        
        // TD的使用依赖run_all_phases & prepare_context执行
        // 后置router_ip处理，router_ip只对run_all_post_processing接口可见
        snprintf(td.aspreq_data.router_ip, sizeof(td.aspreq_data.router_ip), "%s", ip_str.c_str());

        
        if (FLAGS_new_nl_platform) { // if nl request, only print log;
            if (FLAGS_open_online_warning_log) {
                CDEBUG_LOG("qid[%lx] qc[%p] sig[%lx] seed[%lx] write response by service", 
                                td.aspreq_data.qid_64, query_context,
                                query_context->_terminal_signal.load(), query_context->_terminal_seed);
            }
        } else {
            if (FLAGS_terminal_listener && !idl_error) {
                std::lock_guard<std::mutex> lck(query_context->terminal_mutex());

                if (query_context->terminal_signal(query_context->terminal_seed())) {
                    CDEBUG_LOG("seed %lu is terminal", query_context->terminal_seed());
                } else {
                    // write response
                    response->head = *(baidu::rpc::nshead_t*)upstream->_response->c_str();
                    response->body.append(upstream->_response->c_str() + sizeof(nshead_t),
                            upstream->_response->used() - sizeof(nshead_t));
        
                    // send_response
                    done_guard.release();
                    if (FLAGS_open_online_warning_log) {
                        CWARNING_LOG("qid[%lx] qc[%p] done[%p] sig[%lx] seed[%lx] write response by service", 
                                td.aspreq_data.qid_64, query_context, done, 
                                query_context->_terminal_signal.load(), query_context->_terminal_seed);
                    }
                    done->Run();
                }

            } else if (!idl_error){
                // write response
                response->head = *(baidu::rpc::nshead_t*)upstream->_response->c_str();
                response->body.append(upstream->_response->c_str() + sizeof(nshead_t),
                        upstream->_response->used() - sizeof(nshead_t));
        
                // send_response
                done_guard.release();
                if (FLAGS_open_online_warning_log) {
                    CWARNING_LOG("qid[%lx] qc[%p] done[%p] sig[%lx] seed[%lx] write response by service", 
                            td.aspreq_data.qid_64, query_context, done, 
                            query_context->_terminal_signal.load(), query_context->_terminal_seed);
                }
                done->Run();
            }

        }

        if (FLAGS_post_processing) {
            // 为节省检索时间,增加一个后处理接口在返回给上游之后调用,可以供业务层
            // 用来收集日志,监控等信息
            if (REMIX_GO_ON != 
                    env->_module_mgr->run_all_post_processing(env, query_context)) {
                CWARNING_LOG("module run_all_post_processing failed");
            }
        }
    } while (0);

    if (FLAGS_xbox) {
        CDEBUG_LOG("xbox clear %p", &TD(query_context));
        if (xbox::xbox_client::instance().clear() < 0) {
            CFATAL_LOG("failed to clear xbox-client thread");
        }
    }

    if (FLAGS_yacl) {
        yacl::YaclManager& ym = env->get_yacl_manager();
        yacl::YaclContext* thread_yacl_context = query_context->get_yacl_context();
        if (!FLAGS_recover_only_exp) {
            if (ym.context_recover(*thread_yacl_context) < 0) {
                CFATAL_LOG("failed to yacl::context_recover");
            }
        } else {
            if (ym.context_recover_only_exp(*thread_yacl_context) < 0) {
                CFATAL_LOG("failed to yacl::context_recover_only_exp");
            }
        }
    }

    if (!FLAGS_borrow_query_context_in_pool) {
        query_context->clear(); 
    }
}

bvar::LatencyRecorder nshead_service_bthread_delay("nshead_service_bthread_delay_us");

int yacl_dump() {
    im::remix::Environment* env = im::remix::Environment::get_instance();
    const char* output_file = FLAGS_dump_yacl_params_file.c_str();
    const char* rtparam_list = NULL;
    rtparam_list = env->get_yacl_manager().get_ovlexp_param_list(false);
    if (rtparam_list == NULL) {
        CFATAL_LOG("failed to dump yacl params");
        return -1;
    }
    std::ofstream dump_file;
    dump_file.open(output_file);
    dump_file << rtparam_list;
    dump_file.close();
    CDEBUG_LOG("dump yacl param success!");
    return 0;
}

bool FeedasNsheadService::_bthread_timeout() {
    bthread::TaskMeta* const tm
        = bthread::TaskGroup::address_meta(bthread_self());
    if (!tm) {
        CFATAL_LOG("Failed get tls task group info.");
        return false;
    }
    int64_t bthread_start_us = tm->cpuwide_start_ns / 1000;
    int64_t bthread_end_us = base::cpuwide_time_ns() / 1000;
    int64_t bthread_queuing_time = bthread_end_us - bthread_start_us;
    nshead_service_bthread_delay << bthread_queuing_time;

    if (bthread_queuing_time > FLAGS_nshead_service_bthread_timeout_us) {
        CWARNING_LOG("Queuing timeout: %ld > %ld, s:%ld, e:%ld",
                bthread_queuing_time, FLAGS_nshead_service_bthread_timeout_us,
                bthread_start_us, bthread_end_us);
        return true;
    }

    CDEBUG_LOG("Queuing not timeout: %ld < %ld", bthread_queuing_time,
            FLAGS_nshead_service_bthread_timeout_us);
    return false;
}

int init_td(void) {
    g_thrd_data = NULL;
    g_thrd_init_succ = false;
    ScopedSession scoped_ctx;
    im::remix::QueryContext* query_context = NULL;
    if (FLAGS_borrow_query_context_in_pool) {
        scoped_ctx.reset(borrow_thread_local_data());
        query_context = scoped_ctx.get();
    }
    if (query_context == NULL) {
        CWARNING_LOG("thread init failed");
        return -1;
    }

    CWARNING_LOG("thread init succ");
    return 0;
}

int start_dispatcher() {
    auto pd = feed::feedas::ProcessData::instance();
    if (pd == NULL) {
        CWARNING_LOG("thread init failed");
        return -1;
    }
    if (pd->request_dispatcher()->start(
            pd->request_dispatcher_worker_num(),
            [pd](size_t worker_idx) {
                if (worker_idx < pd->request_dispatcher_preinit_td_num()) {
                    if (init_td() != 0) {
                        // we can't continue starting without initialized td.
                        com_closelog_r();
                        _exit(-1);
                    }
                    CWARNING_LOG("workflow td init succ, idx %lu", worker_idx);
                } else {
                    CWARNING_LOG("skip workflow td init, idx %lu", worker_idx);
                }
            }) != 0) {
        CFATAL_LOG("create request dispatcher failed");
        return -1;
    }
    return 0;
}

int init_smart_flow_graph() {
    if (FLAGS_besas_enable_smart_flow) {
        WRITE_LOG(UL_LOG_WARNING, "[sf_log] begin init smartflow graph");
        auto pd = feed::feedas::ProcessData::instance();
        if (pd == NULL) {
            WRITE_LOG(UL_LOG_WARNING, "[sf_log] thread init failed");
            return -1;
        }
        WRITE_LOG(UL_LOG_WARNING, "[sf_log] begin build data_prepare_stra");
        if (pd->data_prepare_stra_sf_build() < 0) {
            WRITE_LOG(UL_LOG_WARNING, "build data prepare stra smartflow failed");
            return -1;
        }
    }

    if (FLAGS_besas_enable_main_sf) {
        WRITE_LOG(UL_LOG_WARNING, "[sf_log] begin init besas_main smartflow graph");
        auto pd = feed::feedas::ProcessData::instance();
        if (pd == NULL) {
            WRITE_LOG(UL_LOG_WARNING, "[sf_log] besas_main thread init failed");
            return -1;
        }
        WRITE_LOG(UL_LOG_WARNING, "[sf_log] begin build besas_main");
        if (pd->besas_main_sf_build() < 0) {
            WRITE_LOG(UL_LOG_WARNING, "build besas_main smartflow failed");
            return -1;
        }
    }
    return 0;
}

}

int im_log_global_init(const char *comlog_path, const char *comlog_file);

namespace im::remix {

int get_opt(int tmpargc, char* tmpargv[], char* conf_name);
size_t get_feedas_search_id_uint64();

int environment_init_brpc(const char *conf_name)
{
    Environment *env = Environment::get_instance(); 
    env->set_remix_conf_file(conf_name);

    // 初始化日志库
    if (im_log_global_init("./", env->get_remix_conf_file()) < 0) {
        CFATAL_LOG("im-log-lib opencomlog failed conf %s.", env->get_remix_conf_file());
        return -1;
    }

    // dont run bthread timer event in besas
    // because TimerThread init before start_fn set 
    bthread_set_worker_startfn(feed::feedas::start_fn);
    auto& mgr = bes::proxy::AServerNanoServiceManager::instance();
    mgr.register_nanoservice<bes::proxy::BesProxyDescriptor>();

    TRACE_FUN_RET(env->init_conf());
    TRACE_FUN_RET(env->init_ioc_containter());

    // xbox
    if (FLAGS_modify_xbox_mempool_block_size <= 0) {
        TRACE_FUN_RET(env->init_xbox_client());
    } else if (FLAGS_xbox) {
        TRACE_FUN_RET(xbox::xbox_client::instance().initialize("./", "./conf/xbmap.conf", 
                (FLAGS_modify_xbox_mempool_block_size << 20U) * 3, FLAGS_modify_xbox_mempool_block_size << 20U));
    }
    TRACE_FUN_RET(env->init_modules());

    // NOTE: modules 初始化成功后调用
    // yacl
    TRACE_FUN_RET(env->init_yacl());

    //初始化smart_flow图，因为要读取yacl配置，所以smart_flow相关的初始化放在yacl之后，同时因为线程级初始化依赖此初始化对象，所以需要放在线程级context初始化之前(init_query_context_pool函数)
    TRACE_FUN_RET(feed::feedas::init_smart_flow_graph());

    // ub_monitor,
    TRACE_FUN_RET(env->init_ub_monitor());
    
    if (FLAGS_eyeserver_req) {
        CDEBUG_LOG("register eyeserver transport");
        RemixTransport::instance().register_transport("eyeserver");
    }

    // gstransport
    TRACE_FUN_RET(env->init_gstransport());

    // nl redis lib initialize
    if (FLAGS_new_nl_platform || FLAGS_load_nl_stra_conf) {
        if (FLAGS_eyeserver_req) {
            CDEBUG_LOG("init nealine with gst manager");
            auto gst_mgr = RemixTransport::instance().gstransport_mgr();

            if (bes::nearline::nl_framework_initialize<bes::nearline::NLHandler<feed::feedas::NearlineRedisWriter>>(
                        im::remix::Environment::get_instance()->get_yacl_manager(), gst_mgr, nullptr) < 0) {
                CFATAL_LOG("nl_framework_initialize failed");
                return -1;
            }
        } else {
            if (bes::nearline::nl_framework_initialize<bes::nearline::NLHandler<feed::feedas::NearlineRedisWriter>>(
                        im::remix::Environment::get_instance()->get_yacl_manager()) < 0) {
                CFATAL_LOG("nl_framework_initialize failed");
                return -1;
            }
        }
    }

    // xbuiltin
    TRACE_FUN_RET(env->init_xbuiltin());
    
    // 对phase中的modules排序，按照从小到大的timeout进行wait
    ModuleMgr::get_instance()->sort_phase_modules();

    // 启动所有注册的transport
    TRACE_FUN_RET(env->enable_gstransport());

    if (FLAGS_enable_besproxy_nanoservice) {
        yacl::YaclManager& ym = env->get_yacl_manager();
        im::aserver::ProcessData::instance()->set_yacl_manager(&ym);         // proxy aserver
        TRACE_FUN_RET(mgr.proc_init());
    }

    if (FLAGS_enable_besas_flow_control) {
        if (::feed::feedas::FlowControlManager::init() < 0) {
            CFATAL_LOG("init feedas flow control manager failed");
        }
    }

    // must be last one
    if (FLAGS_borrow_query_context_in_pool) {
        TRACE_FUN_RET(feed::feedas::init_query_context_pool(env));
    }

    if (FLAGS_yacl_dump) {
        TRACE_FUN_RET(feed::feedas::yacl_dump());
    }

    return 0;
}

int remix_init_brpc(const char *conf_name)
{
    //im::remix::install_signal_handler(feed::feedas::print_ovlexp_in_stack_trace);
    im::remix::install_signal_handler();
    
    /* 系统环境初始化 ependpool, ubmonitor, gstransport etc */
    if (FLAGS_raise_kill) {
        TRACE_FUN_RAISE_KILL(environment_init_brpc(conf_name));
    } else {
        TRACE_FUN_RET(environment_init_brpc(conf_name));
    }

    /* remix reload init */
    TRACE_FUN_RET(RemixReloader::init());

    return 0;
}

int remix_start_brpc()
{
    //启动ub_monitor
    if (FLAGS_ub_monitor) {
        TRACE_FUN_RET(RemixUbMonitor::get_instance()->run());
    }
    TRACE_FUN_RET(RemixReloader::start());

    logging::SetLogSink(logging::ComlogSink::GetInstance());

    int port = 0;
    int max_concurrency = 0;
    int idle_timeout_sec = 0;
    int thread_num = 0;

    REGCFG_ITEM("LISTEN_PORT", &port, CFG_INT);
    REGCFG_ITEM("MAX_CONCURRENCY", &max_concurrency, CFG_INT);
    REGCFG_ITEM("IDLE_TIMEOUT_SEC", &idle_timeout_sec, CFG_INT);
    REGCFG_ITEM("THREAD_NUM", &thread_num, CFG_INT);

    if (FLAGS_use_request_dispatcher) {
        TRACE_FUN_RET(feed::feedas::start_dispatcher());
    }

    if (FLAGS_enable_sonar_trace && !sonar::start_trace_service("./conf", "sonar.conf")) {
        CFATAL_LOG("fail to start sonar");
        return -1;
    }

    baidu::rpc::Server server;
    baidu::rpc::ServerOptions options;
    options.nshead_service = new feed::feedas::FeedasNsheadService;
    options.idle_timeout_sec = idle_timeout_sec;
    options.max_concurrency = max_concurrency;
    options.num_threads = thread_num;

    // Start the server.
    if (server.Start(port, &options) != 0) {
        CFATAL_LOG("Fail to start FeedasNsheadService");
        return -1;
    }
    CWARNING_LOG("SUCC to start FeedasNsheadService");
    server.RunUntilAskedToQuit();

    if (FLAGS_use_request_dispatcher) {
        feed::feedas::ProcessData::instance()->request_dispatcher()->shutdown();
    }

    return 0;
}

int remix_stop_brpc()
{
    CWARNING_LOG("remix_stop_brpc");
    TRACE_FUN_RET(RemixReloader::stop());
    if (FLAGS_ub_monitor) {
        CWARNING_LOG("remix destroy ubm");
        RemixUbMonitor::get_instance()->destroy_ubm();
    }

    return 0;
}

int remix_uninit_brpc()
{
    CWARNING_LOG("remix_finalize_brpc");
    TRACE_FUN_RET(RemixReloader::finalize());
    TRACE_FUN_RET(Environment::get_instance()->finalize());

    delete Environment::get_instance();
    return 0;
}

int remix_main_brpc(int argc, char** argv)
{
    char conf_name[PATH_SIZE] = {0};

    /* get proc name */
    snprintf(g_app_name, MAX_APP_NAME, "%s", basename(argv[0]));
    snprintf(conf_name, PATH_SIZE, "%s%s.conf", Environment::DFT_REMIX_CONF_DIR, g_app_name);

    if (argc >= 2) {
        if (0 == strncmp(argv[1], "--", 2)) {
            google::ParseCommandLineFlags(&argc, &argv, true);
            return 0;
        }
        // parse main argument
        if (0 == im::remix::get_opt(argc, argv, conf_name)) {
            return 0;
        }
    }

    TRACE_FUN_RET(remix_init_brpc(conf_name));
    remix_start_brpc();
    remix_stop_brpc();
    remix_uninit_brpc();

    return 0;
}

}
