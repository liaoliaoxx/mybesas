#include "ad_anti_service.pb.h"
#include "el_common.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "feedas_ubmonitor.h"
#include "antiService_client.h"
#include "anti_service.pb.h"
#include "feedas_dict.h"
#include "time.h"
namespace feed {
namespace feedas {

using ad_anti_service::AdAntiRequestProto;
using ad_anti_service::AdAntiResponseProto;
using ad_anti_service::AdResult;
using ad_anti_service::AdField;
using anti::service::AdAntiService_Stub;
using baidu::rpc::ovlexp_param_t;
using baidu::rpc::module_param_t;

im::gst::GSTransportManager AntiServiceClient::_gst_mgr;

int AntiServiceClient::proc_init(const char* gst_file) {
    CHECK_STAT_FATAL(nullptr != gst_file, -1, "AntiServiceClient gst_file null");
    CHECK_STAT_FATAL(0 == _gst_mgr.register_transport("AntiService"), -1,
            "AntiServiceClient register_transport fail");
    CHECK_STAT_FATAL(0 == _gst_mgr.initialize_manager(gst_file), -1,
            "AntiServiceClient proc_init fail");
    im::gst::GSTransport* gst = _gst_mgr.get_transport("AntiService");
    CHECK_STAT_FATAL(nullptr != gst && 0 == gst->enable(), -1, "enable_transport[AntiService] error");
    _gst_mgr.start_healthy_check();
    _gst_mgr.start_reload_thread();
    return 0;
}

int AntiServiceClient::proc_finalize() {
    _gst_mgr.finalize();
    return 0;
}

int AntiServiceClient::init(im::remix::RemixComMempool* mempool){
    CHECK_STAT_FATAL(mempool != NULL, -1, "AntiServiceClient mempool is null");
    CDEBUG_LOG("AntiServiceClient init start");
    _status = -1;
    im::gst::GSTransport* gst = _gst_mgr.get_transport("AntiService");
    CHECK_STAT_FATAL(gst != NULL, -1, "AntiService get transport fail");
    CHECK_STAT_FATAL(gst->enable() == 0, -1, "AntiService enable transport fail");
    _channel = new(std::nothrow) im::rpc::GSTRpcChannel(gst, im::GlobalMempool::instance());
    _controller = new(std::nothrow)  im::rpc::GSTRpcController;
    CHECK_STAT_FATAL(_channel != NULL && _controller != NULL, -1, "AntiService channel failed");
    _request = new(std::nothrow) AdAntiRequestProto;
    _response = new(std::nothrow) AdAntiResponseProto;
    CHECK_STAT_FATAL(_request != NULL && _response != NULL, -1, "AntiService request or response failed!!");
    _status = 0;
    CDEBUG_LOG("AntiService init sucess");
    return 0;
}

int AntiServiceClient::finalize() {
    if (_response != NULL) {
        delete _response;
        _response = NULL;
    }
    if (_request != NULL) {
        delete _request;
        _request = NULL;
    }
    if (_controller != NULL) {
        delete _controller;
        _controller = NULL;
    }
    if (_channel != NULL) {
        delete _channel;
        _channel = NULL;
    }
    return 0;
}

// 发送请求
int AntiServiceClient::send(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for AntiService");
    CHECK_STAT(_status == 0, -1, "AntiService init fail");
    // 记录请求时间，接受时间和交互时间
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "AntiService_interact_time");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "AntiService_send_time");
    _status = make_request(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "AntiService make_request fail");
    _status = _channel->create_channel();
    CHECK_STAT(_status == 0, -1, "AntiService create_channel fail");
    /*
	// 获取实验参数
    _status = set_ovlexp(q_ctx);
    CHECK_STAT(_status == 0, -1, "SmallappJudge set_ovlexp fail");
    */
	AdAntiService_Stub stub(_channel);
    if (g_switches_on(enable_send_antiservice) && _request->ad_field_list_size() > 0) {
        stub.Query(_controller, _request, _response, NULL);
        CDEBUG_LOG("AntiService send sucess");
        END_FUNC_TIME_TRACKER(q_ctx, "AntiService_send_time");
    }

    return 0;
}

// 接收返回结果
int AntiServiceClient::recv(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL, -1, "q_ctx or advlist is null for AdAntiService");
    CHECK_STAT(_status == 0, -1, "AdAntiService send fail");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "AdAntiService_recv_time");
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _channel->WaitMethodDone();
    }
    CDEBUG_LOG("AdAntiService ip[%s]", _controller->get_downstream_peer_ip());
    _status = _controller->Failed() ? -1 : 0;
    CHECK_STAT(_status == 0, -1, "get AdAntiService response fail");
    _status = parse_response(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "AdAntiService parse_response fail");
    CDEBUG_LOG("AdAntiService recv sucess");
    END_FUNC_TIME_TRACKER(q_ctx, "AdAntiService_recv_time");
    END_FUNC_TIME_TRACKER(q_ctx, "AdAntiService_interact_time");
    return 0;
}

// 解析返回结果
int AntiServiceClient::parse_response(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL &&  _response != NULL, -1, "q_ctx or advlist is null for AntiService");
    ThreadData& td = TD(q_ctx);

    if (td.is_antisend == false) {
        return 0;
    }

    int err_no = _response->err_no();
    if (err_no != 0) {
        std::string err_msg = _response->err_msg();
        CWARNING_LOG("AntiServiceClient failed err_msg[%s]", err_msg.c_str());
        return -1;
    }

    uint64_t searchid = _response->searchid();
    uint32_t resp_size = _response->ad_result_list_size();
    CDEBUG_LOG("AntiServiceClient get result_list_size is[%u]", resp_size);
    for (uint32_t idx = 0; idx < resp_size; ++idx) {
        const AdResult& resp = _response->ad_result_list(idx);
        // td.antiservice_uid_qval[resp.userid()] = resp.q_value();
        td.antiservice_uid_qval[adv_ids[idx]] = std::make_pair(resp.userid(), resp.q_value());
        CDEBUG_LOG("antiservice_uid_qval_map index:[%d], userid:[%d], q_value:[%f]", adv_ids[idx], resp.userid(), resp.q_value());
    }
    return 0;
}

// 构造请求
char AD_ANTI_SERVICE_USERID_DICT[] = "ad_anti_service_userid_dict";
int AntiServiceClient::make_request(im::remix::QueryContext* q_ctx,
        adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for AntiService");
    ThreadData& td = TD(q_ctx);
    LocationInfo loc = LocationInfo();
    aspreq_data_t& aspreq_data = td.aspreq_data;

    //需要遍历广告队列
    _request->set_product_id(params->antiservice_productid().c_str()); 

    _request->set_searchid(aspreq_data.qid_64);
    _request->set_ip(aspreq_data.user_ipv6_str);
    _request->set_ua(aspreq_data.mob_ua);
    _request->set_baiduid(aspreq_data.baidu_id);
    _request->set_cuid(aspreq_data.mob_cuid);
    _request->set_oaid(aspreq_data.oaid);
    _request->set_query(aspreq_data.original_query);
    _request->set_query_purpose(aspreq_data.original_query);
    _request->set_qpid(loc.pid);
    _request->set_qcid(loc.cid);
    _request->set_cnt_name(aspreq_data.charge_name);

    for (auto& it : aspreq_data.cmatch) 
    {
        _request->add_cmatch_list(it);
    }

    for (auto& it : td.ovlexp_set) 
    {
        _request->add_exp_ids(it);
    }
    int index = 0;
    for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it, ++index) {
        if (ADANTISERVICEUSERIDDICT::seek((*it)->user_id) == nullptr) {
            continue;
        } else {
            AdField* ad_field = _request->add_ad_field_list();
            ad_field->set_userid((*it)->user_id);
            ad_field->set_winfoid((*it)->winfo_id);
            ad_field->set_bid_word((*it)->word);

            td.is_antisend = true;
            adv_ids.emplace_back(index);
            CDEBUG_LOG("index is {%d}, AntiService request[%s]", index, _request->DebugString().c_str());
        }
    }
    return 0;
}

// 清理线程数据
void AntiServiceClient::clear() {
    PROTOBUF_CLEAR_PTR(AdAntiRequestProto, _request);
    PROTOBUF_CLEAR_PTR(AdAntiResponseProto, _response);
    _channel->close_channel();
    _controller->Reset();
    adv_ids.clear();
    _status = 0;
}
}
}