#include "pdsuserq_client.h"
#include "feedas_defines.h"
#include "feed_traffic.pb.h"
#include "cmatch_utility.h"
#include "feedas_process_data.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {
void PdsUserqClient::clear() {
    predictor_guard.reset();
    is_valid_pa_flow = false;
    flow_type = 0;
}

bool PdsUserqClient::should_ignore( 
       im::remix::QueryContext* q_ctx) {
    if (!FLAGS_enable_pdsuserq_client || !g_switches_on(move_pdsuserq_to_upin_response)) {
        return true;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    
    int src_id = aspreq.src_id[0];
    if (aspreq.is_pa_req == false) {
        CDEBUG_LOG("src_id[%d] not request pa", src_id);
        return true;
    }

    // 走金门部分的流量才走此流程请求pdsuserq
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (g_switches_on(pa_flow_control_fix)) {
            if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_PA_PRE_PROCESS) {
                CDEBUG_LOG("ignore_feedas_module is [%u], ignore pdsq client ",
                        aspreq.bes_stra.ignore_feedas_module);
                return true;
            }
        }
        if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_GOLDENGATE) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore pdsq client",
                    aspreq.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    const std::string& no_goldengate_srcids = PD()->global_params_conf->no_goldengate_srcids();
    if (is_src_in_config(no_goldengate_srcids, src_id)) {
        CDEBUG_LOG("src_id[%d] in no_goldengate_srcids[%s] true, no request pdsuserq in here", 
                src_id, no_goldengate_srcids.c_str());
        return true;
    }

    if (FLAGS_enable_litegoldengate && g_switches_on(lite_module_parallel)) {
        const std::string& litegoldengate_src_list = PD()->global_params_conf->litegoldengate_src_list();
        if (is_src_in_config(litegoldengate_src_list, src_id)) {
            CDEBUG_LOG("src_id[%d] in litegoldengate_src_list[%s] true, no request pdsuserq in here", 
                src_id, litegoldengate_src_list.c_str());
            return true;
        }
    }
    CDEBUG_LOG("ignore check false, src_id[%d] request pdsuserq", src_id);
    return false;
}

int PdsUserqClient::build_request_ctx(im::remix::QueryContext* q_ctx) {
    // check pa adslot
    is_valid_pa_flow = false;

    // parse src_id
    uint32_t src_id_size = TD(q_ctx).aspreq_data.src_num;
    std::vector<int> src_id_vec;
    src_id_vec.reserve(src_id_size);
    for (int i = 0; i < src_id_size; i++) {
        src_id_vec.push_back(TD(q_ctx).aspreq_data.src_id[i]);
    }

    pa::dsp::utility::FeedSourceId src_id = pa::dsp::utility::CMatchUtility::unique_multi_source_id(
            src_id_vec.begin(), src_id_vec.end());
    if (src_id == pa::dsp::utility::SRC_ID_UNKNOWN) {
        src_id = static_cast<pa::dsp::utility::FeedSourceId>(TD(q_ctx).aspreq_data.src_id[0]);
    }

    const feed::feedas::PaAdSlotItem* adslot_item = NULL;
    for (int i = 0; i < PD()->pa_adslot_conf->items_size(); ++i) {
        if (PD()->pa_adslot_conf->items(i).src_id() == src_id) {
            adslot_item = &PD()->pa_adslot_conf->items(i);
            flow_type = adslot_item->flow_type();
            break;
        }
    }
    // 找不到则为非法流量
    if (adslot_item == NULL || !adslot_item->enable()) {
        CDEBUG_LOG("fail, can not find pa_adslot_item for src_id: %u", src_id);
    } else {
        is_valid_pa_flow = true;
    }
    return 0;
}

int PdsUserqClient::request_pdsuserq(im::remix::QueryContext* q_ctx) {
    if (q_ctx) {
        build_request_ctx(q_ctx);
        if (!is_valid_pa_flow) {
            CDEBUG_LOG("not valid pa flow, no request predictor");
            return 0;
        }
        predictor_guard.set_context(q_ctx);
        return predictor_guard.request_predictor(flow_type);
    }
    return -1;
}

int PdsUserqClient::recv_pdsuserq() {
    if (!is_valid_pa_flow) {
        CDEBUG_LOG("not valid pa flow, no recv predictor");
        return 0;
    }
    
    do {
        PredictorGuard::RecvGuard recv_guard(&(predictor_guard));
    } while (false);
    return 0;
}

}
}
