#include "pa_tear_predictor_schema.h"
#include "pa_constants.h"
#include "common_data_struct.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "upin_process_module.h"
#include "data_manager_module.h"
#include "pa_pre_process_module.h"
#include <im_ipmap.h>

namespace feed {
namespace feedas {

const char DEFAULT_COOKIE_VALUE[] = "00000000000000000000000000000000";
const int MAX_STR_LEN = 20480;
static const int SESS_SEQBUF_SIZE = 1024 * 8;
static const int TERM_LIST_NEED_NUM = 40;

#define DSP_AS_REG_FIELD(name) \
    do { \
        im::tear::QueryFuncUnit unit = &DspAsTearPredictorSchema::get_##name; \
        _name_2_func[#name] = unit; \
    } while(0); \

#define DSP_AS_SET_STR_VAL(name, val) \
    do { \
        *str = val; \
        CDEBUG_LOG("set variable. name[%s]. val[%s]. ", #name, val); \
    } while (0); \

#define DSP_AS_SET_STR_VAL_WITH_SIZE(name, val, size) \
    do { \
        str->assign(val, size); \
        CDEBUG_LOG("set variable. name[%s]. val[%s][%u]. ", #name, val, size); \
    } while (0); \

#define DSP_AS_REG_FUNC_DIRECT_WITH_VALUE(name, src, default_value) \
int DspAsTearPredictorSchema::get_##name(std::string* const str) { \
    const aspreq_data_t& aspreq = TD(_context).aspreq_data; \
    size_t item_size = strlen(aspreq.src); \
    if (item_size > 0) { \
        if (item_size > MAX_STR_LEN) { \
            DSP_AS_SET_STR_VAL_WITH_SIZE(name, aspreq.src, MAX_STR_LEN); \
        } else { \
            DSP_AS_SET_STR_VAL_WITH_SIZE(name, aspreq.src, item_size); \
        } \
    } else { \
        DSP_AS_SET_STR_VAL(name, default_value); \
    } \
    \
    return 0; \
} \

#define DSP_AS_REG_FUNC_DIRECT(name, src) DSP_AS_REG_FUNC_DIRECT_WITH_VALUE(name, src, "-")

#define DSP_AS_REG_FUNC_DIRECT_INT(name, src, check_zero) \
int DspAsTearPredictorSchema::get_##name(std::string* const str) { \
    const aspreq_data_t& aspreq = TD(_context).aspreq_data; \
    if (aspreq.src > 0 || check_zero == false) { \
        DSP_AS_SET_STR_VAL(name, std::to_string(aspreq.src).data()); \
    } else { \
        DSP_AS_SET_STR_VAL(name, "-"); \
    } \
    \
    return 0; \
} \

int DspAsTearPredictorSchema::initialize() {
    DSP_AS_REG_FIELD(search_id);
    DSP_AS_REG_FIELD(pid)
    DSP_AS_REG_FIELD(age_id)
    DSP_AS_REG_FIELD(cn)
    DSP_AS_REG_FIELD(cookieid)
    DSP_AS_REG_FIELD(coordinate)
    DSP_AS_REG_FIELD(co_sclk_w)
    DSP_AS_REG_FIELD(cuid)
    DSP_AS_REG_FIELD(gender_id)
    DSP_AS_REG_FIELD(gs_feed_multi_preq)
    DSP_AS_REG_FIELD(gs_feed_session_seq)
    DSP_AS_REG_FIELD(gs_wise_multi_preq)
    DSP_AS_REG_FIELD(gs_wise_session_seq)
    DSP_AS_REG_FIELD(gs_wise_term_list)
    DSP_AS_REG_FIELD(ip)
    DSP_AS_REG_FIELD(multi_preq)
    DSP_AS_REG_FIELD(passport)
    DSP_AS_REG_FIELD(passp_sclk_w)
    DSP_AS_REG_FIELD(query_profile)
    DSP_AS_REG_FIELD(refer)
    DSP_AS_REG_FIELD(speed)
    DSP_AS_REG_FIELD(ua)
    DSP_AS_REG_FIELD(ui_url)
    DSP_AS_REG_FIELD(wadptid)
    DSP_AS_REG_FIELD(wbwsid)
    DSP_AS_REG_FIELD(wbwsver)
    DSP_AS_REG_FIELD(wosid)
    DSP_AS_REG_FIELD(wosver)
    DSP_AS_REG_FIELD(wpt)
    DSP_AS_REG_FIELD(cmatch)
    return 0;
}

// demo
int DspAsTearPredictorSchema::get_search_id(std::string* const str) {
    const aspreq_data_t& aspreq = TD(_context).aspreq_data;
    unsigned long long search_id = aspreq.qid_64;
    if (search_id > 0) {
        base::string_printf(str, "%016llx", search_id);
    } else {
        *str = "-";
    }
    return 0;
}

int DspAsTearPredictorSchema::get_ip(std::string* const str) {
    const aspreq_data_t& aspreq = TD(_context).aspreq_data;
    if (aspreq.user_ip == 0) {
        DSP_AS_SET_STR_VAL("ip", std::string(aspreq.user_ipv6_str).data());
    } else {
        DSP_AS_SET_STR_VAL("ip", std::string(aspreq.user_ip_str).data());
    }

    return 0;
}

int DspAsTearPredictorSchema::get_ui_url(std::string* const str) {
    const aspreq_data_t& aspreq = TD(_context).aspreq_data;
    size_t item_size = strlen(aspreq.ui_url);
    if (item_size > 0) {
        char encode_url[MAX_STR_BUFF_LEN * 2] = {0};
        CDEBUG_LOG("orign ui_url:%s", aspreq.ui_url);
        if (url_encode(aspreq.ui_url, item_size, encode_url, MAX_STR_BUFF_LEN * 2) <= 0) {
            DSP_AS_SET_STR_VAL("ui_url", "-");
            CWARNING_LOG("encode ui_url fail");
        } else {
            char cut_url[MAX_STR_BUFF_LEN] = {0};
            strncpy(cut_url, encode_url, MAX_STR_BUFF_LEN - 1);
            DSP_AS_SET_STR_VAL("ui_url", cut_url);
        }
    } else {
        DSP_AS_SET_STR_VAL("ui_url", "-");
    }

    return 0;
}

int DspAsTearPredictorSchema::get_passp_sclk_w(std::string* const str) {
    DSP_AS_SET_STR_VAL("passp_sclk_w", "-");
    return 0;
}

int DspAsTearPredictorSchema::get_query_profile(std::string* const str) {
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_context, UpinProcessModule));
    if (upin_ctx == nullptr) {
        DSP_AS_SET_STR_VAL("query_profile", "-");
    } else {
        std::string query_profile = upin_ctx->get_wise_dt_attr_info().query_profile;
        if (query_profile.empty()) {
            DSP_AS_SET_STR_VAL("query_profile", "-");
        } else {
            DSP_AS_SET_STR_VAL("query_profile", query_profile.data());
        }
    }

    return 0;
}

int DspAsTearPredictorSchema::get_co_sclk_w(std::string* const str) {
    DSP_AS_SET_STR_VAL("co_sclk_w", "-");
    return 0;
}

int DspAsTearPredictorSchema::get_gender_id(std::string* const str) {
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(_context, UpinProcessModule));
    if (upin_ctx == nullptr) {
        DSP_AS_SET_STR_VAL("gender_id", "-");
    } else {
        uint32_t gender = upin_ctx->get_wise_dt_attr_info().gender_id;
        if (gender > pa::dsp::interface::MALE) {
            DSP_AS_SET_STR_VAL("gender_id", 
                std::to_string(static_cast<uint32_t>(pa::dsp::interface::UNKNOWN_GENDER)).data());
        } else {
            DSP_AS_SET_STR_VAL("gender_id", std::to_string(gender).data());
        }
    }
       
    return 0;
}

int DspAsTearPredictorSchema::get_age_id(std::string* const str) {
    ThreadData& td = TD(_context);
    uint32_t age;
    if (td.new_age_v2_id != 0) {
        age = td.new_age_v2_id;
    } else {
        age = td.age_v2_id;
    }
    if (age > pa::dsp::interface::AGE_55_100) {
        DSP_AS_SET_STR_VAL("age", std::to_string(static_cast<uint32_t>(pa::dsp::interface::AGE_55_100)).data());
    } else {
        DSP_AS_SET_STR_VAL("age", std::to_string(age).data());
    }

    return 0;
}

int DspAsTearPredictorSchema::get_wosid(std::string* const str) {
    const aspreq_data_t& aspreq = TD(_context).aspreq_data;
    pa::dsp::interface::OS os;
    if (aspreq.os_id == MOB_OS_ID_IPHONE) {
        os = pa::dsp::interface::IOS;
    } else if (aspreq.os_id == MOB_OS_ID_ANDROID) {
        os = pa::dsp::interface::ANDROID;
    } else if (aspreq.os_id == MOB_OS_ID_WINDOWS){
        os = pa::dsp::interface::WINDOWS;
    } else {
        os = pa::dsp::interface::UNKNOWN_OS;
    }
    DSP_AS_SET_STR_VAL("os", std::to_string(static_cast<uint32_t>(os)).data());

    return 0;
}

int DspAsTearPredictorSchema::get_cuid(std::string* const str) {
    const aspreq_data_t& aspreq = TD(_context).aspreq_data;
    if (aspreq.is_app_req && aspreq.mob_cuid[0] != 0) {
        DSP_AS_SET_STR_VAL("cuid", aspreq.mob_cuid);
    } else {
        DSP_AS_SET_STR_VAL("cuid", "-");
    }

    return 0;
}

int DspAsTearPredictorSchema::get_cmatch(std::string* const str) {
    PaPreProcessQueryCtx* pa_ctx = dynamic_cast<PaPreProcessQueryCtx*>(GET_MODULE_CONTEXT(_context, PaPreProcessModule));
    if (g_switches_on(fix_cmatch_val)) {
        if (TD(_context).aspreq_data.ctr_cmatch[0] == 0) {
            DSP_AS_SET_STR_VAL("cmatch", "-");
        } else {
            DSP_AS_SET_STR_VAL("cmatch", std::to_string(TD(_context).aspreq_data.ctr_cmatch[0]).data());    
            CDEBUG_LOG("cmatch is %s", std::to_string(TD(_context).aspreq_data.ctr_cmatch[0]).data());
        }
    } else {
        if (pa_ctx == nullptr || pa_ctx->pa_adslot_item == nullptr) {
            DSP_AS_SET_STR_VAL("cmatch", "-");
        } else {
            DSP_AS_SET_STR_VAL("cmatch", std::to_string(
                static_cast<uint32_t>(pa_ctx->pa_adslot_item->cmatch_id())).data());
        }
    }

    return 0;
}

int DspAsTearPredictorSchema::get_multi_preq(std::string* const str) {
    DSP_AS_SET_STR_VAL("multi_preq", "-");
    return 0;
}

int DspAsTearPredictorSchema::get_gs_feed_multi_preq(std::string* const str) {
    *str = "-";
    return 0;
}

int DspAsTearPredictorSchema::get_gs_feed_session_seq(std::string* const str) {
    *str = "-";
    return 0;
}

int DspAsTearPredictorSchema::get_gs_wise_multi_preq(std::string* const str) {
    *str = "-";
    return 0;
}

int DspAsTearPredictorSchema::get_gs_wise_session_seq(std::string* const str) {
    char session_buf[SESS_SEQBUF_SIZE] = { 0 };
    if (set_gs_wise_session_seq(session_buf, SESS_SEQBUF_SIZE) == 0) {
        DSP_AS_SET_STR_VAL("gs_wise_session_seq", session_buf);
    } else {
        DSP_AS_SET_STR_VAL("gs_wise_session_seq", "-");
    }
       
    return 0;
}

int DspAsTearPredictorSchema::set_gs_wise_session_seq(char* session_buf, int buf_len) {
    //如果没有写入任何东西、发生截断、发生异常，则设定为session_first
    CDEBUG_LOG("Click info:buf_len=%d,ss_buf=%s", buf_len, session_buf);
    snprintf(session_buf, buf_len, "%s", "session_first");

    char en_seq[SESS_SEQBUF_SIZE] = { 0 };
    if (ctrstat_encode(en_seq, SESS_SEQBUF_SIZE, session_buf) == NULL) {
        CWARNING_LOG("encode gs_wise_session_seq failed");
        return -1;
    }

    snprintf(session_buf, SESS_SEQBUF_SIZE, "%s", en_seq);
    CDEBUG_LOG("get gs_wise_session_seq %s.", session_buf);
    return 0;
}

int DspAsTearPredictorSchema::get_gs_wise_term_list(std::string* const str) {
    char session_buf[SESS_SEQBUF_SIZE] = { 0 };
    if (set_gs_wise_term_list(session_buf, SESS_SEQBUF_SIZE, TERM_LIST_NEED_NUM) == 0) {
        DSP_AS_SET_STR_VAL("gs_wise_term_list", session_buf);
    } else {
        DSP_AS_SET_STR_VAL("gs_wise_term_list", "-");
    }
       
    return 0;
}

int DspAsTearPredictorSchema::set_gs_wise_term_list(char* session_buf, int buf_len, int need_num) {
    snprintf(session_buf, buf_len, "%s", "session_first");
    return 0;
}

DSP_AS_REG_FUNC_DIRECT(refer, refer)
DSP_AS_REG_FUNC_DIRECT(ua, mob_ua)
DSP_AS_REG_FUNC_DIRECT(coordinate, mob_coordinate)

DSP_AS_REG_FUNC_DIRECT(cn, charge_name)
DSP_AS_REG_FUNC_DIRECT(wosver, android_version)
DSP_AS_REG_FUNC_DIRECT_INT(passport, passport_user_id, true)
DSP_AS_REG_FUNC_DIRECT(wbwsver, browser_version)

DSP_AS_REG_FUNC_DIRECT_WITH_VALUE(cookieid, baidu_id, DEFAULT_COOKIE_VALUE)

DSP_AS_REG_FUNC_DIRECT_INT(speed, mob_speed, false)
DSP_AS_REG_FUNC_DIRECT_INT(pid, region_idx[0], false)
DSP_AS_REG_FUNC_DIRECT_INT(wadptid, phone_id, false)
DSP_AS_REG_FUNC_DIRECT_INT(wbwsid, browser_id, false)
DSP_AS_REG_FUNC_DIRECT_INT(wpt, pt_id, false)

thread_local im::remix::QueryContext* DspAsTearPredictorSchema::_context;

}
}
