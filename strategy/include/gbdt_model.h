/***************************************************************************
 * 
 * Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file gbdt_model.h
 * @author wanlunjun(com@baidu.com)
 * @date 2017/07/16 06:34:22
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_GBDT_MODEL_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_GBDT_MODEL_H

#include <math.h>
#include "im_common.h"
#include "bsl/string.h"
#include "cvm_gbm_model.h"
#include "feedas_defines.h"

namespace feed {
namespace feedas {

static const int MAX_GBDT_FEA_NUM = 1024;
static const int MAX_GBDT_PV_NUM = 1024;

static const char* CONF_KEY_MODEL_ID = "model_id";
static const char* CONF_KEY_MODEL_PV_NUM = "model_pv_num";
static const char* CONF_KEY_MODEL_FEA_NAMES = "model_fea_names";
static const char* CONF_KEY_MODEL_FEA_NAME = "fea_name";


class GbdtModel {
public :
    explicit GbdtModel(const bsl::string& model_name) :
        _model_name(model_name),
        _fea_num(0),
        _pv_num(0),
        _initialized(false) {
    }
    
    ~GbdtModel() {
        finalize();
    }

    int init(const char* model_path, uint32_t fea_num, uint32_t pv_num);

    int initialize(
            const comcfg::ConfigUnit &model_conf,
            const char* model_file);

    int reload();

    int fea_extract(
            float * fea_buf,
            float * pv_buf,
            uint32_t * fea_num,
            uint32_t * pv_num,
            std::map<std::string, float> fea_value_map);
    
    int predict(const float* fea_buffer, 
            const float* pv_buffer, 
            uint32_t fea_num, 
            uint32_t pv_num, 
            double* q_value);

    bool need_reload() {
        if (!_initialized) {
            CDEBUG_LOG("not initialized, need reload");
            return true;
        }

        int fd = ::open(_local_model_file, O_RDONLY);
        if (fd < 0) {
            CFATAL_LOG("get file[%s] state failed.", _local_model_file);
            return false;
        }
    
        struct stat file_stat;
        if (fstat(fd, &file_stat) < 0) {
            CFATAL_LOG("get file[%s] state failed.", _local_model_file);
            return false;
        }

        _new_gbdt_model_file_time = file_stat.st_mtime;
        ::close(fd);
        CDEBUG_LOG("gbdt_model reload _gbdt_model_file_time[%ld] _new_gbdt_model_file_time[%ld]", 
                    _gbdt_model_file_time, _new_gbdt_model_file_time);
        return _new_gbdt_model_file_time != _gbdt_model_file_time;
    }

private :
    int finalize();

    model::cvm_gbdt_predict::gbm::CvmGbmModel _model;
    model::cvm_gbdt_predict::gbm::CvmGbmModel _double_buffer_model[2];
    time_t _reload_time;
    int32_t _cur;
    bool _initialized;
    time_t _gbdt_model_file_time;
    time_t _new_gbdt_model_file_time;
    char _local_model_file[MAX_MODEL_PATH_LEN];
    bsl::string _model_name;
    uint32_t _model_id;
    uint32_t _fea_num;
    uint32_t _pv_num;
    std::vector<std::string> _fea_list;

};

} //namespace feedas
} //namespace feed

#endif  // APP_ECOM_FEED_FEEDAS_INCLUDE_GBDT_MODEL_H
