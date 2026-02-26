#pragma once
#include "sonar/libtrace/libtrace.h"
#include "remix_pub.h"
#include "fugue_lite/fugue_lite.h"

namespace bes {
namespace proxy {

extern setup_sonar_handler(im::fugue_lite::AsyncContext* ctx, sonar::TracerId tracer_id);

}
}

namespace feed {
namespace feedas {
class SonarManager {
public:
    SonarManager(): _tracer_id(sonar::TRACER_INITIALIZER), _enable(false) {}
    virtual ~SonarManager() {}
    void reset() {
        _enable = false;
        _tracer_id = sonar::TRACER_INITIALIZER;
    }
    int open_tracer(im::remix::QueryContext* q_ctx);
    int sample(im::remix::QueryContext* q_ctx);
    int close_tracer();
    int server_begin(im::remix::QueryContext* q_ctx);
    int server_end(im::remix::QueryContext* q_ctx);
    int client_begin(im::remix::QueryContext* q_ctx, const std::string& client_name);
    int client_end(im::remix::QueryContext* q_ctx, const std::string& client_name,
                   const std::string& client_ip, int port);
    sonar::TracerId* mutable_tracer_id();
    sonar::TracerId tracer_id();
    bool enabled();

private:
    sonar::TracerId _tracer_id;
    bool _enable; 
};

}
}