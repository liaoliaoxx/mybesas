// Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved

#include "rtaserver_process_module.h"

#include <ctime>

#include <xbuiltin/DictV2.h>

#include "feedas_adv_data.h"
#include "feedas_mri_trace.h"
#include "feedas_utils.h"
#include "feedas_thread_data.h"
#include "rtaserver_utils.h" // generate_balance_keyid
#include "feedas_lib_md5.h" // MD5String

#include "feedas_dict.h"
#include "strategy_plugin_dict.pb.h"

#define MOD_NAME "RtaserverProcessModule"

namespace feed {
namespace feedas {

MODULE_REGISTER(RtaserverProcessModule);

extern const uint32_t device_brand_id_default = 10;

static const uint32_t REQ_UNKNOWN_OS_MAJOR_VERSION_MARK = 0; // 未知主版本号标记,即请求无版本号
static const uint32_t OS_VERSION_ELEMENT_MIN_COUNT = 1; // 版本号元素的标注最小数量
static const uint32_t OS_VERSION_ELEMENT_MAX_COUNT = 3; // 版本号元素的标注最大数量
static const uint32_t OS_VERSION_MAJOR_INDEX = 0; // 主版本号的索引位置，例如12.0.1，则取第0个，即12
static const uint32_t REALTIME_APP_IAD_ID_POS_SHIFT = 6;
static const uint64_t REALTIME_APP_IAD_ID_POS_MASK = 0x3F;
static const uint32_t ACTIVATE_APP = 0; // 拉活
static const uint32_t DOWNLOAD_APP = 1; // 拉新
static const char DEVICE_ID_ENCRYPT_TYPE_ORIGINAL = '0';
static const char DEVICE_ID_ENCRYPT_TYPE_SHA1 = '1';
static const char DEVICE_ID_ENCRYPT_TYPE_MD5 = '2';

void RtaserverProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    bsl::string& notice_log = TD(q_ctx).notice_log_buffer;
    notice_log.appendf("rtasv_ip=%s ", _rtaserver_ip.c_str());
    notice_log.appendf("rtasv_st=%d ", _is_rtaserver_valid);

    return;
}

bool RtaserverProcessModule::should_ignore(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    if (!g_switches_on(enable_rtaserver)) {
        CDEBUG_LOG("enable_rtaserver is off, not interact rtaserver");
        return true;
    }

    CHECK_WARNING_RETURN(NULL != env &&  NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;

    if (g_switches_on(enable_rtaserver_random)) {
        if (!td.is_request_rtaserver) {
            CDEBUG_LOG("not interact rta_server for random");           
            return true;   
        }
    }

    if (aspreq_data.device_id[0] == '\0') {
        CDEBUG_LOG("device_id is empty");
        if (g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut)) {
            if (td.aspreq_data.os_id != MOB_OS_ID_IPHONE || 
               (td.caid_vec.empty() && td.rta_ios_aaid.empty() 
                && td.rta_ios_bt.empty() && td.rta_ios_ut.empty())) {
                if (!g_switches_on(enable_rta_ios_empty_dev)) {
                    return true;
                } else if (td.aspreq_data.os_id != MOB_OS_ID_IPHONE) {
                    return true;
                }
            }
        } else {
            return true;
        }
    }

    if (g_switches_on(rta_fix_bad_oaid)) {
        if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID && td.aspreq_data.oaid[0] != '\0'
            && 0 == strncmp(td.aspreq_data.device_id, td.aspreq_data.oaid, strlen(td.aspreq_data.oaid))) {
            if(BadOaidDict::seek(td.aspreq_data.oaid) != NULL) {
                CDEBUG_LOG("bad_oaid_dict_res find bad oaid[%s]", td.aspreq_data.oaid);
                return true;
            }
        }
    }

    CDEBUG_LOG("enable_uas is on, interact rtaserver");
    return false;
}

void RtaserverProcessModule::set_rtaserver_ovlexp(
        im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx) {

    CHECK_NULL_VOID(q_ctx);
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;

    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).rtaserver_ovlexp_buff,
                sizeof(TD(q_ctx).rtaserver_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).rtaserver_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], rtaserver_ovlexp[%s]",
                        ovlexp_info->module_params(0).params(0).name(),
                        ovlexp_info->module_params(0).params(0).value(),
                        TD(q_ctx).rtaserver_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set rtaserver request ovlexp_info is null");
    }
}

im::remix::remix_ret_t RtaserverProcessModule::create_rpc_channel(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {

    im::remix::PbrpcModQueryContext* module_ctx = this->get_self_context(q_ctx);

    CHECK_FATAL_RETURN_REMIX(NULL != env &&  NULL != q_ctx);
    CHECK_FATAL_RETURN_REMIX(NULL != module_ctx);

    const char* service_name = _service_name;
    if (FLAGS_rta_new_gst && g_switches_on(rta_new_gst)) {
        service_name = _service_name_new;
        CDEBUG_LOG("use new rta gst[%s]", service_name);
    }
    im::gst::GSTransport* module_transport = im::remix::RemixTransport::instance().get_transport(service_name);

    CHECK_FATAL_RETURN_REMIX(NULL != module_transport);
    
    if (FLAGS_besas_enable_main_sf) {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    } else {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, q_ctx->get_mem_pool());
    }

    CHECK_FATAL_RETURN_REMIX(NULL != module_ctx->_rpc_channel);

    module_ctx->_rpc_channel->create_channel();

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        uint32_t limit_time = TD(q_ctx).elastic_manager.calc_limit_time(ELASTIC_CONTROL_MODULE::RTASERVER_MODULE);
        CDEBUG_LOG("elastic[%u] get rtaserver timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);

        if (limit_time && g_switches_on(elastic_framework_use_rtaserver_timeout)) {
            im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
            CHECK_FATAL_RETURN_REMIX(handler != NULL);
            handler->set_read_tmo_ms(limit_time);
            if (g_switches_on(fixed_elastic_hedge)) {
                handler->set_hedge_tmo_ms(limit_time);
            }
            CDEBUG_LOG("elastic[%u] set rtaserver timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);
        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RtaserverProcessModule::prepare_request(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    CHECK_WARNING_RETURN_REMIX(NULL != env &&  NULL != q_ctx);

    RtaserverProcessQueryCtx* curr_ctx = dynamic_cast<RtaserverProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, RtaserverProcessModule));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    MriLatencyTracer mri_tracer(&RTASERVER_REQ);
    feed::rtaserver::RtaServerRequest* rtaserver_request = NULL;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_rtaserver_req == nullptr) {
            // 只申请一次，后续通过clear清理后复用
            rtaserver_request = new (std::nothrow) feed::rtaserver::RtaServerRequest();
            curr_ctx->_rtaserver_req = rtaserver_request;
        } else {
            rtaserver_request = curr_ctx->_rtaserver_req;
        }
    } else {
        rtaserver_request = dynamic_cast<feed::rtaserver::RtaServerRequest*>(q_ctx->alloc_message(_request_message_name));
    }

    CHECK_WARNING_RETURN_REMIX(rtaserver_request != NULL);

    if (make_rtaserver_request(q_ctx, rtaserver_request) < 0) {
        CWARNING_LOG("make rtaserver request failed");
        return im::remix::REMIX_ERROR;
    }

    // gst add request
    im::rpc::GSTRpcController* cntl = NULL;
    if (FLAGS_besas_enable_main_sf) {
        cntl = new (std::nothrow) im::rpc::GSTRpcController();
        curr_ctx->_rtaserver_cntl = cntl;
    } else {
        cntl = q_ctx->alloc_rpc_controller();
    }
    CHECK_WARNING_RETURN_REMIX(cntl != NULL);

    cntl->set_partition(0);
    cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);
    set_rtaserver_ovlexp(cntl, q_ctx);

    im::gst::GSTController* gst_cntl = cntl->get_transport_controller();
    CHECK_WARNING_RETURN_REMIX(gst_cntl != NULL);

    if (g_switches_on(update_rta_ios_balance_key) 
        && !rtaserver_request->common_info().device_id().empty()) {
        uint32_t key_id = feed::rtaserver::generate_balance_keyid(rtaserver_request->common_info().device_id().c_str());
        gst_cntl->set_balance_key(key_id);
        CDEBUG_LOG("use common_info device_id generate balance_keyid");
    } else {
        uint32_t key_id = feed::rtaserver::generate_balance_keyid(TD(q_ctx).aspreq_data.device_id);
        gst_cntl->set_balance_key(key_id);
    }    

    feed::rtaserver::RtaServerResponse* rtaserver_response = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_rtaserver_res == nullptr) {
            rtaserver_response = new (std::nothrow) feed::rtaserver::RtaServerResponse();
            curr_ctx->_rtaserver_res = rtaserver_response;
        } else {
            rtaserver_response = curr_ctx->_rtaserver_res;
        }
        CHECK_WARNING_RETURN_REMIX(rtaserver_response != NULL);
        curr_ctx->add_request(cntl, rtaserver_request, rtaserver_response);
    } else {
        add_request(q_ctx, cntl, rtaserver_request);
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t RtaserverProcessModule::handle_response(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {

    MriLatencyTracer mri_tracer(&RTASERVER_PROCESS);

    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);

    ::google::protobuf::RpcController* rpc_cntl = NULL;
    feed::rtaserver::RtaServerResponse* rtaserver_response =
        dynamic_cast<feed::rtaserver::RtaServerResponse*>(get_response(q_ctx, 0, &rpc_cntl));
    im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);

    CHECK_WARNING_RETURN_REMIX(rtaserver_response != NULL && cntl != NULL);

    if (g_switches_on(asplog_record_latency)) {
        TD(q_ctx).elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::RTASERVER_MODULE, cntl);
    }

    if (cntl->Failed()) {
        CWARNING_LOG("cntl failed, msg[%s]", cntl->ErrorText().c_str());
        return im::remix::REMIX_ERROR;
    }

    CDEBUG_LOG("rtaserver_response[%s]", rtaserver_response->DebugString().c_str());

    get_self_context(q_ctx)->_rtaserver_ip = STR_DEFAULT(cntl->get_downstream_peer_ip(), "");
    get_self_context(q_ctx)->_is_rtaserver_valid = true;
    get_self_context(q_ctx)->_rtaserver_res = rtaserver_response;

    return im::remix::REMIX_GO_ON;
}

int RtaserverProcessModule::generate_ios_nodeviceid_key(im::remix::QueryContext* q_ctx, std::string& rta_ios_deviceid) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;

    bsl::string deviceinfo_key = "";
    if (strlen(aspreq_data.encoded_ua_new) > 0) {
        deviceinfo_key.appendf("%s", aspreq_data.encoded_ua_new);
    } else {
        deviceinfo_key.appendf("%s", aspreq_data.encoded_ua);
    }

    if (strlen(aspreq_data.user_ip_str) > 0) {
        deviceinfo_key.appendf("%s", aspreq_data.user_ip_str);
    } else if (strlen(aspreq_data.user_ipv6_str) > 0) {
        deviceinfo_key.appendf("%s", aspreq_data.user_ipv6_str);
    }
    
    if (!deviceinfo_key.empty()) {
        rta_ios_deviceid = deviceinfo_key.c_str();
    } else {
        rta_ios_deviceid = aspreq_data.search_id;
    }
    CDEBUG_LOG("generate_ios_nodeviceid_key[%s]", rta_ios_deviceid.c_str());
    return 0;
}

int RtaserverProcessModule::set_extra_device_id(
        im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request, bool& is_update_device_id) {
    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;
    feed::rtaserver::CommonInfo* common_info = rtaserver_request->mutable_common_info();
    std::vector<std::string> caid_version_vec;
    parse_string_into_string_vector(PD()->global_params_conf->caid_versions(), caid_version_vec);
    std::string latest_version_caid;
    for (int i = 0; i < caid_version_vec.size(); i++) {
        for (int j = 0; j < td.caid_vec.size(); j++) {
            if (caid_version_vec[i] == td.caid_vec[j].first) {
                latest_version_caid = td.caid_vec[j].second;
                CDEBUG_LOG("get latest version caid[%s]", td.caid_vec[j].second.c_str());
                break;
            }
        }
        if (!latest_version_caid.empty()) {
            break;
        }
    }
    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if ((aspreq_data.device_id[0] == '\0') 
            || (std::string(aspreq_data.device_id) == td.rta_ios_aaid)) {
            is_update_device_id = true;
        }
        for (int i = 0; i < td.caid_vec.size(); i++) {
            if (std::string(aspreq_data.device_id) == td.caid_vec[i].second) {
                is_update_device_id = true;
                break;
            }
        }
        
        if (aspreq_data.device_id[0] != '\0' && td.device_id_is_valid) {
            common_info->set_device_id(aspreq_data.device_id);
        } else if (!latest_version_caid.empty()) {
            common_info->set_device_id(latest_version_caid.c_str());
            CDEBUG_LOG("besrta set latest_version_caid[%s] to device_id", latest_version_caid.c_str());
        } else if (!td.rta_ios_aaid.empty()) {
            common_info->set_device_id(td.rta_ios_aaid.c_str());
            CDEBUG_LOG("besrta set rta_ios_aaid[%s] to device_id", td.rta_ios_aaid.c_str());
        } else if (g_switches_on(pdd_paid_update) && !td.paid.empty()) {
            common_info->set_device_id(td.paid.c_str());
            CDEBUG_LOG("besrta set paid[%s] to device_id", td.paid.c_str());
        } else if (!td.rta_ios_bt.empty() || !td.rta_ios_ut.empty()) {
            std::string comb_bt_ut = td.rta_ios_bt + td.rta_ios_ut;
            common_info->set_device_id(comb_bt_ut.c_str());
            CDEBUG_LOG("besrta set comb_bt_ut[%s] to device_id", comb_bt_ut.c_str());
        } else if (g_switches_on(enable_rta_ios_empty_dev)) {
            if (g_switches_on(update_rta_ios_balance_key)) {
                std::string rta_ios_deviceid;
                generate_ios_nodeviceid_key(q_ctx, rta_ios_deviceid);
                common_info->set_device_id(rta_ios_deviceid.c_str());
                CDEBUG_LOG("set ios_nodeviceid_key[%s]", rta_ios_deviceid.c_str());
            } else {
                common_info->set_device_id("");
            }
            is_update_device_id = true;
            CDEBUG_LOG("ios empty device set null");
        } else {
            is_update_device_id = false;
        }
        if (g_switches_on(rtaserver_update_idfa) && aspreq_data.idfa[0] == '\0') {
            is_update_device_id = true;
            CDEBUG_LOG("empty idfa set is_update_device_id true");
        }
    } else {
        common_info->set_device_id(aspreq_data.device_id);
    }
    return 0;
}

int RtaserverProcessModule::make_rtaserver_request(
        im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request) {

    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);

    if (make_rtaserver_interact_info(q_ctx, rtaserver_request) < 0) {
        CWARNING_LOG("make rtaserver request interact_info failed");
        return -1;
    }

    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;

    rtaserver_request->set_qid(aspreq_data.qid_64);

    uint32_t rta_cmd = PD()->global_params_conf->interact_rtaserver_cmd();
    if (g_switches_on(enable_rta_trochi_cmd) && FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && td.trochi_index_conf) {
        rta_cmd = td.trochi_index_conf->downstream_param().interact_rtaserver_cmd();
    }

    switch (rta_cmd) {
        case 0:
            rtaserver_request->set_cmd(feed::rtaserver::READ_ONLY);
            CDEBUG_LOG("req rtaserver cmd[0] -> READ_ONLY");
            break;
        case 1:
            rtaserver_request->set_cmd(feed::rtaserver::WRITE_ONLY);
            CDEBUG_LOG("req rtaserver cmd[1] -> WRITE_ONLY");
            break;
        case 2:
            rtaserver_request->set_cmd(feed::rtaserver::WRITE_AND_RETURN_REDIS);
            CDEBUG_LOG("req rtaserver cmd[2] WRITE_AND_RETURN_REDIS");
            break;
        case 3:
            rtaserver_request->set_cmd(feed::rtaserver::SYNCH_WRITE_AND_READ);
            CDEBUG_LOG("req rtaserver cmd[3] SYNCH_WRITE_AND_READ");
            break;
        case 4:
            rtaserver_request->set_cmd(feed::rtaserver::WRITE_AND_RETURN_REDIS_AS);
            CDEBUG_LOG("req rtaserver cmd[4] WRITE_AND_RETURN_REDIS_AS");
            break;
        case 5:
            rtaserver_request->set_cmd(feed::rtaserver::WRITE_AND_RETURN_REDIS_PROXY);
            CDEBUG_LOG("req rtaserver cmd[5] WRITE_AND_RETURN_REDIS_PROXY");
            break;
        default:
            rtaserver_request->set_cmd(feed::rtaserver::READ_ONLY);
            CDEBUG_LOG("req rtaserver cmd[default] READ_ONLY");
            break;
    }
    // bes流量，默认走hash，使用hgetall方式获取所有RTA结果
    rtaserver_request->set_redis_cmd_type(feed::rtaserver::RedisCmdType::HGETALL);
    if (g_switches_on(enable_rta_idea_bid)) {
        rtaserver_request->set_need_wait(false);
        rtaserver_request->set_req_type_bit(feed::rtaserver::SIGNAL_ONLY);
    }

    feed::rtaserver::CommonInfo* common_info = rtaserver_request->mutable_common_info();

    // 设置 srcid & cmatch
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        common_info->add_src_id(aspreq_data.src_id[i]);
        common_info->add_cmatchs(aspreq_data.cmatch[i]);
    }

    // 设置操作系统信息
    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        common_info->set_os_type(feed::rtaserver::ANDROID);
        if (aspreq_data.android_id[0] != '\0') {
            common_info->set_android_id(aspreq_data.android_id);
            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_RTA_SERVER);
                add_req_id->set_id_type(DUMP_ANDROID_ID);
                add_req_id->set_id_value(common_info->android_id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
        
        if (aspreq_data.oaid[0] != '\0') {
            if (g_switches_on(rta_fix_bad_oaid)) {
                if (BadOaidDict::seek(td.aspreq_data.oaid) == NULL) {
                    CDEBUG_LOG("rtabs user_info set oaid[%s]", td.aspreq_data.oaid);
                    common_info->set_oaid(td.aspreq_data.oaid);
                }
            } else {
                common_info->set_oaid(td.aspreq_data.oaid);
            }
        }
        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_RTA_SERVER);
            add_req_id->set_id_type(DUMP_OAID);
            add_req_id->set_id_value(common_info->oaid());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        common_info->set_os_type(feed::rtaserver::IOS);
    } else {
        common_info->set_os_type(feed::rtaserver::UNKNOWN);
    }
    
    bool is_update_device_id = false;
    if (g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut)) {
        if (set_extra_device_id(q_ctx, rtaserver_request, is_update_device_id) != 0) {
            return -1;
        }
    } else {
        common_info->set_device_id(aspreq_data.device_id);
    }
    if (g_switches_on(enable_bes_req_dump)) {
        baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
        add_req_id->set_stage(AS_RTA_SERVER);
        add_req_id->set_id_type(DUMP_DEVICE_ID);
        add_req_id->set_id_value(common_info->device_id());
        CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
    }
    if ((g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut) && aspreq_data.device_id[0] == '\0')
    || (g_switches_on(enable_rta_ios_empty_dev) && !td.device_id_is_valid)) {
        common_info->set_device_id_encrypt_type(feed::rtaserver::ORIGINAL);
    } else {
        if (aspreq_data.device_id_encrypt_type[0] == DEVICE_ID_ENCRYPT_TYPE_ORIGINAL) {
            common_info->set_device_id_encrypt_type(feed::rtaserver::ORIGINAL);
        } else if (aspreq_data.device_id_encrypt_type[0] == DEVICE_ID_ENCRYPT_TYPE_SHA1) {
            common_info->set_device_id_encrypt_type(feed::rtaserver::SHA1);
        } else if (aspreq_data.device_id_encrypt_type[0] == DEVICE_ID_ENCRYPT_TYPE_MD5) {
            common_info->set_device_id_encrypt_type(feed::rtaserver::MD5);
        } else {
            CWARNING_LOG("unkown device_id_encrypt_type[%s]", aspreq_data.device_id_encrypt_type);
            return -1;
        }
    }

    if (g_switches_on(enable_rta_ios_add_caid_aaid_bt_ut)) {
        for (int i = 0; i < td.caid_vec.size(); i++) {
            feed::rtaserver::CaidInfo* caid_info = common_info->add_caid_info();
            caid_info->set_caid_version(td.caid_vec[i].first);
            caid_info->set_caid(td.caid_vec[i].second);
            CDEBUG_LOG("besrta add caid[%s] version[%s] to common_info", td.caid_vec[i].second.c_str(), td.caid_vec[i].first.c_str());
        }
        common_info->set_is_update_device_id(is_update_device_id);
        if (!td.rta_ios_aaid.empty()) {
            common_info->set_aaid(td.rta_ios_aaid);
        }
        if (!td.rta_ios_bt.empty()) {
            common_info->set_bt(td.rta_ios_bt);
        }
        if (!td.rta_ios_ut.empty()) {
            common_info->set_ut(td.rta_ios_ut);
        }
    }

    if (g_switches_on(rtaserver_update_idfa) && aspreq_data.idfa[0] != '\0') {
        common_info->set_idfa(aspreq_data.idfa);
        CDEBUG_LOG("rtaserver set idfa[%s]", aspreq_data.idfa);
    }
    if (g_switches_on(enable_parse_paid) && !td.paid.empty()) {
        common_info->set_paid(td.paid);
        CDEBUG_LOG("rtaserver set paid[%s]", td.paid.c_str());
    }

    // ip信息默认下发，由rtaserver处理
    common_info->set_user_ip_v4(aspreq_data.user_ip_str);
    common_info->set_user_ip_v6(aspreq_data.user_ipv6_str);
    // bes流量，默认走hash
    common_info->set_redis_hash_format(true);

    if (g_switches_on(pdd_support_rta_bid)) {
        common_info->set_media_id(aspreq_data.media_id);

        // 只取第一个媒体行业
        if (aspreq_data.bes_media_group_list.size()) {
            common_info->set_bes_media_group(aspreq_data.bes_media_group_list[0]);
        }

        for (int i = 0; i < aspreq_data.iad_ex_list.size(); ++i) {
            common_info->add_installed_app_list(aspreq_data.iad_ex_list[i]);
        }
    }

    if (g_switches_on(send_appsid_to_rta)) {
        common_info->set_app_sid(aspreq_data.chargelog[0].app_sid);
        CDEBUG_LOG("send appsid to besrtaserver");
    }

    if (g_switches_on(rtaserver_add_adclass)) {
        uint32_t ad_class = std::atoi(aspreq_data.chargelog[0].adclass);
        common_info->set_ad_class(ad_class);
        CDEBUG_LOG("send adclass[%lu] to besrtaserver", ad_class);
    }

    if (g_switches_on(rtaserver_add_bundle_tu)) {
        common_info->set_apk_id(aspreq_data.bundle_id);
        common_info->set_tuid(aspreq_data.chargelog[0].tu);
        CDEBUG_LOG("send apk_id[%s] tu[%s] to besrtaserver", aspreq_data.bundle_id, aspreq_data.chargelog[0].tu);
    }

    if (g_switches_on(send_sensitive_to_rta)) {
        common_info->set_model(aspreq_data.mobile_model);
        common_info->set_osv(td._os_version);
        CDEBUG_LOG("send model and osv to besrtaserver"); 
    }

    if (g_switches_on(enable_rta_long_cache)) {
        common_info->set_trochi_index(aspreq_data.bes_stra.trochi_index);
        common_info->set_need_long_cache(true);
        CDEBUG_LOG("set trochi_index[%u] need long_cache", aspreq_data.bes_stra.trochi_index);
    }

    CDEBUG_LOG("add rtaserver common_info[%s]", common_info->ShortDebugString().c_str());

    get_self_context(q_ctx)->_rtaserver_req = rtaserver_request;

    return 0;
}

uint32_t get_os_major_version(const char* android_version) {
    if (NULL == android_version) {
        return REQ_UNKNOWN_OS_MAJOR_VERSION_MARK;
    }

    std::vector<std::string> version_str_vec;
    split_string_to_vec(android_version, '.', &version_str_vec);
    if (version_str_vec.size() >= OS_VERSION_ELEMENT_MIN_COUNT
            && version_str_vec.size() <= OS_VERSION_ELEMENT_MAX_COUNT
            && OS_VERSION_MAJOR_INDEX < version_str_vec.size()) {
        try {
            uint32_t major_version = boost::lexical_cast<uint32_t>(version_str_vec[OS_VERSION_MAJOR_INDEX]);
            CDEBUG_LOG("user OS major version[%d]", major_version);
            return major_version;
        } catch (boost::bad_lexical_cast& e) {
            CDEBUG_LOG("catch exception when converting version to int, msg[%s]", e.what());
        } catch (...) {
            CDEBUG_LOG("catch unknown exception when converting version to int");
        }
    } else {
        CWARNING_LOG("user os_version[%s] not in the format MAJOR.MINOR.PATCH", android_version);
    }

    return REQ_UNKNOWN_OS_MAJOR_VERSION_MARK;
}

char BES_PREFETCH_USER_TOKENS_DICT[] = "bes_prefetch_user_tokens_dict";
char BES_PREFETCH_USERS_DICT[] = "bes_prefetch_users_dict";
char BES_RTA_PREFETCH_USER_DICT_NEW[] = "bes_rta_prefetch_user_dict_new";

int RtaserverProcessModule::make_rtaserver_interact_info(
        im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request) {

    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;
    if (g_switches_on(enable_rta_ios_empty_dev) && td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        td.device_id_is_valid = is_valid_device_id(aspreq_data.device_id);
        if (!td.device_id_is_valid && td.caid_vec.empty() && td.rta_ios_aaid.empty() 
                && td.rta_ios_bt.empty() && td.rta_ios_ut.empty()) {
            td.ios_device_id_all_null = true;
        }
        if (g_switches_on(rtaserver_update_idfa) 
            && td.caid_vec.empty() && td.rta_ios_aaid.empty() 
            && td.rta_ios_bt.empty() && td.rta_ios_ut.empty()
            && aspreq_data.idfa[0] == '\0') {
            td.ios_device_id_all_null = true;
            CDEBUG_LOG("ios_device_id_all_null update");
        }
        CDEBUG_LOG("ios device[%s] device_id_is_valid[%lu] ios_device_id_all_null[%lu]", 
                            aspreq_data.device_id, td.device_id_is_valid, td.ios_device_id_all_null);
    }

    uint32_t rand_num = std::rand() % RAND_MAX; // 用户级别随机数
    uint32_t max_rta_interact_size = PD()->global_params_conf->max_rta_interact_size(); // 防止异常词表

    bool is_iad_credible = true;
    if (g_switches_on(enable_rtaserver_user_app)) {
        auto iad_list = td.aspreq_data.iad_ex_list;
        uint64_t app_state = 0;
        for (int i = 0; i < iad_list.size(); ++i) {
            app_state |= iad_list[i];
        }
        if (app_state == 0) {
            is_iad_credible = false;
        }
    }

    std::unordered_map<std::string, uint32_t> refresh_cache_map;

    if (g_switches_on(rta_refresh_cache)) {
        size_t params_size = PD()->global_params_conf->rta_refresh_cache_params_size();
        for (size_t idx = 0; idx < params_size; idx++) {
            const auto& refresh_cache_param = PD()->global_params_conf->rta_refresh_cache_params(idx);
            if (refresh_cache_param.alive() == 1 && refresh_cache_param.has_period()) {
                refresh_cache_map.emplace(refresh_cache_param.token(), refresh_cache_param.period());
            }   
        }

        CDEBUG_LOG("RtaserverProcessModule rta_refresh_cache_params_map size[%zu]",
            refresh_cache_map.size());
    }

    const std::string& bes_rta_users_key = PD()->global_params_conf->bes_rta_users_key();

    const feed::feedas::new_dict::z::BesPrefetchUserTokensDict::V* bes_rta_tokens = NULL;
    bes_rta_tokens = BesPrefetchUserTokensDict::seek(bes_rta_users_key.c_str());

    CHECK_STAT_FATAL(bes_rta_tokens != NULL, -1,
            "BesRtaPrefetch bes_rta_users_key [%s] fetch empty tokens", bes_rta_users_key.c_str());

    CDEBUG_LOG("BesRtaPrefetch bes_rta_users_key [%s] tokens [%s]",
            bes_rta_users_key.c_str(), bes_rta_tokens->tokens().c_str());

    std::vector<std::string> tokens;
    split_string_to_vec(bes_rta_tokens->tokens().c_str(), ',', &tokens);

    int line = 0;
    for (auto token : tokens) {

        if (g_switches_on(send_sensitive_to_rta)) {

        const feed::feedas::new_dict::z::BesRtaPreFetchUserDictNew::V* iter = NULL;
        iter = BesRtaPreFetchUserDictNew::seek(token.c_str());

        if (iter == NULL) {
            continue;
        }

        if (!should_interact_rta_server(q_ctx, iter->api_url().c_str(), rand_num, is_iad_credible)) {
            continue;
        }

        bool is_need_send_ios_empty_dev = false;
        if (g_switches_on(enable_rta_ios_empty_dev) && td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (BesIosNullDeviceTokenWhiteDict::seek(token.c_str()) != NULL) {
                is_need_send_ios_empty_dev = true;
            } else if (td.ios_device_id_all_null) {
                continue;
            }
        }

        feed::rtaserver::InteractInfo* interact_info = rtaserver_request->add_interact_info();
        if (interact_info == NULL) {
            CWARNING_LOG("line[%d] get interact_info point failed", line);
            continue;
        }
        if (is_need_send_ios_empty_dev) {
            interact_info->set_is_requesting_with_invalid_device_id(true);
        }

        interact_info->set_customer_id(iter->customer_id());

        interact_info->set_rta_url(iter->api_url().c_str());
        interact_info->set_token(token.c_str());
        if (iter->rta_customer_token().c_str()[0] != '\0') {
            interact_info->set_rta_custom_token(iter->rta_customer_token().c_str());
        }

        if (g_switches_on(rta_refresh_cache)) {
            const auto& cache_it = refresh_cache_map.find(token);
            if (cache_it != refresh_cache_map.end()) {
                interact_info->set_refresh_cache_time(cache_it->second);
            }
        }

        uint32_t request_timeout = iter->request_timeout();
        request_timeout = std::max(request_timeout, PD()->global_params_conf->rta_prefetch_request_timeout());
        interact_info->set_timeout(request_timeout);

        interact_info->set_cache_time(iter->cache_time());
        for (int i = 0; i < iter->rta_ids_size(); ++i) {
            interact_info->add_rta_ids(iter->rta_ids(i));
        }

        if (g_switches_on(bes_rta_antou_open) 
                && (BesRtaAntouAppsidWhiteDict::seek(aspreq_data.chargelog[0].app_sid) != NULL)
                && (BesRtaAntouTokenWhiteDict::seek(token.c_str()) != NULL)) {
            interact_info->set_flow_type(feed::rtaserver::SHOUBAI);
        } else {
            interact_info->set_flow_type(feed::rtaserver::UNION);
        }

        if (iter->need_device_brand_id()) {
            if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                const feed::feedas::new_dict::z::DeviceBrandFormatDict::V* device_brand_format_dict_ptr = NULL;
                if ((device_brand_format_dict_ptr = DeviceBrandFormatDict::seek(
                                aspreq_data.mobile_model)) != NULL) {
                    interact_info->set_android_device_brand_type(device_brand_format_dict_ptr->device_brand_id());
                } else {
                    interact_info->set_android_device_brand_type(device_brand_id_default);
                }
            }
        }

        if (iter->need_os_major_version()) {
            interact_info->set_os_major_version(get_os_major_version(aspreq_data.android_version));
        }

        if (iter->need_cuid() && aspreq_data.mob_cuid[0] != '\0') {
            std::vector<std::string> cuid_split_str;
            split_string_to_vec(aspreq_data.mob_cuid, '|', &cuid_split_str);
            if (cuid_split_str.size() > 0) {
                char cuid_md5_str[MD5_SIZE] = {0};
                std::transform(cuid_split_str[0].begin(), cuid_split_str[0].end(),
                        cuid_split_str[0].begin(), ::toupper);
                MDString(cuid_md5_str, const_cast<char*>(cuid_split_str[0].c_str()));
                interact_info->set_cuid_md5(cuid_md5_str);
            }
            interact_info->set_cuid(aspreq_data.mob_cuid);
            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_RTA_SERVER);
                add_req_id->set_id_type(DUMP_CUID);
                add_req_id->set_id_value(interact_info->cuid());
            }
        }

        if (iter->is_alipay_request()) {
            interact_info->set_cunstomer_request_format(feed::rtaserver::ALIPAY_JSON_REQUEST);
        }

        if (g_switches_on(enable_bes_rta_exp_id)) {
            const RtaExpInfo* exp_info = PD()->rta_exp_info_conf->get_bes_rta_exp_by_key(token);
            if (exp_info != nullptr) { 
                if (exp_info->exp_id() != 0) {
                    interact_info->set_exp_id(exp_info->exp_id());
                }
            }
        }

        } else {

        const feed::feedas::new_dict::z::BesRtaPreFetchUserDict::V* iter = NULL;
        iter = BesRtaPreFetchUserDict::seek(token.c_str());

        if (iter == NULL) {
            CDEBUG_LOG("BesRtaPrefetch token [%s] no found", token.c_str());
            continue;
        }

        if (!should_interact_rta_server(q_ctx, iter->api_url().c_str(), rand_num, is_iad_credible)) {
            CDEBUG_LOG("line[%d] skip interact rtaserver", line);
            continue;
        }

        bool is_need_send_ios_empty_dev = false;
        if (g_switches_on(enable_rta_ios_empty_dev) && td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            if (BesIosNullDeviceTokenWhiteDict::seek(token.c_str()) != NULL) {
                is_need_send_ios_empty_dev = true;
            } else if (td.ios_device_id_all_null) {
                CDEBUG_LOG("ios_device_id_all_null token[%s] skip interact rtaserver", token.c_str());
                continue;
            }
        }

        feed::rtaserver::InteractInfo* interact_info = rtaserver_request->add_interact_info();
        if (interact_info == NULL) {
            CWARNING_LOG("line[%d] get interact_info point failed", line);
            continue;
        }
        if (is_need_send_ios_empty_dev) {
            interact_info->set_is_requesting_with_invalid_device_id(true);
            CDEBUG_LOG("ios_device_id_all_null token[%s] interact rtaserver", token.c_str());
        }

        interact_info->set_rta_url(iter->api_url().c_str());
        interact_info->set_token(token.c_str());
        if (iter->rta_customer_token().c_str()[0] != '\0') {
            interact_info->set_rta_custom_token(iter->rta_customer_token().c_str());
        }

        if (g_switches_on(rta_refresh_cache)) {
            const auto& cache_it = refresh_cache_map.find(token);
            if (cache_it != refresh_cache_map.end()) {
                interact_info->set_refresh_cache_time(cache_it->second);
                CDEBUG_LOG("make_rtaserver_interact_info token[%s] refresh_cache_time[%u]",
                        token.c_str(), cache_it->second);
            }
        }

        uint32_t request_timeout = iter->request_timeout();
        request_timeout = std::max(request_timeout, PD()->global_params_conf->rta_prefetch_request_timeout());
        CDEBUG_LOG("set rta prefetch request_timeout[%u]", request_timeout);
        interact_info->set_timeout(request_timeout);

        interact_info->set_cache_time(iter->cache_time());
        for (int i = 0; i < iter->rta_ids_size(); ++i) {
            interact_info->add_rta_ids(iter->rta_ids(i));
        }

        if (g_switches_on(bes_rta_antou_open) 
                && (BesRtaAntouAppsidWhiteDict::seek(aspreq_data.chargelog[0].app_sid) != NULL)
                && (BesRtaAntouTokenWhiteDict::seek(token.c_str()) != NULL)) {
            interact_info->set_flow_type(feed::rtaserver::SHOUBAI);
            CDEBUG_LOG("app_sid[%s] token[%s] use rta antou", 
                    aspreq_data.chargelog[0].app_sid, token.c_str());
        } else {
            interact_info->set_flow_type(feed::rtaserver::UNION);
        }

        if (iter->need_device_brand_id()) {
            if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                const feed::feedas::new_dict::z::DeviceBrandFormatDict::V* device_brand_format_dict_ptr = NULL;
                if ((device_brand_format_dict_ptr = DeviceBrandFormatDict::seek(
                                aspreq_data.mobile_model)) != NULL) {
                    interact_info->set_android_device_brand_type(device_brand_format_dict_ptr->device_brand_id());
                } else {
                    interact_info->set_android_device_brand_type(device_brand_id_default);
                }
            }
        }

        if (iter->need_os_major_version()) {
            interact_info->set_os_major_version(get_os_major_version(aspreq_data.android_version));
        }

        if (iter->need_cuid() && aspreq_data.mob_cuid[0] != '\0') {
            std::vector<std::string> cuid_split_str;
            split_string_to_vec(aspreq_data.mob_cuid, '|', &cuid_split_str);
            if (cuid_split_str.size() > 0) {
                char cuid_md5_str[MD5_SIZE] = {0};
                std::transform(cuid_split_str[0].begin(), cuid_split_str[0].end(),
                        cuid_split_str[0].begin(), ::toupper);
                MDString(cuid_md5_str, const_cast<char*>(cuid_split_str[0].c_str()));
                interact_info->set_cuid_md5(cuid_md5_str);
            }
            interact_info->set_cuid(aspreq_data.mob_cuid);
            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_RTA_SERVER);
                add_req_id->set_id_type(DUMP_CUID);
                add_req_id->set_id_value(interact_info->cuid());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                        add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }

        if (iter->is_alipay_request()) {
            interact_info->set_cunstomer_request_format(feed::rtaserver::ALIPAY_JSON_REQUEST);
        }

        if (g_switches_on(enable_bes_rta_exp_id)) {
            const RtaExpInfo* exp_info = PD()->rta_exp_info_conf->get_bes_rta_exp_by_key(token);
            if (exp_info != nullptr) { 
                CDEBUG_LOG("BesRtaUtils make_rtaserver_interact_info: token[%s] has exp_info", token.c_str());
                if (exp_info->exp_id() != 0) {
                    interact_info->set_exp_id(exp_info->exp_id());
                    CDEBUG_LOG("BesRtaUtils make_rtaserver_interact_info: set exp_id[%lu]", interact_info->exp_id());
                }
            }
        }

        CDEBUG_LOG("line[%d] interact_info[%s]", line++, interact_info->ShortDebugString().c_str());
        }
    }

    return 0;
}

char RTA_USER_CMATCH_APPSID_BLACKLIST[] = "rta_user_cmatch_appsid_blacklist";
char RTA_USER_QPS_LIMIT_DICT[] = "rta_user_qps_limit_dict";
char RTA_USER_APP_DICT[] = "rta_user_app_dict";
char RTA_USER_APPSID_WHITE_LIST[] = "rta_user_appsid_white_list";
bool RtaserverProcessModule::should_interact_rta_server(
        im::remix::QueryContext* q_ctx, const char* api_url, uint32_t rand_num, const bool& is_iad_credible) {

    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.src_num < 1) {
        return false;
    }
    uint32_t cmatch = aspreq_data.cmatch[0];

    if (g_switches_on(enable_rtaserver_user_app)) {
        const std::string& cmatchs = PD()->global_params_conf->rta_user_cmatch_blacklist();

        if (is_src_in_config(cmatchs, cmatch)) {
            CDEBUG_LOG("cmatch[%u] hit rta_user_cmatch_blacklist", cmatch);
        } else {
            const feed::feedas::new_dict::z::RtaUserAppDict::V* user_app = NULL;
            if ((user_app = RtaUserAppDict::seek(api_url)) != NULL) {
                uint32_t appbit = user_app->appbit();
                uint32_t iad_ex_idx = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                uint64_t iad_id = ((uint64_t) 1) << bit_idx;
                if (!is_iad_credible && appbit < 64) {
                    iad_id = ((uint64_t) 1) << appbit;
                }
                auto iad_list = td.aspreq_data.iad_ex_list;
                if (is_iad_credible) {
                    if (user_app->app_type() == ACTIVATE_APP &&
                            (iad_list.size() > iad_ex_idx && ((iad_list[iad_ex_idx] & iad_id) != 0))) {
                        CDEBUG_LOG("api_url[%s] appbit[%u] hit rta_user_app_dict", api_url, appbit);
                    } else if (user_app->app_type() == DOWNLOAD_APP &&
                            (iad_list.size() > iad_ex_idx && ((iad_list[iad_ex_idx] & iad_id) == 0))) {
                        CDEBUG_LOG("api_url[%s] appbit[%u] hit rta_user_app_dict", api_url, appbit);
                    } else {
                        CDEBUG_LOG("api_url[%s] appbit[%u] iad ex list not match", api_url, appbit);
                        return false;
                    }
                } else {
                    if (td.aspreq_data.iad_id != 0 && appbit < 64) {
                        if ((user_app->app_type() == ACTIVATE_APP && ((td.aspreq_data.iad_id & iad_id) != 0)) ||
                                (user_app->app_type() == DOWNLOAD_APP && ((td.aspreq_data.iad_id & iad_id) == 0))) {
                            CDEBUG_LOG("api_url[%s] appbit[%u] hit rta_user_app_dict", api_url, appbit);
                        } else {
                            CDEBUG_LOG("api_url[%s] appbit[%u] iad id not match", api_url, appbit);
                            return false;
                        }
                    } else if (user_app->app_type() == DOWNLOAD_APP){
                        CDEBUG_LOG("no iad, call for download");
                    } else {
                        CDEBUG_LOG("api_url[%s] appbit[%u] has no iad, not call", api_url, appbit);
                        return false;
                    }
                }
            } else {
                CDEBUG_LOG("not find api_url[%s]", api_url);
            }
        }
    }

    if (RtaUserCmatchAppsidBlacklistDict::seek(api_url, cmatch, aspreq_data.app_sid) != NULL) {
        CDEBUG_LOG("api_url[%s] cmatch[%u] app_sid[%s] hit rta_user_cmatch_appsid_blacklist",
                api_url, cmatch, aspreq_data.app_sid);
        return false;
    }

    if (g_switches_on(enable_rta_appsid_white_list)) {
        const feed::feedas::new_dict::z::RtaUserAppsidWhitelist::V* appsid_whitelist = NULL;
        if ((appsid_whitelist = RtaUserAppsidWhitelist::seek(api_url)) != NULL) {
            bool is_hit_appsid = false;
            for (int i = 0; i < appsid_whitelist->appsid_list().size(); ++i) {
                if (strcmp(aspreq_data.chargelog[0].app_sid, appsid_whitelist->appsid_list(i).c_str()) == 0) {
                    is_hit_appsid = true;
                    CDEBUG_LOG("api[%s] app_sid[%s] need to send rtaserver", api_url, aspreq_data.chargelog[0].app_sid);
                    break;
                }
            }
            if (is_hit_appsid == false) {
                CDEBUG_LOG("api[%s] app_sid[%s] not need to send rtaserver", api_url, aspreq_data.chargelog[0].app_sid);
                return false;
            }
        }
    }

    double probs = PD()->global_params_conf->interact_rta_default_probability();
    const feed::feedas::new_dict::z::RtaUserQpsLimit::V* qps_limit = NULL;
    if ((qps_limit = RtaUserQpsLimitDict::seek(api_url)) != NULL) {
        probs = qps_limit->request_probs();
        CDEBUG_LOG("update qps_limit to %lf", probs);
    } else {
        CDEBUG_LOG("not find qps limit, interact acquiescently");
        return true;
    }

    uint32_t interact_prob = (uint32_t)(std::min(probs, 1.0) * RAND_MAX);

    if (g_switches_on(rta_user_limit_down)) {
        interact_prob = (uint32_t)(1.0 * RAND_MAX);
        CDEBUG_LOG("user limit dict down to rtaserver");
    }

    return rand_num <= interact_prob;
}

int RtaserverProcessModule::initialize_service(const im::remix::RemixConfUnit* module_conf_unit) {
    if (FLAGS_rta_new_gst) {
        CHECK_FATAL_RETURN(module_conf_unit != nullptr);
        if (module_conf_unit->get_conf_cstr("service_name_new",
                    _service_name_new, sizeof(_service_name_new)) != 0) {
            CWARNING_LOG("fail to load service_name_new");
            return -1;
        }

        im::remix::RemixTransport::instance().register_transport(_service_name_new);
        CDEBUG_LOG("upstream module : regist transport[%s]", _service_name_new);
    }
    return PbrpcBaseModule::initialize_service(module_conf_unit);
}

int RtaserverProcessModule::enable_transport() {
    if (FLAGS_rta_new_gst) {
        if (im::remix::RemixTransport::instance().enable_transport(_service_name_new) < 0) {
            CFATAL_LOG("upstream module[%s] : enable transport fialed", _service_name_new);
            return -1;
        }
        CDEBUG_LOG("upstream module : enable transport[%s]", _service_name_new);
    }
    return PbrpcBaseModule::enable_transport();
}

} // namespace feedas
} // namespace feed

#undef MOD_NAME
/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
