#include "predictor_handler.h"
#include "feedas_ubmonitor.h"

namespace feed {
namespace feedas {
namespace predict {

static const uint32_t Q_FACTOR = 1000000;
const char* BES_DELAYDEEPROIQ_MODEL_NAME = "bes_delaydeeproiq";
const char* BES_WINQ_PARAM2_MODEL_NAME = "bes_winq_param2";

int besroihq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->roiq = (uint32_t) (quality.q() * Q_FACTOR);
    adv->roiq = (adv->roiq == (Q_FACTOR >> 1)) ? 0 : adv->roiq;
    CDEBUG_LOG("adv[%u] parse %s value [%u]", adv->user_id, quality.q_name().c_str(), adv->roiq);
    if (g_switches_on(enable_feedbesroihq_coldboost)) {
        adv->feedbesroihq_orig = adv->roiq;
        CDEBUG_LOG("adv[%u] %s value [%u]", adv->user_id, "feedbesroihq_orig", adv->feedbesroihq_orig);
    }
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->roiq);
    return 0;
}

int besroiq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->roiq = (uint32_t) (quality.q() * Q_FACTOR);
    adv->roiq = (adv->roiq == (Q_FACTOR >> 1)) ? 0 : adv->roiq;
    CDEBUG_LOG("adv[%u] %s value [%u]", adv->user_id, quality.q_name().c_str(), adv->roiq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->roiq);
    return 0;
}

int feedbesroihq_coldboost_handler(im::remix::QueryContext* q_ctx, 
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->feedbesroihq_coldboost = (uint32_t) (quality.q() * Q_FACTOR);
    adv->feedbesroihq_coldboost = adv->feedbesroihq_coldboost  == (Q_FACTOR >> 1) ? 0 : adv->feedbesroihq_coldboost;
    adv->is_request_feedbesroihq_coldboost_succ = true;
    CDEBUG_LOG("adv[%u] %s value [%u]", adv->user_id, quality.q_name().c_str(), adv->feedbesroihq_coldboost);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->feedbesroihq_coldboost);
    return 0;
}

int feeddnnbesq_handler(im::remix::QueryContext* q_ctx, 
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->ctrq = (uint32_t) (quality.q() * Q_FACTOR);

    adv->orig_asq = (uint32_t) (quality.q() * Q_FACTOR);
    if (adv->ctrq == 0) {
        adv->ctrq = 1;
    }
    CDEBUG_LOG("%s orig value [%u]", quality.q_name().c_str(), adv->orig_asq);

    CDEBUG_LOG("adv[%u] %s value [%u]", adv->user_id, quality.q_name().c_str(), adv->ctrq);

    if (g_switches_on(enable_check_bes_request_feeddnnbesq_status)){
        adv->is_bes_request_feeddnnbesq_succ = true;
        CDEBUG_LOG("adv[%lu] requests %s success", adv->idea_id, quality.q_name().c_str());
    }
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->ctrq);
    return 0;
}

int feedwconvq_handler(im::remix::QueryContext* q_ctx, 
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->wconvq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("adv[%u] %s value [%u]", adv->user_id, quality.q_name().c_str(), adv->wconvq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->wconvq);
    return 0;
}

int bes_deeproiq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    if (g_switches_on(enable_bes_delaydeeproiq)) {
        if (quality.q_name() == BES_DELAYDEEPROIQ_MODEL_NAME) {
            adv->delay_deeproiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
            CDEBUG_LOG("delay_deeproiq[%u] before setting", adv->delay_deeproiq);
            adv->delay_deeproiq = (adv->delay_deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("adv[%lu] delay_deeproiq[%u]", adv->idea_id, adv->delay_deeproiq);
            ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->delay_deeproiq);
        } else {
            adv->deeproiq = (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("deeproiq[%u] before setting", adv->deeproiq);
            adv->deeproiq = (adv->deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("adv[%lu] deeproiq[%u]", adv->idea_id, adv->deeproiq);
            ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->deeproiq);            
        }
        return 0;
    }
    adv->deeproiq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("deeproiq[%u] before setting", adv->deeproiq);
    adv->deeproiq = (adv->deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("adv[%lu] deeproiq[%u]", adv->idea_id, adv->deeproiq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->deeproiq);
    return 0;
}

int bes_remain_deeproiq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {
    if (g_switches_on(enable_bes_delaydeeproiq) && quality.q_name() == BES_DELAYDEEPROIQ_MODEL_NAME) {
        CDEBUG_LOG("adv[%lu] remain_deeproiq_handler skip parse delay_deeproiq", adv->idea_id);
        return 0;
    }
    adv->remain_deeproiq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("remain_deeproiq[%u] before setting", adv->remain_deeproiq);
    adv->remain_deeproiq = (adv->remain_deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("adv[%lu] remain_deeproiq[%u]", adv->idea_id, adv->remain_deeproiq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->remain_deeproiq);
    return 0;
}

int bes_winq_new_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {
    if (g_switches_on(enable_bes_winq_new_handler)){
        CDEBUG_LOG("start bes_winq_new_handler quality[%s]!", quality.ShortDebugString().c_str());
        if (quality.has_reserved()){
            im::ctrx::CtrXReserved model_res;
            CDEBUG_LOG("start parse survival_model_res size[%u]", quality.reserved().size());
            if (model_res.ParseFromArray(quality.reserved().data(), quality.reserved().size())) {
                int model_res_len = model_res.weight_item_size();
                CDEBUG_LOG("bes_winq survival_model_res:[%d]", model_res_len);
                if(model_res_len == 2){
                    float tmp_a = model_res.weight_item(0);
                    float tmp_b = model_res.weight_item(1);
                    CDEBUG_LOG("adv[%lu] get a[%f] b[%f]", adv->idea_id, tmp_a, tmp_b);

                    float truncate_digit_a = min(max(tmp_a / 10.0, float(-10.0)), float(10.0));
                    float digit_a = 1.0 / (1 + exp(-1.0 * truncate_digit_a));
                    adv->winq = (uint32_t) (digit_a * Q_FACTOR);

                    float truncate_digit_b = min(max(tmp_b / 10.0, float(-10.0)), float(10.0));
                    float digit_b = 1.0 / (1 + exp(-1.0 * truncate_digit_b));
                    adv->winq_param2 = (uint32_t) (digit_b * Q_FACTOR);
                    CDEBUG_LOG("adv[%lu] set winq[%u] winq_param2[%u]", 
                                        adv->idea_id, adv->winq, adv->winq_param2);
                }
            }
        }
    }
    return 0;
}

int bes_winq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {
    if (g_switches_on(enable_bes_winq_param2)){
        if (g_switches_on(enable_bes_winq_for_survival) && quality.has_reserved()) {
            im::ctrx::CtrXReserved survival_model_res;
            CDEBUG_LOG("start parse survival_model_res size[%u]", quality.reserved().size());
            if (survival_model_res.ParseFromArray(quality.reserved().data(), quality.reserved().size())) {
                int survival_model_res_len = survival_model_res.weight_item_size();
                CDEBUG_LOG("bes_winq survival_model_res:[%d]", survival_model_res_len);
                if (survival_model_res_len == PD()->global_params_conf->bes_winq_sdk_survival_model_res_len()
                    || survival_model_res_len == PD()->global_params_conf->bes_winq_adx_survival_model_res_len()) {
                    for(int i = 0; i < survival_model_res_len; ++i) {
                        CDEBUG_LOG("survival_model_res[%d] value[%f]", i, survival_model_res.weight_item(i));
                        uint32_t tmp_winq = (uint32_t)(survival_model_res.weight_item(i) * Q_FACTOR);
                        tmp_winq = (tmp_winq == (Q_FACTOR >> 1)) ? 0 : tmp_winq;
                        adv->winq_survival_model_res.emplace_back(tmp_winq);
                        CDEBUG_LOG("winq_survival_model_res[%d] value[%u]", i, tmp_winq);
                    }
                }
            }
        }else if(quality.q_name() == BES_WINQ_PARAM2_MODEL_NAME){
            adv->winq_param2 = (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("winq_param2[%u] before setting", adv->winq_param2);
            adv->winq_param2 = (adv->winq_param2 == (Q_FACTOR >> 1)) ? 0 : adv->winq_param2;
            CDEBUG_LOG("adv[%lu] winq_param2[%u]", adv->idea_id, adv->winq_param2);
            ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->winq_param2);  
        }else{
            adv->winq = (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("winq[%u] before setting", adv->winq);
            adv->winq = (adv->winq == (Q_FACTOR >> 1)) ? 0 : adv->winq;
            CDEBUG_LOG("adv[%lu] winq[%u]", adv->idea_id, adv->winq);
            ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->winq);
        }
        return 0;
    } 
    adv->winq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("winq[%u] before setting", adv->winq);
    adv->winq = (adv->winq == (Q_FACTOR >> 1)) ? 0 : adv->winq;
    CDEBUG_LOG("adv[%lu] winq[%u]", adv->idea_id, adv->winq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->winq);
    return 0;
}

int bes_remarketq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {
    adv->remarketq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("remarketq[%u] before setting", adv->remarketq);
    adv->remarketq = (adv->remarketq == (Q_FACTOR >> 1)) ? 0 : adv->remarketq;
    CDEBUG_LOG("adv[%lu] remarketq[%u]", adv->idea_id, adv->remarketq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->remarketq);
    return 0;
}

int feedpayq_handler(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, feed::feedas::advt_data_t* adv) {

    adv->feedpayq = (uint32_t) (quality.q() * Q_FACTOR);
    CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->feedpayq);
    ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->feedpayq);
    return 0;
}

} // namespace predict
} // namespace feedas
} // namespace feed
