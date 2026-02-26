#include "sonar.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {
int SonarManager::open_tracer(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (!aspreq_data.sonar_context.has_trace_id()) {
        CDEBUG_LOG("do not need to trace");
        // 暂时不开启从besas开始的trace
        return -1;
    }
    if (!sonar::open_tracer(mutable_tracer_id(), aspreq_data.sonar_context)) {
        CWARNING_LOG("open tracer failed");
        return -1;
    }
    return 0;
}

sonar::TracerId* SonarManager::mutable_tracer_id() {
    return &_tracer_id;
}

sonar::TracerId SonarManager::tracer_id() {
    return _tracer_id;
}

bool SonarManager::enabled() {
    return _enable;
}

int SonarManager::close_tracer() {
    if (_tracer_id != sonar::TRACER_INITIALIZER) {
        int ret = sonar::close_tracer(_tracer_id);
        _tracer_id = sonar::TRACER_INITIALIZER;
        return sonar::close_tracer(_tracer_id);
    }
    return 0;
}

int SonarManager::server_begin(im::remix::QueryContext* q_ctx) {
    if (!open_tracer(q_ctx)) {
        sample(q_ctx);
        if (_enable) {
            sonar::annotate_server_begin(_tracer_id);
        }
    }
    return 0;
}

int SonarManager::server_end(im::remix::QueryContext* q_ctx) {
    if (_enable) {
        sonar::annotate_server_end(_tracer_id);
    }
    return 0;
}

int SonarManager::client_begin(im::remix::QueryContext* q_ctx, const std::string& client_name) {
    if (_enable) {
        sonar::annotate_client_begin(_tracer_id, client_name);
    }
    return 0;
}

int SonarManager::client_end(im::remix::QueryContext* q_ctx,
                             const std::string& client_name,
                             const std::string& client_ip,
                             int port) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (_enable) {
        sonar::Annotation* anno =
                sonar::annotate_client_end(_tracer_id, client_name, inet_addr(client_ip.c_str()), port);
        // Additional
        if (anno) {
            anno->set_endpoint_span_id(aspreq_data.sonar_context.span_id());
        }
    }
    return 0;
}

int SonarManager::sample(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    if (aspreq_data.adx_trans_req.adslot_size() > 0) {
        sonar::add_sample_param(_tracer_id, "tu", tu);
        sonar::add_sample_param(_tracer_id, "appid", app_sid);
    }
    if (sonar::sample(_tracer_id)) {
        if (aspreq_data.adx_trans_req.adslot_size() > 0) {
            sonar::add_digest(_tracer_id, "tu", tu);
        }
        CWARNING_LOG("sonar sample success");
        _enable = true;
        return 0;
    }
    return -1;
}

}
}