#pragma once

#include <vector>
#include <unordered_map>
#include <string.h>
#include <base/containers/flat_map.h>
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "base/strings/string_piece.h"

namespace feed {
namespace feedas {

// 用来渲染字符串，提供转义功能
class Renderer {

public:
    enum ESCAPE_TYPE {
        NO_ESCAPE = 0,
        JSON_ESCAPE = 1,
        URL_ESCAPE = 2,
        URL_ESCAPE_WITHOUT_START = 3, // 内部使用，该方法无对应转义处理，内部会映射成2
        ESCAPE_NUM
    };

public:
    enum ERROR_CODE {
        UNKNOWN_ERROR           = 0,
        JSON_ESCAPE_ERROR       = 1,
        URL_ESCAPE_ERROR        = 2,
        ITEM_TOO_LONG_ERROR     = 3,
        CONTENT_TOO_LONG_ERROR  = 4,
        FUNCTION_FAILED_ERROR   = 5,
        ITEM_CANT_FIND_ERROR    = 6,
        BAD_ESCAPE_TYPE         = 7,
        BAD_TEMPLATE_ERROR      = 8,
        ERROR_NUM
    };

public:
    // 1. 功能
    //   根据提供的物料模板，把源字符串渲染到目标地址，并且提供转义
    // 2. Input
    //   src: 源字符串
    //   dest_len: 目标地址最大长度
    //   start_with: 模板开始标记
    //   end_with: 模板结束标记
    //   item_map: 物料模板, key是item的签名，value是替换字符串
    //   escape_type: 参数转义类型，0: 不转义，1：json转义，2：url转义，3：url转义并忽略开头的模板
    //   white_name_set: 当模板命中白名单时，不进行替换，原样输出
    //   allow_partial_replace: 允许部分替换
    // 3. Output
    //   dest: 渲染后的字符串
    // 4. Return
    //   <  0 : 失败
    //   >= 0 : 拷贝到dest的长度
    int render(const char* src,
               char* dest, int dest_len,
               const char* start_with, const char* end_with,
               const base::FlatMap<uint64_t, const char*>& item_map,
               int escape_type = NO_ESCAPE,
               const std::unordered_map<uint64_t, std::string>* white_name_set = NULL,
               bool allow_partial_replace = false);
    
    const int& get_error_code() const {
        return _error_code;
    }

    const std::string& get_error_item() const {
        return _error_item;
    }

private:
    // 1. 功能
    //   支持函数模板功能，函数模板定义:
    //      FUNC[[func_name,param1,param2,...]]
    //   当render函数发现了函数模板的时候会调用该函数进行函数计算
    // 2. Input
    //   current_item: 函数参数内容:func_name,param1,param2,...
    // 3. Output
    //   value_buf: 计算后的值
    // 4. Return
    //   =  0 : success
    //   != 0 : failed
    int function_eval(const char* current_item, char* value_buf);

    // 1. 功能
    //   解析模板参数的参数部分和转义描述部分
    //   NOTE: 保证输入输出等长，不需要校验长度
    // 2. Input
    //   current_item: 模板参数: ABC|JSON_ESCAPE|URL_ESCAPE
    // 3. Output
    //   key: 解析出的模板参数key: ABC
    //   escape_type: 转义方式
    //   has_escape: 表示有没有转义配置，即使配置为NONE也会置为true
    // 4. Return
    //   >  0 : success,返回key长度
    //   <  0 : failed
    int parse_tmpl(const char* current_item, char* key,
                          ESCAPE_TYPE& escape_type, bool& has_escape);

    // 根据转义类型转义src字符串
    int escape_str(const char* src, char* buf, int len, ESCAPE_TYPE escape_type);

    // 设置错误码和错误item
    void set_error(int error_code, const std::string& error_item);
    void set_error(int error_code, const char* error_item);
    void clear_error();

private:
    static const int ITEM_MAX_LEN = 256; // 每个模板key最大长度校验
    static const int ITEM_VALUE_MAX_LEN = 2048; // 每个模板value最大长度校验
    static const char FUNC_PARAM_SEP = ','; // 函数模板中参数分隔符
    static const char TMPL_ESCAPE_SEP = '|'; // 普通模板的转义函数分隔符，函数模板不支持转义

private:
    static std::unordered_map<base::StringPiece, ESCAPE_TYPE,
                              BASE_HASH_NAMESPACE::hash<base::StringPiece> > _escape_map;

    int _error_code;
    std::string _error_item;
};

} // namespace feedas
} // namespace feed
