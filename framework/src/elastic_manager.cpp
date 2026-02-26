#include "elastic_manager.h"

#include <chrono>
#include <comlog/comlog.h>

#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas-proto/asp_cmd_def.h"
#include "Connection.h"

namespace feed {
namespace feedas {

uint32_t ElasticManager::elastic_id() const {
    return _elastic_id;
}

uint64_t ElasticManager::elastic_ignore_downstream() const {
    return _elastic_ignore_downstream;
}

uint32_t ElasticManager::feedas_timeout() const {
    return _feedas_timeout;
}

int64_t ElasticManager::feedas_start_time() const {
    return _feedas_start_time_us;
}

const uint32_t ElasticManager::predictor_package_num() const {
    return _module_config.predictor_package_num();
}

const uint32_t ElasticManager::adv_per_pack() const {
    return _adv_per_pack;
}

void ElasticManager::set_elastic_id(uint32_t elastic_id) {
    _elastic_id = elastic_id;
}

void ElasticManager::set_elastic_ignore_downstream(uint64_t elastic_ignore_downstream) {
    _elastic_ignore_downstream = elastic_ignore_downstream;
}

void ElasticManager::set_feedas_timeout(uint32_t feedas_timeout) {
    _feedas_timeout = feedas_timeout;
}

void ElasticManager::set_adv_per_pack(uint32_t num) {
    _adv_per_pack = num;
}

void ElasticManager::set_flow_degraded_desc(const EpvqFlowDegradedConf* desc) {
    _flow_degraded_desc = desc;
}

const EpvqFlowDegradedConf*  ElasticManager::flow_degraded_desc() {
    return _flow_degraded_desc;
}

void ElasticManager::start() {
    _feedas_start_time_us = std::chrono::system_clock::now().time_since_epoch().count() / 1000;
    CDEBUG_LOG("elastic feedas_start_time_us[%ld]", _feedas_start_time_us);

    flow_degrade();

    for (int i = 0; i < PD()->bes_framework_conf->eid_module_deadline_desc_size(); ++i) {
        const auto& eid_module_conf = PD()->bes_framework_conf->eid_module_deadline_desc(i);
        CDEBUG_LOG("tmo=%u eid=%u", eid_module_conf.timeout(), eid_module_conf.elastic_id());
        if (eid_module_conf.timeout() == _feedas_timeout && eid_module_conf.elastic_id() == _elastic_id) {
            _module_config.CopyFrom(eid_module_conf);
            CDEBUG_LOG("tmo=%u eid=%u in eid_module_deadline", _feedas_timeout, _elastic_id);
            return;
        }
    }

    int idx = -1;
    int tmo = 0;
    for (int i = 0; i < PD()->bes_framework_conf->tmo_module_deadline_desc_size(); ++i) {
        const auto& tmo_module_conf = PD()->bes_framework_conf->tmo_module_deadline_desc(i);
        CDEBUG_LOG("tmo=%u eid=%u", tmo_module_conf.timeout(), tmo_module_conf.elastic_id());
        if (tmo_module_conf.timeout() <= _feedas_timeout && tmo_module_conf.timeout() > tmo) {
            idx = i;
            tmo = tmo_module_conf.timeout();
        }
    }

    if (idx != -1 && idx < PD()->bes_framework_conf->tmo_module_deadline_desc_size()) {
        const auto& tmo_module_conf = PD()->bes_framework_conf->tmo_module_deadline_desc(idx);
        _module_config.CopyFrom(tmo_module_conf);
        CDEBUG_LOG("tmo=%u eid=%u in tmo_module_deadline[%u]",
                _feedas_timeout, _elastic_id, tmo_module_conf.timeout());
    } else {
        CWARNING_LOG("tmo=%u eid=%u not found module_deadline", _feedas_timeout, _elastic_id);
    }

}

void ElasticManager::flow_degrade() {
    CDEBUG_LOG("elastic[%d] with ignore_downstream[%lu] before degrade", _elastic_id, _elastic_ignore_downstream);

    if (PD()->bes_framework_conf->degrade_desc().ignore_besbs()) {
        _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_BESBS);
    }
    if (PD()->bes_framework_conf->degrade_desc().ignore_besadplus()) {
        _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_BESADPLUS);
    }
    if (PD()->bes_framework_conf->degrade_desc().ignore_pa()) {
        _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_PA);
    }

    CDEBUG_LOG("elastic[%d] with ignore_downstream[%lu] after degrade", _elastic_id, _elastic_ignore_downstream);
}

void ElasticManager::set_cache_flow_ignore_downstream(uint32_t cache_type, uint32_t cache_product) {

    for (int i = 0; i < PD()->bes_framework_conf->cache_flow_ignore_downstreams_size(); ++i) {
        const auto& cache_flow_ignore = PD()->bes_framework_conf->cache_flow_ignore_downstreams(i);
        if (cache_type != cache_flow_ignore.cache_type()) {
            continue;
        }
        if (cache_flow_ignore.has_cache_product() && cache_product != cache_flow_ignore.cache_product()) {
            continue;
        }
        CDEBUG_LOG("cache_type[%u] cache_product[%u] hit cache_flow_ignore[%u]", cache_type, cache_product, i);

        if (cache_flow_ignore.ignore_uas()) {
            _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_UAS);
        }
        if (cache_flow_ignore.ignore_intentservice()) {
            _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_INTENTSERVICE);
        }
        if (cache_flow_ignore.ignore_besbs()) {
            _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_BESBS);
        }
        if (cache_flow_ignore.ignore_besadplus()) {
            _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_BESADPLUS);
        }
        if (cache_flow_ignore.ignore_pa()) {
            _elastic_ignore_downstream |= (1ULL << feedas_feed::IGNORE_PA);
        }

        if (cache_flow_ignore.ignore_besannq()) {
            _module_config.set_besannq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_scvrannq()) {
            _module_config.set_scvrannq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_bsuserq()) {
            _module_config.set_bsuserq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_cvrq()) {
            _module_config.set_cvrq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_ctrq()) {
            _module_config.set_ctrq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_wconvq()) {
            _module_config.set_wconvq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_deeproiq()) {
            _module_config.set_deeproiq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_payq()) {
            _module_config.set_payq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        if (cache_flow_ignore.ignore_rawdeeproiq()) {
            _module_config.set_rawdeeproiq_switch(ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST);
        }
        break;
    }
}

void ElasticManager::clear() {
    _elastic_id = 0;
    _elastic_ignore_downstream = 0;
    _feedas_timeout = 0;

    _feedas_start_time_us = 0;
    for (int i = 0; i < MODULE_SIZE; ++i) {
        _timers[i].clear();
    }
    _module_config.Clear();
    _adv_per_pack = 0;
    _flow_degraded_desc = NULL;
}

bool ElasticManager::skip_module(uint32_t bit) {
    return _elastic_ignore_downstream & (1ULL << bit);
}

uint32_t ElasticManager::get_intent_level() {
    return _module_config.intent_level();
}

uint32_t ElasticManager::get_predictor_switch(ELASTIC_CONTROL_PREDICTOR predictor_id) {
    if (_flow_degraded_desc) {
        switch(predictor_id) {
            case BESANNQ_MODULE:
                return _flow_degraded_desc->besannq_switch();
            case SCVRANNQ_MODULE:
                return _flow_degraded_desc->scvrannq_switch();
            case BSUSERQ_MODULE:
                return _flow_degraded_desc->bsuserq_switch();
            case CVRQ_MODULE:
                return _flow_degraded_desc->cvrq_switch();
            case CTRQ_MODULE:
                return _flow_degraded_desc->ctrq_switch();
            case WCONVQ_MODULE:
                return _flow_degraded_desc->wconvq_switch();
            case DEEPROIQ_MODULE:
                return _flow_degraded_desc->deeproiq_switch();
            case PAYQ_MODULE:
                return _flow_degraded_desc->payq_switch();
            case RAWDEEPROIQ_MODULE:
                return _flow_degraded_desc->rawdeeproiq_switch();
            case ASSISTQ_MODULE:
                return _flow_degraded_desc->assistq_switch();
        }
    }
    return ELASTIC_CONTROL_PREDICTOR_SWITCH::USE_DNN_MODEL;
}

uint32_t ElasticManager::get_module_deadline(ELASTIC_CONTROL_MODULE module_id) {
    switch(module_id) {
        case RTASERVER_MODULE:
            return _module_config.rtaserver_deadline();
        case UAS_MODULE:
            return _module_config.uas_deadline();
        case INTENTSERVICE_MODULE:
            return _module_config.intentservice_deadline();
        case LITE_GOLDENGATE_MODULE:
            return _module_config.litegoldengate_deadline();
        case LITE_INTENTSERVICE_MODULE:
            return _module_config.liteintentservice_deadline();
        case FEEDPROXY_MODULE:
            return _module_config.feedproxy_deadline();
        case FEEDPAT_MODULE:
            return _module_config.feedpat_deadline();
        case PREDICTOR_MODULE:
            return _module_config.predictor_deadline();
        case USER_EMBEDDING_MODULE:
            return _module_config.user_embedding_deadline();
    }
    return 0;
}

uint32_t ElasticManager::get_limit_time(ELASTIC_CONTROL_MODULE module_id) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("get_limit_time with invalid module_id[%d]", module_id);
        return 0;
    }
    return _timers[module_id].limit_time;
}

uint32_t ElasticManager::calc_limit_time(ELASTIC_CONTROL_MODULE module_id) {

    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("calc_limit_time with invalid module_id[%d]", module_id);
        return 0;
    }

    if (0 == _feedas_start_time_us) {
        CFATAL_LOG("calc_limit_time elastic_manager has invalid param[start=%ld]", _feedas_start_time_us);
        return 0;
    }
    _timers[module_id].start_time_us = std::chrono::system_clock::now().time_since_epoch().count() / 1000;

    uint32_t module_deadline = get_module_deadline(module_id);
    if (module_deadline == 0) {
        CDEBUG_LOG("unset module[%d] time_limit", module_id);
        return 0;
    }

    int64_t used_time_us = std::max(_timers[module_id].start_time_us - _feedas_start_time_us, (int64_t)0);
    int64_t remain_time = module_deadline - used_time_us / 1000;

    if (remain_time < 0) {
        CWARNING_LOG("get invalid remain_time[%ld] in module[%d] with param[start=%ld,cur_time=%ld,deadline=%u]",
                remain_time, module_id, _feedas_start_time_us, _timers[module_id].start_time_us, module_deadline);
        return 0;
    }

    if (g_switches_on(qa_customize_elastic_timeout)) {
        remain_time = PD()->global_params_conf->qa_elastic_timeout();
    }

    CDEBUG_LOG("get remain_time[%ld] in module[%d] with param[start=%ld,cur_time=%ld,deadline=%u]",
            remain_time, module_id, _feedas_start_time_us, _timers[module_id].start_time_us, module_deadline);
    _timers[module_id].limit_time = remain_time;
    return _timers[module_id].limit_time;
}

void ElasticManager::set_limit_time(ELASTIC_CONTROL_MODULE module_id, uint32_t limit) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("calc_limit_time with invalid module_id[%d]", module_id);
        return;
    }
    _timers[module_id].limit_time = limit;
}

void ElasticManager::record_latency(ELASTIC_CONTROL_MODULE module_id) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("calc_limit_time with invalid module_id[%d]", module_id);
        return;
    }

    int64_t end_us = std::chrono::system_clock::now().time_since_epoch().count() / 1000;
    _timers[module_id].latency = ( end_us - _timers[module_id].start_time_us) / 1000;
    CDEBUG_LOG("module[%d] latency[%u]", module_id, _timers[module_id].latency);
}

void ElasticManager::set_latency(ELASTIC_CONTROL_MODULE module_id, uint32_t latency) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("calc_limit_time with invalid module_id[%d]", module_id);
        return;
    }
    _timers[module_id].latency = latency;
    CDEBUG_LOG("module[%d] latency[%u]", module_id, latency);
}

void ElasticManager::set_latency(ELASTIC_CONTROL_MODULE module_id, im::rpc::GSTRpcController* rpc_controller) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("set_latency with invalid module_id[%d]", module_id);
        return;
    }

    if (rpc_controller == NULL) {
        CFATAL_LOG("rpc_controller is null");
        return;
    }

    im::gst::GSTController* cntl = rpc_controller->get_transport_controller();
    if (cntl == NULL || cntl->context() == NULL) {
        CFATAL_LOG("cntl is null");
        return;
    }

    int64_t rpc_start;
    int64_t rpc_end;
    const im::gst::CallTimer* timer = NULL;
    if (cntl->context()->success_call) {
        timer = &cntl->context()->success_call->timer();
        rpc_start = timer->write_end;
        rpc_end = timer->read_start;
    } else {
        const im::gst::Call& first_call = cntl->context()->first_call;
        timer = &first_call.timer();
        rpc_start = timer->write_end;
        rpc_end = cntl->context()->cputime_done_end;
    }

    int64_t time_offset = timer->abs_start_time - timer->start;
    rpc_start += time_offset;
    rpc_end += time_offset;

    _timers[module_id].latency = std::max((int64_t)0, rpc_end - rpc_start) / 1000;
    CDEBUG_LOG("module[%d] latency[%u]", module_id, _timers[module_id].latency);
}

// 支持收集多分库耗时
void ElasticManager::set_latency(
        ELASTIC_CONTROL_MODULE module_id, std::vector<im::rpc::GSTRpcController*> rpc_controllers) {

    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("set_latency with invalid module_id[%d]", module_id);
        return;
    }

    int64_t min_start = INT64_MAX;
    int64_t max_end = 0;

    for (int i = 0; i < rpc_controllers.size(); ++i) {
        if (rpc_controllers[i] == NULL) {
            continue;
        }

        im::gst::GSTController* cntl = rpc_controllers[i]->get_transport_controller();
        if (cntl == NULL || cntl->context() == NULL) {
            continue;
        }

        int64_t rpc_start;
        int64_t rpc_end;
        const im::gst::CallTimer* timer = NULL;
        if (cntl->context()->success_call) {
            timer = &cntl->context()->success_call->timer();
            rpc_start = timer->write_end;
            rpc_end = timer->read_start;
        } else {
            const im::gst::Call& first_call = cntl->context()->first_call;
            timer = &first_call.timer();
            rpc_start = timer->write_end;
            rpc_end = cntl->context()->cputime_done_end;
        }
        
        int64_t time_offset = timer->abs_start_time - timer->start;
        min_start = std::min(min_start, rpc_start + time_offset);
        max_end = std::max(max_end, rpc_end + time_offset);
        CDEBUG_LOG("module[%d] part[%d] rpc_start[%ld] rpc_end[%ld] min_start[%ld] max_end[%ld]",
                module_id, i, rpc_start, rpc_end, min_start, max_end);
    }

    _timers[module_id].latency = std::max((int64_t)0, max_end - min_start) / 1000;
    CDEBUG_LOG("module[%d] latency[%u]", module_id, _timers[module_id].latency);
}

void ElasticManager::get_asp_log(ELASTIC_CONTROL_MODULE module_id, bsl::string* log_str) {
    if (module_id < 0 || module_id >= MODULE_SIZE) {
        CFATAL_LOG("calc_limit_time with invalid module_id[%d]", module_id);
        return;
    }

    if (log_str == NULL) {
        CFATAL_LOG("log_str is null, module_id[%d]", module_id);
        return;
    }

    log_str->clear();
    log_str->appendf("%u_%u", _timers[module_id].latency, _timers[module_id].limit_time);
}

void ElasticManager::record_notice_log(bsl::string* notice_log) {
    if (notice_log == NULL) {
        CFATAL_LOG("notice_log is null");
        return;
    }

    notice_log->appendf("elastic(%u|%lu|%u) elastic_time=(",
            _elastic_id, _elastic_ignore_downstream, _feedas_timeout);
    for (int i = 0; i < MODULE_SIZE; ++i) {
        notice_log->appendf("%u_%u|", _timers[i].latency, _timers[i].limit_time);
    }
    notice_log->appendf(") ");
}

} // namespace feedas
} // namespace feed
