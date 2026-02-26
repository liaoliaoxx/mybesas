#include "feedas_debugpf_api.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include <pthread.h>

namespace feed {
namespace feedas {

// debug线程级数据
struct DebugThreadData {
    // for debug_record_deleted_adv()
    const char *strategy_name;
    const char *plugin_name;
    const char *strategy_line;

    // for debug_make_temp_path()
    char path_buffer[256];
};

static __thread DebugThreadData s_debug_td;

void debug_thread_data_init(void) {
    s_debug_td.strategy_name = NULL;
    s_debug_td.plugin_name = NULL;
    s_debug_td.strategy_line = NULL;
    s_debug_td.path_buffer[0] = '\0';
}

const char* debug_make_temp_path(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(s_debug_td.path_buffer, sizeof(s_debug_td.path_buffer), format, args);
    va_end(args);
    return s_debug_td.path_buffer;
}

static void debug_add_basic_adv_info_to_obj(
        im::debugpf::debug_object_t &obj, const advt_data_t &adv) {
    
    D_OBJ_PUT(obj, adv, user_id);
    D_OBJ_PUT(obj, adv, plan_id);
    D_OBJ_PUT(obj, adv, unit_id);
    D_OBJ_PUT(obj, adv, winfo_id);
    D_OBJ_PUT(obj, adv, idea_id);
    D_OBJ_PUT(obj, adv, word_id);
    obj.put("bid", adv.bid());
    D_OBJ_PUT(obj, adv, minbid);
    D_OBJ_PUT(obj, adv, ori_bid);
    D_OBJ_PUT(obj, adv, bsq_value);
    D_OBJ_PUT(obj, adv, ctrq);
    D_OBJ_PUT(obj, adv, orig_ctrq);
    obj.put("bid", adv.price());
    D_OBJ_PUT(obj, adv, rank);
    D_OBJ_PUT(obj, adv, match_type);
    D_OBJ_PUT(obj, adv, word_type);
    D_OBJ_PUT(obj, adv, filter_id);
    obj.put("word", adv.word.c_str());
    D_OBJ_PUT(obj, adv, target_url);
    obj.put("title", adv.title.c_str());
    obj.put("desc1", adv.desc1.c_str());
    obj.put("desc2", adv.desc2.c_str());
    D_OBJ_PUT(obj, adv, bid_ratio);
    D_OBJ_PUT(obj, adv, bid_type);
    D_OBJ_PUT(obj, adv, mining_type);
    D_OBJ_PUT(obj, adv, roiq);
    D_OBJ_PUT(obj, adv, orig_roiq);
    D_OBJ_PUT(obj, adv, mt_id);
    D_OBJ_PUT(obj, adv, ocpc_level);
    D_OBJ_PUT(obj, adv, ocpc_bid);
    D_OBJ_PUT(obj, adv, is_ocpc_cancel_1stage);
    D_OBJ_PUT(obj, adv, ocpc_bid_ratio);
    D_OBJ_PUT(obj, adv, reach_adjust_coe);
    D_OBJ_PUT(obj, adv, price_adjust_coe);
    D_OBJ_PUT(obj, adv, pay_type);
    D_OBJ_PUT(obj, adv, cmatch);
}

void debug_dump_advlist(DebugDumpAdvlistLevel level, const adv_list_t &advlist,
        const char *path_fmt, ...) {
    bsl::string path;
    bsl::string title;
    {
        va_list args;
        va_start(args, path_fmt);
        path.vsetf(path_fmt, args);
        va_end(args);
    }

    for (adv_list_t::const_iterator it = advlist.begin(); it != advlist.end(); ++it) {
        // *it 是 *advt_data_t 类型
        const advt_data_t &adv = **it;

        D_FILTER_SET_VALUE(D_USER_LEVEL, adv.user_id);
        D_FILTER_SET_VALUE(D_PLAN_LEVEL, adv.plan_id);
        D_FILTER_SET_VALUE(D_UNIT_LEVEL, adv.unit_id);
        D_FILTER_SET_VALUE(D_WINFO_LEVEL, adv.winfo_id);
        D_FILTER_SET_VALUE(D_IDEA_LEVEL, adv.idea_id);
        D_FILTER_SET_VALUE(D_BIDWORD_LEVEL, adv.word_id);

        D_BEGIN_DETAIL;

        im::debugpf::debug_object_t obj = D_OBJECT();

        title.setf("winfo=%lu, idea=%lu", adv.winfo_id, adv.idea_id);
        obj.put("__title", title.c_str());

        debug_add_basic_adv_info_to_obj(obj, adv);

        obj.close();

        D_DETAIL(path.c_str(), obj);

        D_END;
        D_FILTER_CLEAR_VALUE(D_BIDWORD_LEVEL);
        D_FILTER_CLEAR_VALUE(D_IDEA_LEVEL);
        D_FILTER_CLEAR_VALUE(D_WINFO_LEVEL);
        D_FILTER_CLEAR_VALUE(D_UNIT_LEVEL);
        D_FILTER_CLEAR_VALUE(D_PLAN_LEVEL);
        D_FILTER_CLEAR_VALUE(D_USER_LEVEL);
    }
}

void debug_record_deleted_adv(const advt_data_t *deleted_adv, const char *reason_fmt, ...) {
    if (!g_switches_on(enable_debugpf_rec_del_adv)) {
        return;
    }
    if (!deleted_adv) {
        CWARNING_LOG("deleted_adv is NULL");
        return;
    }
    if (!s_debug_td.strategy_name || !s_debug_td.plugin_name || !s_debug_td.strategy_line) {
        return;
    }

    const advt_data_t &adv = *deleted_adv;
    bsl::string reason;
    bsl::string title;

    D_FILTER_SET_VALUE(D_USER_LEVEL, adv.user_id);
    D_FILTER_SET_VALUE(D_PLAN_LEVEL, adv.plan_id);
    D_FILTER_SET_VALUE(D_UNIT_LEVEL, adv.unit_id);
    D_FILTER_SET_VALUE(D_WINFO_LEVEL, adv.winfo_id);
    D_FILTER_SET_VALUE(D_IDEA_LEVEL, adv.idea_id);
    D_FILTER_SET_VALUE(D_BIDWORD_LEVEL, adv.word_id);
    D_BEGIN_DETAIL;

    // build D_OBJECT
    im::debugpf::debug_object_t obj = D_OBJECT();
    {
        title.setf("winfo=%lu, idea=%lu", adv.winfo_id, adv.idea_id);
        obj.put("__title", title.c_str());

        {
            va_list args;
            va_start(args, reason_fmt);
            reason.vsetf(reason_fmt, args);
            va_end(args);
        }
        obj.put("reason", reason.c_str());

        D_OBJ_PUT(obj, s_debug_td, strategy_name);
        D_OBJ_PUT(obj, s_debug_td, plugin_name);

        if (g_switches_on(multiproduct_debugpf)) {
            D_OBJ_PUT(obj, s_debug_td, strategy_line);
        }

        debug_add_basic_adv_info_to_obj(obj, adv);

        obj.close();
    }

    D_DETAIL("/StrategyProcessModule/deleted_adv", obj);

    D_END;
    D_FILTER_CLEAR_VALUE(D_BIDWORD_LEVEL);
    D_FILTER_CLEAR_VALUE(D_IDEA_LEVEL);
    D_FILTER_CLEAR_VALUE(D_WINFO_LEVEL);
    D_FILTER_CLEAR_VALUE(D_UNIT_LEVEL);
    D_FILTER_CLEAR_VALUE(D_PLAN_LEVEL);
    D_FILTER_CLEAR_VALUE(D_USER_LEVEL);
}

void debug_record_deleted_adv_begin(
        const char *strategy_line, const char *strategy_name, const char *plugin_name) {
    s_debug_td.strategy_line = strategy_line;
    s_debug_td.strategy_name = strategy_name;
    s_debug_td.plugin_name = plugin_name;
}

void debug_record_deleted_adv_end() {
    s_debug_td.strategy_line = NULL;
    s_debug_td.strategy_name = NULL;
    s_debug_td.plugin_name = NULL;
}

} // ns feedas
} // ns feed
