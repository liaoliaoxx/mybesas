/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predictor_model.h
 * @author wangmingxuan02(com@baidu.com)
 * @date 2018/11/30 15:50:51
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_H

#include <string>
#include <vector>
#include <functional>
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
#include "feeduserq_if.pb.h"
#include "predict_schema_defines.h"
#include "predictor_model_base.h"

namespace feed {
namespace predictor {
namespace api {
class ResQuality;
}
}
}

namespace feed {
namespace feedas {

class NewPredictorModelConf;
class NewPredictPhase;
class NewSeparateModelConf;
class NewSchemaSet;
class adv_list_t;
class advt_data_t;

class PredictorModel:public PredictorModelBase {

public:
    
    PredictorModel() {}
    ~PredictorModel() {}

    //初始化model相关的配置
    int init(im::gst::GSTransport* gst, bsl::mempool* mempool, const NewSeparateModelConf* model_conf);

    void set_model_type(model_type_t model_type) {
        _model_type = model_type;
    }
    
    int finalize();
    
    //发送model的请求
    int send(im::remix::QueryContext* q_ctx = NULL);
    
    //分包发送请求
    int split_package_send(im::remix::QueryContext* q_ctx = NULL);
    
    //接收model的返回结果
    int recv(im::remix::QueryContext* q_ctx, model_time& mt);
    //handle model的返回结果
    int handle_response(im::remix::QueryContext* q_ctx, model_time& mt);

    //构造请求
    int make_request(im::remix::QueryContext* q_ctx, const NewPredictPhase* phases_conf = NULL);

    //清理线程数据
    void clear();
    bool is_need_send() { return _is_need_send;};
    bool query_condition(im::remix::QueryContext* q_ctx) { return (nullptr != _condition) && _condition(q_ctx); }

    int set_remain_time(im::rpc::GSTRpcChannel* channel, feed::predictor::api::RequestInnerData* req_data = nullptr);

    void set_read_timeout(uint32_t read_time_out) {
       _read_time_out = read_time_out; 
    }

    const std::string& get_module_name() const {
        return _module_name;
    }
    const std::string& get_model_name() const {
        return _model_name;
    }

    void set_phase_name(std::string& phase_name) {
        _phase_name = phase_name;
    }
    int split_adv_list(im::remix::QueryContext* q_ctx, adv_list_t* adv_list);
    int parse_response_data_from_cache(im::remix::QueryContext* q_ctx = NULL);
    bool find_adv_in_pcache_read_map(im::remix::QueryContext* q_ctx, uint64_t com_idea_id);
    int skip_inheritor_advs(im::remix::QueryContext* q_ctx);

    PCacheWriteMap* get_p_cache_map() {
        return &_p_cache_map;
    }
    bool is_qdiff_mode() {
        return _qdiff_mode;
    }
    bool is_use_predictor_cache() {
        return _use_predictor_cache;
    }

protected:

    struct extractor_carrier {
        extractor_carrier() : extractor(NULL), schema_name("") , extractor_idx(-1) {
        }
        pair_schema_extractor extractor;
        const char* schema_name;
        int extractor_idx;
    };

    //填充query_schema
    int make_query_schema(im::remix::QueryContext* q_ctx);

    //填充modellist
    int set_modellist(im::remix::QueryContext* q_ctx);
        
    //填充extra_pair_schemas
    int make_extra_pair_schema(im::remix::QueryContext* q_ctx);
    
    // make_auto_query_schema
    int make_auto_query_schema(im::remix::QueryContext* q_ctx);

    //填充pair_schema
    int make_pair_schema();
    
    //复制填充各个分包的共用字段
    int copy_pb();

    //填充pair_schema_key
    int make_one_package_pair_schema_key(im::remix::QueryContext* q_ctx);

    int parse_mri_trace_data(const feed::predictor::api::ResponseData*, im::remix::QueryContext* q_ctx);
    int parse_response_data(im::remix::QueryContext* q_ctx);
    int parse_response_userq_data(im::remix::QueryContext* q_ctx);
    void parse_adv_response(im::remix::QueryContext* q_ctx, 
            const feed::predictor::api::ResQuality& quality, advt_data_t* adv,
            bool is_cached_adv = false);
    void fill_userq_res(std::string qname, im::remix::QueryContext* q_ctx,
            feeduserq_if::FeedUserqRes& userq_res); 
    int ovlexp_route(im::remix::QueryContext* q_ctx);
    int set_ovlexp(im::remix::QueryContext* q_ctx);
    void print_kpi();
    int make_one_package_style_schema_key(im::remix::QueryContext* q_ctx);
    int parse_response_positionq_data_on_style_level(im::remix::QueryContext* q_ctx);
    int usq_parse_response_new(im::remix::QueryContext* q_ctx);
    int parse_response_positionq_ue_data_on_style_level(im::remix::QueryContext* q_ctx);
    int parse_response_positionq_eshow_data_on_style_level(im::remix::QueryContext* q_ctx);
    int parse_response_examq(im::remix::QueryContext* q_ctx);
    std::string _phase_name;
    std::string _model_name;
    std::string _module_name;
    model_type_t _model_type;
    bool _is_need_send;
    feed::predictor::api::RequestInnerData* _request_data = nullptr;
    feed::predictor::api::ResponseData* _response_data = nullptr;
    std::vector<feed::predictor::api::RequestInnerData*> _request_datas;
    std::vector<feed::predictor::api::ResponseData*> _response_datas;
    std::vector<extractor_carrier> _pair_extractors;
    std::vector<extractor_carrier> _style_extractors;
    pair_reserved_extractor _pair_reserved_extractor;
    request_condition_handler _condition;
    adv_response_handler _adv_response_handler;
    const NewSeparateModelConf* _model_conf;
    std::string _gst_name;
    size_t _package_num;
    size_t _package_size;
    adv_list_t* _adv_list;
    std::vector<uint32_t> _ecom_adv_list;
    std::vector<im::rpc::GSTRpcController*> _controllers;
    im::rpc::GSTRpcChannel* _channel;
    int _status;

    uint64_t _succ_num;
    uint64_t _req_num;
    uint64_t _interval;
    timeval update_time;
    std::vector<std::string> _q_names;

    uint32_t _read_time_out;

    // predictor cache
    bool _use_predictor_cache {false};
    bool _qdiff_mode {false};
    adv_list_t _cached_adv_list {""};
    adv_list_t _need_send_predictor_adv_list {""};
    PCacheWriteMap _p_cache_map;
    int _hit_cache_adv_num {0};

    adv_list_t _adv_list_without_inheritors {""};
};

}
}

#endif  //BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_MODEL_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
