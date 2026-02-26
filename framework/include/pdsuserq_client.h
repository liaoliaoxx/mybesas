#pragma once
#include "pa_predictor_guard.h"
#include "remix_pub.h"

namespace feed {
namespace feedas {
class PdsUserqClient {
public:
    void clear();
    bool should_ignore(im::remix::QueryContext* q_ctx);
    int build_request_ctx(im::remix::QueryContext* q_ctx);
    int request_pdsuserq(im::remix::QueryContext* q_ctx);
    int recv_pdsuserq();

public:
    PredictorGuard predictor_guard;
    bool is_valid_pa_flow;
    uint32_t flow_type;
};
}
}
