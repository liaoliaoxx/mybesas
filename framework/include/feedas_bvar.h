#ifndef  APP_ECOM_FEED_FEEDAS_BVAR_H
#define  APP_ECOM_FEED_FEEDAS_BVAR_H

#include <boost/preprocessor/repetition/repeat.hpp>
#include "bvar/bvar.h"
#include "cmatch_bvar.h"
#include "window_based_metric_manager.h"

namespace bvar {
    DECLARE_bool(bvar_dump);
    DECLARE_string(bvar_dump_file);
}
namespace feed {
namespace feedas {

    extern bvar::LatencyRecorder g_nl_p0_res;
    extern bvar::LatencyRecorder g_nl_p1_res;
    extern bvar::LatencyRecorder g_nl_p2_res;
    extern bvar::LatencyRecorder g_nl_p3_res;

    extern bvar::LatencyRecorder g_nl_total_res;

    extern bvar::LatencyRecorder g_nl_valid_pv;

    extern bvar::LatencyRecorder g_nl_invalid_pv;
    
    extern bvar::LatencyRecorder g_nl_no_ad_pv;

class AsBVar {
public:
    // 声明用到的latency
    // bdrp
    // 耗时
    DEFINE_LATENCY_RECORDER(pa_pre_process, bdrp);
    // 请求统计
    DEFINE_WINDOW_ADDER_RECORDER(pa_pre_process, bdrp_fail_times, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_pre_process, bdrp_fail_times_of_1000, 60);
    DEFINE_WINDOW_ADDER_RECORDER(pa_pre_process, bdrp_timeout_times, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_pre_process, bdrp_timeout_times_of_1000, 60);
    DEFINE_WINDOW_ADDER_RECORDER(pa_pre_process, bdrp_cancel_times, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_pre_process, bdrp_cancel_times_of_1000, 60);

    // jd-updater
    // fifo size
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, device_fifo_size, 60);
    // fifo溢出率
    DEFINE_WINDOW_ADDER_RECORDER_NO_CMATCH(pa_pre_process, device_fifo_full_times, 60);
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, device_fifo_full_times_of_1000, 60);
    // 单次更新设备数量
    DEFINE_WINDOW_ADDER_RECORDER_NO_CMATCH(pa_pre_process, device_updated_count, 60);
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, device_updated_count_of_1000, 60);
    // jd-proxy
    DEFINE_WINDOW_ADDER_RECORDER_NO_CMATCH(pa_pre_process, jd_proxy_fail_times, 60);
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, jd_proxy_fail_times_of_1000, 60);
    DEFINE_WINDOW_ADDER_RECORDER_NO_CMATCH(pa_pre_process, jd_proxy_timeout_times, 60);
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, jd_proxy_timeout_times_of_1000, 60);

    // pdsq status
    DEFINE_WINDOW_AVG_RECORDER_NO_CMATCH(pa_pre_process, pdsuserq_fail_times_of_1000, 60);

    // pastore adrest
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_product_creative_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_campaign_creative_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_ecomstore_product_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_ecomstore_campaign_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_ecomstore_campaign_direct_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_ecomstore_campaign_redirect_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, product_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_adv_count, 60); 
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_count, 60); 

    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, product_xbox_miss_avg_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, product_xbox_error_avg_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_xbox_miss_avg_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_xbox_error_avg_count, 60);

    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_filtered_adv_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_filtered_product_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_filtered_adv_count, 60);

    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_gps_info_inrange_percent, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_gps_info_valid_percent, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_mt_comp_count, 60);

#define DEFINE_ADV_MATCH_TYPE_RECORDER(z, n, name) \
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, name##_##n, 60);

    // 批量定义分match_type广告数bvar
    // 21 == PA_ADV_MATCH_TYPE_NUM, 若更新需修改此处 
    BOOST_PP_REPEAT(21, DEFINE_ADV_MATCH_TYPE_RECORDER, pa_adv_match_type_final_count)
    BOOST_PP_REPEAT(21, DEFINE_ADV_MATCH_TYPE_RECORDER, store_adv_match_type_final_count)

#undef DEFINE_ADV_MATCH_TYPE_RECORDER

    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_adv_final_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_adv_final_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, pa_adv_shown_count, 60);
    DEFINE_WINDOW_AVG_RECORDER(pa_adrest_process, store_adv_shown_count, 60);

    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_ctrq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_cvrq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_cvrq_3, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_cvrq_4, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_cvrq_71, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_deepcvrq_26, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_deepcvrq_28, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_deepcvrq_o, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_cvrq_o, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_deeproiq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_bsroiq_as_asroiq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_bsdeeproiq_as_asdeeproiq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_winq, 60, true);
    DEFINE_WINDOW_AVG_RECORDER(response_process, show_adv_mock_cvrq, 60, true);

public:
    static AsBVar* instance() {
        return &_s_instance;
    }

private:
    static AsBVar _s_instance;
};


/* Register a mbvar into wbm for monitor.
    Attention:
      FeedEmetric MUST allocated in heap and NOT allowed to destroy in case of coredump during exit
    Usage:
      auto my_emetric = new FeedEmetric<bvar::Adder<uint64_t>>("adder1", {"method", "status", "idc"});
      ......
      my_emetric->get_stats({"gst", "0", "nj"}) << 1;
 */
template<typename T>
class FeedEmetric {
public:
    FeedEmetric(const std::string& name, const std::list<std::string>& il) : _metric(il) {
        if (0 != _metric.expose(name)) {
            CFATAL_LOG("FeedEmetric register_metric[%s] fail.", name.c_str());
            return;
        }
        baidu::wbm::WBMManager::instance()->register_metric(&_metric, "wbm:" + name, baidu::wbm::DiffMethod::DIFF);
    }
    T* get_stats(const std::list<std::string>& il) {
        return _metric.get_stats(il);
    }
private:
    FeedEmetric(const FeedEmetric&) = delete;
    FeedEmetric& operator=(const FeedEmetric&) = delete;
    bvar::MultiDimension<T> _metric;
};

#define LATENCY_BVAR(name, ...) \
    (AsBVar::instance()->name##_latency_recorder(__VA_ARGS__))

#define WINDOW_ADDER_BVAR(name, ...) \
    (AsBVar::instance()->name##_adder_recorder(__VA_ARGS__))

#define WINDOW_AVG_BVAR(name, ...) \
    (AsBVar::instance()->name##_avg_recorder(__VA_ARGS__))

}
}

#endif
