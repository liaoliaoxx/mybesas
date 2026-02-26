#ifndef BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_ELASTIC_MANAGER_H
#define BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_ELASTIC_MANAGER_H 

#include <stdio.h>
#include <stdint.h>

#include "bsl/string.h"
#include "GSTRpcController.h"

#include "bes_framework_conf.yacl.h"

namespace feed {
namespace feedas {

enum ELASTIC_CONTROL_MODULE {
    RTASERVER_MODULE,
    UAS_MODULE,
    INTENTSERVICE_MODULE,
    USER_EMBEDDING_MODULE,
    LITE_INTENTSERVICE_MODULE,
    LITE_GOLDENGATE_MODULE,
    FEEDPROXY_MODULE,
    FEEDPAT_MODULE,

    ADPLUS_MODULE,
    BESBS_MODULE,
    FEEDPROXY_STRATEGY,
    ADV_SERVER_MODULE,
    PREDICTOR_MODULE,

    MODULE_SIZE
};

enum ELASTIC_CONTROL_PREDICTOR_SWITCH {
    USE_DNN_MODEL = 0,
    USE_LR_MODEL = 1,
    NOT_REQUEST = 2,
    PART_REQUEST = 3
};

enum ELASTIC_CONTROL_PREDICTOR {
    BESANNQ_MODULE,
    SCVRANNQ_MODULE,
    BSUSERQ_MODULE,
    CVRQ_MODULE,
    CTRQ_MODULE,
    WCONVQ_MODULE,
    DEEPROIQ_MODULE,
    PAYQ_MODULE,
    RAWDEEPROIQ_MODULE,
    ASSISTQ_MODULE
};

struct elastic_timer {
    int64_t start_time_us;
    uint32_t limit_time;
    uint32_t latency;

    void clear() {
        start_time_us = 0;
        limit_time = 0;
        latency = 0;
    }
};

class ElasticManager {
public:
    ElasticManager() {
        clear();
    }

    ~ElasticManager() {}

    uint32_t elastic_id() const;
    uint64_t elastic_ignore_downstream() const;
    uint32_t feedas_timeout() const;
    int64_t feedas_start_time() const;
    const uint32_t predictor_package_num() const;
    const uint32_t adv_per_pack() const;

    void set_elastic_id(uint32_t elastic_id);
    void set_elastic_ignore_downstream(uint64_t elastic_ignore_downstream);
    void set_feedas_timeout(uint32_t feedas_timeout);
    void set_adv_per_pack(uint32_t num);
    void set_flow_degraded_desc(const EpvqFlowDegradedConf* desc);
    const EpvqFlowDegradedConf* flow_degraded_desc();

    void start();
    void clear();

    uint32_t get_limit_time(ELASTIC_CONTROL_MODULE module_id);
    uint32_t calc_limit_time(ELASTIC_CONTROL_MODULE module_id);
    void set_limit_time(ELASTIC_CONTROL_MODULE module_id, uint32_t limit);

    bool skip_module(uint32_t bit);
    void record_latency(ELASTIC_CONTROL_MODULE module_id);
    void set_latency(ELASTIC_CONTROL_MODULE module_id, uint32_t latency);
    void set_latency(ELASTIC_CONTROL_MODULE module_id, im::rpc::GSTRpcController* rpc_controller);
    void set_latency(ELASTIC_CONTROL_MODULE module_id, std::vector<im::rpc::GSTRpcController*> rpc_controllers);

    void get_asp_log(ELASTIC_CONTROL_MODULE module_id, bsl::string* log_str);
    void record_notice_log(bsl::string* notice_log);

    uint32_t get_predictor_switch(ELASTIC_CONTROL_PREDICTOR predictor_id);

    void set_cache_flow_ignore_downstream(uint32_t cache_type, uint32_t cache_product);
    uint32_t get_intent_level();

private:
    uint32_t get_module_deadline(ELASTIC_CONTROL_MODULE module_id);
    void flow_degrade();

    uint32_t _elastic_id;                        // 上游下发弹性框架配置id
    uint64_t _elastic_ignore_downstream;         // 上游下发弹性框架跳过模块标记位
    uint32_t _feedas_timeout;                    // 上游对feedas的超时限制

    int64_t _feedas_start_time_us;               // feedas 开始处理pv的时间

    elastic_timer _timers[MODULE_SIZE];
    feed::feedas::ModuleConfDesc _module_config;
    // 根据epvq降级的配置，在start时通过tu src epvq查询而得的配置指针
    const EpvqFlowDegradedConf* _flow_degraded_desc;
    uint32_t _adv_per_pack;
};

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_ELASTIC_MANAGER_H
