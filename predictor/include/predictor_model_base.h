/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predictor_model_base.h
 * @author wangmingxuan02(com@baidu.com)
 * @date 2018/11/30 15:50:51
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_BASE_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_BASE_H

#include <string>
#include <vector>
#include "remix_pub.h"
#include "predict_schema_extractor.h"
#include "predictor_gst.h"
#include "GSTransport.h"
#include "GSTransportManager.h"
#include "GSTransportUtil.h"
#include "GSTRpcChannel.h"
#include "GSTRpcController.h"
#include "hulu/pbrpc/pbrpc.h"
#include "bsl/pool.h"
#include "hulu/pbrpc/common.h"
#include "predict_schema_defines.h"
#include "predictor_model_base.h"

namespace feed {
namespace feedas {

enum model_type_t {
    DEFAULT_MODEL = 0,
    USERQ_MODEL = 1,
    USQ_MODEL = 2,
    POSITIONQ_MODEL = 3,
    POSITIONQ_UE_MODEL = 4,
    POSITIONQ_ESHOW_MODEL = 5,
    EXAMQ_MODEL = 6,

    MODEL_TYPE_COUNT,
};

class PredictorModelBase {

public:

    //初始化model相关的配置
    virtual int init(im::gst::GSTransport* gst, bsl::mempool* mempool, 
            const NewSeparateModelConf* model_conf) = 0;

    //finalize
    virtual int finalize() = 0;
    
    //finalize
    virtual void set_model_type(model_type_t model_type) = 0;
    
    //发送model的请求
    virtual int send(im::remix::QueryContext* q_ctx = NULL) = 0;
    
    //接收model的返回结果
    virtual int recv(im::remix::QueryContext* q_ctx, model_time& mt) = 0;
    //handle model的返回结果
    virtual int handle_response(im::remix::QueryContext* q_ctx, model_time& mt) = 0;

    //构造请求
    virtual int make_request(im::remix::QueryContext* q_ctx, const NewPredictPhase* phases_conf = NULL) = 0;

    //清理线程数据
    virtual void clear() = 0;
    virtual bool is_need_send() = 0;

    virtual void set_read_timeout(uint32_t read_timeout) = 0;

    virtual const string& get_module_name() const = 0;
    virtual const string& get_model_name() const = 0;
    virtual bool query_condition(im::remix::QueryContext* q_ctx) = 0;
    virtual void set_phase_name(std::string& phase_name) = 0;

    // for predictor cache
    virtual int split_adv_list(im::remix::QueryContext* q_ctx, adv_list_t* adv_list) = 0;
    virtual int parse_response_data_from_cache(im::remix::QueryContext* q_ctx = NULL) = 0;
    virtual PCacheWriteMap* get_p_cache_map() = 0;
    virtual bool is_qdiff_mode() = 0;
    virtual bool is_use_predictor_cache() = 0;

    bool get_enabled() {
        return _enabled;
    }
    void set_enabled(bool enabled) {
        _enabled = enabled;
    }

    int _total_adv_num {0};
    int _send_adv_num {0};
    int _succ_adv_num {0};
    bool _enabled {false};
};

}
}

#endif  //BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_BASE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
