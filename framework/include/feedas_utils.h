/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/feedas_utils.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/30 23:00:58
 * @brief 
 *  
 **/
#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UTILS_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UTILS_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <vector>
#include <string>
#include <string_view>
#include <el_common.h>
#include <limits>
#include <random>
#include <boost/algorithm/string.hpp>
#include <boost/algorithm/string/regex.hpp>
#include <boost/math/distributions/beta.hpp>
#include <boost/random/beta_distribution.hpp>
#include <sstream>
#include <algorithm>
#include <base/strings/string_number_conversions.h>
#include <base/strings/string_piece.h>
#include <base/strings/stringprintf.h>
#include <uln_sign_murmur.h>
#include <fugue/helpers.h>
#include <sys/time.h>
#include <base/strings/string_number_conversions.h>
#include "compack/buffer.h"
#include "compack/compack.h"
#include "mcpack_idl.h"
#include "remix_pub.h"
#include "redis_helper.h"
//#include "feedas_defines.h"
#include "feedas_adv_data.h"
#include "feedas_process_data.h"
#include "ul_ccode.h"
#include "uln_url.h"
#include "ul_url.h"
#include "common_types.pb.h"
#include "common.pb.h"
#include "uconv.h"
#include "feedas_adv_data.h"
#include "dynamic_ads.pb.h"
#include "common_data_struct.h"
#include <float.h>
#include <math.h>
#include "feedas_dict.h"
#include "feedas_gflags.h"
#include "openssl/evp.h"
#include "openssl/hmac.h"
#include <openssl/md5.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <base/base64.h>
#include "redis_helper.h"
#include "bes/nl/nearline_storage.pb.h"
#include "feedas_defines.h"
#include <baidu/rpc/server.h>
#include <baidu/rpc/nshead_service.h>
#include "feedas-proto/asp_if.idl.h"

#ifndef UINT32_MAX
#  define UINT32_MAX     (4294967295U)
#endif

#ifndef UINT64_MAX
#  define UINT64_MAX     (18446744073709551615ULL)
#endif

#ifndef INT32_MAX
#  define INT32_MAX     (2147483647)
#endif

namespace control_header {
class lvlexp_t;
class ovlexp_t;
}

namespace feed {
namespace feedas {

class adv_list_t;
class RedisHelper;

// 入参_str为空，do nothing
#define TRANS_STR_TO_GBK(_tmp_buf, _str) \
    do { \
        if (_str[0] == '\0') { \
            break; \
        } \
        _tmp_buf[0] = '\0'; \
        if (g_switches_on(fix_gbk)) { \
            if (is_utf8(_str, strlen(_str), 0) != 0) { \
                if (ul_utf8_to_gbk(_tmp_buf, sizeof(_tmp_buf), _str) <= 0) { \
                    CWARNING_LOG("tans [%s] to gbk failed", _str); \
                } else { \
                    snprintf(_str, sizeof(_str), "%s", _tmp_buf); \
                } \
            } \
        } else { \
            if (g_switches_on(add_judge_utf8) && is_utf8(_str, strlen(_str), 0) != 0) { \
                if (ul_utf8_to_gbk(_tmp_buf, sizeof(_tmp_buf), _str) <= 0) { \
                    WRITE_LOG(UL_LOG_WARNING, "tans [%s] to gbk failed", _str); \
                } else { \
                    snprintf(_str, sizeof(_str), "%s", _tmp_buf); \
                } \
            } else {\
                if (ul_utf8_to_gbk(_tmp_buf, sizeof(_tmp_buf), _str) <= 0) { \
                    WRITE_LOG(UL_LOG_WARNING, "tans [%s] to gbk failed", _str); \
                } else { \
                    snprintf(_str, sizeof(_str), "%s", _tmp_buf); \
                } \
            } \
        } \
    } while (0)

void generate_transtype_model_id_mapping(int model_id, std::string& transtype_list,
                                        std::map<uint32_t, int>& transtype_model_id_dict);
void roiq_predict_transtype_map(std::map<uint32_t, uint32_t>& predict_transtype_mapping_dict);
void wx_roiq_predict_mode2transtype_map(std::map<uint32_t, uint32_t>& predict_m2t_mapping_dict);
void get_transtype_model_id_mapping(std::map<uint32_t, int>& transtype_model_id_dict);
void get_transtype_feedroiq_dnn_model_mapping(std::map<uint32_t, int>& transtype_model_id_dict);
float get_duration(timeval st, timeval ed);
const char* product_id_to_string(uint64_t product_id);
void split_string_to_vec(const char* str, char sep, std::vector<string>* vec);
std::vector<std::string> vectors_intersection(std::vector<std::string> v1, std::vector<std::string> v2);

template <typename idl_inf>
std::string idl_to_json(idl_inf* req) {
    if (req == NULL) {
        CWARNING_LOG("idl to print is NULL.");
        return "";
    }
    std::string str_log;

    const int MAX_DEBUG_LEN = 20 * 1024 * 1024;

    char* buf = new char[MAX_DEBUG_LEN];
    try {
        compack::Buffer debug_buf(buf, MAX_DEBUG_LEN);
        compack::JsonFormatter<compack::Buffer> formatter(true);
        std::stringstream stream;
        req->save(&debug_buf);
        formatter.format(debug_buf, &stream);
        str_log = stream.str();
    } catch (bsl::BadArgumentException& e) {
        CWARNING_LOG("param error: [%s] [%s]", e.what(), e.stack());
    } catch (bsl::ParseErrorException& e) {
        CWARNING_LOG("parse data error: [%s] [%s]", e.what(), e.stack());
    } catch (bsl::Exception& e) {
        CWARNING_LOG("parse data error: [%s] [%s]", e.what(), e.stack());
    } catch (...) {
        CWARNING_LOG("exception occur when dump to json.");
    }

    delete[] buf;
    return str_log;
}

template <typename idl_inf>
void print_debug_info(idl_inf* req)
{
    if (req == NULL) {
        CWARNING_LOG("idl to print is NULL.");
        return;
    }
    if (_el_log_level < UL_LOG_DEBUG) {
        return;
    }

    const int MAX_DEBUG_LEN = 20 * 1024 * 1024;

    char* buf = new char[MAX_DEBUG_LEN];
    try {
        //json格式打印
        compack::Buffer debug_buf(buf, MAX_DEBUG_LEN);
        compack::JsonFormatter<compack::Buffer> formatter(true);
        std::stringstream stream;
        std::string str_log;

        req->save(&debug_buf);
        formatter.format(debug_buf, &stream);
        str_log = stream.str();
        CDEBUG_LOG("[BODY]:%s", str_log.c_str());
    } catch (bsl::BadArgumentException& e) {
        CWARNING_LOG("param error: [%s] [%s]", e.what(), e.stack());
    } catch (bsl::ParseErrorException& e) {
        CWARNING_LOG("parse data error: [%s] [%s]", e.what(), e.stack());
    } catch (bsl::Exception& e) {
        CWARNING_LOG("parse data error: [%s] [%s]", e.what(), e.stack());
    } catch (...) {
        CWARNING_LOG("exception occur when dump to json.");
    }

    delete[] buf;
}

// 记录观星请求
void record_predictor_request(std::map<std::string, uint32_t>& predictor_records,
        std::string q_name,
        uint32_t adv_num);

template <typename T>
int anytype_to_string(T& value, std::string& wild_str) {
    std::stringstream out;
    out << value;
    wild_str = out.str();
    return 0;
}

#define REPLACE_URL_MAP(url_map, key, value)\
    {\
        std::string s_value;\
        anytype_to_string(value, s_value);\
        if (s_value.empty()){\
            s_value = "NULL";\
        }\
        url_map.set(key, s_value, 1);\
    }\

#define FILL_URL_MAP(url_map, key, value)\
    {\
        std::string s_value;\
        anytype_to_string(value, s_value);\
        if (s_value.empty()){\
            s_value = "NULL";\
        }\
        url_map.set(key, s_value);\
    }\

#define FILL_URL_MAP_FORMAT(url_map, format, key, value) \
    { \
        std::string s_value; \
        int ret = snprintf(buffer, MAX_URL_MAP_VALUE_LEN, format, value); \
        if (ret <= 0 || NULL == buffer || strlen(buffer) == 0) { \
            s_value = "NULL"; \
        } else { \
            s_value = buffer; \
        } \
        url_map.set(key, s_value); \
    } \

// for deeplink url
#define FILL_DEEPLINK_URL_MAP_FORMAT(url_map, format, key, value) \
    { \
        std::string s_value; \
        int ret = snprintf(buffer, DEEPLINK_URL_LEN, format, value); \
        if (ret <= 0 || NULL == buffer || strlen(buffer) == 0) { \
            s_value = "NULL"; \
        } else { \
            s_value = buffer; \
        } \
        url_map.set(key, s_value); \
    } \

// 根据fd获取ip
const char* get_ip(int fd, char* ipstr, size_t len);

//获取当前时间戳
uint64_t get_us_time();

// 计算crc校验码
uint32_t rcv_url_crc32(char* s, int len);

// copy from asp_tools.h
u_int_16 url_crc32(char* s, int len);

// 判断空字符串
const char* null_str(char* s);

int remove_end_half_chinese_char(char* p_str);

bool is_first_half_chinese(unsigned char ch);

bool is_second_half_chinese(unsigned char ch);

bool is_bad_half_chinese(unsigned char ch0, unsigned char ch1);

// 计算组合数C[n, m], m,n不要太大
int cal_c_m_n(int n, int m);
// 均匀随机产生[a,b)范围内的n个不同随机数
int gen_random_num_inrange(int n, int a, int b, std::vector<int32_t>& result);

bool is_contain_config_strings(const bsl::string& big_str, const std::string& config_str, char split_params);
bool is_contain_config_strings(const std::string& big_str, const std::string& config_str, char split_params);
bool is_contain_config_strings(const char* big_str, const std::string& config_str, char split_params);
bool is_string_in_config(const std::string& str, const char* c_str);
bool is_src_in_config(const std::string& src_list, int src_id);
bool is_valid_device_id(const char* device_id);
bool is_meg_in_config(const std::string& meg_list, uint32_t meg_id);
bool is_mt_in_config(const std::string& src_list, int src_id);
bool is_intvalue_in_config(const std::string& invalue_list, uint32_t intvalue);
bool parse_string_into_int_set(const std::string& para, std::set<int>& value);
bool parse_string_into_uint_set(const std::string& para, std::set<uint32_t>& value);
bool parse_string_into_uint_unordered_set(const std::string& para, std::unordered_set<uint32_t>& value);
bool parse_string_into_uint64_set(const std::string& params, std::set<uint64_t>& value);
bool parse_string_into_int_vector(const std::string& para, std::vector<uint32_t>& value);
bool parse_string_into_uint64_vector(const std::string& para, std::vector<uint64_t>& value);
bool parse_common_str_into_uint64_vector(const char* the_string_to_split, std::vector<uint64_t>& value);
bool parse_string_into_string_vector(const std::string& para, std::vector<std::string>& value);
bool parse_string_into_string_set(const std::string& para, std::set<std::string>& value);
bool parse_string_into_string_vector_any_split_params(const std::string& para,
        std::vector<std::string>& value, char split_params);
bool parse_uint32_vector_into_string_withindex(const std::vector<uint32_t>& para, bsl::string& value);
bool parse_uint64_vector_into_string(const std::vector<uint64_t>& para, bsl::string& value);
bool parse_string_into_double_vector(const std::string& para, std::vector<double>& value);
bool parse_string_into_float_vector(const std::string& para, std::vector<float>& value);
bool build_mt_config(std::vector<int> & mt_vector, const std::string& mt_list);
bool is_mt_in_config(const std::vector<int> & mt_vector, int mt_id);
bool is_mt_in_config(const std::vector<std::string> & mt_vector, int mt_id);
bool is_mt_in_config(const std::vector<uint32_t> & mt_vector, int mt_id);
bool is_contain_prog_mt(const std::string& mt);
bool is_filter_id_in_config(const std::string& filter_id_list, uint32_t filter_id);
bool is_match_type_in_config(const std::string& match_type_list, int match_type);
bool is_trans_type_need_bs_bid(const std::string& trans_type_list, uint32_t trans_type);
bool is_size_info_in_config(const std::vector<std::pair<uint32_t, uint32_t> > & size_config,
        std::pair<uint32_t, uint32_t> & size_info);
uint32_t get_mt_id_by_image_type(uint32_t image_type);
bool is_vertical_video_mt(uint32_t mt_id);
bool is_prog_vertical_video_materiel(uint32_t etype);
bool is_horizontal_video_mt(uint32_t mt_id);
bool is_pass_poster_csid_check(int ad_type);
bool check_bt_format(const char* bt_str);
bool check_ut_format(const char* ut_str);
int replace_char_str(char* s,char replace_from,char replace_to);

void load_str_to_set(std::unordered_set<uint32_t>* desc, const char* str, char split_params = ',');

uint64_t set_media_id_by_userid(
    advt_data_t& adv_data,
    uint64_t cur_media_id,
    uint32_t wosid,
    float rand_prob);

static inline int convert_to_uint32(const char* str, uint32_t* value,
        uint32_t VALUE_MIN = 0, uint32_t VALUE_MAX = UINT32_MAX) {
    if (NULL == str || NULL == value) {
        CWARNING_LOG("convert_to_uint32 failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0] || '-' == str[0]) {
        // 这里单独判断负数的原因是: strtoul会转换负数(-1 -> 4294967295)
        CDEBUG_LOG("convert_to_uint32 failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    unsigned long val = strtoul(str, &endptr, 10);
    if ((ERANGE == errno && ULONG_MAX == val)       // overflow
            || (0 != errno && 0 == val)                 // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)                        // invalid character
            || (val < VALUE_MIN || val > VALUE_MAX)) {  // range
        CWARNING_LOG("convert_to_uint32 failed. "
                "errno[%d][%m], val[%lu][%u][%u], str[%p][%s], endptr[%p][%s].",
                errno, val, VALUE_MIN, VALUE_MAX, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<uint32_t>(val);

    return 0;
}

static inline int convert_to_uint64(const char* str, uint64_t* value,
        uint64_t VALUE_MIN = 0, uint64_t VALUE_MAX = UINT64_MAX) {
    if (NULL == str || NULL == value) {
        CWARNING_LOG("convert_to_uint64 failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0] || '-' == str[0]) {
        // 这里单独判断负数的原因是: strtoul会转换负数(-1 -> 4294967295)
        CDEBUG_LOG("convert_to_uint64 failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    unsigned long val = strtoul(str, &endptr, 10);
    if ((ERANGE == errno && ULONG_MAX == val)       // overflow
            || (0 != errno && 0 == val)                 // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)                        // invalid character
            || (val < VALUE_MIN || val > VALUE_MAX)) {  // range
        CWARNING_LOG("convert_to_uint64 failed. "
                "errno[%d][%m], val[%lu][%lu][%lu], str[%p][%s], endptr[%p][%s].",
                errno, val, VALUE_MIN, VALUE_MAX, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<uint64_t>(val);

    return 0;
}

static inline int convert_to_float(const char* str, float* value) {
    if (NULL == str || NULL == value) {
        CWARNING_LOG("convert_to_float failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0]) {
        CDEBUG_LOG("convert_to_float failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    float val = strtof(str, &endptr);
    if ((ERANGE == errno)                           // overflow or underflow
            || (0 != errno)                             // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)) {                     // invalid character
        CWARNING_LOG("convert_to_float failed. "
                "errno[%d][%m], val[%f], str[%p][%s], endptr[%p][%s].",
                errno, val, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<float>(val);

    return 0;
}

static inline int convert_to_double(const char* str, double* value) {
    if (NULL == str || NULL == value) {
        CWARNING_LOG("convert_to_double failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0]) {
        CDEBUG_LOG("convert_to_double failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    double val = strtod(str, &endptr);
    if ((ERANGE == errno)                           // overflow or underflow
            || (0 != errno)                             // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)) {                     // invalid character
        CWARNING_LOG("convert_to_double failed. "
                "errno[%d][%m], val[%lf], str[%p][%s], endptr[%p][%s].",
                errno, val, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<double>(val);

    return 0;
}

static inline uint32_t high_32bits(uint64_t value) {
    return static_cast<uint32_t>(value >> 32);
}

static inline uint32_t low_32bits(uint64_t value) {
    return static_cast<uint32_t>(value & 0xffffffff);
}

inline char *get_token(char *&str_begin, char delimiter) {
    if (str_begin == NULL) {
        return 0;
    }

    unsigned char *p = (unsigned char*)str_begin;
    unsigned char *p_end = (unsigned char*)str_begin;

    while (*p_end) {
        if (*p_end == delimiter) {
            break;
        }

        unsigned char first_byte = *p_end;
        unsigned char second_byte = *(p_end+1);
        if (first_byte >= 0x81 && first_byte <= 0xfe
                && second_byte >= 0x40 && second_byte <= 0xfe) {
            ++p_end;//汉字一次跳过两个char
        }
        ++p_end;
    }

    if (0 != *p_end) {
        *p_end = 0;
        str_begin = (char*)(p_end + 1);
    }
    else {
        str_begin = 0;
    }
    return (char*)p;
}

int _strcmp(const void* l, const void* r);
std::string format_timestamp(uint64_t ts);

int cat_all_expids(const control_header::ovlexp_t* ovlexp,
        char* outbuf, size_t size, char split_char);

const char* get_exp_route(control_header::lvlexp_t* ovl, const char* plat_name);
const char* get_exp_route(control_header::ovlexp_t* ovl, const char* plat_name);
const char* get_exp_route(control_header::ovlexp_t* ovl, const char* plat_name,
        const char* model_name);

class rt_string_t {
    char* buf;           /**<字符串指针*/
    int len;             /**<字符串长度*/
    int cur_idx;         /**<当前字符串下标*/
public:
    rt_string_t(char* p = NULL, int l = 0) {
        set_buf(p, l);
    }

    void set_buf(char* p, int l) {
        buf = p;
        len = l;
        cur_idx = 0;
        if (buf)
        { *buf = 0; }
    }

    void reset() {
        cur_idx = 0;
        if (buf)
        { *buf = 0; }
    }

    inline int append(const char* fmt, ...) {
        int ret = 0;
        if (cur_idx >= len - 1)
        { return 0; }
        va_list ap;
        va_start(ap, fmt);
        ret = vsnprintf(buf + cur_idx, len - cur_idx, fmt, ap);
        va_end(ap);
        if (ret >= len - cur_idx) {
            ret = len - cur_idx - 1;
            cur_idx = len;
        } else if (ret > 0) {
            cur_idx += ret;
        }
        return ret;
    }

    inline int length() {
        return cur_idx;
    }

    inline char* c_str() {
        return buf;
    }
};

template<typename T>
inline const char* array_items_to_string(const ::idl::vector<T>& array, char* buff, size_t buflen,
        const char* format, const char spliter)
{
    if (buflen == 0) {
        return NULL;
    }   

    if (array.size() == 0) {
        *buff = '\0';
        return ""; 
    }   

    char* ptr = buff;
    rt_string_t arr_str(ptr, buflen);
    for (size_t i = 0; i < array.size(); i++) {
        arr_str.append(format, array[i]);
        if (i != array.size() - 1) {
            arr_str.append("%c", spliter);
        }   
    }   

    return buff;
}

// 判断这个 char 是不是 GBK 编码的中文
inline bool is_chinese_char(char c) {
    return (c & 0x80);
}

template <typename T>
inline bool bit_true(const T& dst, const uint32_t& idx ) {
    return (dst >> idx) & 0x1;
}

template <typename T>
inline void set_bit(T& dst, const uint32_t& idx ) {
    dst |=  (0x1 << idx);
}

// 两个 char 连在一起，生成一个 int (用于生成一个汉字的 ID)
inline int concat_two_chars(unsigned char char1, unsigned char char2) {
    return (static_cast<unsigned int>(char1) << CHAR_BIT) | static_cast<unsigned int>(char2);
}

// 把字符串中的每个字符（中文则是两个字符）映射成一个整数集
static std::set<int> build_set_for_str_hash(const char* str) {
    std::set<int> set;
    if (str == NULL) {
        WRITE_LOG(UL_LOG_FATAL, "str is NULL.");
        return set;
    }
    int i = 0;
    int len = strlen(str);
    int hash = 0;
    while (i < len) {
        char c = str[i];
        if (is_chinese_char(c) && (i + 1 < len)) {
            hash = concat_two_chars(c, str[i + 1]);
            set.insert(hash);
            i += 2;
        } else {
            hash = static_cast<int>(c);
            set.insert(hash);
            i++;
        }
    }
    return set;
}

inline void del_interpunction(std::string &str) {
    str.erase(   
        remove_if(str.begin(), str.end(), static_cast<int(*)(int)>(&ispunct)),
            str.end());
    str.erase(
        remove_if(str.begin(), str.end(), static_cast<int(*)(int)>(&isspace)),
            str.end());
    int n = 0;
    int count = 0;
    unsigned char c1;
    unsigned char c2;
    setlocale(LC_ALL, "");
    while (n < str.size()) {
        count = mblen(&str[n], 2);
        if (count == 1) {
            str.erase(n, 1);
        }
        else
        {   
            if (n+1 == str.size()) {
                break;
            }
            c1 = (unsigned char)str[n];
            c2 = (unsigned char)str[n + 1];
            if (((c1 >= 0xa1 && c1 <= 0xa9) && (c2 >= 0xa1 && c2 <= 0xfe)) ||
                ((c1 >= 0xa8 && c1 <= 0xa9) && (c2 >= 0x40 && c2 <= 0xa0))) {
                str.erase(n, 2);
            }
            else {
                n += 2;
            }
        }
    }
}

inline std::set<int> get_text_hashset(const char * text) {
    std::set<int> title_set;
    if (text == NULL) {
        return title_set;
    }
    std::string t = text;
    del_interpunction(t);
    title_set = build_set_for_str_hash(t.c_str());
    return title_set;
}

inline double string_similarity(const char* title1, const char* title2) {
    if (title1 == NULL || title2 == NULL) {
        return 0.0;
    }
    std::set<int> title_set1 = build_set_for_str_hash(title1);
    std::set<int> title_set2 = build_set_for_str_hash(title2);

    std::vector<int> v_intersection;
    std::set_intersection(title_set1.begin(), title_set1.end(),
            title_set2.begin(), title_set2.end(),
            std::back_inserter(v_intersection));
    int avg_size = (title_set1.size() + title_set2.size()) / 2;
    if (avg_size == 0) {
        return 0.0;
    } 
        
    return static_cast<double>(v_intersection.size()) / avg_size;
}

inline double string_similarity_v2(char* title1, char* title2) {
    if (title1 == NULL || title2 == NULL) {
        return 0.0;
    }
    std::string t1 = title1;
    std::string t2 = title2;
    del_interpunction(t1);
    del_interpunction(t2);
   
    double similarity = string_similarity(t1.c_str(), t2.c_str());
    return similarity;
}

inline double string_similarity_v3(std::set<int>& title_set1, std::set<int>& title_set2) {
    if (title_set1.size() == 0 || title_set2.size() == 0) {
        return 0.0;
    }
    std::vector<int> v_intersection;
    std::set_intersection(title_set1.begin(), title_set1.end(),
            title_set2.begin(), title_set2.end(),
            std::back_inserter(v_intersection));
    int avg_size = (title_set1.size() + title_set2.size()) / 2;
    if (avg_size == 0) {
        return 0.0;
    } 
        
    return static_cast<double>(v_intersection.size()) / avg_size;
}
/**
 * @brief [内联] get_token_str() 函数在字符串中查找分隔字符串并切分
 *
 * @param str_begin [in/out] : char *&,字符'\0'不会被比较;输出分隔字符串后的指针;
 * @param delimiter [in]     : char *;分隔字符串;
 *
 * @return char*
 * @retval  成功返回原字符串指针str_begin; 失败不做任何改写,返回NULL
 * @note    本函数修改字符串str_begin内容;
 */
inline char *get_token_str(char *&str_begin, const char *delimiter)
{
    if (str_begin == NULL || delimiter == NULL) {
        return NULL;
    }
    char *p_start = str_begin;
    char *p_end = strstr(str_begin, delimiter);

    int delimiter_len = strlen(delimiter);
    if (delimiter_len > 0 && p_end != NULL) {
        *p_end = '\0';
        p_end += delimiter_len;
    }

    str_begin = p_end;

    return (char *)p_start;
}

inline uint64_t make_uint64(uint32_t high, uint32_t low) {
    return (static_cast<uint64_t>(high) << 32) | low;
}

inline int str_to_int_set(
    const char* conf_line, 
    char sep, 
    std::set<uint32_t> &target_set) 
{
    if (conf_line == NULL || conf_line[0] == '\0') {
        return 0;
    }
    try {
        for (base::StringSplitter s(conf_line, sep); s; ++s) {
            uint32_t value = 0;
            if (s.to_uint(&value) == 0) {
                target_set.insert(value);
            }
        }
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

static inline int str_to_float_vector(
        const char* vec_str,
        char sep,
        std::vector<float> &vec) {
    if (vec_str == NULL || vec_str[0] == '\0') {
        return 0;
    }

    try {
        for (base::StringSplitter s(vec_str, sep); s; ++s) {
            float value = 0;
            if (s.to_float(&value) == 0) {
                vec.emplace_back(value);;
            }
        }
    } catch (...) {
        CWARNING_LOG("convert str to float vec failed");
        return -1;
    }

    return 0;
}

static inline uint32_t rand_from_vector(const std::vector<uint32_t>& arr) {
    if (arr.empty()) {
        return INT_MAX;
    }
    return arr[rand() % arr.size()];
}

static const int MAX_SITE_LEN = 1024;

int uln_get_site(const char *url, char *buf, size_t buf_len);

bool is_sub_domain(const std::string & father, const std::string & child);

/********************************
*author:zhaohang01 20180603
*比较app_version 前缀
*appversion 为.分割的数字 fg:10.5.13.2
*0:前缀相等  -1:小于  1:大于
*l or r null return 0
*********************************/
int compare_app_version_prefex(const char* l, const char* r);

int trans2lower(const char *ori_str, rt_string_t & lower_str);

cm::Mobile_AppFlowType get_feedbes_acctype(const char *sdk_v);

// 判断是否是16进制char
bool is_hex_char(const char c);
// 从配置读入的转义字符不生效，对16进制ascii码进行转义
int convert_hex_ascii_str(const std::string& str, std::string& output);

// liucheng07
double vector_dot(const std::vector<double>* vec1, const std::vector<double>* vec2);
uint64_t csid_to_uint64(const std::string& csid);

double gauss ();
int get_random_index(uint32_t size);
double uniform ();
double gamma(uint64_t alpha);
double beta(uint64_t eshow, uint64_t click);

//hanyuxuan01
int encode_one_hot(uint32_t val, std::string val_list, std::vector<uint32_t>& vec);
double sigmoid(double val);
double normal();
double relu(double val);


// wangxuebin
std::string csid_to_uint64_str(const std::string& csid);

// creat sign from cstring
uint64_t get_creat_sign64(const char* buf);
uint32_t get_cur_day();
static inline bool get_cur_time(uint32_t * hour, uint32_t * min) {
    if (hour == nullptr || min == nullptr) {
        return false;
    }
    time_t tt = ::time(NULL);
    struct tm t_m{};
    ::localtime_r(&tt, &t_m);
    *hour = t_m.tm_hour;
    *min = t_m.tm_min;
    return true;
}

static inline bool check_nearline(const idl::vector<uint32_t>& nearline_type) {
    for (int i = 0; i < nearline_type.size(); ++i) {
        if (nearline_type[i] == 0) {
            CFATAL_LOG("nearline type[%d] is 0", i);
            return false;
        }
    }
    return true;
}

int toupper(char *s);
int add_params_to_url(bsl::string& url, const char* params);
int add_params_to_url(std::string& url, const std::string params);
// 这个不太规范，重写一下
int string_split(std::vector<std::string>& elements, const char *split_str, char sep, bool allow_empty_field = 0);
bool is_feed_ad_type(int ad_type);
bool is_pa_ad_type(int ad_type);
bool is_store_ad_type(int ad_type);
bool is_estore_ad_type(int ad_type);
bool is_gd_ad_type(int ad_type);
uint32_t get_mt_from_etype(bool is_program_download_mt, uint32_t etype);
uint32_t get_etype_from_mt(uint32_t mt_id);

bool parse_string_to_list(const std::string& raw_str, std::vector<uint32_t>& res);
//统计gbk字符串长度
int gbk_str_length(const std::string str_gbk);
// gdb转utf8
std::string gbk_to_utf8(const std::string &src);
//按要求使用trunc_replace_num个“.”符号截断gbk字符串超出trunc_top_num的部
std::string gbk_str_trunc(const std::string str_gbk, uint32_t trunc_top_num, int trunc_replace_num);
// 按pair.second 从低到高排序
bool tag_priority_compare(pair<uint64_t, uint32_t> const & left, pair<uint64_t, uint32_t> const & right);

const im::fugue::ItemGroup* advlist_to_item_group(adv_list_t* advlist);

static inline int str_to_str_array(
    const std::string& conf_line, const char sep,
    std::vector<std::string>& array) {
    if (conf_line.empty()) {
        CDEBUG_LOG("str_to_str_array error. param is null");
        return -1;
    }
    for (base::StringSplitter s(conf_line.c_str(), sep); s; ++s) {
        array.push_back(std::string(s.field(), s.length()));
    }
    return 0;
} 

// 线程安全内存池分配的string buffer
inline char* g_string_buffer(int cap) {
    char* s = (char*)im::GlobalMempool::instance()->malloc(cap);
    s[0] = 0;
    return s;
}

inline uint32_t get_timestamp() {
    time_t rawtime;
    return (uint32_t)::time(&rawtime);
}

int string_copy(char* dest, int dest_len, const char* src, int src_len);
int string_copy(char* dest, int dest_len, const char* src);

// huanghaixin01, 架构融合新增
uint32_t hamming_sim(uint64_t d1, uint64_t d2);
// 将char* 小写变大写
void CharToUpperASCII(char* str);
void CharToLowerASCII(char* str);
// murmurhash sign64
uint64_t create_sign64(const void* src, int len);
// '\0'结尾字符串可以直接调用此接口
uint64_t create_sign64(const void* src);
uint64_t create_sign64(const std::string& src);

uint64_t create_sign_fs64(const std::string& src);
uint64_t create_sign_fs64(const std::string& src1, uint64_t src2);
uint64_t create_sign_fs64(uint64_t src1, uint64_t src2);
uint64_t create_sign_fs64(const std::string& src1, uint64_t src2, uint64_t src3);

std::string expand_key(const std::string& key, int index);
int get_expand_index(const char* expand_key, base::StringPiece* base_key = NULL);
int get_cmatch_by_src(uint32_t& cmatch, const uint32_t& src);

int json_escape(const char* src, int src_len, char* desc, int desc_len);
int json_decode(char* src, char replace_from = '\0', char replace_to = '\0');
int url_encode(const char* src, int src_len, char* desc, int desc_len);
int url_escape(const char* src, int src_len, char* desc, int desc_len);
int url_unescape(const char* src, char* desc, int desc_len);
// 截断GBK字符串，并且避免截断乱码
int truncate_gbk(char *s, int left);
int truncate_gbk(std::string &s, int left);

//HMAC_SHA256加密算法
bool gen_hmac_sha256(const std::string& data, const std::string& key, std::string &out);
//rsa算法加密
bool gen_RSA_str(const std::string& data, const std::string& private_key, std::string &out);

// suweidong, 推荐理由通用
class advt_data_t;

bool rec_reason_freq_control(
    im::remix::QueryContext *q_ctx, 
    advt_data_t& adv_data,
    std::set<uint64_t>& freq_control_set,
    const std::string& reason);
bool compare_condition(
        advt_data_t& adv_data,
        std::vector<std::string>& reason_conditions,
        uint32_t condition_idx,
        const char* user_info);
uint64_t gen_str_sign(const std::string& str_val);
int get_recreason_eshow_clk_conv(
    advt_data_t& adv_data,
    std::vector<std::string>& candidate_list,
    dict::RecReasonThompsonDataDict& thompson_data_res,
    std::vector<thompson_opt_info_t>& thompson_opt_info_list);
int recreason_epsilon_opt(std::vector<bool>& cold_boot, int idx, int material_info_size, double epsilon);
uint64_t change_stage_id_from_intent(uint64_t invest_will);
uint64_t add_uas_stage_to_invest_will(uint64_t old_stage_id, uint64_t invest_will);
uint64_t add_uas_asset_to_invest_will(uint64_t old_asset_id);

base::StringPiece get_domain(const char* url);

// ailisi
int get_srcid_text_eshow_clk_conv(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        const feed::feedas::new_dict::z::SrcidCallToActionThompsonDataDict::V*& newstyle_info_res);
int main_text_thompson_opt(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        std::string& select_mt_json);
        
// url util，定义url常用操作
class URLUtil {
public:
    static void append_attr(std::string& src_url, const std::string& key, const std::string& value);
    static void append_attr(std::string& src_url, const char* key, const char* value);
};

static char* sprintf_string(size_t size, const char* format, ...) {
    char* buffer = (char*)im::GlobalMempool::instance()->malloc(size);
    if (buffer == NULL) {
        return NULL;
    }

    va_list args;
    va_start(args, format);
    int ret = vsnprintf(buffer, size, format, args);
    va_end(args);

    if (ret < 0) {
        return NULL;
    } else if ((size_t)ret >= size) { // 出错或者buffer太小
        CWARNING_LOG("vsnprintf, real size[%d] exceed limit[%zu]", ret, size);
        return NULL;
    }

    return buffer;
}

// 度小店获取非空 target_url
const std::string BLANK_DXD_TARGET_URL = "https://cover.baidu.com/cover/blank";
std::string get_noblank_target_url(advt_data_t* adv);
// 产生bd_vid
void generate_bdvid_v2(ThreadData& td, advt_data_t& adv_data, std::string& bd_vid_str);
// 产生bd_bxst
void generate_bdbxst_v2(ThreadData& td, advt_data_t& adv_data, std::string& bd_bxst_str);

int multichar_split(const std::string_view& ori_str,
            const std::string_view& sep, std::vector<std::string>* result);
            
bool is_inheritor(const advt_data_t* adv);
bool is_ocpc(const advt_data_t* adv);
bool is_ocpm(const advt_data_t* adv);

// xujiaheng01
bool is_wechat_miniapp(const advt_data_t* const adv);
void get_redis_reply_text(const baidu::rpc::RedisReply &reply, std::string &str);
void replace_title_wildcard(
    std::string& title, 
    const std::string& desc, 
    const std::string& wildcard);
void replace_title_wildcard(
        std::string in_title,
        std::string& out_title,
        std::string& desc,
        const char*& wildcard);

void insert_deviceid_to_map(ThreadData& td, std::map<bsl::string, uint32_t>* contain, 
    const bsl::string &prefix, uint32_t device_id_bits, uint32_t value);

void iaa_fill_redis_key(ThreadData& td, RedisHelper* p_redis, 
        const feed::feedas::new_dict::z::BuySellRedisInfo::V* _redis_ptr, 
        const char* app_sid, const char* prefix, const char* redis_type,
        uint32_t redis_index);


template <class _Fn>
void iaa_fill_redis_key_v2(IaaRedis* p_redis,
        const std::map<std::pair<bsl::string, advt_data_t*>, uint32_t> &container,
        std::vector<std::vector<advt_data_t*>>* recorder, _Fn fn) {
    bsl::string* last_str = nullptr;
    if (p_redis == nullptr || !p_redis->get_status()) {
        return;
    }
    for (auto &[_pair, key_ttl]: container) {
        p_redis->redis_keys.emplace(_pair.first, key_ttl);
        if (last_str == nullptr || last_str->compare(_pair.first) != 0) {
            recorder->emplace_back(std::vector<advt_data_t*>());
            last_str = &_pair.first;
        }
        (*recorder)[recorder->size() - 1].emplace_back(_pair.second);
    }
    p_redis->read_redis(recorder, fn);
}

// 金额转字符
template <class _Ty>
typename std::enable_if<std::is_integral_v<_Ty> || std::is_floating_point_v<_Ty> >::type
amount2str(char* output, _Ty value) {
    float diff = std::abs(value - std::round(value));
    if (diff < 0.01) {
        snprintf(output, NORMAL_BUFFER_LEN, "%d", static_cast<int>(std::round(value)));
    } else if (diff < 0.1) {
        snprintf(output, NORMAL_BUFFER_LEN, "%.1f", value);
    } else {
        snprintf(output, NORMAL_BUFFER_LEN, "%.2f", value);
    }
}

std::string gen_apk_sign(advt_data_t* adv, const ThreadData& td);
bool enable_filter_adv_backward(advt_data_t* adv, const ThreadData& td, uint32_t filter_id);

advt_data_t* find_top_adv(adv_list_t* advlist);

// 打印字符串，出错则退出
#define STRING_PRINT_RETURN(dest, size, format, args...) \
    do { \
        int ret = snprintf(dest, size, format, ##args); \
        if (ret < 0 || ret >= size) { \
            CWARNING_LOG("sprintf to " #dest " failed"); \
            return -1; \
        } \
    } while (0)

#define STRING_POOL(q_ctx, size, format, args...) \
    sprintf_string(size, format, ##args)

#define STRING_POOL_RETURN(q_ctx, param, size, format, args...) \
    char* param = STRING_POOL(q_ctx, size, format, ##args); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " is mempool failed"); \
        return -1; \
    }

#define STRING_COPY_RETURN(dest, dest_len, src) \
    do { \
        int copy_len = string_copy(dest, dest_len, src); \
        if (copy_len < 0) { \
            CWARNING_LOG("sprintf to " #dest " failed"); \
            return -1; \
        } \
    } while (0)

#define STRING_COPY_RETURN_WITH_LEN(dest, dest_len, src, src_len) \
    do { \
        int copy_len = string_copy(dest, dest_len, src, src_len); \
        if (copy_len < 0) { \
            CWARNING_LOG("sprintf to " #dest " failed"); \
            return -1; \
        } \
    } while (0)

#define STRING_POOL_CONTINUE(q_ctx, param, size, format, args...) \
    char* param = STRING_POOL(q_ctx, size, format, ##args); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " is mempool failed"); \
        continue; \
    }

#define STRING_POOL_COPY_RETURN(q_ctx, param, size, src) \
    char* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, char, size); \
    STRING_COPY_RETURN(param, size, src);

#define STRING_POOL_COPY_RETURN_WITH_LEN(q_ctx, param, size, src, src_len) \
    char* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, char, size); \
    STRING_COPY_RETURN_WITH_LEN(param, size, src, src_len);

#define RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size) \
    REQ_RP(q_ctx)->create_array<TYPE>(size)

#define RESOURCE_POOL_CREATE_ARRAY_RETURN(q_ctx, param, TYPE, size) \
    TYPE* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        return -1; \
    }

#define RESOURCE_POOL_CREATE(q_ctx, TYPE) \
        REQ_RP(q_ctx)->createp<TYPE>()

#define RESOURCE_POOL_CREATE_ARG1(q_ctx, TYPE, arg1) \
        REQ_RP(q_ctx)->createp<TYPE>(arg1)

#define RESOURCE_POOL_CREATE_RETURN(q_ctx, param, TYPE) \
    TYPE* param = RESOURCE_POOL_CREATE(q_ctx, TYPE); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        return -1; \
    }

#define RESOURCE_POOL_CREATE_CONTINUE(q_ctx, param, TYPE) \
    TYPE* param = RESOURCE_POOL_CREATE(TYPE); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        continue; \
    }

#define RESOURCE_POOL_CREATE_ARG1_RETURN(q_ctx, param, TYPE, arg1) \
    TYPE* param = RESOURCE_POOL_CREATE_ARG1(q_ctx, TYPE, arg1); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        return -1; \
    }

#define RESOURCE_POOL_CREATE_ARG1_CONTINUE(q_ctx, param, TYPE, arg1) \
    TYPE* param = RESOURCE_POOL_CREATE_ARG1(q_ctx, TYPE, arg1); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        continue; \
    }

#define RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size) \
        REQ_RP(q_ctx)->create_array<TYPE>(size)

#define RESOURCE_POOL_CREATE_ARRAY_RETURN(q_ctx, param, TYPE, size) \
    TYPE* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        return -1; \
    }

#define RESOURCE_POOL_CREATE_ARRAY_CONTINUE(q_ctx, param, TYPE, size) \
    TYPE* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        continue; \
    }

#define RESOURCE_POOL_CREATE_ARRAY_RETURN_NULL(q_ctx, param, TYPE, size) \
    TYPE* param = RESOURCE_POOL_CREATE_ARRAY(q_ctx, TYPE, size); \
    if (param == NULL) { \
        CWARNING_LOG("create " #param " in resource pool failed"); \
        return NULL; \
    }

static const char* FETE_TRACE_REQUEST = "FETE_TRACE_REQUEST";
static const char* FETE_TRACE_RESPONSE = "FETE_TRACE_RESPONSE";

void print_fete_trace_log(const uint64_t sid,
                          const char* module,
                          const char* type,
                          const google::protobuf::Message* message,
                          int shard = -1);

void write_rpc_empty_response(baidu::rpc::ClosureGuard* closure_guard,
                              baidu::rpc::NsheadMessage* response,
                              feedas_feed::asp_res_t* asp_res_idl,
                              itp::res_writer_t<feedas_feed::asp_res_t>* asp_res_writer,
                              uint32_t time_sign,
                              char* id_list_buf,
                              uint32_t sid);

template <typename idl_interface>
void print_fete_trace_log_for_itp(const uint64_t sid,
                                  const char* module,
                                  const char* type,
                                  idl_interface* message) {
    if (module == nullptr || type == nullptr || message == nullptr) {
        return;
    }

    const int MAX_DEBUG_LEN = 20 * 1024 * 1024;

    char* buf = new char[MAX_DEBUG_LEN];
    try {
        //json格式打印
        compack::Buffer debug_buf(buf, MAX_DEBUG_LEN);
        compack::JsonFormatter<compack::Buffer> formatter(true);
        std::stringstream stream;

        message->save(&debug_buf);
        formatter.format(debug_buf, &stream);
        std::string data = stream.str();
        com_writelog(type, "{\"sid\":\"%016lx\",\"module\":\"%s\"}\x01\x01%s",
                     sid, module, data.c_str());
    } catch (...) {
        CWARNING_LOG("failed to trans module[%s] type[%s] shard[%d] message to json", module, type, -1);
    }

    delete[] buf;
}

bool trade_tag_seek_dict(ThreadData& td, advt_data_t* adv, const std::function<bool(uint32_t, uint32_t)>& func);
}
}

#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_UTILS_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
