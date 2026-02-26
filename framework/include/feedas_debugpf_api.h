#ifndef APP_ECOM_FEED_FEEDAS_DEBUGPF_API_H
#define APP_ECOM_FEED_FEEDAS_DEBUGPF_API_H

#include <stdarg.h>
#include "debugpf.h"
#include "bsl/string.h"
#include "feedas_adv_data.h"

// DP_BRIEF()和DP_DETAIL()宏用法与D_BRIEF()和D_DETAIL()一致，但其第一个参数path仅支持字面值
// 因为：只有多个地方向同一个被迫硬编码的路径下打印时才应考虑使用这两个宏。
// 如果可以，应当以路径来区分打印位置，不应多处代码向同一路径打印。

#define __DEBUGPF_STRINGIZE_(x)  #x
#define __DEBUGPF_STRINGIZE(x)  __DEBUGPF_STRINGIZE_(x)

#define DP_BRIEF(path, obj)                                                 \
    do {                                                                    \
        D_BRIEF(path "/__src", __FILE__ ":" __DEBUGPF_STRINGIZE(__LINE__)); \
        D_BRIEF(path, obj);                                                 \
    } while (0)

#define DP_DETAIL(path, obj)                                                 \
    do {                                                                    \
        D_DETAIL(path "/__src", __FILE__ ":" __DEBUGPF_STRINGIZE(__LINE__)); \
        D_DETAIL(path, obj);                                                 \
    } while (0)

// put the member x of the instance var into the D_OBJECT obj
#define D_OBJ_PUT(obj, var, x) obj.put(#x, (var).x)

#define D_BRIEF_APPEND(prefix, format, var, elem) \
    D_BRIEF(prefix "/" #elem, (format), (var).elem)

namespace feed {
namespace feedas {

enum DebugDumpAdvlistLevel {
    DEBUG_DUMP_ADVLIST_LEVEL_SIMPLE,
    DEBUG_DUMP_ADVLIST_LEVEL_FULL
};

// 打印advlist
void debug_dump_advlist(DebugDumpAdvlistLevel level, const adv_list_t &advlist,
        const char *path_fmt, ...) __attribute__((format (printf, 3, 4)));

// 策略删除广告原因打印。
// 当前策略识别由TLS完成，所以可以在多个策略的公用函数里调用。
// 策略之外调用会打WARNING
void debug_record_deleted_adv(const advt_data_t *deleted_adv, const char *reason_fmt, ...)
        __attribute__((format (printf, 2, 3)));

// 初始化debug线程数据，线程安全，每次debug请求到来时调用。
void debug_thread_data_init(void);

// 使用DebugThreadData里的path_buffer生成一个临时的path，用于D_xxx宏
const char* debug_make_temp_path(const char *format, ...) __attribute__((format (printf, 1, 2)));

// 开始支持debug_record_deleted_adv()。三个参数会出现在被删广告的D_OBJECT里
void debug_record_deleted_adv_begin(
        const char *strategy_line, const char *strategy_name, const char *plugin_name);

// 停止支持debug_record_deleted_adv()。
// 在debug_record_deleted_adv_begin()调用之前，使用debug_record_deleted_adv()都不会有效果。
void debug_record_deleted_adv_end(void);

}
}

#endif
