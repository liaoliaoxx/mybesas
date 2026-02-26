#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_RTASERVER_CLIENT_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_RTASERVER_CLIENT_H

#include <string>
#include <vector>
#include "remix_pub.h"
#include "GSTController.h"
#include "GSTRpcChannel.h"
#include "rtaserver-interface.pb.h"
#include "strategy_process_module.h"

namespace feed {
namespace feedas {

class im::remix::QueryContext;
struct adv_list_t;

struct idea_bid_t {
    bool ignore;
    uint32_t idea_bid;

    void clear() {
        ignore = false;
        idea_bid = 0;
    }
};

class RtaserverBidClient {
public:
    RtaserverBidClient():
            _rpc_channel(NULL),
            _rpc_cntl(NULL),
            _request(NULL),
            _response(NULL),
            _rtaserver_ip(""),
            _should_recv_response(false),
            _bid_status(0) {}
    ~RtaserverBidClient() {
        finalize();
    }

    bool init();
    void finalize();
    bool reset();

    int async_send_request(im::remix::QueryContext* td);
    int async_recv_response(im::remix::QueryContext* td, adv_list_t* advlist);
    int set_idea_bid(im::remix::QueryContext* td, adv_list_t* advlist);

    const char* rtaserver_ip() const {
        return _rtaserver_ip.c_str();
    }

    uint32_t bid_status() const {
        return _bid_status;
    }

    feed::rtaserver::RtaServerRequest* get_request() {
        return _request;
    }

    std::unordered_map<uint64_t, idea_bid_t>& get_rta_bid_map() {
        return rta_bid_map;
    }

private:
    int create_rpc_channel(im::remix::QueryContext* td);
    int prepare_request(im::remix::QueryContext* td);
    int send_request(im::remix::QueryContext* td);
    int wait_response(im::remix::QueryContext* td);
    int handle_response(im::remix::QueryContext* td);
    int set_rtaserver_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* td);

    im::rpc::GSTRpcChannel* _rpc_channel;
    im::rpc::GSTRpcController* _rpc_cntl;
    feed::rtaserver::RtaServerRequest* _request;
    feed::rtaserver::RtaServerResponse* _response;

    std::string _rtaserver_ip;
    bool _should_recv_response;
    uint32_t _bid_status;
    std::unordered_map<uint64_t, idea_bid_t> rta_bid_map;
};

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_RTASERVER_CLIENT_H
