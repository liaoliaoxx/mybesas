/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predictor_gst.h
 * @author wangmingxuan02(com@baidu.com)
 * @date 2018/11/30 15:50:51
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_GST_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_GST_H

#include <string>
#include <vector>
#include "remix_pub.h"

namespace feed {
namespace feedas {

class PredictorModelBase;
class NewPredictPhase;
class NewSeparateModelConf;

struct model_time {
    im::remix::timer_t make_request_time;
    im::remix::timer_t send_time;
    im::remix::timer_t recv_time;
    im::remix::timer_t recv_wait_time;

    std::vector<std::string> remote_sides;
    std::vector<bool> talk_succ;
    int hit_cache_adv_num {0};
    int total_adv_num {0};
};

struct model_priority_item {
    int priority;
    uint32_t mod_idx;
};

struct PredictorContext {
    im::remix::QueryContext* q_ctx;
    const NewPredictPhase* phases_conf;
    PredictorModelBase* model;
    model_time* time;
};


class PredictorGst {

public:

    PredictorGst() {}
    ~PredictorGst() {}

    //进程初始化
    int init(bsl::mempool* mempool, const std::string& phase_name);

    int finalize();

    //发送异步请求
    int send(im::remix::QueryContext* q_ctx, bool adjust_q_order = false);

    //按照q优先级发送请求
    int send_by_priority(im::remix::QueryContext* q_ctx);

    //按照q优先级接收请求
    int recv_by_priority(im::remix::QueryContext* q_ctx);

    //接收异步结果
    int recv(im::remix::QueryContext* q_ctx, bool adjust_q_order = false);

    //线程清理
    void clear();

    im::remix::timer_t get_time() {
        return _predictor_time;
    }
    void start_predictor_time() {
        _predictor_time.start();
    }
    void end_predictor_time() {
        _predictor_time.end();
    }

    uint32_t get_read_timeout(ElasticManager& elastic_mgr) {
        if(_module_enum < 0 || _module_enum >= MODULE_SIZE) {
            return 0;   
        }
        if (_need_special_tmo) {
            return elastic_mgr.calc_limit_time(_module_enum);
        }
        return elastic_mgr.get_limit_time(_module_enum);    
    }

    uint32_t get_parallel_count() const {
        return _parallel_count;
    }

    int merge_model_p_cache_adv_item_map(im::remix::QueryContext* q_ctx);

    int send_one_model_by_name_in_sf(im::remix::QueryContext* q_ctx, const std::string& model_name, int m_idx);

    int prepare_data_before_predictor_node_sf(im::remix::QueryContext *q_ctx);

    int handle_response_all_model_sf(im::remix::QueryContext* q_ctx);
    
private:
    //构造所有model的请求
    void set_module_enum(const std::string& phase_name);
        
    int make_request_all(im::remix::QueryContext* q_ctx);

    //发送所有model的请求
    int send_all(im::remix::QueryContext* q_ctx = NULL);
                
    // 查找NewPredictPhase配置      
    const NewPredictPhase* find_predict_phase(const std::string& phase_name);

    std::string _phase_name;
    const NewPredictPhase* _phases_conf;
    std::vector<PredictorModelBase*> _models;
    std::vector<const NewSeparateModelConf*> _models_conf;
    im::remix::timer_t _predictor_time;
    im::remix::timer_t _send_recv_interval_time;
    std::vector< model_time > _model_times;
    ELASTIC_CONTROL_MODULE _module_enum;
    im::bftl::ConcurrentExecutor _executor;
    im::bftl::ConcurrentExecutor _schedule_ex;
    std::vector<PredictorContext> _contexts;
    uint32_t _parallel_count;

    bool _need_special_tmo;
private:
    static im::gst::GSTransportManager _gst_mgr;

    static im::gst::GSTransport* get_transport(const char* transport_name);

    static int register_transport(const std::string& name);

    static int enable_transport(const char* name);

    static int gst_initialize(const char* conf_path, const char* conf_name);
    
    static void process_predictor_in_thread(PredictorContext* ctx);
    static void process_executor_in_thread(im::bftl::ConcurrentExecutor* ex, std::vector<PredictorContext>* ctxs);

public:

    bsl::string get_model_times();

    static int proc_init(const char* conf_path, const char* conf_name);

    static int proc_finalize();

};

}
}

#endif  //BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_PREDICTOR_GST_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
