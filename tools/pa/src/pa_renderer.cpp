#include <base/iobuf.h>
#include <ul_ccode_string.h>
#include <sstream>
#include <base/strings/string_number_conversions.h>
#include <base/time/time.h>
#include "ul_sign.h"
#include "pa_constants.h"
#include "pa_renderer.h"

namespace feed {
namespace feedas {

std::unordered_map<base::StringPiece, Renderer::ESCAPE_TYPE,
                   BASE_HASH_NAMESPACE::hash<base::StringPiece> > Renderer::_escape_map = {
    {base::StringPiece("NONE"), Renderer::NO_ESCAPE },
    {base::StringPiece("JSON"), Renderer::JSON_ESCAPE},
    {base::StringPiece("URL"), Renderer::URL_ESCAPE}
};

int Renderer::function_eval(const char* current_item, char* value_buf) {
    base::StringSplitter ss(current_item, FUNC_PARAM_SEP);
    if (!ss) {
        return -1;
    }

    if (strncmp(ss.field(), "CountDown", strlen("CountDown")) == 0) {
        if (!(++ss)) {
            return -1;
        }
        base::Time::Exploded explode;
        base::StringSplitter l_ss(const_cast<char*>(ss.field()), '-');
        explode.hour = 0;
        explode.minute = 0;
        explode.second = 0;
        explode.millisecond = 0;
        explode.day_of_week = 0;
        if (l_ss) {
            (l_ss++).to_int(&explode.year);
        } else {
            return -1;
        }
        if (l_ss) {
            (l_ss++).to_int(&explode.month);
        } else {
            return -1;
        }
        if (l_ss) {
            l_ss.to_int(&explode.day_of_month);
        } else {
            return -1;
        }
        if (!explode.HasValidValues()) {
            set_error(FUNCTION_FAILED_ERROR, ss.field());
            return -1;
        }
        CDEBUG_LOG("CountDown: year: %d, month: %d, day: %d",
                explode.year, explode.month, explode.day_of_month);
        base::TimeDelta time_delta = base::Time::FromLocalExploded(explode) - base::Time::Now();
        if (time_delta.InMinutes() < 0) { // 超过destday 0点就过滤
            set_error(FUNCTION_FAILED_ERROR, ss.field());
            return -1;
        }
        snprintf(value_buf, ITEM_VALUE_MAX_LEN, "%d", time_delta.InDays() + 1);
        return 0;
    }
    // 不支持的函数模板名，异常退出
    return -1;
}

int Renderer::parse_tmpl(const char* current_item, char* key,
                       ESCAPE_TYPE& escape_type, bool& has_escape) {
    escape_type = NO_ESCAPE;
    has_escape = false;
    base::StringSplitter ss(current_item, TMPL_ESCAPE_SEP);
    if (!ss) {
        return -1;
    }
    // current_item和key长度一样，所以不需要校验
    int copy_len = string_copy(key, ITEM_MAX_LEN, ss.field(), ss.length());

    ++ss;
    if (ss) { // 目前只支持一级转义
        auto find = _escape_map.find(base::StringPiece(ss.field(), ss.length()));
        if (find == _escape_map.end()) {
            set_error(BAD_ESCAPE_TYPE, ss.field());
            return -1;
        } else {
            escape_type = find->second;
            has_escape = true;
        }
    }

    return copy_len;
}

int Renderer::escape_str(const char* src, char* buf, int len, ESCAPE_TYPE escape_type) {
    if ((ESCAPE_TYPE)escape_type == NO_ESCAPE) {
        int copy_len = string_copy(buf, len, src);
        if (copy_len < 0) {
            set_error(CONTENT_TOO_LONG_ERROR, src);
            return -1;
        }
        return copy_len;
    } else if ((ESCAPE_TYPE)escape_type == JSON_ESCAPE) {
        int copy_len = json_escape(src, strlen(src), buf, len - 1);
        if (copy_len < 0) {
            set_error(JSON_ESCAPE_ERROR, src);
            return -1;
        }
        return copy_len;
    } else if ((ESCAPE_TYPE)escape_type == URL_ESCAPE) {
        int copy_len = url_escape(src, strlen(src), buf, len - 1);
        if (copy_len < 0) {
            set_error(URL_ESCAPE_ERROR, src);
            return -1;
        }
        return copy_len;
    }

    return -1;
}

int Renderer::render(const char* src,
        char* dest, int dest_len,
        const char* start_with, const char* end_with,
        const base::FlatMap<uint64_t, const char*>& item_map,
        int escape_type,
        const std::unordered_map<uint64_t, std::string>* white_name_map,
        bool allow_partial_replace) {
    CHECK_FATAL_RETURN(src != NULL);
    CHECK_FATAL_RETURN(dest != NULL);
    CHECK_FATAL_RETURN(start_with != NULL);
    CHECK_FATAL_RETURN(end_with != NULL);
    clear_error();

    char current_item[ITEM_MAX_LEN]; // 每次循环中找到的模板item（可能包含转义方法）
    char current_key[ITEM_MAX_LEN]; // 每次循环找到的模板key
    char value_buf[ITEM_VALUE_MAX_LEN]; // 每次循环找到key对应的value
    char escaped_buf[ITEM_VALUE_MAX_LEN]; // 转义之后的value

    uint32_t start_len = strlen(start_with);
    uint32_t end_len = strlen(end_with);
    const char* find_pos = src; // 每次循环开始查找模板的指针（上一个模板结束位置）
    int left_dest_len = dest_len; // dest剩余长度
    char* copy_pos = dest; // 每次往dest拷贝数据时的位置，和left_dest_len一一对应

    bool is_function = (strcmp(start_with, FUNCTION_TEPL_START_WITH) == 0);

    while (1) {
        ESCAPE_TYPE inner_escape_type = NO_ESCAPE;
        // 查找模板start_with字符串,如果查不到则说明所有模板已经替换完毕，break循环
        const char* start = strstr(find_pos, start_with);
        if (start == NULL) {
            break;
        }

        // 找到start_with后,找end_with,两者必须成对出现并且不紧接着，否则异常退出
        const char* end = strstr(start + start_len, end_with);
        if (end == NULL || end == start) {
            set_error(BAD_TEMPLATE_ERROR, start);
            return -1;
        }

        // 拷贝当前item到current_item并计算其签名
        int current_len = end - (start + start_len);
        if (string_copy(current_item, ITEM_MAX_LEN, start + start_len, current_len) < 0) {
            set_error(ITEM_TOO_LONG_ERROR, start);
            return -1;
        }

        const char* value_ptr = value_buf; // 在不需要发生拷贝的时候，直接用指针赋值减少拷贝
        if (is_function) {
            if (function_eval(current_item, value_buf) != 0) {
                if (get_error_code() == UNKNOWN_ERROR) {
                    set_error(FUNCTION_FAILED_ERROR, current_item);
                }
                return -1;
            }
        } else {
            bool has_escape = false;
            int current_key_len = parse_tmpl(current_item,
                    current_key, inner_escape_type, has_escape);
            if (current_key_len <= 0) {
                set_error(UNKNOWN_ERROR, current_item);
                return -1;
            }
            CDEBUG_LOG("current_key: %s", current_key);
            CDEBUG_LOG("parse_tmpl, ori[%s], key[%s], escape[%d]",
                    current_item, current_key, inner_escape_type);
            // 模板中指定的转义方式有限，如果模板没指定则使用参数中转义类型
            if (!has_escape) {
                if (escape_type == JSON_ESCAPE) {
                    inner_escape_type = JSON_ESCAPE;
                } else if (escape_type == 2 || (escape_type == 3 && start != src)) {
                    inner_escape_type = URL_ESCAPE;
                }
            }
            uint64_t key_sign = create_sign64(current_key);
            // 开关打开并且使用白名单且能查到的时候
            if (white_name_map != NULL && white_name_map->find(key_sign) != white_name_map->end()) {
                // 用原来的模板样式构造替换串，原封不动将模版拷贝到dest str
                if (start_len + end_len + current_key_len >= ITEM_VALUE_MAX_LEN) {
                    set_error(ITEM_TOO_LONG_ERROR, current_key);
                    return -1;
                }
                memcpy(value_buf, start_with, start_len);
                memcpy(value_buf + start_len, current_key, current_key_len);
                memcpy(value_buf + start_len + current_key_len, end_with, end_len);
                value_buf[start_len + end_len + current_key_len] = '\0';
                inner_escape_type = NO_ESCAPE;
            } else {
                // 其他情况下都使用原来的逻辑
                const char** ptr = item_map.seek(key_sign);
                CDEBUG_LOG("item map key_sign:%lu", key_sign);
                if (allow_partial_replace) {
                    // 允许部分替换, 无法替换时使用原始占位符
                    if (!ptr || !*ptr) {
                        memcpy(value_buf, start_with, start_len);
                        memcpy(value_buf + start_len, current_key, current_key_len);
                        memcpy(value_buf + start_len + current_key_len, end_with, end_len);
                        value_buf[start_len + end_len + current_key_len] = '\0';
                        CDEBUG_LOG("item map key_sign:%lu not found in item_map, use ori: %s",
                                key_sign, value_buf);
                    } else {
                        value_ptr = *ptr;
                    }
                } else {
                    if (!ptr || !*ptr) {
                        set_error(ITEM_CANT_FIND_ERROR, current_key);
                        return -1;
                    }
                    value_ptr = *ptr;
                }
                CDEBUG_LOG("key_sign: %lu, value_ptr: %s", key_sign, value_ptr);
            }
        }

        if (!value_ptr) {
            set_error(ITEM_CANT_FIND_ERROR, current_key);
            return -1;
        }

        const char* escaped_ptr = value_ptr;
        if (inner_escape_type != NO_ESCAPE) {
            if (escape_str(value_ptr, escaped_buf, ITEM_VALUE_MAX_LEN, inner_escape_type) < 0) {
                set_error(UNKNOWN_ERROR, current_item);
                return -1;
            }
            escaped_ptr = escaped_buf;
        }

        // 拷贝数据到dest，包括find_pos-start和模板替换两部分
        int current_prefix_len = start - find_pos;
        int current_item_len = strlen(escaped_ptr);

        // 判断拷贝后dest是否会溢出
        if (current_prefix_len + current_item_len > left_dest_len) {
            set_error(CONTENT_TOO_LONG_ERROR, src);
            return -1;
        }

        // 拷贝到dest，同时更新copy_pos和left_dest_len
        memcpy(copy_pos, find_pos, current_prefix_len);
        memcpy(copy_pos + current_prefix_len, escaped_ptr, current_item_len);
        copy_pos += current_item_len + current_prefix_len;
        copy_pos[0] = '\0';
        left_dest_len -= (current_item_len + current_prefix_len);

        // 更新下次find_pos为当前模板结束后
        find_pos = end + end_len;
    }

    // 上述循环只有一个跳出条件，即找不到start_with字符串
    // 说明剩余字符串已经不包含模板，此时把剩余字符串全部复制到dest

    // 剩余部分也不能超出dest范围
    int left_src_len = strlen(find_pos);
    if (left_src_len > left_dest_len) {
        set_error(CONTENT_TOO_LONG_ERROR, src);
        return -1;
    }

    memcpy(copy_pos, find_pos, left_src_len);
    copy_pos[left_src_len] = '\0';

    return copy_pos - dest + left_src_len;
}

void Renderer::set_error(int error_code, const std::string& error_item) {
    CDEBUG_LOG("render set error, code=[%d], item=[%s]", error_code, error_item.c_str());
    _error_code = error_code;
    _error_item.assign(error_item);
}
void Renderer::set_error(int error_code, const char* error_item) {
    CDEBUG_LOG("render set error, code=[%d], item=[%s]", error_code, error_item);
    _error_code = error_code;
    _error_item.assign(error_item);
}
void Renderer::clear_error() {
    _error_code = 0;
    _error_item.clear();
}

} // namespace feedas
} // namespace feed
