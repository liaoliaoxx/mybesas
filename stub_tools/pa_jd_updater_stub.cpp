#include <unistd.h>
#include <fstream>
#include <streambuf>
#include <map>
#include <functional>
#include "base/logging.h"
#include "base/comlog_sink.h"
#include "gflags/gflags.h"
#include "baidu/rpc/server.h"
#include "baidu/rpc/channel.h"
#include "json_to_pb.h"
#include "pb_to_json.h"
#include "base/time.h"
#include "Configure.h"

#include "jd_rt.pb.h"

using namespace pa::dsp::interface;

void log_message(const google::protobuf::Message& message, const char* desc, const char* remote_ip) {
    std::string json;
    std::string err;
    LOG(WARNING) << remote_ip << " " << desc << "PB: " << message.ShortDebugString();
    if (!ProtoMessageToJson(message, &json, &err)) {
        LOG(FATAL) << remote_ip << " " << desc << " convert proto to json failed because: " << err;
    } else {
        LOG(WARNING) << remote_ip << " " << desc << "JSON: " << json;
    }
}

template <typename S, typename Req, typename Res> 
class ServiceImpl : public S {
public:
    ServiceImpl(const char* input_file, bool is_http) : g_resjson(input_file), _is_http(is_http) {};
    virtual void update_device(::google::protobuf::RpcController* cntl_base,
            const Req* request,
            Res* response,
            ::google::protobuf::Closure* done) {
        baidu::rpc::ClosureGuard done_guard(done);
        baidu::rpc::Controller* cntl = static_cast<baidu::rpc::Controller*>(cntl_base);
        const char* remote_ip = base::endpoint2str(cntl->remote_side()).c_str();
        base::Timer tm;
        tm.start();
        if (!_is_http) {
            log_message(*request, "REQ", remote_ip);
        } else {
            for (auto it = cntl->http_request().uri().QueryBegin(); it != cntl->http_request().uri().QueryEnd(); ++it) {
                LOG(WARNING) << it->first << '=' << it->second;
            }
        }
        std::ifstream ifs(g_resjson.c_str());
        if (!ifs) {
            PLOG(FATAL) << "open resjson file " << g_resjson << " failed";
            cntl->SetFailed("resjson fail");
            return;
        }
        std::string json_err;
        std::string res_json((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

        if (!_is_http) {
            if (!JsonToProtoMessage(res_json, response, &json_err)) {
                LOG(FATAL) << "convert json to proto failed because: " << json_err;
                cntl->SetFailed("resjson parse fail");
                return;
            }
            log_message(*response, "RES", remote_ip);
            cntl->set_response_compress_type(baidu::rpc::COMPRESS_TYPE_SNAPPY);
        } else {
            cntl->http_response().set_content_type("application/json");
            cntl->response_attachment().append(res_json);
            LOG(WARNING) << "response_json=" << res_json;
        }
        tm.stop();
    }
public:
    std::string g_resjson;
    bool _is_http;
};

static int do_main(void) {
    // 初始化log
    if (logging::ComlogSink::GetInstance()->SetupFromConfig("conf/comlog.conf") != 0) {
        LOG(FATAL) << "Fail to setup comlog";
        return -1;
    }

    comcfg::Configure cfg;
    int32_t g_port;
    // 注册map 
    std::map<std::string, std::function<google::protobuf::Service* (const char *)> > fuction_map;
    fuction_map.insert(std::make_pair(std::string("jd_proxy"), [](const char* req_json){
                return new ServiceImpl<JdProxyService, JdProxyRequest, JdProxyResponse>(req_json, false);
                }));

    // 最后执行的
    std::vector<google::protobuf::Service*> services;
    if (cfg.load("./conf", "stub.conf") != 0) {
        LOG(FATAL) << "conf read failed";
        return -1;
    }
    try {
        g_port = cfg["port"].to_int32();
        int num = (int)cfg["server"].size();
        LOG(WARNING) << "load server " << num << std::endl; 
        for(int i = 0; i < num; ++i) {
            const char* name = cfg["server"][i]["name"].to_cstr();
            const char* path = cfg["server"][i]["data_path"].to_cstr();
            auto item = fuction_map.find(std::string(name));
            if (item != fuction_map.end()) {
                services.push_back(item->second(path)); 
                LOG(WARNING) << "add Service:" << name; 
            } else {
                LOG(WARNING) << "serverice:" << name <<  "not find";
            }

        }
    } catch (...) {
        LOG(FATAL) << "conf read failed";
        return -1;
    }

    baidu::rpc::Server server;
    if (services.size() <= 0) {
        LOG(FATAL) << "no services return";
    }
    for (auto item: services) {
        if (server.AddService(item, baidu::rpc::SERVER_OWNS_SERVICE) != 0) {
            LOG(FATAL) << "Fail to add service";
            return -1;
        }
    }

    baidu::rpc::ServerOptions options;
    if (server.Start(g_port, &options) != 0) {
        LOG(FATAL) << "Fail to start Server";
        return -1;
    }

    LOG(WARNING) << "start server success";
    server.RunUntilAskedToQuit();
    LOG(WARNING) << "server has stopped";
    return 0;
}

int main(int argc, char* argv[]) {
    google::ParseCommandLineFlags(&argc, &argv, true);
    _exit(do_main());
}
