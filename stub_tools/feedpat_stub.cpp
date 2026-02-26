#include <iostream>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <base/string_printf.h>
#include <base/string_splitter.h>
#include <json_to_pb.h>
#include <bthread.h>
#include <Configure.h>
#include <gflags/gflags.h>
#include <baidu/rpc/server.h>
#include "feedpat.pb.h"
// with mu = 15 and sigma = 20, expected average latency would be 15ms and 99.97% requests' latency
// // within mu + 3 * sigma = 75ms
DEFINE_double(randomize_feedpat_latency_mu, 15,
        "mu value for randomizing feedpat latency");
DEFINE_double(randomize_feedpat_latency_sigma, 20,
        "sigma value for randomizing feedpat latency");
DEFINE_int32(randomize_feedpat_latency_max, -1,
        "Randomize feedpat latency using Gaussian Distribution with this flag as max latency,"
        " disable randomizing feedpat latency if this flag value is 0 or negative.");
DEFINE_bool(match_baidu_id, true,
        "By default feedpat will only return response that matches the baiduid field in request");

namespace im {
namespace feedpat {
namespace interface {
class FeedpatStubService : public FeedpatService {
public:
    FeedpatStubService(const char *filename) : _data_filename(filename) {}
    int init(std::map<std::string, FeedpatResponse*> *response_data) {
        std::fstream stream(_data_filename, std::fstream::in);
        if (!stream) {
            CFATAL_LOG("Open %s failed", _data_filename);
            return -1;
        }
        std::string line;
        size_t count = 0;
        while (std::getline(stream, line)) {
            base::StringSplitter sp(line.c_str(), '\t');
            std::string key(sp.field(), sp.length());
            ++sp;
            if (!sp) {
                CFATAL_LOG("Failed to parse data: %s", line.c_str());
                return -1;
            }
            std::string value(sp.field(), sp.length());
            CDEBUG_LOG("value[%s]", value.c_str());
            FeedpatResponse* res = new FeedpatResponse;
            if (!JsonToProtoMessage(value, res)) {
                CFATAL_LOG("Parse json to FeedpatResponse failed, line: %s.", line.c_str());
                return -1;
            }
            response_data->emplace(key, res);
            CDEBUG_LOG("load %s success, add key[%s], res[%s]", 
                    line.c_str(), key.c_str(), res->DebugString().c_str());
            count += 1;
        }
        CDEBUG_LOG("Load done, %zu line loaded", count);
        return 0;
    }

    void destory(std::map<std::string, FeedpatResponse*> *response_data) {
        for (std::map<std::string, FeedpatResponse*>::iterator
                it  = response_data->begin();
                it != response_data->end(); ++it) {
            delete it->second;
        }
        response_data->clear();
    }

    virtual void search(::google::protobuf::RpcController* controller,
            const FeedpatRequest* request, FeedpatResponse* response,
            ::google::protobuf::Closure* done) {
        baidu::rpc::ClosureGuard done_guard(done);
        std::map<std::string, FeedpatResponse*> response_data;
        if (init(&response_data) != 0) {
            return;
        }
        baidu::rpc::Controller* cntl
            = reinterpret_cast<baidu::rpc::Controller*>(controller);
        if (NULL == cntl) {
            CFATAL_LOG("cntl is NULL");
            return;
        }
        if (!request->has_search_id()) {
            cntl->SetFailed("searhc_id required");
            return;
        }
        CDEBUG_LOG("Received search request: %s", request->DebugString().c_str());
        std::map<std::string, FeedpatResponse*>::iterator it = response_data.begin();
        CDEBUG_LOG("data parsed: %s", it->second->DebugString().c_str());
        *response = *(it->second);
        CDEBUG_LOG("response: %s", response->DebugString().c_str());
        destory(&response_data);
    }
private:
    const char *_data_filename;
};
}
}
}

int main(int argc, char* argv[]) {
    google::ParseCommandLineFlags(&argc, &argv, true);
    ::srandom(::time(NULL));
    com_loadlog("./conf", "log.conf");
    comcfg::Configure conf;
    if (conf.load("./conf", "feedpat_stub.conf") != 0) {
        CFATAL_LOG("load ./conf/feedpat_stub.conf failed");
        return -1;
    }
    int32_t port = -1;
    baidu::rpc::Server server;
    im::feedpat::interface::FeedpatStubService service_impl(conf["data_file"].to_cstr());
    try {
        port = conf["server_port"].to_int32();
        if (server.AddService(&service_impl,
                    baidu::rpc::SERVER_DOESNT_OWN_SERVICE) != 0) {
            CFATAL_LOG("Add serice failed");
            return -1;
        }
        baidu::rpc::ServerOptions options;
        if (server.Start(port, &options) != 0) {
            CFATAL_LOG("Start serivce failed");
            return -1;
        }
    } catch (comcfg::ConfigException& e) {
        CFATAL_LOG("Parse config failed, message:%s", e.what());
        return -1;
    }
    CDEBUG_LOG("Server is running on port:%d", port);
    server.RunUntilAskedToQuit();
    return 0;
}

