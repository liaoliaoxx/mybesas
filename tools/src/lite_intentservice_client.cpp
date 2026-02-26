#include "lite_intentservice_client.h"
#include "liteintentservice_send_process_module.h"
#include "data_manager_module.h"
#include "uas_process_module.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "feedas_lib_md5.h"
#include "intentservice_process_module.h"
#include "utility.h"
#include "uap.pb.h"

#define Big2Little32(A) ((uint32_t)(A & 0xff000000) >> 24 | (uint32_t)( A & 0x00ff0000) >> 8 | \
        (uint32_t)(A & 0x0000ff00) << 8 | (uint32_t)(A & 0x000000ff) << 24)

namespace feed {
namespace feedas {

static const char* LITE_INTENT_SERVICE_NAME = "lite_intent";
static const char* DEFAULT_PLATFORM_NAME = "n";

void LiteIntentServiceClientCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;

    notice_log.appendf("lintent_ip=%s ", _intentservice_ip.c_str());
    notice_log.appendf("lintent_st=%d|%d ",
                       _is_intentservice_valid,
                       td.aspreq_data.adx_trans_req.is_intent_prefetch() ? 1 : 0);

    return;
}

bool LiteIntentServiceClient::should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is null");
        return true;
    }

    ThreadData& td = TD(q_ctx);

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf) {
        if (TD(q_ctx).trochi_index_conf->downstream_param().ignore_liteintentservice()) {
            CDEBUG_LOG("trochi[%u] skip lite_intentservice", TD(q_ctx).aspreq_data.bes_stra.trochi_index);
            return true;
        }
    } else {

    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()) {
        if (td.elastic_manager.skip_module(feedas_feed::IGNORE_INTENTSERVICE)) {
            CDEBUG_LOG("elastic_ignore_downstream is [%lu], ignore liteintentservice module",
                    td.elastic_manager.elastic_ignore_downstream());
            return true;
        }
    }

    }

    if (g_switches_on(enable_intent_req_alignment_by_flag)) {
        if (td.aspreq_data.adx_trans_req.has_is_intent_feature()
                && td.aspreq_data.adx_trans_req.is_intent_feature()
                && td.aspreq_data.adx_trans_req.is_intent_prefetch() == false) {
            CDEBUG_LOG("lite_intentservice ignore for has intent_feature from adx");
            return true;
        }
    } else {
        // 若adx已访问意图中台并下发了结果 则在as中就不再访问。否则，在as中请求意图中台
        if (g_switches_on(enable_intent_req_alignment)) {
            if (td.aspreq_data.adx_trans_req.has_intent_all_response()) {
                CDEBUG_LOG("lite_intentservice ignore for has intent_all_response from adx");
                return true;
            }
        }
    }

    if (g_switches_on(enable_lite_intentservice)) {
        int src_id = td.aspreq_data.src_id[0];
        const std::string& lite_intentservice_srcids = PD()->global_params_conf->lite_intentservice_srcids();
        if (is_src_in_config(lite_intentservice_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in lite_intentservice_srcids[%s], do lite_intentservice module",
                    src_id, lite_intentservice_srcids.c_str());
            return false;
        }
    }
    return true;
}

im::remix::remix_ret_t LiteIntentServiceClient::prepare_request(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    LiteIntentServiceClientCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    // fill intentservice request
    im::goldengate::intent::IntentAllRequest* intentservice_request = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_liteintentservice_request == nullptr) {
            intentservice_request = new (std::nothrow) im::goldengate::intent::IntentAllRequest();
            curr_ctx->_liteintentservice_request = intentservice_request;
        } else {
            intentservice_request = curr_ctx->_liteintentservice_request;
        }
    } else {
        intentservice_request = 
            dynamic_cast<im::goldengate::intent::IntentAllRequest*>(q_ctx->alloc_message(_request_message_name));
    }
        
    CHECK_FATAL_RETURN_REMIX(intentservice_request != NULL);
    if (make_lite_intentservice_request(q_ctx, intentservice_request) < 0) {
        CFATAL_LOG("make lite intentservice request failed");
        return im::remix::REMIX_ERROR;
    }

    // gst add request
    im::rpc::GSTRpcController* cntl = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        cntl = new (std::nothrow) im::rpc::GSTRpcController();
        curr_ctx->_liteintentservice_cntl = cntl;
    } else {
        cntl = q_ctx->alloc_rpc_controller();
    }
    CHECK_FATAL_RETURN_REMIX(cntl != NULL);

    cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);
    set_intentservice_ovlexp(cntl, q_ctx);

    im::goldengate::intent::IntentAllResponse* intentservice_response = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_liteintentservice_response == nullptr) {
            intentservice_response = new (std::nothrow) im::goldengate::intent::IntentAllResponse();
            curr_ctx->_liteintentservice_response = intentservice_response;
        } else {
            intentservice_response = curr_ctx->_liteintentservice_response;
        }
        CHECK_WARNING_RETURN_REMIX(intentservice_response != NULL);
        _lite_intentservice_client_ctx.add_request(cntl, intentservice_request, intentservice_response);
    } else {
        add_request(q_ctx, cntl, intentservice_request);
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceClient::handle_response(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    // get intentservice response
    ::google::protobuf::RpcController* rpc_cntl = NULL;
    im::goldengate::intent::IntentAllResponse* intentservice_response = 
        dynamic_cast<im::goldengate::intent::IntentAllResponse*>(get_response(q_ctx, 0, &rpc_cntl));
    im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);
    CHECK_FATAL_RETURN_REMIX(intentservice_response != NULL && cntl != NULL);

    // check response valid
    get_self_context(q_ctx)->_intentservice_ip = STR_DEFAULT(cntl->get_downstream_peer_ip(), "");

    if (g_switches_on(asplog_record_latency)) {
        TD(q_ctx).elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::LITE_INTENTSERVICE_MODULE, cntl);
    }

    if (cntl->Failed()) {
        CWARNING_LOG("lite intentservice handle response failed, intentservice_ip[%s] msg[%s]", 
                get_self_context(q_ctx)->_intentservice_ip.c_str(), cntl->ErrorText().c_str());
        return im::remix::REMIX_GO_ON;
    }
    CDEBUG_LOG("lite_intentservice_response[%s]", intentservice_response->DebugString().c_str());

    // parse intentservice response
    get_self_context(q_ctx)->_is_intentservice_valid = true;
    parse_lite_intentservice_response(q_ctx, intentservice_response);

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceClient::create_rpc_channel(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    im::remix::PbrpcModQueryContext* module_ctx = this->get_self_context(q_ctx);
    CHECK_FATAL_RETURN_REMIX(module_ctx != NULL);

    im::gst::GSTransport* module_transport = im::remix::RemixTransport::instance().get_transport(_service_name);
    CHECK_FATAL_RETURN_REMIX(module_transport != NULL);

    if (FLAGS_besas_enable_main_sf) {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    } else {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, q_ctx->get_mem_pool());
    }

    CHECK_FATAL_RETURN_REMIX(module_ctx->_rpc_channel != NULL);
    uint32_t dynamic_read_timeout = PD()->global_params_conf->lite_intentservice_dynamic_read_timeout();

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf
            && TD(q_ctx).trochi_index_conf->downstream_param().liteintentservice_tmo()) {
        dynamic_read_timeout = TD(q_ctx).trochi_index_conf->downstream_param().liteintentservice_tmo();
        CDEBUG_LOG("trochi[%u] set liteintent timeout[%u]",
                TD(q_ctx).aspreq_data.bes_stra.trochi_index, dynamic_read_timeout);

    } else {

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        uint32_t limit_time = TD(q_ctx).elastic_manager.calc_limit_time(
                ELASTIC_CONTROL_MODULE::LITE_INTENTSERVICE_MODULE);

        CDEBUG_LOG("elastic[%u] get uas timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);

        if (limit_time && g_switches_on(elastic_framework_use_liteintentservice_timeout)) {
            // 以动态分配超时为准
            dynamic_read_timeout = limit_time;
            CDEBUG_LOG("elastic[%u] update lite_intent timeout[%u]",
                    TD(q_ctx).elastic_manager.elastic_id(), dynamic_read_timeout);
        }
    }

    }

    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];
    const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2intent");
    const char* plat_tag = PD()->process_data_conf->intent_platform_tag().c_str();
    if (ovlexp_route != NULL){
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
        create_result = module_ctx->_rpc_channel->create_channel(condition);
        if (create_result != 0) {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        }
    } else {
        if (FLAGS_intent_exp_platform_on) {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, FLAGS_intent_exp_platform.c_str());
        } else {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
        }
        create_result = module_ctx->_rpc_channel->create_channel(condition);
    }
    if (create_result != 0) {
        CFATAL_LOG("gst rpc channel failed to create channel");
        return im::remix::REMIX_ERROR;
    }

    CDEBUG_LOG("add lite_intentservice router");

    im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
    if (handler && dynamic_read_timeout > 0) {
        handler->set_read_tmo_ms(dynamic_read_timeout);
        handler->set_hedge_tmo_ms(dynamic_read_timeout);
        CDEBUG_LOG("lite_intentservice set read_time[%u]", dynamic_read_timeout);
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceClient::async_send_request(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    if (!should_ignore(env, q_ctx)) {
        _lite_intentservice_client_ctx._mod_query_time.start();

        do {
            // prepare context
            _lite_intentservice_client_ctx._ctx_prepare_time.start();
            if (_lite_intentservice_client_ctx.prepare_context(im::GlobalMempool::instance()) < 0) {
                CWARNING_LOG( "[%s] prepare_context fail", this->get_module_identifier().c_str());
                _lite_intentservice_client_ctx._status = im::remix::CONTEXT_UNAVAILABLE;
                _lite_intentservice_client_ctx._ctx_prepare_time.end();
                break;
            }
            _lite_intentservice_client_ctx._ctx_prepare_time.end();

            // create channel
            _lite_intentservice_client_ctx._create_channel_time.start();
            if (create_rpc_channel(env, q_ctx) == im::remix::REMIX_ERROR) {
                CWARNING_LOG("upstream[%s] create rpc channel failed", this->get_module_identifier().c_str());
                _lite_intentservice_client_ctx._status = im::remix::CONTEXT_UNAVAILABLE;
                _lite_intentservice_client_ctx._create_channel_time.end();
                break;
            }
            _lite_intentservice_client_ctx._create_channel_time.end();

            if (_lite_intentservice_client_ctx._rpc_channel) {
                im::gst::GSHandler* handler = _lite_intentservice_client_ctx._rpc_channel->get_handler();
                if (handler) {
                    handler->set_sub_service_name(LITE_INTENT_SERVICE_NAME);
                }
            }

            // prepare request
            _lite_intentservice_client_ctx._prepare_request_time.start();
            if (prepare_request(env, q_ctx) == im::remix::REMIX_ERROR) {
                CWARNING_LOG("upstream[%s] prepare request failed", get_module_identifier().c_str());
                _lite_intentservice_client_ctx._status = im::remix::CONTEXT_UNAVAILABLE;
                _lite_intentservice_client_ctx._prepare_request_time.end();
                break;
            }
            _lite_intentservice_client_ctx._prepare_request_time.end();

            // send_request
            _lite_intentservice_client_ctx._send_request_time.start();
            if (send_request(q_ctx) == im::remix::REMIX_ERROR) {
                CWARNING_LOG("run[%s] send_request fail", this->get_module_identifier().c_str());
                _lite_intentservice_client_ctx._status = im::remix::CONTEXT_UNAVAILABLE;
                _lite_intentservice_client_ctx._send_request_time.end();
                break;
            }
            _lite_intentservice_client_ctx._send_request_time.end();
        } while (0);

    } else {
        _lite_intentservice_client_ctx.set_ignored(true);
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceClient::async_recv_response(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    if (!_lite_intentservice_client_ctx.is_ignored()) {
        do {
            if (get_self_context(q_ctx)->_status == im::remix::CONTEXT_UNAVAILABLE) {
                break;
            }

            _lite_intentservice_client_ctx._wait_response_time.start();
            wait_response(q_ctx);
            _lite_intentservice_client_ctx._wait_response_time.end();

            _lite_intentservice_client_ctx._handle_response_time.start();
            if (handle_response(env, q_ctx) == im::remix::REMIX_ERROR) {
                CWARNING_LOG("upstream[%s] handle response failed", get_module_identifier().c_str());
                _lite_intentservice_client_ctx._status = im::remix::CONTEXT_UNAVAILABLE;
                _lite_intentservice_client_ctx._handle_response_time.end();
                break;
            }
            _lite_intentservice_client_ctx._handle_response_time.end();
        } while (0);

        _lite_intentservice_client_ctx._close_channel_time.start();
        close_rpc_channel(q_ctx);
        _lite_intentservice_client_ctx._close_channel_time.end();
        _lite_intentservice_client_ctx._mod_query_time.end();
    }
    return im::remix::REMIX_GO_ON;
}

int LiteIntentServiceClient::make_lite_intentservice_request(
        im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* intentservice_request) {

    CDEBUG_LOG("make_lite_intentservice_request");

    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];

    intentservice_request->set_search_id(asp_req.qid_64);
    intentservice_request->set_client_id(im::goldengate::intent::GXP);
    intentservice_request->set_is_fetch(asp_req.adx_trans_req.is_intent_prefetch());

    // make flow_info
    if (fill_flow_info(q_ctx, intentservice_request->mutable_flow_info()) < 0) {
        CWARNING_LOG("fill flow_info failed");
        return -1;
    }

    // make dmp_request
    if (fill_dmp_request(q_ctx, intentservice_request->mutable_dmp_request()) < 0) {
        CWARNING_LOG("fill dmp_request failed");
        return -1;
    }

    // make idm_request
    if (fill_idm_request(q_ctx, intentservice_request) < 0) {
        CWARNING_LOG("fill idm_request failed");
        return -1;
    }

    CDEBUG_LOG("make intentservice_request succ");
    return 0;
}

int LiteIntentServiceClient::fill_idm_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {

    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);

    intentservice_request->mutable_idm_request()->set_source(im::goldengate::intent::idm::DMP);
    intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::UUID);

    CDEBUG_LOG("fill idm request succ");
    return 0;
}

int LiteIntentServiceClient::fill_dmp_request(
        im::remix::QueryContext* q_ctx, im::goldengate::intent::DMPRequest* dmp_request) {

    CHECK_WARNING_RETURN(q_ctx != NULL && dmp_request != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;

    dmp_request->set_client_id(im::goldengate::intent::GXP);
    dmp_request->set_search_id(asp_req.search_id);

    im::goldengate::intent::DMPRequest::FeatureParam* p_fea_param = dmp_request->add_feature_params();
    CHECK_WARNING_RETURN(p_fea_param != NULL);
    p_fea_param->set_type(im::goldengate::intent::DMPRequest::USER_BUSINESS_TAG);
    p_fea_param->set_max_num(1000); // optional
    p_fea_param->set_need_text(false); // optional

    if (asp_req.mob_cuid[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::CUID);
        user_id->set_id(asp_req.mob_cuid);
    }
    if (asp_req.baidu_id[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::BAIDUID);
        user_id->set_id(asp_req.baidu_id);
    }
    if (asp_req.device_id[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        if (MOB_OS_ID_ANDROID == asp_req.os_id) {
            user_id->set_type(uap::proto::interface::UserID::IMEI);
            user_id->set_id(asp_req.device_id);
        } else if (MOB_OS_ID_IPHONE == asp_req.os_id) {
            user_id->set_type(uap::proto::interface::UserID::IDFA);
            user_id->set_id(asp_req.device_id);
        }
    }

    char passport[64] = {'\0'};
    if (asp_req.passport_user_id_ums != 0) {
        snprintf(passport, sizeof(passport), "%lu", asp_req.passport_user_id_ums);
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::BAIDU_PASSPORT);
        user_id->set_id(passport);
        CDEBUG_LOG("set intent request ums passport:%lu", asp_req.passport_user_id_ums);
    } else if (asp_req.passport_user_id != 0) {
        snprintf(passport, sizeof(passport), "%lu", asp_req.passport_user_id);
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::BAIDU_PASSPORT);
        user_id->set_id(passport);
        CDEBUG_LOG("set intent request passport:%lu", asp_req.passport_user_id);
    }

    if (asp_req.oaid[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::OAID);
        user_id->set_id(asp_req.oaid);
        CDEBUG_LOG("intent_request set oaid[%s]", asp_req.oaid);
    }
    return 0;
}

int LiteIntentServiceClient::fill_flow_info(
        im::remix::QueryContext* q_ctx, im::goldengate::intent::FlowInfo* flow_info) {

    CHECK_WARNING_RETURN(q_ctx != NULL && flow_info != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");

    if (asp_req.user_ip == 0) {
        flow_info->set_ipv6(asp_req.user_ipv6_str);
    } else {
        flow_info->set_ip(Big2Little32(asp_req.user_ip));
    }

    flow_info->set_mob_os_id(td.aspreq_data.os_id);
    CDEBUG_LOG("add mob_os_id:%u", td.aspreq_data.os_id);

    switch (src_info->flow_type()) {
        case FLOW_TYPE_APP:
            flow_info->add_flow_type(im::goldengate::intent::APP);
            break;
        case FLOW_TYPE_WAP:
            flow_info->add_flow_type(im::goldengate::intent::WAP);
            break;
    }
    if (asp_req.mob_cuid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::CUID);
        user_id->set_id(asp_req.mob_cuid);
    }
    if (asp_req.baidu_id[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::BAIDUID);
        user_id->set_id(asp_req.baidu_id);
    }
    if (asp_req.imei[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI);
        user_id->set_id(asp_req.imei);
    }
    if (asp_req.imei_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI_MD5);
        user_id->set_id(asp_req.imei_md5);
    }
    if (asp_req.idfa[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IDFA);
        user_id->set_id(asp_req.idfa);
        char idfa_md5[NORMAL_BUFFER_LEN];
        MDString(idfa_md5, asp_req.idfa);
        if (idfa_md5[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::IDFA_MD5);
            user_id->set_id(idfa_md5);
        }
    }
    if (asp_req.oaid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID);
        user_id->set_id(asp_req.oaid);
    }
    if (asp_req.oaid_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID_MD5);
        user_id->set_id(asp_req.oaid_md5);
    }

    if (g_switches_on(enable_intent_user_action)) {
        const feed::BesDeviceIdInfo& bes_device_id_info_src = TD(q_ctx).aspreq_data.bes_device_id_info;
        if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id()
            && bes_device_id_info_src.device_id().id().length() > 0) {
            const std::string& device_id_v2 = bes_device_id_info_src.device_id().id();
            flow_info->set_device_id_v2(device_id_v2.c_str());
            CDEBUG_LOG("set_lite_intent_flow_info_with_deviceIdV2: [%s]", device_id_v2.c_str());
        }
    }

    if (g_switches_on(enable_intent_deviceid)) {
        if (asp_req.device_id[0] != '\0') {
            flow_info->set_device_id(asp_req.device_id);
        }
        CDEBUG_LOG("set_lite_intent_flow_info_with_deviceId: [%s]", asp_req.device_id);
    }

    for (int i = 0; i < td.aspreq_data.caid_company_group.size(); ++i) {
        const caid_company_group_t& caid_company_group = td.aspreq_data.caid_company_group[i];
        uint32_t vendor;
        uint64_t generate_timestamp;
        try {
            vendor = std::stoul(caid_company_group.vendor);
            generate_timestamp = std::stoull(caid_company_group.generateTime);
        } catch (...) {
            CWARNING_LOG("error caid in vendor[%s] and generate_timestamp[%s]",
                    caid_company_group.vendor.c_str(), caid_company_group.generateTime.c_str());
            continue;
        }

        for (int j = 0; j < caid_company_group.caid_version_group_vec.size(); ++j) {
            const caid_version_group_t& caid_version_group = caid_company_group.caid_version_group_vec[j];

            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");

            user_id->set_type(im::goldengate::intent::idm::CAID);
            user_id->set_vendor(vendor);
            user_id->set_generate_timestamp(generate_timestamp);
            user_id->set_version(caid_version_group.version);
            user_id->set_id(caid_version_group.caid);
            CDEBUG_LOG("add caid[%s] vendor[%u] generate_timestamp[%lu] version[%s] to IntentServiceReq",
                    caid_version_group.caid.c_str(), vendor, generate_timestamp, caid_version_group.version.c_str());
        }
    }

    // 厂商流量请求意图中台升级预取功能，需要填充adx下发原始sid
    if (asp_req.adx_trans_req.has_search_id()) {
        uint64_t adx_sid = std::strtoul(asp_req.adx_trans_req.search_id().c_str(), NULL, 16);
        flow_info->set_search_id(adx_sid);
        CDEBUG_LOG("src_id[%u] in as_req_intent_upgrade_srcids sid16=[%s] sid=[%lu]",
            src_id, asp_req.adx_trans_req.search_id().c_str(), adx_sid);
    }

    for (int index = 0; index < asp_req.src_num && index < MAX_SRC_NUM; ++index) {
        flow_info->add_srcids(asp_req.src_id[index]);
    }

    flow_info->set_client_id(im::goldengate::intent::GXP);
    flow_info->set_wbwsid(asp_req.browser_id);
    CDEBUG_LOG("fill wbwsid[%u] in flow info", flow_info->wbwsid());
    for (int index = 0; index < asp_req.src_num && index < MAX_SRC_NUM; ++index) {
        flow_info->add_cmatch_list(asp_req.cmatch[index]);
    }
    CDEBUG_LOG("fill %d cmatch in flow info", flow_info->cmatch_list_size());
    CDEBUG_LOG("getui flow_info[%s]", flow_info->DebugString().c_str());
    return 0;
}

int LiteIntentServiceClient::set_lookalike_item(
        const uap::proto::interface::UserBusinessTagItem& tag_item,
        int source, kaiwu::kaiwu4nad::UserProfile* lal_crowd) {

    if (!lal_crowd) {
        return -1;
    }
    CHECK_AND_SET_FIELD(tag_item.basic(), id, lal_crowd, tag_id);
    CHECK_AND_SET_FIELD(tag_item.basic(), weight, lal_crowd, weight);
    CHECK_AND_SET_FIELD(tag_item.basic(), timestamp, lal_crowd, timestamp);
    lal_crowd->set_source(kaiwu::kaiwu4nad::UserProfile::OpenIDSource(source));
    uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty* openid_prop 
        = lal_crowd->mutable_openid_property();
    CHECK_POINTER_NULL(openid_prop);

    if (tag_item.has_property()) {
        CHECK_AND_SET_FIELD(tag_item.property(), has_good, openid_prop, has_good);
        CHECK_AND_SET_FIELD(tag_item.property(), url, openid_prop, url);
        CHECK_AND_SET_FIELD(tag_item.property(), user_class, openid_prop, user_class);
        for (int k = 0; k < tag_item.property().pa_property_list_size(); ++k) {
            const uap::proto::interface::BusinessTagProperty::PaProperty& ori_pa_property = 
                tag_item.property().pa_property_list(k);
            uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty* pa_property = 
                openid_prop->add_pa_property_list();
            switch (ori_pa_property.trade_id()) {
                case uap::proto::interface::BusinessTagProperty::PaProperty::ECOM:
                    pa_property->set_trade_id(PaProperty_Old::ECOM);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::TRAVEL:
                    pa_property->set_trade_id(PaProperty_Old::TRAVEL);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::TRAFFIC:
                    pa_property->set_trade_id(PaProperty_Old::TRAFFIC);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::REAL_ESTATE:
                    pa_property->set_trade_id(PaProperty_Old::REAL_ESTATE);
                    break;
                default:
                    break;
            }
            CHECK_AND_SET_FIELD(ori_pa_property, timestamp, pa_property, timestamp);
            CHECK_AND_SET_FIELD(ori_pa_property, good_id, pa_property, good_id);
            CHECK_AND_SET_FIELD(ori_pa_property, brand_id, pa_property, brand_id);
            CHECK_AND_SET_FIELD(ori_pa_property, city_id, pa_property, city_id);
            CHECK_AND_SET_FIELD(ori_pa_property, region_id, pa_property, region_id);
            CHECK_AND_SET_FIELD(ori_pa_property, category_id, pa_property, category_id);
            CHECK_AND_SET_FIELD(ori_pa_property, user_class, pa_property, user_class);
            CHECK_AND_SET_FIELD(ori_pa_property, bhv_type, pa_property, bhv_type);
            CHECK_AND_SET_FIELD(ori_pa_property, good_weight, pa_property, good_weight);
            CHECK_AND_SET_FIELD(ori_pa_property, price, pa_property, price);
            CHECK_AND_SET_FIELD(ori_pa_property, depart_id, pa_property, depart_id);
            CHECK_AND_SET_FIELD(ori_pa_property, dest_id, pa_property, dest_id);
            CHECK_AND_SET_FIELD(ori_pa_property, shop_id, pa_property, shop_id);
            CHECK_AND_SET_REPEATED_FIELD(ori_pa_property, category_ids, pa_property, category_ids);
            CHECK_AND_SET_FIELD(ori_pa_property, url, pa_property, url);
        }
    }

    return 0;
}

int LiteIntentServiceClient::parse_lite_intentservice_response(
        im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllResponse* intentservice_response) {

    CDEBUG_LOG("parse_lite_intentservice_response");
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);

    const im::goldengate::intent::DMPResponse& dmp_response = intentservice_response->dmp_response();

    IntentServiceProcessQueryCtx* intent_ctx =
        dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    CHECK_WARNING_RETURN(intent_ctx != NULL);

    uint32_t intent_lookalike_truncate_num = PD()->global_params_conf->intent_lookalike_truncate_num(); 
    uint32_t intent_pa_lookalike_truncate_num = PD()->global_params_conf->intent_pa_lookalike_truncate_num();

    intent_ctx->_pa_user_profile.reserve(intent_lookalike_truncate_num);
    intent_ctx->_looklike_crowds.reserve(intent_pa_lookalike_truncate_num);
    uint32_t intent_lookalike_cur_num = 0;
    uint32_t intent_pa_lookalike_cur_num = 0;
    bool has_cutoff = false;

    for (uint32_t i = 0; i < dmp_response.user_business_tag_size(); ++i) {
        if (intent_lookalike_cur_num >= intent_lookalike_truncate_num
                && intent_pa_lookalike_cur_num >= intent_pa_lookalike_truncate_num) {
            if (g_switches_on(check_looklike_crowd) && i < dmp_response.user_business_tag_size()) {
                has_cutoff = true;
            }
            break;
        }

        int source = dmp_response.user_business_tag(i).type();

        for (int j = 0; j < dmp_response.user_business_tag(i).tags_size(); ++j) {
            if (intent_lookalike_cur_num >= intent_lookalike_truncate_num &&
                    intent_pa_lookalike_cur_num >= intent_pa_lookalike_truncate_num) {
                break;
            }

            const uap::proto::interface::UserBusinessTagItem& tag_item =
                dmp_response.user_business_tag(i).tags(j);

            if (tag_item.has_property() && tag_item.property().has_only_for_pa()
                    && tag_item.property().only_for_pa()) {
                if (intent_pa_lookalike_cur_num < intent_pa_lookalike_truncate_num) {
                    intent_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& pa_user_profile = intent_ctx->_pa_user_profile.back();
                    set_lookalike_item(tag_item, source, &pa_user_profile);
                    ++intent_pa_lookalike_cur_num;
                }
            } else {
                if (intent_lookalike_cur_num < intent_lookalike_truncate_num) {
                    intent_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& looklike_crowd = intent_ctx->_looklike_crowds.back();
                    set_lookalike_item(tag_item, source, &looklike_crowd);
                    ++intent_lookalike_cur_num;
                }
            }
            if (g_switches_on(check_looklike_crowd)) {
                if (tag_item.basic().has_id()) {
                    const u_int64_t need_check_crowd_id = PD()->global_params_conf->need_check_crowd_id();
                    if (need_check_crowd_id == tag_item.basic().id()) {
                        td.c_stat |= LITE_INTENT_HAVE_EXLUDE_CROWDID;
                    }
                }
                CDEBUG_LOG("lite intent c_stat:%d", td.c_stat);
            }
        }
    }
    
    if (g_switches_on(check_looklike_crowd) && has_cutoff) {
        td.c_stat |= LITE_INTENT_HAS_CUTOFF_CROWDID;
    }
    CDEBUG_LOG("new looklike pa_size[%u], not_pa_size[%u]",
            intent_ctx->_pa_user_profile.size(), intent_ctx->_looklike_crowds.size());

    if (g_switches_on(enable_parse_fc_query_in_lite_intentservice) && intentservice_response->has_behavior_response()) {

        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
    	CDEBUG_LOG("req in lite intentservice, parse bes fc_query from behavior_response, wise_query_list status [%u]", td.is_parse_bes_wise_query_list);
        const auto& bev_res = intentservice_response->behavior_response();
        intent_service_module->parse_fc_query(q_ctx, bev_res);
	    td.is_parse_bes_wise_query_list = true;
    }

    if (g_switches_on(enable_parse_bes_appstore_search_query_lite_intent)
            && intentservice_response->has_behavior_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("lite intentservice parse bes_appstore_search_query from behavior_response");
        const auto& bev_res = intentservice_response->behavior_response();
        intent_service_module->parse_bes_appstore_search_query(q_ctx, bev_res);
    }

    if (g_switches_on(enable_parse_operators_lite_intent) && intentservice_response->has_user_profile_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("lite intentservice parse operatores from user_profile_response.");
        const auto& user_profile = intentservice_response->user_profile_response();
        intent_service_module->parse_operators(q_ctx, user_profile);
    } 

    if (g_switches_on(enable_parse_hierarchy_singals) && intentservice_response->has_user_tag_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("begin to parse hierarchy_trigger_signals in lite intentservice");
        const auto& user_tag = intentservice_response->user_tag_response();
        intent_service_module->parse_user_understand_xbox_signal(q_ctx, intentservice_response->user_tag_response());
    }

    if (g_switches_on(enable_intent_user_action) && intentservice_response->has_user_profile_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("begin to parse user_action_info in lite intentservice");
        intent_service_module->parse_bes_user_action_info(q_ctx, intentservice_response->user_profile_response());
    }

    if (g_switches_on(enable_parse_bes_feed_fc_clk_title_lite_intent) && intentservice_response->has_behavior_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("lite intentservice parse 180_clk_title from behavior_response");
        const auto& bev_res = intentservice_response->behavior_response();
        intent_service_module->parse_half_year_clk_titles(q_ctx, bev_res);
    }

    if (g_switches_on(bes_change_winlose_source_v1) && intentservice_response->has_behavior_response()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module == NULL) {
            CFATAL_LOG("intent_service_module is NULL");
            return -1;
        }
        CDEBUG_LOG("lite intentservice parse bes_win_lose_info from behavior_response");
        const auto& bev_res = intentservice_response->behavior_response();
        intent_service_module->parse_bes_win_lose_info(q_ctx, bev_res);
    }

    if (intentservice_response->has_intent_response()) {
        if (g_switches_on(enable_parse_bes_entity)) {
            for (const auto& entity : intentservice_response->intent_response().bes_ad_clk_entity_list()) {
                UserIntentionItem item;
                make_user_intention_item(entity, item);
                td.user_intention_ad_list.emplace_back(item);
            }
            std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
            CDEBUG_LOG("beslite, length of user_intention_ad_list [%d]", td.user_intention_ad_list.size());
        }

        if (g_switches_on(enable_parse_feed_entity)) {
            for (const auto& entity : intentservice_response->intent_response().search_query_entity_list()) {
                UserIntentionItem item;
                make_user_intention_item(entity, item);
                td.user_intention_query_list.emplace_back(item);
            }
            std::sort(td.user_intention_query_list.begin(), td.user_intention_query_list.end());
            CDEBUG_LOG("feedlite, length of user_intention_query_list [%d]", td.user_intention_query_list.size());

            for (const auto& entity : intentservice_response->intent_response().feed_ad_clk_entity_list()) {
                UserIntentionItem item;
                make_user_intention_item(entity, item);
                td.user_intention_ad_list.emplace_back(item);
            }
            std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
            CDEBUG_LOG("feedlite, length of user_intention_ad_list [%d]", td.user_intention_ad_list.size());
        }
    }

    if (g_switches_on(enable_lite_intentservice_auto_trans_fea) && intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_common_profile()) {
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module != NULL) {
            intent_service_module->parse_common_profile(q_ctx, intentservice_response);
            CDEBUG_LOG("parse lite intentservice response for auto trans to predictor");
        }
    }

    if (td.aspreq_data.adx_trans_req.is_intent_prefetch()) {
        CDEBUG_LOG("begin parse uas rewrite data in lite intent");
        IntentServiceProcessModule* intent_service_module = GET_MODULE(IntentServiceProcessModule);
        if (intent_service_module != NULL && (intent_service_module->hit_intent_prefetch_kpi_opt(q_ctx) || need_parse_feature_with_levelinfo(q_ctx))) {
            // 解析uas_profile数据
            UasProcessModule* uas_module = GET_MODULE(UasProcessModule);
            UasProcessQueryCtx* uas_ctx = dynamic_cast<UasProcessQueryCtx *>(
                GET_MODULE_CONTEXT(q_ctx, UasProcessModule));
            if (uas_module != NULL && uas_ctx != NULL
                && intentservice_response->has_user_profile_response()
                && g_switches_on(liteintent_parse_uas_switch)) {
                // 从意图新接口里解析UAS
                uas_module->handle_intent_merged_uas_data(q_ctx, *intentservice_response);
                CDEBUG_LOG("liteintent parse uas_profile response");
            }

            //解析rewrite数据
            // parse_rewrite_data(q_ctx, intent_service_module, intent_ctx);
            if (g_switches_on(liteintent_parse_rewrite_switch)) {
                uint64_t cur_time = td.feedas_cur_time;
                if (FLAGS_bda_test) {
                    cur_time = 1680162476;
                }
                uint32_t one_week = 3600 * 24 * 7; 

                for (const auto& entity : 
                        intentservice_response->intent_response().search_query_rewrite_feedbw_list()) {
                    UserIntentRewriteItem item;
                    intent_service_module->make_user_intent_query_bidword_item(entity, item);
                    TD(q_ctx).user_query_bidword_list.emplace_back(item);

                    CDEBUG_LOG("current timestamp [%ld]", cur_time);
                    if (cur_time <= entity.timestamp() + one_week) {

                        CDEBUG_LOG("bidword [%s] is added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());
                        const char* query = entity.rewrite_intent().c_str();
                        uint32_t query_len = strlen(query);
                        uint32_t high = 0;
                        uint32_t low = 0;
                        creat_sign_fs64(const_cast<char*>(query), query_len, &high, &low);
                        uint64_t query_sign = (static_cast<uint64_t>(high) << 32) | low;

                        IntentInfoAs searchkeyword_info;
                        searchkeyword_info.query_sign = query_sign;
                        searchkeyword_info.query = entity.rewrite_intent();
                        searchkeyword_info.branch = SQ_WIDE;
                        searchkeyword_info.time_type = SQ_SEVEN_DAY;
                        searchkeyword_info.query_trigger = "as_intentservice";
                        
                        TD(q_ctx).search_keyword_list.emplace_back(searchkeyword_info);
                    } else {
                        CDEBUG_LOG("bidword [%s] is not added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());
                    }
                }

                CDEBUG_LOG("lite_intent length of searchkeyword [%d]", TD(q_ctx).search_keyword_list.size());
            }
    
            if (g_switches_on(liteintent_parse_rewrite_switch)) {
                for (const auto& entity : 
                        intentservice_response->intent_response().title_rewrite_bidword_list()) {
                    UserIntentRewriteItem item(INTENT_TITLE_BIDWORD);
                    intent_service_module->make_user_intent_title_bidword_item(entity, item);
                    TD(q_ctx).user_title_bidword_list.emplace_back(item);
                }
                CDEBUG_LOG("outer liteintent title bidword, length [%d]", TD(q_ctx).user_title_bidword_list.size());
            }
        }
    }

    return 0;
}

void LiteIntentServiceClient::make_user_intention_item(
        const im::goldengate::intent::IntentEntityItem& entity,
        UserIntentionItem& item) {
    item.entity = entity.entity();
    item.type = user_intention_type(static_cast<uint32_t>(entity.type()));
    item.click = entity.click();
    item.show = entity.show();
    item.conv = entity.conv();
    item.click_timestamp = entity.click_timestamp();
    item.show_timestamp = entity.show_timestamp();
    item.score = entity.score();
    item.show_on_click = entity.show_on_click();
    CDEBUG_LOG("make user intention item entity[%s] type[%u] click[%f] show[%f], show_on_click[%u], debug_string[%s]", 
            item.entity.c_str(), item.type, item.click, item.show, item.show_on_click, entity.ShortDebugString().c_str());
}

void LiteIntentServiceClient::set_intentservice_ovlexp(
        im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx) {

    CHECK_NULL_VOID(q_ctx);
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info; 

    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).intentservice_ovlexp_buff,
                sizeof(TD(q_ctx).intentservice_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).intentservice_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], lite_intentservice_ovlexp[%s]",
                        ovlexp_info->module_params(0).params(0).name(),
                        ovlexp_info->module_params(0).params(0).value(),
                        TD(q_ctx).intentservice_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set lite_intentservice request ovlexp_info is null");
    }
}

bool LiteIntentServiceClient::need_parse_feature_with_levelinfo(im::remix::QueryContext *q_ctx)
{
    if (!g_switches_on(intent_set_level_with_tmo_switch)) {
        return false;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx *>(
                GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (!intent_ctx) {
        return false;
    }

    im::goldengate::intent::IntentAllRequest *intentservice_request = intent_ctx->_intentservice_request;
    if (!intentservice_request) {
        return false;
    }

    // level_info
    im::goldengate::intent::FlowInfo *flow_info = intentservice_request->mutable_flow_info();
    // CHECK_STAT(flow_info != NULL, false, "flow_info is null");
    if (!flow_info) {
        return false;
    }

    uint32_t level_info = flow_info->level_info();

    if (INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE == level_info) {
        return true;
    }

    return false;
}

} // namespace feedas
} // namespace feed
