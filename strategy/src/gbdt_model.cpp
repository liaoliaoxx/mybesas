/***************************************************************************
 * 
 * Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file gbdt_model.cpp
 * @author wanlunjun(com@baidu.com)
 * @date 2017/07/16 07:12:21
 * @brief 
 *  
 **/

#include "gbdt_model.h"

namespace feed {
namespace feedas {

int GbdtModel::init(
        const char* model_path, 
        uint32_t fea_num, 
        uint32_t pv_num) {
    if (model_path == NULL || strlen(model_path) == 0) {
        CFATAL_LOG("gbdt model path is valid");
        return -1;
    }

    // load model
    if (_model.load(model_path) != 0) {
        CFATAL_LOG("ERROR: Failed to load gbdt model. model_name=%s, file=%s",
                _model_name.c_str(),
                model_path);
        return -1;
    }
    
    // check model's fea_num 
    if ((int32_t) fea_num != (int32_t)(_model.model().info.fea_num)) {
        CFATAL_LOG("invaliad model fea_num:%d , expected fea_num:%d",
                _model.model().info.fea_num,
                fea_num);
        return -1;
    }
    
    if ((int64_t) pv_num <= (int64_t)(_model.model().max_pv_id)) {
        CFATAL_LOG("invaliad model pv_num:%d , max_pv_id pv_num:%d",
                pv_num,
                _model.model().max_pv_id);
        return -1;
    }
    
    _fea_num = fea_num;
    _pv_num = pv_num;
    _initialized = true;

    CNOTICE_LOG("load gbdt model success, model_name=%s, file=%s, fea_num=%u, pv_num=%u",
            _model_name.c_str(),
            model_path,
            _fea_num,
            _pv_num);
    return 0;       
}

int GbdtModel::initialize(
        const comcfg::ConfigUnit &model_conf,
        const char* model_file) {
    if (model_file == NULL || strlen(model_file) == 0) {
        CFATAL_LOG("gbdt model path is valid");
        return -1;
    }

    //record model path
    int ret = snprintf(_local_model_file, sizeof(_local_model_file), "%s", model_file);
    if (ret <= 0 || ret >= sizeof(_local_model_file)) {
        CFATAL_LOG("snprintf _local_model_file buffer error, ret=%d", ret);
        return -1;
    }

    _model_id = model_conf[CONF_KEY_MODEL_ID].to_uint32();
    if (model_conf[CONF_KEY_MODEL_PV_NUM].selfType() == comcfg::CONFIG_ERROR_TYPE) {
        CFATAL_LOG("gbdt_roiq_model conf [%s] read failed. model_id[%u]", 
                    CONF_KEY_MODEL_PV_NUM, _model_id);
        return -1;
    }
    _pv_num = model_conf[CONF_KEY_MODEL_PV_NUM].to_uint32();

    if (model_conf[CONF_KEY_MODEL_FEA_NAMES][CONF_KEY_MODEL_FEA_NAME].selfType() != comcfg::CONFIG_ARRAY_TYPE) {
        CFATAL_LOG("gbdt_roiq_model conf [%s][%s] is not array. model_id[%u]", 
                    CONF_KEY_MODEL_FEA_NAMES, CONF_KEY_MODEL_FEA_NAME, _model_id);
        return -1; 
    }
    for (uint32_t i = 0; i < model_conf[CONF_KEY_MODEL_FEA_NAMES][CONF_KEY_MODEL_FEA_NAME].size(); i++) {
        std::string tmp_fea_name = model_conf[CONF_KEY_MODEL_FEA_NAMES][CONF_KEY_MODEL_FEA_NAME][i].to_cstr();
        _fea_list.push_back(tmp_fea_name);
    }
    _fea_num = _fea_list.size();
    _reload_time = 0;
    _cur = 0;
    _initialized = false;

    CNOTICE_LOG("load gbdt model conf success, model_id=%u, model_file=%s, fea_num=%u, pv_num=%u",
            _model_id,
            _local_model_file,
            _fea_num,
            _pv_num);
    return 0;       
}

int GbdtModel::reload() {
    //not initialized or modelfile has updated
    if (need_reload()) {
        CDEBUG_LOG("start reload, [%d]", _initialized);
        int32_t ret = 0;
        int32_t reload_cur = 1 - _cur;
        //clear model
        _double_buffer_model[reload_cur].destroy(); 
        // load model
        if (_double_buffer_model[reload_cur].load(_local_model_file) != 0) {
            CFATAL_LOG("ERROR: Failed to load gbdt model. model_id=%d, file=%s, idx=%d",
                    _model_id,
                    _local_model_file, reload_cur);
            return -1;
        }
        // check model's fea_num 
        if ((int32_t) _fea_num != (int32_t)(_double_buffer_model[reload_cur].model().info.fea_num)) {
            CFATAL_LOG("invaliad model fea_num:%d , expected fea_num:%d",
                    _double_buffer_model[reload_cur].model().info.fea_num,
                    _fea_num);
            return -1;
        }
        
        if ((int64_t) _pv_num <= (int64_t)(_double_buffer_model[reload_cur].model().max_pv_id)) {
            CFATAL_LOG("invaliad model pv_num:%d , max_pv_id pv_num:%d",
                    _pv_num,
                    _double_buffer_model[reload_cur].model().max_pv_id);
            return -1;
        }
        _cur = reload_cur;  
        _model = _double_buffer_model[_cur];
        _initialized = true;
        _gbdt_model_file_time = _new_gbdt_model_file_time;
        CDEBUG_LOG("model[%u] reload success. reload_cur[%u]", _model_id, reload_cur);
    } else {
        CDEBUG_LOG("initialize true and modelfile not update.");
    }
    return 0;
}

int GbdtModel::fea_extract(
        float * fea_buf,
        float * pv_buf,
        uint32_t * fea_num,
        uint32_t * pv_num,
        std::map<std::string, float> fea_value_map) {
    /* 特征抽取 */
    if (fea_buf == NULL
            || pv_buf == NULL
            || fea_value_map.size() == 0) {
        CFATAL_LOG("gbdt model feature extract parameter error");
        return -1;
    }

    *fea_num = _fea_list.size();
    *pv_num = _pv_num;
    for (uint32_t i = 0; i < _fea_list.size(); i++) {
        std::string fea_name = _fea_list[i];
        if (fea_value_map.count(fea_name) <= 0) {
            fea_buf[i] = 0.0;
        } else {
            fea_buf[i] = fea_value_map[fea_name];
        }
        pv_buf[i] = 0.0;
        CDEBUG_LOG("gbdt model fea_name[%s] "
                              "fea_value[%f] "
                              "pv_value[%f]",
            fea_name.c_str(),
            fea_buf[i],
            pv_buf[i]);
    }

    return 0;
}

int GbdtModel::predict(
        const float* fea_buffer, 
        const float* pv_buffer, 
        uint32_t fea_num,
        uint32_t pv_num,
        double* q_value) {
    if (!_initialized) {
        CFATAL_LOG("gbdt model is not initialized!");
        return -1;
    }

    // check parameters 
    if (_model.model().feature_average == NULL
            || fea_buffer == NULL 
            || pv_buffer == NULL
            || fea_num != _fea_num
            || pv_num != _pv_num) {
        CFATAL_LOG("predict parameter error.");
        return -1;
    }
    
    float _fea_buffer[MAX_GBDT_FEA_NUM] = {0.0};

    if (_fea_buffer == NULL) {
        CFATAL_LOG("Fail to allocate memory.");
        return -1;
    }
    for (uint32_t fea_id = 0; fea_id < _fea_num; fea_id++) {
        if (isnan(fea_buffer[fea_id])) {
            _fea_buffer[fea_id] = _model.model().feature_average[fea_id];
        } else {
            _fea_buffer[fea_id] = fea_buffer[fea_id];
        }
        CDEBUG_LOG("_fea_buf[%u]=%f", fea_id, _fea_buffer[fea_id]);
    }

    float _pv_buffer[MAX_GBDT_PV_NUM] = {0.0};
    if (_pv_buffer == NULL) {
        CFATAL_LOG("Fail to allocate memory.");
        return -1;
    }
    for (uint32_t pv_id = 0; pv_id < _pv_num; pv_id++) {
        if (isnan(pv_buffer[pv_id])) {
            _pv_buffer[pv_id] = 0;
        } else {
            _pv_buffer[pv_id] = pv_buffer[pv_id];
        }
        CDEBUG_LOG("_pv_buf[%u]=%f", pv_id, _pv_buffer[pv_id]);
    }
    
    double pred_result = 1.0;
    if (_model.predict(_fea_buffer, _pv_buffer, pred_result) != 0) {
        CFATAL_LOG("gbdt predict failed.");
        return -1;
    }
    
    // q_value regularization
    // q should be in [0.0,1.0]
    // *q_value = (double)(max(min(pred_result, max_qvalue), min_qvlaue));
    *q_value = pred_result;
    CDEBUG_LOG("gbdt model predict q[%f]", *q_value); 
    return 0;
}

int GbdtModel::finalize() {
    _double_buffer_model[0].destroy();
    _double_buffer_model[1].destroy();
    _model.destroy();
    _fea_num = 0;
    _pv_num = 0;
    _model_name = "";
    _initialized = false;
    _reload_time = 0;
    _cur = 0;
    _gbdt_model_file_time = 0;
    _new_gbdt_model_file_time = 0;
    _local_model_file[0] = '\0';
    _fea_list.clear();
    _model_id = 0;
    return 0;
}

} // namespace feed
} // namespace feedas

