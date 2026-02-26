#include "pdsuserq_recv_module.h" 
#include "data_manager_module.h"
#include "feedas_thread_data.h"

namespace feed {
namespace feedas {
MODULE_REGISTER(PdsUserqRecvModule);

im::remix::remix_ret_t PdsUserqRecvModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PdsUserqRecvModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PdsUserqRecvModule::init_monitor_item() {
    return im::remix::REMIX_GO_ON;
}

bool PdsUserqRecvModule::should_ignore(
        im::remix::Environment* env, 
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(q_ctx);

    if (FLAGS_enable_pdsuserq_client && g_switches_on(move_pdsuserq_to_upin_response)) {
        ThreadData& td = TD(q_ctx);
        PdsUserqClient* pdsuserq_client = td.pdsuserq_client;
        if (pdsuserq_client == NULL) {
            CFATAL_LOG("pdsuserq client is null.");
            return false;
        }
        if (!pdsuserq_client->should_ignore(q_ctx)) {
            CDEBUG_LOG("should not ignore pdsuserq recv module.");
            return false;
        }
    }
    CDEBUG_LOG("should ignore pdsuserq recv module.");
    return true;
}

im::remix::remix_ret_t PdsUserqRecvModule::handle_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);
    CDEBUG_LOG("upin request, pdsuserq recv data");
    //MriLatencyTracer mri_tracer(&PA_PDSUSERQ_RECV);
    ThreadData& td = TD(q_ctx);
    PdsUserqClient* pdsuserq_client = td.pdsuserq_client;
    pdsuserq_client->recv_pdsuserq();
    return im::remix::REMIX_GO_ON;
}


}
}
