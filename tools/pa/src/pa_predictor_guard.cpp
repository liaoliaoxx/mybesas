#include "pa_predictor_guard.h"
#include <vector>
#include "pa_pre_process_module.h"
#include "tear_predictor.h"
#include "pa_tear_predictor_schema.h"
#include "feedas_bvar.h"

namespace feed {
namespace feedas {

PredictorGuard::RecvGuard::RecvGuard(PredictorGuard* guard) :
    _guard(guard) {}

PredictorGuard::RecvGuard::~RecvGuard() {
    _guard->recv_predictor();
}

PredictorGuard::~PredictorGuard() {
    _context = nullptr;
}

void PredictorGuard::reset() {
    _requested = false;
    _recved = false;
    _flow_type = 0;
    if (FLAGS_enable_pa_predictor) {
        if (im::tear::TearPredictor::instance()->thread_clear() < 0) {
            CWARNING_LOG("thread clear failed. ");
        }
    }
}

int PredictorGuard::request_predictor(uint32_t flow_type) {
    if (! _requested) {
        _flow_type = flow_type;
        int ret = request_predictor_impl();
        if (ret == 0) {
            _requested = true;
        }
        return ret;
    } else {
        return 0;
    }
}

int PredictorGuard::recv_predictor() {
    if (_requested && ! _recved) {
        int ret = recv_predictor_impl();
        if (ret == 0) {
            _recved = true;
        }
        return ret;
    } else {
        return 0;
    }
}

int PredictorGuard::request_predictor_impl() {
    CDEBUG_LOG("begin request_predictor_impl.");
    if (!FLAGS_enable_pa_predictor) {
        return 0;
    }
    if (g_switches_on(move_pdsuserq_to_upin_response)) {
        if (_flow_type == pa::dsp::interface::BES && !g_switches_on(bes_enable_pa_predictor)) {
            CDEBUG_LOG("union flow no request predictor");
            return 0;
        }
    } else {
        PaPreProcessQueryCtx* pa_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
                GET_MODULE_CONTEXT(_context, PaPreProcessModule));
        if (pa_ctx == nullptr || pa_ctx->pa_adslot_item == nullptr) {
            CFATAL_LOG("pa_ctx or pa_adslot_item is null");
            return -1;
        }
        if (pa_ctx->pa_adslot_item->flow_type() == pa::dsp::interface::BES && !g_switches_on(bes_enable_pa_predictor)) {
            CDEBUG_LOG("union flow no request predictor");
            return 0;
        }
    }

    uint64_t s_id = TD(_context).aspreq_data.qid_64;
    DspAsTearPredictorSchema::set_context(_context);

    if (g_switches_on(tear_enable_ovlexp_info)) {
        CDEBUG_LOG("tear_enable_ovlexp_info is enabled.");
        control_header::ovlexp_t* ovlexp_info = TD(_context).ovlexp_info;

        if (im::tear::TearPredictor::instance()->add_msg(s_id, ovlexp_info) < 0) {
            CWARNING_LOG("add msg failed. searchid[%lu]. ", s_id);
            WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 1000;
            return -1;
        }
    } else {
        CDEBUG_LOG("tear_enable_ovlexp_info is disabled.");

        if (im::tear::TearPredictor::instance()->add_msg(s_id) < 0) {
            CWARNING_LOG("add msg failed. searchid[%lu]. ", s_id);
            WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 1000;
            return -1;
        }

    }

    if (im::tear::TearPredictor::instance()->request() < 0) {
        CWARNING_LOG("request failed. searchid[%lu]. ", s_id);
        WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 1000;   
        return -1;
    }

    CDEBUG_LOG("requet predictor succeed. ");
    return 0;
}

int PredictorGuard::recv_predictor_impl() {
    if (!FLAGS_enable_pa_predictor) {
        return 0;
    }
    
    PaPreProcessQueryCtx* pa_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_context, PaPreProcessModule));
    if (pa_ctx == nullptr) {
        CFATAL_LOG("pa_ctx is null");
        return -1;
    }
    if (g_switches_on(move_pdsuserq_to_upin_response)) {
        if (_flow_type == pa::dsp::interface::BES && !g_switches_on(bes_enable_pa_predictor)) {
            CDEBUG_LOG("union flow no recv predictor");
            return 0;
        }
    } else {
        if (pa_ctx->pa_adslot_item == nullptr) {
            CFATAL_LOG("pa_adslot_item is null");
            return -1;
        }
        if (pa_ctx->pa_adslot_item->flow_type() == pa::dsp::interface::BES && !g_switches_on(bes_enable_pa_predictor)) {
            CDEBUG_LOG("union flow no recv predictor");
            return 0;
        }
    }

    uint64_t s_id = TD(_context).aspreq_data.qid_64;
    if (im::tear::TearPredictor::instance()->recv() < 0) {
        CWARNING_LOG("recv failed. searchid[%lu]. ", s_id);
        WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 1000;
        return -1;
    }

    std::vector<float>& weight_list = pa_ctx->pdsq_user_vector;
    if (im::tear::TearPredictor::instance()->get_msg(&weight_list) < 0) {
        CWARNING_LOG("get msg failed. searchid[%lu]. ", s_id);
        WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 1000;
        return -1;
    } else {
        WINDOW_AVG_BVAR(pdsuserq_fail_times_of_1000) << 0;
    }
    if (com_log_enabled(COMLOG_DEBUG)) {
        for (auto idx = 0; idx < weight_list.size(); idx++) {
            CDEBUG_LOG("pdsuerq[%d][%04f]", idx, weight_list[idx]);
        }
    }
    return 0;
}

}
}
