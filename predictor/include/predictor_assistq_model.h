/***************************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
/**
 * @file include/predictor_model.h
 * @author keshuai(com@baidu.com)
 * @date 2021/5/20
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_ASSISTQ_MODEL_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_ASSISTQ_MODEL_H

#include <string>
#include <vector>
#include "remix_pub.h"
#include "predict_schema_extractor.h"
#include "GSTransport.h"
#include "GSTransportManager.h"
#include "GSTransportUtil.h"
#include "GSTRpcChannel.h"
#include "GSTRpcController.h"
#include "hulu/pbrpc/pbrpc.h"
#include "bsl/pool.h"
#include "hulu/pbrpc/common.h"
#include "predict_schema_defines.h"
#include "predictor_model.h"
#include "feedas_adv_data.h"

namespace feed {
namespace feedas {

class adv_list_t;
class NewPredictPhase;
class PredictorAssistqModel;

class PredictorAssistqHandler {
public:
    PredictorAssistqHandler() : _valid(false), _partition(0), _advlist("assistq_advlist"), _controller(NULL) {}
    ~PredictorAssistqHandler() { 
        if (_request_data) {
            delete _request_data;
        }
        if (_response_data) {
            delete _response_data;
        }
    }

    void clear();

    friend class PredictorAssistqModel;

private:
    bool _valid;
    int32_t _partition;
    im::rpc::GSTRpcController* _controller;
    adv_list_t _advlist;
    feed::predictor::api::RequestInnerData* _request_data;
    feed::predictor::api::ResponseData* _response_data;
};

class PredictorAssistqModel: public PredictorModel {
public:
    PredictorAssistqModel() : _assistq_advlist("assistq_advlist") {}
    ~PredictorAssistqModel() {}

    //初始化model相关的配置
    int init(im::gst::GSTransport* gst, bsl::mempool* mempool,
            const NewSeparateModelConf* model_conf);

    //finalize
    int finalize();

    void set_model_type(model_type_t model_type) {
        _model_type = model_type;
    }

    //发送model的请求
    int send(im::remix::QueryContext* q_ctx = NULL);

    //接收model的返回结果
    int recv(im::remix::QueryContext* q_ctx, model_time& mt);
    //handle model的返回结果
    int handle_response(im::remix::QueryContext* q_ctx, model_time& mt);

    //构造请求
    int make_request(im::remix::QueryContext* q_ctx, const NewPredictPhase* phases_conf = NULL);
    // 获取子key值
    std::string get_subkey_value(const advt_data_t* adv, int assistq_idx);
    
    //清理线程数据
    void clear();
    bool is_need_send();
    bool query_condition(im::remix::QueryContext* q_ctx) {
        return (nullptr != _query_condition) && _query_condition(q_ctx);
    }

    int split_adv_list(im::remix::QueryContext* q_ctx, adv_list_t* adv_list);
    int parse_response_data_from_cache(im::remix::QueryContext* q_ctx = NULL);

protected:

    int make_pair_schema_value(im::remix::QueryContext* q_ctx);
    int make_pair_schema_value_single(im::remix::QueryContext* q_ctx, PredictorAssistqHandler* handler);

    int make_pair_schema_value_single(im::remix::QueryContext* q_ctx,
            adv_list_t* advlist, PredictorAssistqHandler* handler);
    void parse_adv_response(im::remix::QueryContext* q_ctx,
    const feed::predictor::api::ResQuality& quality, advt_data_t* adv, int idx, bool is_cached_adv = false);

    uint32_t _assistq_type;
    uint32_t _antiq_type;
    uint32_t _vvq_type;
    uint32_t _partition_count;    
    uint32_t _model_stage;
    
    std::vector<std::unique_ptr<PredictorAssistqHandler> > _assistq_handlers;
    request_condition_handler _query_condition;
    ad_condition_handler _ad_condition;
    
    // 要请求助攻q的广告请插入到这个队列当中，基类的_adv_list不持有广告队列本身
    adv_list_t _assistq_advlist;
};

} // namespace feedas
} // namespace feed

#endif  // BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_ASSISTQ_MODEL_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
