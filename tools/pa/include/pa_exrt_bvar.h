#pragma once

#include "feedas_bvar.h"
#include "pa_constants.h"

/**
 * BDRP ExRT的业务数据BVar
 * 新增这个主要是为了便于新增广告主时便于配置
 * 能够通过客户ID获取对应bvar，而非每次都要用一大堆switch case
**/

namespace feed {
namespace feedas {

#define DECLARE_EXRT_WINDOW_AVG_RECORDER(window_name)                       \
    pa::dsp::utility::IntWindowRecorderMap _##window_name##_avg_recorder;   \
    pa::dsp::utility::IntWindowRecorderMap::CMatchBvarWrapper               \
        window_name##_avg_recorder(pa::dsp::utility::FeedCMatch cmatch      \
                = pa::dsp::utility::CMATCH_ID_UNKNOWN) {                    \
        return _##window_name##_avg_recorder.get(cmatch);                   \
    }

class ExrtBVar {
public:
    ExrtBVar(const char *cust_name);
public:
    // 数据统计
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_no_data_of_100);
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_data_updated_of_100);
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_data_expired_of_100);
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_data_invalid_of_100);
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_data_dt);
    DECLARE_EXRT_WINDOW_AVG_RECORDER(bdrp_fea_list_size);
public:
    static ExrtBVar* instance(uint32_t custid) {
        if (custid >= EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
            custid = 0;
        }
        return _s_instance[custid];
    }

private:
    static ExrtBVar *_s_instance[EXRT_CUST_NUM + MAX_RTA_CUST_NUM];
    static ExrtBVar _s_jd_instance;
    static ExrtBVar _s_ali1688_instance;
    static ExrtBVar _s_jdm_instance;
    static ExrtBVar _s_rta_instance_1;
    static ExrtBVar _s_rta_instance_2;
    static ExrtBVar _s_rta_instance_3;
    static ExrtBVar _s_rta_instance_4;
    static ExrtBVar _s_rta_instance_5;
    static ExrtBVar _s_rta_instance_6;
    static ExrtBVar _s_rta_instance_7;
    static ExrtBVar _s_rta_instance_8;
    static ExrtBVar _s_rta_instance_9;

private:
    const char *get_window_name(const char *cust_name, const char *window_name);
    char _window_name_buf[MAX_WINDOW_NAME_LEN];
};

#define WINDOW_EXRT_AVG_BVAR(cust_id, name, ...) \
    (ExrtBVar::instance(cust_id)->name##_avg_recorder(__VA_ARGS__))

using pa::dsp::utility::FeedCMatch;
using pa::dsp::utility::FeedSourceId;

} // namespace feedas
} // namespace feed
