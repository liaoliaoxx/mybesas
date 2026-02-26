#pragma once

#include "query_context.h"

namespace feed {
namespace feedas {

class PredictorGuard {
public:
    class RecvGuard {
    public:
        RecvGuard(PredictorGuard* guard);
        ~RecvGuard();

    private:
        PredictorGuard* _guard;
    };

public:
    PredictorGuard() {};
    ~PredictorGuard();
    void reset();
    bool get_is_requested() {
        return _requested;
    }

    int request_predictor(uint32_t flow_type);
    int recv_predictor();

    void set_context(im::remix::QueryContext* ctx) {
        _context = ctx;
    }

private:
    inline int request_predictor_impl();
    inline int recv_predictor_impl();

private:
    im::remix::QueryContext* _context = nullptr;
    uint32_t _flow_type;
    bool _requested;
    bool _recved;
};

} 
}
