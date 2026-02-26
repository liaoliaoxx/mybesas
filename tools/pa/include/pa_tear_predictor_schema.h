#pragma once

#include "tear_predictor.h"
#include "query_context.h"

namespace feed {
namespace feedas {

#define DSP_AS_DECLARE_FUNC(name) \
public: \
        static int get_##name(std::string* const);

class DspAsTearPredictorSchema : public im::tear::TearSchema {
public:
    static int initialize();
    static int set_context(im::remix::QueryContext* context) {
        _context = context;
        return 0;
    }
public:
    DSP_AS_DECLARE_FUNC(search_id)
    DSP_AS_DECLARE_FUNC(pid)
    DSP_AS_DECLARE_FUNC(age_id)
    DSP_AS_DECLARE_FUNC(cn)
    DSP_AS_DECLARE_FUNC(cookieid)
    DSP_AS_DECLARE_FUNC(coordinate)
    DSP_AS_DECLARE_FUNC(co_sclk_w)
    DSP_AS_DECLARE_FUNC(cuid)
    DSP_AS_DECLARE_FUNC(gender_id)
    DSP_AS_DECLARE_FUNC(gs_feed_multi_preq)
    DSP_AS_DECLARE_FUNC(gs_feed_session_seq)
    DSP_AS_DECLARE_FUNC(gs_wise_multi_preq)
    DSP_AS_DECLARE_FUNC(gs_wise_session_seq)
    DSP_AS_DECLARE_FUNC(gs_wise_term_list)
    DSP_AS_DECLARE_FUNC(ip)
    DSP_AS_DECLARE_FUNC(multi_preq)
    DSP_AS_DECLARE_FUNC(passport)
    DSP_AS_DECLARE_FUNC(passp_sclk_w)
    DSP_AS_DECLARE_FUNC(query_profile)
    DSP_AS_DECLARE_FUNC(refer)
    DSP_AS_DECLARE_FUNC(speed)
    DSP_AS_DECLARE_FUNC(ua)
    DSP_AS_DECLARE_FUNC(ui_url)
    DSP_AS_DECLARE_FUNC(wadptid)
    DSP_AS_DECLARE_FUNC(wbwsid)
    DSP_AS_DECLARE_FUNC(wbwsver)
    DSP_AS_DECLARE_FUNC(wosid)
    DSP_AS_DECLARE_FUNC(wosver)
    DSP_AS_DECLARE_FUNC(wpt)
    DSP_AS_DECLARE_FUNC(cmatch)

private:
    static int set_gs_wise_session_seq(char* session_buf, int buf_len);
    static int set_gs_wise_term_list(char* session_buf, int buf_len, int need_num);

public:
    static thread_local im::remix::QueryContext* _context;
};

}
}
