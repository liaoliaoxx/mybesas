/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file tools/src/predictor_gst.cpp
 * @author wangmingxuan02(com@baidu.com)
 * @date 2018/11/30 15:50:51
 * @brief 
 *  
 **/

#include "predictor_api.pb.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "predictor_model.h"
#include "predictor_assistq_model.h"
#include "predictor_gst.h"
#include "common_data_struct.h"
#include "feedas_ubmonitor.h"

namespace feed {
namespace feedas {

extern const char* USQ_NAME;
extern const char* POSITIONQ_NAME;
extern const char* POSITIONQ_UE_NAME;
extern const char* POSITIONQ_ESHOW_NAME;
extern const char* EXAMQ_NAME;

im::gst::GSTransportManager PredictorGst::_gst_mgr;

void model_priority_sort(std::vector<model_priority_item>& model_priority_items) {
    model_priority_item temp;
    int len = model_priority_items.size();
    for (int i = 0; i < len - 1; i++) {
        for (int j = 0; j < len - 1 - i; j++) {
            if (model_priority_items[j].priority > model_priority_items[j + 1].priority)
            {
                temp = model_priority_items[j];
                model_priority_items[j] = model_priority_items[j + 1];
                model_priority_items[j + 1] = temp;
            }
        }
    }
}
const NewPredictPhase* PredictorGst::find_predict_phase(
        const std::string& phase_name) {
    size_t phase_size = PD()->new_predictor_conf->new_predict_phases_size();
    for (size_t p_idx = 0; p_idx < phase_size; ++p_idx) {
        const NewPredictPhase& phase = PD()->new_predictor_conf->new_predict_phases(p_idx);
        if (strcmp(phase.phase_name().c_str(), phase_name.c_str()) == 0) {
            return &phase;
        }
    }
    return NULL;
}

int PredictorGst::init(bsl::mempool* mempool, const std::string& phase_name) {
    _phase_name = phase_name;
    set_module_enum(phase_name);
    _need_special_tmo = false;
    CDEBUG_LOG("ready to init phase [%s], _module_enum [%d]", _phase_name.c_str(), _module_enum);
    CHECK_STAT_FATAL(mempool != NULL, -1, "mempool is NULL!!");

    //获取phase的配置
    _phases_conf = PD()->new_predictor_conf->get_new_predict_phases_by_key(_phase_name);
    CHECK_STAT_FATAL(_phases_conf != NULL, -1, 
            "phase[%s] not found!!", _phase_name.c_str());

    //初始化models
    size_t model_size = _phases_conf->models_size();
    _models_conf.resize(model_size);
    _model_times.resize(model_size);
    for (size_t m_idx = 0; m_idx < model_size; ++m_idx) {
        _models_conf[m_idx] = &(_phases_conf->models(m_idx));
        const char* model_name = _models_conf[m_idx]->model_name().c_str();

        PredictorModelBase* model = NULL;
        if (FLAGS_add_predictor_asssitq_model && _models_conf[m_idx]->has_assistq_type()) {
            model = new(nothrow) PredictorAssistqModel;
        } else {
            model = new(nothrow) PredictorModel;
        }

        string gst_id;
        if (_models_conf[m_idx]->has_gst_id()) {
            gst_id = _models_conf[m_idx]->gst_id();
        } else {
            gst_id = _models_conf[m_idx]->module_name();
        }
        int ret = model->init(_gst_mgr.get_transport(gst_id.c_str()), mempool, _models_conf[m_idx]);

        model->set_phase_name(_phase_name);
        if (_phase_name == USER_EMBEDDING_PHASE) {
            model->set_model_type(USERQ_MODEL);
        }
        model->set_enabled((_models_conf[m_idx]->enabled() == 1));
        
        CDEBUG_LOG("_phase_name[%s], model_name[%s]", _phase_name.c_str(), model_name);
        if (_phase_name.compare(USQ_PHASE) == 0) {
            string feedusq_model = USQ_NAME;
            string feedpositionq_model = POSITIONQ_NAME;
            string feedpositionq_ue_model = POSITIONQ_UE_NAME;
            string feedpositionq_eshow_model = POSITIONQ_ESHOW_NAME;
            string examq_model = EXAMQ_NAME;
            if (feedusq_model.compare(model_name) == 0) {
                model->set_model_type(USQ_MODEL);
                CDEBUG_LOG("set_model_type[%d]", USQ_MODEL);
            } 
            if (feedpositionq_model.compare(model_name) == 0) {
                model->set_model_type(POSITIONQ_MODEL);
                CDEBUG_LOG("set_model_type[%d]", POSITIONQ_MODEL);
            }
            if ((feedpositionq_ue_model.compare(model_name) == 0) && FLAGS_add_positionq_ue_model) {
                model->set_model_type(POSITIONQ_UE_MODEL);
                CDEBUG_LOG("set_model_type[%d]", POSITIONQ_UE_MODEL);
            }
            if ((feedpositionq_eshow_model.compare(model_name) == 0) && FLAGS_add_positionq_eshow_model) {
                model->set_model_type(POSITIONQ_ESHOW_MODEL);
                CDEBUG_LOG("set_model_type[%d]", POSITIONQ_ESHOW_MODEL);
            }
            CDEBUG_LOG("examq_model[%s] model_name[%s]", examq_model.c_str(), model_name);
            if (examq_model.compare(model_name) == 0) {
                model->set_model_type(EXAMQ_MODEL);
                CDEBUG_LOG("set_model_type[%d]", EXAMQ_MODEL);
            }
        }

        CHECK_STAT_FATAL(ret == 0, -1, 
            "models[%s] init failed!!", _models_conf[m_idx]->model_name().c_str());
        _models.push_back(model);
    }

    return 0;
}

int PredictorGst::finalize() {
    for (size_t m_idx = 0; m_idx < _phases_conf->models_size(); ++m_idx) {
        int ret = _models[m_idx]->finalize();
        CHECK_STAT_FATAL(ret == 0, -1, 
            "models[%s] finalize failed!!", _models_conf[m_idx]->model_name().c_str());
        delete _models[m_idx];
    }
    return 0;
}
int PredictorGst::send_by_priority(im::remix::QueryContext* q_ctx) {

    if (!q_ctx) {
        return -1;
    }
    size_t model_size = _phases_conf->models_size();
    std::vector<model_priority_item> model_priority_items;
    model_priority_items.resize(model_size);
    for (size_t m_idx = 0; m_idx < model_size; ++m_idx) {
        model_priority_items[m_idx].mod_idx = m_idx;
        model_priority_items[m_idx].priority = _phases_conf->models(m_idx).send_priority();
    }
    model_priority_sort(model_priority_items);
    int flag = 0;
    CDEBUG_LOG("phase_name %s model size %d", _phase_name.c_str(), _models.size());
    for (size_t index = 0; index < model_priority_items.size(); ++index) {
        size_t m_idx = model_priority_items[index].mod_idx;
        _models[m_idx]->set_read_timeout(get_read_timeout(TD(q_ctx).elastic_manager));
        if (g_switches_on(enable_stra_predictor_tmo) && FLAGS_besas_trochi_framework 
                && get_read_timeout(TD(q_ctx).elastic_manager) <= 0
                && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf) {
            CDEBUG_LOG("trochi and stra_predictor_tmo source");
            uint32_t limit_time = TD(q_ctx).trochi_index_conf->downstream_param().stra_predictor_tmo();
            if (limit_time != 0) {
                _models[m_idx]->set_read_timeout(limit_time);
                CDEBUG_LOG("phase [%s],model_idx[%zu], set_read_tmo[%u]", _phase_name.c_str(), m_idx, limit_time);
            }
        }
        _model_times[m_idx].make_request_time.start();
        int ret = _models[m_idx]->make_request(q_ctx, _phases_conf);
        _model_times[m_idx].make_request_time.end();
        flag += ret;
        if (_models[m_idx]->is_need_send()) {
            _model_times[m_idx].send_time.start();
            ret = _models[m_idx]->send(q_ctx);
            _model_times[m_idx].send_time.end();
            flag += ret;
        }
        CDEBUG_LOG("new send phase [%s], model_idx[%zu], flag[%d]", _phase_name.c_str(), m_idx, flag);
    }
    _send_recv_interval_time.start();
    return (flag == 0) ? 0 : -1;
}
//构造并发送phase的所有model请求
int PredictorGst::send(im::remix::QueryContext* q_ctx, bool adjust_q_order) {
    CDEBUG_LOG("ready to send phase [%s]", _phase_name.c_str());
    _predictor_time.start();
    if(g_switches_on(elastic_framework) 
            && TD(q_ctx).elastic_manager.elastic_id() 
            && (_module_enum >= 0 && _module_enum < MODULE_SIZE)
            && g_switches_on(enable_elastic_framework_on_predictor)) {
        TD(q_ctx).elastic_manager.calc_limit_time(_module_enum);
        if(g_switches_on(need_special_tmo)) {
            _need_special_tmo = true;
        }
    }
    //获取merge后的配置
    _phases_conf = PD()->new_predictor_conf->get_new_predict_phases_by_key(_phase_name);
    CHECK_STAT_FATAL(_phases_conf != NULL, -1, 
            "phase[%s] not found!!", _phase_name.c_str());
    if (adjust_q_order) {
         return send_by_priority(q_ctx); 
    }
    int flag = 0;
    CDEBUG_LOG("phase_name %s model size %d", _phase_name.c_str(), _models.size());
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        _models[m_idx]->set_read_timeout(get_read_timeout(TD(q_ctx).elastic_manager));
        _model_times[m_idx].make_request_time.start();
        int ret = _models[m_idx]->make_request(q_ctx, _phases_conf);
        _model_times[m_idx].make_request_time.end();
        flag += ret;
        if (_models[m_idx]->is_need_send()) {
            _model_times[m_idx].send_time.start();
            ret = _models[m_idx]->send(q_ctx);
            _model_times[m_idx].send_time.end();
            flag += ret;
            CDEBUG_LOG("send phase [%s], model_idx[%zu], flag[%d]", _phase_name.c_str(), m_idx, flag);
        }
    }
    _send_recv_interval_time.start();
    return (flag == 0) ? 0 : -1;
}

//构造所有需要发送的请求，全部失败返回-1
int PredictorGst::make_request_all(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to make_request_all phase [%s]", _phase_name.c_str());
    int flag = 0;
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        _models[m_idx]->set_read_timeout(get_read_timeout(TD(q_ctx).elastic_manager));
        _model_times[m_idx].make_request_time.start();
        int ret = _models[m_idx]->make_request(q_ctx, _phases_conf);
        _model_times[m_idx].make_request_time.end();
        flag += ret;
    }
    return (flag == 0) ? 0 : -1;
}

bsl::string PredictorGst::get_model_times() {
    bsl::string s;
    uint64_t make_request_total_time = 0;
    uint64_t send_time_total_time = 0;
    uint64_t recv_total_time = 0;
    uint64_t recv_wait_total_time = 0;
    uint64_t make_request_max_time = 0;
    uint64_t send_time_max_time = 0;
    uint64_t recv_max_time = 0;
    uint64_t recv_wait_max_time = 0;

    s.appendf(" pt=");
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        s.appendf("%ld|", _model_times[m_idx].make_request_time.usec_elapsed());
        s.appendf("%ld|", _model_times[m_idx].send_time.usec_elapsed());
        s.appendf("%ld|", _model_times[m_idx].recv_time.usec_elapsed());

        make_request_total_time += _model_times[m_idx].make_request_time.usec_elapsed();;
        send_time_total_time += _model_times[m_idx].send_time.usec_elapsed();
        recv_total_time += _model_times[m_idx].recv_time.usec_elapsed();
        recv_wait_total_time += _model_times[m_idx].recv_wait_time.usec_elapsed();
        if (FLAGS_besas_enable_smart_flow 
                && g_switches_on(besas_enable_smart_flow) 
                && g_switches_on(data_prepare_stra_smart_flow)) {
            make_request_max_time = make_request_max_time > _model_times[m_idx].make_request_time.usec_elapsed() 
                ? make_request_max_time : _model_times[m_idx].make_request_time.usec_elapsed();
            send_time_max_time = send_time_max_time > _model_times[m_idx].send_time.usec_elapsed() 
                ? send_time_max_time : _model_times[m_idx].send_time.usec_elapsed();
            recv_max_time = recv_max_time > _model_times[m_idx].recv_time.usec_elapsed() 
                ? recv_max_time : _model_times[m_idx].recv_time.usec_elapsed();
            recv_wait_max_time = recv_wait_max_time > _model_times[m_idx].recv_time.usec_elapsed() 
                ? recv_wait_max_time : _model_times[m_idx].recv_time.usec_elapsed();
        }
    }

    if (g_switches_on(enable_notice_for_debug)) {
        s.appendf(" pt_t="); 
        s.appendf("%ld|%ld|%ld|%ld|%ld ", make_request_total_time, send_time_total_time,
                recv_total_time, recv_wait_total_time, _send_recv_interval_time.usec_elapsed()); 
    }
    if (FLAGS_besas_enable_smart_flow 
                && g_switches_on(besas_enable_smart_flow) 
                && g_switches_on(data_prepare_stra_smart_flow)) {
        s.appendf(" pt_m=");
        s.appendf("%ld|%ld|%ld|%ld|%ld ", make_request_max_time, send_time_max_time,
                  recv_max_time, recv_wait_max_time, _send_recv_interval_time.usec_elapsed());
    }
    if (g_switches_on(add_predictor_rpc_details_in_notice)) {
        // format: prd[phase]=(model_name,gst_id/module_name,+/-ip+/-ip|...)
        // prd: predictor rpc details, +/-: mt.talk_succ[i] ? '+' : '-'
        s.appendf(" prd[%s]=(", _phase_name.c_str());
        bool first = true;
        for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
            const auto& mt = _model_times[m_idx];
            if (mt.talk_succ.size() != mt.remote_sides.size()) {
                CFATAL_LOG("succ and remote side size mismatch");
                continue;
            }
            if (mt.remote_sides.empty()) {
                continue;
            }
            if (!first) {
                s.append("|");
            }
            first = false;

            s.appendf("%s,", _models_conf[m_idx]->model_name().c_str());
            if (_models_conf[m_idx]->has_gst_id()) {
                s.appendf("%s/", _models_conf[m_idx]->gst_id().c_str());
            } else {
                s.appendf("%s/", _models_conf[m_idx]->module_name().c_str());
            }

            for (size_t i = 0; i < mt.remote_sides.size(); ++i) {
                s.appendf("%c%s,", (mt.talk_succ[i] ? '+' : '-'), mt.remote_sides[i].c_str());
            }

            s.appendf("/%d,%d,%d", _models[m_idx]->_total_adv_num,      // 广告队列数
                    _models[m_idx]->_send_adv_num,                      // 发送数
                    _models[m_idx]->_succ_adv_num);                     // 接收成功数
        }
        s.append(") ");
    }

    if (g_switches_on(add_predictor_cache_hit_rate_in_notice)) {
        // format: pcache[phase]=(model_name,gst_id/module_name,hit_cache_adv_num/total_adv_num|...)
        s.appendf(" pcache[%s]=(", _phase_name.c_str());
        bool first = true;
        for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
            const auto& mt = _model_times[m_idx];
            if (mt.total_adv_num == 0 || !_models[m_idx]->is_use_predictor_cache()) {
                continue;
            }
            if (!first) {
                s.append("|");
            }
            first = false;

            s.appendf("%s,", _models_conf[m_idx]->model_name().c_str());
            if (_models_conf[m_idx]->has_gst_id()) {
                s.append(_models_conf[m_idx]->gst_id().c_str());
            } else {
                s.append(_models_conf[m_idx]->module_name().c_str());
            }
            s.appendf(",%d/%d", mt.hit_cache_adv_num, mt.total_adv_num);
        }
        s.append(") ");
    }
    return s;
}
//发送所有请求，全部失败返回-1
int PredictorGst::send_all(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to send_all phase [%s]", _phase_name.c_str());
    int flag = 0;
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        _model_times[m_idx].send_time.start();
        int ret = _models[m_idx]->send(q_ctx);
        _model_times[m_idx].send_time.end();
        flag += ret;
    }
    return (flag == 0) ? 0 : -1;
}

// 合并各个模块的p_cache_map到td中
int PredictorGst::merge_model_p_cache_adv_item_map(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("[Predictor Cache] start to merge_model_p_cache_adv_item_map, phase_name[%s]",
            _phase_name.c_str());
    // com_idea到item的map
    auto& p_cache_write_map = TD(q_ctx).pcache_info.predictor_cache_write_map;

    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        const std::string& model_name = _models[m_idx]->get_model_name();
        auto p_cache_map = _models[m_idx]->get_p_cache_map();
        // 对于map非空的map, merge到td中
        if (!p_cache_map) {
            CWARNING_LOG("p_cache_map is null");
            continue;
        }
        if (!p_cache_map->empty()) {
            p_cache_write_map[_phase_name][model_name] = p_cache_map;
        }
        // 标记哪些模型是qdiff模式,需要落simulation日志
        if (_models[m_idx]->is_qdiff_mode()) {
            TD(q_ctx).pcache_info.qdiff_mode_model_set.insert(std::make_pair(_phase_name, model_name));
        }
    }
    CDEBUG_LOG("phase[%s] has %d model_cache_map", _phase_name.c_str(), p_cache_write_map[_phase_name].size());
    return 0;
}

//接收异步结果，全部失败返回-1
int PredictorGst::recv(im::remix::QueryContext* q_ctx, bool adjust_q_order) {
    CDEBUG_LOG("ready to recv phase [%s]", _phase_name.c_str());
    _send_recv_interval_time.end();
    if (adjust_q_order) {
        return recv_by_priority(q_ctx);
    }
    int flag = 0;
    CDEBUG_LOG("phase_name %s model size %d", _phase_name.c_str(), _models.size());
    for (int m_idx = _models.size() - 1; m_idx >= 0; --m_idx) {
        _model_times[m_idx].recv_time.start();
        flag += _models[m_idx]->recv(q_ctx, _model_times[m_idx]);
        flag += _models[m_idx]->handle_response(q_ctx, _model_times[m_idx]);
        _model_times[m_idx].recv_time.end();
        CDEBUG_LOG("recv phase [%s], model_idx[%d], flag[%d]", _phase_name.c_str(), m_idx, flag);
    }
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis) {
        if (merge_model_p_cache_adv_item_map(q_ctx) != 0) {
            CWARNING_LOG("merge model_p_cache_adv_item_map failed");
        }
    }
    _predictor_time.end();
    CHECK_STAT(flag == 0, -1, 
        "%s recv failed!!", _phase_name.c_str());
    return 0;
}

int PredictorGst::recv_by_priority(im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return -1;
    }
    CDEBUG_LOG("ready to recv phase [%s]", _phase_name.c_str());
    size_t model_size = _phases_conf->models_size();
    std::vector<model_priority_item> model_priority_items;
    model_priority_items.resize(model_size);
    for (int m_idx = model_size - 1; m_idx >= 0; --m_idx) {
        int index = model_size - m_idx - 1;
        model_priority_items[index].mod_idx = m_idx;
        model_priority_items[index].priority = _phases_conf->models(m_idx).recv_priority();
    }
    model_priority_sort(model_priority_items);
    int flag = 0;
    CDEBUG_LOG("phase_name %s model size %d", _phase_name.c_str(), _models.size());
    for (size_t index = 0; index < model_size; ++index) {
        size_t m_idx = model_priority_items[index].mod_idx;
        _model_times[m_idx].recv_time.start();
        flag += _models[m_idx]->recv(q_ctx, _model_times[m_idx]);
        flag += _models[m_idx]->handle_response(q_ctx, _model_times[m_idx]);
        _model_times[m_idx].recv_time.end();
        CDEBUG_LOG("new recv phase [%s], model_idx[%zu], flag[%d]", _phase_name.c_str(), m_idx, flag);
    }
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis) {
        if (merge_model_p_cache_adv_item_map(q_ctx) != 0) {
            CWARNING_LOG("merge model_p_cache_adv_item_map failed");
        }
    }
    _predictor_time.end();
    CHECK_STAT(flag == 0, -1, 
        "%s recv failed!!", _phase_name.c_str());
    return 0;
}

//线程数据清理
void PredictorGst::clear() {
    CDEBUG_LOG("ready to clear phase [%s]", _phase_name.c_str());
    _predictor_time.clear();
    _need_special_tmo = false;
    _send_recv_interval_time.clear();
    if (FLAGS_close_executor_init_clear) {
        if (g_thrd_data || thread_data_ptr) {
            // 仅在clear操作, init禁止clear
            _schedule_ex.clear();
            _executor.clear();
        }
    } else {
        if ((!FLAGS_use_baidu_rpc) || g_thrd_data) {
            // 仅在clear操作, init禁止clear
            _schedule_ex.clear();
            _executor.clear();
        }
    }
    _contexts.clear();
    _parallel_count = 0;
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        _models[m_idx]->clear();
        _model_times[m_idx].make_request_time.clear();
        _model_times[m_idx].send_time.clear();
        _model_times[m_idx].recv_time.clear();
        _model_times[m_idx].recv_wait_time.clear();

        _model_times[m_idx].remote_sides.clear();
        _model_times[m_idx].talk_succ.clear();
    }
}

im::gst::GSTransport* PredictorGst::get_transport(const char* transport_name) {
    if (transport_name == NULL) {
        return NULL;
    }
    return _gst_mgr.get_transport(transport_name);
}

int PredictorGst::register_transport(const std::string& name) {
    return _gst_mgr.register_transport(name);
}

int PredictorGst::enable_transport(const char* name) {
    im::gst::GSTransport* gstransport = get_transport(name);
    if (gstransport == NULL) {
        return -1;
    }
    return gstransport->enable();
}

int PredictorGst::gst_initialize(const char* conf_path, const char* conf_name) {
    if (conf_path == NULL || conf_name == NULL) {
        CFATAL_LOG("PredictorGst initialize error, input is null");
        return -1;
    }
    // register all gstransport
    comcfg::Configure conf;
    if (conf.load(conf_path, conf_name) != 0) {
        CFATAL_LOG("failed to load transport conf[%s/%s]", conf_path, conf_name);
        return -1;
    }
    const char* gst_file = NULL;
    std::vector<std::string> gst_vec;
    try {
        gst_file = conf["GSTransportConf"]["GSTransportFile"].to_cstr();
        if (gst_file == NULL) {
            CFATAL_LOG("GSTransportFile is null");
            return -1;
        }
        
        uint32_t gst_id_size = conf["GSTransportConf"]["GSTransportID"].size();
        for (uint32_t i = 0; i < gst_id_size; i++) {
            const char* gst_name = conf["GSTransportConf"]["GSTransportID"][i].to_cstr();
            if (gst_name == NULL) {
                CFATAL_LOG("gst_name[%u] is null", i);
                return -1;
            }
            if (register_transport(gst_name) != 0) {
                CFATAL_LOG("register_transport %s error", gst_name);
                return -1;
            }
            gst_vec.push_back(gst_name);
        }
    } catch (...) {
        CFATAL_LOG("PredictorGst read conf exception");
        return -1;
    }
    
    if (_gst_mgr.initialize_manager(gst_file) < 0) {
        CFATAL_LOG("failed to initialize transport manager, conf[%s]", gst_file);
        return -1;
    }
    for (uint32_t i = 0; i < gst_vec.size(); i++) {
        if (enable_transport(gst_vec[i].c_str()) != 0) {
            CFATAL_LOG("enable_transport[%s] error", gst_vec[i].c_str());
            return -1;
        }
    }
    _gst_mgr.start_healthy_check();
    _gst_mgr.start_reload_thread();
    return 0;
}

int PredictorGst::proc_init(const char* conf_path, const char* conf_name) {
    if (gst_initialize(conf_path, conf_name) < 0) {
        CFATAL_LOG("failed to initialize gst conf[%s/%s]", conf_path, conf_name);
        return -1;
    }
    return 0;
}

int PredictorGst::proc_finalize() {
    _gst_mgr.finalize();
    return 0;
}

void PredictorGst::set_module_enum(const std::string& phase_name) {
    if(phase_name == UNIFIED_PREDICT_PHASE) {_module_enum = PREDICTOR_MODULE; return;}
    if(phase_name == USER_EMBEDDING_PHASE) {_module_enum = USER_EMBEDDING_MODULE; return;}
    if(phase_name == USQ_PHASE) {_module_enum = MODULE_SIZE; return;}
    if(phase_name == LABELMODEL_PHASE) {_module_enum = MODULE_SIZE; return;}
    _module_enum = MODULE_SIZE; 
    return;
}

//在并行执行所有观星node之前设置冲突和全局字段
int PredictorGst::prepare_data_before_predictor_node_sf(im::remix::QueryContext *q_ctx) {
    if (_models.size() == 0) {
        return -1;
    }
    for (size_t m_idx = 0; m_idx < _models.size(); ++m_idx) {
        auto model = _models[m_idx];
        TD(q_ctx).predictor_status[model->get_model_name()] = MODEL_REQUEST_INIT; // 冲突字段预先设置
    }
    return 0;
}

//构造并发送单个model，运行在一个sf的观星node中
int PredictorGst::send_one_model_by_name_in_sf(im::remix::QueryContext* q_ctx, const std::string& model_name, int m_idx) {
    if (!q_ctx) {
        return -1;
    }
    CDEBUG_LOG("[sf_log] begin send_one_model_in_sf cur_node_name:%s",
               model_name.c_str());
    // 获取merge后的配置
    _phases_conf = PD()->new_predictor_conf->get_new_predict_phases_by_key(_phase_name);
    CHECK_STAT_FATAL(_phases_conf != NULL, -1, 
            "[sf_log] phase[%s] not found!!", _phase_name.c_str());
    
    int flag = 0;
    int models_size = _models.size();
    int model_times_size = _model_times.size();

    //按照idx直接拿model obj
    if (m_idx >= models_size || m_idx >= model_times_size) {
        CFATAL_LOG("model idx out of bounds");
        return -1;
    }
    const PredictorModelBase *cur_model = _models[m_idx];
    //校验根据idx拿到的model_name和当前node的model_name不一致，则报FATAL
    if (cur_model->get_model_name() != model_name) {
        CFATAL_LOG("model idx dose not match modelname");
        return -1;
    }
    model_time& cur_model_time = _model_times[m_idx];
    cur_model->set_read_timeout(get_read_timeout(TD(q_ctx).elastic_manager)); // 这里如果开实验的话可能会有core风险，但sf图中没有迁移这部分逻辑（因为之前效果不好没有继续推，开关为enable_elastic_framework_on_predictor），所以没有风险
    if (g_switches_on(enable_stra_predictor_tmo) && FLAGS_besas_trochi_framework 
            && get_read_timeout(TD(q_ctx).elastic_manager) <= 0
            && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf) {
        CDEBUG_LOG("trochi and stra_predictor_tmo source");
        uint32_t limit_time = TD(q_ctx).trochi_index_conf->downstream_param().stra_predictor_tmo();
        if (limit_time != 0) {
            cur_model->set_read_timeout(limit_time);
            CDEBUG_LOG("phase [%s],model_idx[%zu], set_read_tmo[%u]", _phase_name.c_str(), m_idx, limit_time);
        }
    }
    cur_model_time.make_request_time.start();
    int ret = cur_model->make_request(q_ctx, _phases_conf);
    cur_model_time.make_request_time.end();
    flag += ret;
    if (cur_model->is_need_send()) {
        cur_model_time.send_time.start();
        ret = cur_model->send(q_ctx);
        cur_model_time.send_time.end();
        flag += ret;
    }
    //因为make_request中有分包请求逻辑，只有部分Q的发送请求逻辑放到了send函数中，所以要在外面recv
    cur_model_time.recv_time.start();
    flag += cur_model->recv(q_ctx, cur_model_time);
    cur_model_time.recv_time.end();
    CDEBUG_LOG("[sf_log] send model [%s] end, flag[%d]", model_name.c_str(), flag);
    return (flag == 0) ? 0 : -1;
}

//解析处理所有结果
int PredictorGst::handle_response_all_model_sf(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to handle response phase [%s]", _phase_name.c_str());
    int flag = 0;

    size_t model_size = _models.size();
    std::vector<model_priority_item> model_priority_items(model_size);
    for (int m_idx = model_size - 1; m_idx >= 0; --m_idx) {
        int index = model_size - m_idx - 1;
        model_priority_items[index].mod_idx = m_idx;
        model_priority_items[index].priority = _phases_conf->models(m_idx).recv_priority();
    }
    model_priority_sort(model_priority_items);
    for (size_t index = 0; index < model_size; ++index) {
        size_t m_idx = model_priority_items[index].mod_idx;
        // if (!_models[m_idx]->get_enabled()) {
        //     continue;
        // }
        _models[m_idx]->handle_response(q_ctx, _model_times[m_idx]);
    }
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis) {
        if (merge_model_p_cache_adv_item_map(q_ctx) != 0) {
            CWARNING_LOG("[sf_log] merge model_p_cache_adv_item_map failed");
        }
    }
    _predictor_time.end();
    CHECK_STAT(flag == 0, -1, 
        "%s recv failed!!", _phase_name.c_str());
    return flag;
}


}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
