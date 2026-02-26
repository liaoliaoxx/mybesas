#ifndef APP_ECOM_FEED_FEEDAS_XBOX_PARALLEL_REQUEST_MANAGER_H
#define APP_ECOM_FEED_FEEDAS_XBOX_PARALLEL_REQUEST_MANAGER_H

#include "xbox_client.h"
#include <unordered_map>
#include <vector>

namespace feed {
namespace feedas {

class XboxParallelRequest {
public:
    XboxParallelRequest() {
        seek = false;
        status = true;
    };
    virtual ~XboxParallelRequest() {};
    virtual int fill_request(xbox::XboxHandle* handler) = 0;
    virtual int parse_response(xbox::XboxHandle* handler) = 0;

public:
    bool seek;
    bool status;
};

class XboxParallelRequestManager {
private:
    struct req_data_t {
        std::string table_name;
        XboxParallelRequest* request;
        xbox::XboxHandle* handler;
        bool seek;
        bool status;
    };

public:
    XboxParallelRequestManager() {};
    ~XboxParallelRequestManager() {};

    int register_request(const char* table_name, XboxParallelRequest* request);

    void wait_all_done();
    
    void send_request();
    void recv_response();
    void clear();

private:
    std::vector<req_data_t> _all_reqs;

};

} // namespace feedas
} // namespace feed

#endif
