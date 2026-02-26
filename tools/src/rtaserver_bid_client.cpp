#include "rtaserver_bid_client.h"

#include <xbuiltin/DictV2.h>

#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "feedas_mri_trace.h"
#include "feedas_utils.h"
#include "feedas_thread_data.h"
#include "feedas_dict.h"
#include "feedas_adv_data.h"
#include "rtaserver_process_module.h"
#include "rtaserver_utils.h" 

namespace feed {
namespace feedas {

char WAIT_RTA_BID_TOKEN_DICT[] = "wait_rta_bid_token_dict";

void parse_rta_response(const feed::rtaserver::RtaServerResponse& rtaserver_res,
        std::unordered_map<uint64_t, idea_bid_t>& rta_bid_map) {

    for (int i = 0; i < rtaserver_res.interact_res_size(); ++i) {
        const auto& interact_res_pb = rtaserver_res.interact_res(i);
        if (interact_res_pb.token().empty()) {
            continue;
        }

        for (auto& rta_idea_bid : interact_res_pb.rta_idea_bid()) {
            idea_bid_t idea_bid_value;
            idea_bid_value.ignore = rta_idea_bid.ignore();
            idea_bid_value.idea_bid = rta_idea_bid.idea_bid();
            rta_bid_map[rta_idea_bid.idea_id()] = idea_bid_value;
        }
    }
}

bool RtaserverBidClient::init() {
    _request = new (std::nothrow)feed::rtaserver::RtaServerRequest;
    CHECK_STAT_FATAL((NULL != _request), false, "rtaserver request allocate failed");

    _response = new (std::nothrow)feed::rtaserver::RtaServerResponse;
    CHECK_STAT_FATAL((NULL != _response), false, "rtaserver response allocate failed");

    _rtaserver_ip.clear();
    _should_recv_response = false;
    rta_bid_map.clear();
    _bid_status = 0;

    return true;
}

void RtaserverBidClient::finalize() {
    _rtaserver_ip.clear();
    _should_recv_response = false;
    rta_bid_map.clear();
    _bid_status = 0;
    
    if (_rpc_channel) {
        delete _rpc_channel;
        _rpc_channel = NULL;
    }
    if (_rpc_cntl) {
        delete _rpc_cntl;
        _rpc_cntl = NULL;
    }
    if (_request) {
        delete _request;
        _request = NULL;
    }
    if (_response) {
        delete _response;
        _response = NULL;
    }
}

bool RtaserverBidClient::reset() {
    if (NULL != _rpc_channel) {
        _rpc_channel->close_channel();
    }

    if (NULL != _rpc_cntl) {
        _rpc_cntl->Reset();
    }

    PROTOBUF_CLEAR_PTR(feed::rtaserver::RtaServerRequest, _request);
    PROTOBUF_CLEAR_PTR(feed::rtaserver::RtaServerResponse, _response);

    _rtaserver_ip.clear();
    _should_recv_response = false;
    rta_bid_map.clear();
    _bid_status = 0;
    return true;
}

int RtaserverBidClient::create_rpc_channel(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");

    im::gst::GSTransport* module_transport =
            im::remix::RemixTransport::instance().get_transport("RtaServerService");
    if (FLAGS_rta_new_gst && g_switches_on(rta_new_gst)) {
        module_transport = im::remix::RemixTransport::instance().get_transport("RtaServerServiceNew");
    }
    
    if (module_transport == nullptr) {
        CWARNING_LOG("invalid module_transport");
        return -1;
    }
    
    _rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    CHECK_STAT_FATAL(NULL != _rpc_channel, -1, "create _rpc_channel fail");

    _rpc_channel->create_channel();

    return 0;
}

int RtaserverBidClient::set_rtaserver_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");
    control_header::ovlexp_t * ovlexp_info = TD(td).ovlexp_info;

    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(td).rtaserver_ovlexp_buff,
                sizeof(TD(td).rtaserver_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(td).rtaserver_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], rtaserver_ovlexp[%s]",
                        ovlexp_info->module_params(0).params(0).name(),
                        ovlexp_info->module_params(0).params(0).value(),
                        TD(td).rtaserver_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set rtaserver request ovlexp_info is null");
    }

    return 0;
}

int RtaserverBidClient::prepare_request(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");
    // gst add request
    im::rpc::GSTRpcController* cntl = td->alloc_rpc_controller();
    CHECK_STAT_FATAL(cntl != NULL, -1, "cntl is null");

    cntl->set_partition(0);
    cntl->set_qid(TD(td).aspreq_data.qid_64);

    CHECK_STAT_FATAL(_request != NULL, -1, "_request is null");
    _request->set_need_wait(false);
    _request->set_req_type_bit(feed::rtaserver::BID_ONLY);
    for (int i = 0; i < _request->interact_info_size(); i++) {
        if (WaitRtaBidTokenDict::seek(_request->interact_info(i).token().c_str()) != NULL) {
            _request->set_need_wait(true);
            break;
        }
    }

    set_rtaserver_ovlexp(cntl, td);

    im::gst::GSTController* gst_cntl = cntl->get_transport_controller();
    CHECK_WARNING_RETURN_REMIX(gst_cntl != NULL);

    if (g_switches_on(update_rta_ios_balance_key) 
        && !_request->common_info().device_id().empty()) {
        uint32_t key_id = feed::rtaserver::generate_balance_keyid(_request->common_info().device_id().c_str());
        gst_cntl->set_balance_key(key_id);
        CDEBUG_LOG("use common_info device_id generate balance_keyid");
    } else {
        uint32_t key_id = feed::rtaserver::generate_balance_keyid(TD(td).aspreq_data.device_id);
        gst_cntl->set_balance_key(key_id);
    }   

    _rpc_cntl = cntl;

    CDEBUG_LOG("rtaserver prepare request succ");
    return 0;
}

int RtaserverBidClient::send_request(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");
    _should_recv_response = true;

    feed::rtaserver::RtaServerService_Stub rtaserver_stub(_rpc_channel);
    rtaserver_stub.RtaServerRpc(_rpc_cntl, 
            _request, _response, NULL);
    CDEBUG_LOG("rtaserver send request succ");
    _bid_status = 1;
    return 0;
}

int RtaserverBidClient::wait_response(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "td is NULL");
    CHECK_STAT_FATAL((NULL != _rpc_channel), -1, "rpc_channel is NULL");

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _rpc_channel->WaitMethodDone();
    }
    
    return 0;
}

int RtaserverBidClient::handle_response(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");
    im::rpc::GSTRpcController* rpc_cntl = _rpc_cntl;
    feed::rtaserver::RtaServerResponse* response = _response;

    CHECK_STAT_FATAL((NULL != rpc_cntl), -1, "rpc_cntl is NULL");
    CHECK_STAT_FATAL((NULL != response), -1, "response is NULL");

    _rtaserver_ip = rpc_cntl->get_downstream_peer_ip();

    // check response valid
    if (rpc_cntl->Failed()) {
        CWARNING_LOG("rtaserver handle response failed, rtaserver_ip[%s] msg[%s]",
                _rtaserver_ip.c_str(), rpc_cntl->ErrorText().c_str());
        return -1;
    }
    CDEBUG_LOG("rtaserver_response[%s]", response->ShortDebugString().c_str());

    // parse rtaserver response
    parse_rta_response(*response, rta_bid_map);
    _bid_status = 2;
    return 0;
}

int RtaserverBidClient::async_send_request(im::remix::QueryContext* td) {
    CHECK_STAT_FATAL((NULL != td), -1, "RtaserverBidClient get thread data fail");

    CHECK_STAT_FATAL(_request != NULL, -1, "_request is null");
    if (_request->interact_info_size() == 0) {
        CDEBUG_LOG("no interact_info, dont need interact");
        return -1;
    }
    
    if (create_rpc_channel(td) != 0) {
        CWARNING_LOG("rtaserver create_rpc_channel failed");
        return -1;
    }

    if (prepare_request(td) != 0) {
        CWARNING_LOG("rtaserver prepare_request failed");
        return -1;
    }

    if (send_request(td) != 0) {
        CWARNING_LOG("rtaserver send_request failed");
        return -1;
    }

    CDEBUG_LOG("async send rtaserver request");

    _should_recv_response = true;
    return 0;
}

int RtaserverBidClient::async_recv_response(im::remix::QueryContext* td, adv_list_t* advlist) {
    CHECK_STAT_FATAL((NULL != td && NULL != advlist), -1, "RtaserverBidClient get thread data or advlist fail");
    if (_should_recv_response) {
        if (wait_response(td) != 0) {
            CWARNING_LOG("rtaserver wait_response failed");
            return -1;
        }
        if (handle_response(td) != 0) {
            CWARNING_LOG("rtaserver handle_response failed");
            return -1;
        }
        _should_recv_response = false;
        CDEBUG_LOG("async recv rtaserver response");
    }
    return 0;
}

int RtaserverBidClient::set_idea_bid(im::remix::QueryContext* td, adv_list_t* advlist) {
    CHECK_STAT_FATAL((NULL != td && NULL != advlist), -1, "RtaserverBidClient get thread data or advlist fail");
    uint32_t min_rta_idea_obid = PD()->global_params_conf->min_rta_idea_obid();
    uint32_t max_rta_idea_obid = PD()->global_params_conf->max_rta_idea_obid();
    uint32_t min_rta_idea_cpc_bid = PD()->global_params_conf->min_rta_idea_cpc_bid();
    uint32_t max_rta_idea_cpc_bid = PD()->global_params_conf->max_rta_idea_cpc_bid();
    for (adv_list_t::iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }

        auto rta_bid_iter = rta_bid_map.find(adv->idea_id);
        if (rta_bid_iter != rta_bid_map.end()) {
            uint32_t idea_bid = rta_bid_iter->second.idea_bid;
            if (rta_bid_iter->second.ignore) {
                CDEBUG_LOG("ignore adjust rta idea[%lu]", adv->idea_id);
                continue;
            }
            if (adv->bid_type == OCPC_BID_TYPE) {
                if (idea_bid < min_rta_idea_obid || idea_bid > max_rta_idea_obid){
                    advlist->delete_adv_new(iter, INVAILD_RTA_IDEA_BID_FIL_NUM);
                    continue;
                }
                CDEBUG_LOG("adjust rta idea[%lu] bid from [%u] to [%u]",
                        adv->idea_id, adv->ocpc_bid, idea_bid);
                adv->ocpc_bid = idea_bid;
                if (g_switches_on(bes_add_rta_bid_type)) {
                    adv->rta_bid_type = RTA_BID_IDEA;
                } else {
                    adv->rta_bid_type = RTA_BID;
                }
            } else if (adv->bid_type == CPC_BID_TYPE) {
                if (idea_bid < min_rta_idea_cpc_bid || idea_bid > max_rta_idea_cpc_bid){
                    advlist->delete_adv_new(iter, INVAILD_RTA_IDEA_BID_FIL_NUM);
                    continue;
                }
                CDEBUG_LOG("adjust rta idea[%lu] bid from [%u] to [%u]",
                        adv->idea_id, adv->cpc_bid, idea_bid);
                adv->cpc_bid = idea_bid;
                if (g_switches_on(bes_add_rta_bid_type)) {
                    adv->rta_bid_type = RTA_BID_IDEA;
                } else {
                    adv->rta_bid_type = RTA_BID;
                }
            }
        }
    }
    advlist->compact_list();

    return 0;
}

} // namespace feedas
} // namespace feed
