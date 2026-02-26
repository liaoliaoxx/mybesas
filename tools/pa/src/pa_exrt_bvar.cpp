#include "pa_exrt_bvar.h"
#include <stdio.h>

namespace feed {
namespace feedas {

#define DEFINE_EXRT_WINDOW_AVG_RECORDER(module_name, window_name, window_size)  \
    _##window_name##_avg_recorder(#module_name,                                 \
            get_window_name(cust_name, #window_name),                           \
            window_size, false, true)

ExrtBVar ExrtBVar::_s_jd_instance("jd");
ExrtBVar ExrtBVar::_s_ali1688_instance("ali1688");
ExrtBVar ExrtBVar::_s_jdm_instance("jdm");

ExrtBVar ExrtBVar::_s_rta_instance_1("taobao");
ExrtBVar ExrtBVar::_s_rta_instance_2("rta2");
ExrtBVar ExrtBVar::_s_rta_instance_3("rta3");
ExrtBVar ExrtBVar::_s_rta_instance_4("rta4");
ExrtBVar ExrtBVar::_s_rta_instance_5("rta5");
ExrtBVar ExrtBVar::_s_rta_instance_6("rta6");
ExrtBVar ExrtBVar::_s_rta_instance_7("rta7");
ExrtBVar ExrtBVar::_s_rta_instance_8("rta8");
ExrtBVar ExrtBVar::_s_rta_instance_9("rta9");

ExrtBVar *ExrtBVar::_s_instance[EXRT_CUST_NUM + MAX_RTA_CUST_NUM] = {
        &ExrtBVar::_s_jd_instance,
        &ExrtBVar::_s_ali1688_instance,
        &ExrtBVar::_s_jdm_instance,
        &ExrtBVar::_s_rta_instance_1,
        &ExrtBVar::_s_rta_instance_2,
        &ExrtBVar::_s_rta_instance_3,
        &ExrtBVar::_s_rta_instance_4,
        &ExrtBVar::_s_rta_instance_5,
        &ExrtBVar::_s_rta_instance_6,
        &ExrtBVar::_s_rta_instance_7,
        &ExrtBVar::_s_rta_instance_8,
        &ExrtBVar::_s_rta_instance_9
};

ExrtBVar::ExrtBVar(const char *cust_name) :
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_no_data_of_100, 60),
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_data_updated_of_100, 60),
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_data_expired_of_100, 60),
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_data_invalid_of_100, 60),
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_data_dt, 60),
    DEFINE_EXRT_WINDOW_AVG_RECORDER(pa_dsp_as, bdrp_fea_list_size, 60)
{}

const char *ExrtBVar::get_window_name(const char *cust_name, const char *window_name) {
    _window_name_buf[0] = '\0';
    snprintf(_window_name_buf, MAX_WINDOW_NAME_LEN - 1, "%s_%s", cust_name, window_name);
    return _window_name_buf;
}

} // namespace feedas
} // namespace feed
