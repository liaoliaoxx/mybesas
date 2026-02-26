#ifndef TOOLS_H_INCLUDED
#define TOOLS_H_INCLUDED

#include "ul_net.h"
#include "el_common.h"
#include "im_common.h"
//By qa in 2010.4.27
#include <ul_thr.h>
#include "imas_def.h"
#include <sstream>
#include <vector>
#include <string>
#include "im_strrep.h"
#include "ul_ccode.h"
#include "xbox_client.h"

#define IMAS_EXCEPT_NORET()    \
    catch(const bsl::Exception &cre) {    \
        WRITE_LOG(UL_LOG_FATAL, "bsl except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_FATAL, "bsl except stack:%s", cre.stack());    \
    }catch(const std::exception &cre) {    \
        WRITE_LOG(UL_LOG_FATAL, "std except msg:%s", cre.what());    \
    }catch(...) {    \
        WRITE_LOG(UL_LOG_FATAL, "other except");    \
    }

#define IMAS_EXCEPT_WARNING_NORET()    \
    catch (const bsl::Exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except stack:%s", cre.stack());    \
    } catch (const std::exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "std except msg:%s", cre.what());    \
    } catch (...) {    \
        WRITE_LOG(UL_LOG_WARNING, "other except");    \
    }

#define IMAS_EXCEPT_CATCH(_ret_val_)    \
    catch(const bsl::Exception &cre) {    \
        WRITE_LOG(UL_LOG_FATAL, "bsl except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_FATAL, "bsl except stack:%s", cre.stack());    \
        return _ret_val_;    \
    }catch(const std::exception &cre) {    \
        WRITE_LOG(UL_LOG_FATAL, "std except msg:%s", cre.what());    \
        return _ret_val_;    \
    }catch(...) {    \
        WRITE_LOG(UL_LOG_FATAL, "other except");    \
        return _ret_val_;    \
    }

#define IMAS_EXCEPT_CATCH_WARNING(_ret_val_)    \
    catch(const bsl::Exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except stack:%s", cre.stack());    \
        return _ret_val_;    \
    }catch(const std::exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "std except msg:%s", cre.what());    \
        return _ret_val_;    \
    }catch(...) {    \
        WRITE_LOG(UL_LOG_WARNING, "other except");    \
        return _ret_val_;    \
    }

#define IMAS_EXCEPT_CATCH_WARNING_LOG(_ret_val_, fmt, args...)    \
    catch (const bsl::Exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_WARNING, "bsl except stack:%s", cre.stack());    \
        WRITE_LOG(UL_LOG_WARNING, fmt, ##args);   \
        return _ret_val_;    \
    } catch (const std::exception &cre) {    \
        WRITE_LOG(UL_LOG_WARNING, "std except msg:%s", cre.what());    \
        WRITE_LOG(UL_LOG_WARNING, fmt, ##args);   \
        return _ret_val_;    \
    } catch (...) {    \
        WRITE_LOG(UL_LOG_WARNING, "other except");    \
        WRITE_LOG(UL_LOG_WARNING, fmt, ##args);   \
        return _ret_val_;    \
    }
//-------------------------------------------------
//define ovlexp register
//无论gflags是否打开，都必须注册，才能保证每次thrd_init时候，将所有的值从proc_val copy到 thrd_val正常使用
#define OVLEXP_REG_PARAM(rtparam, confname)    \
    if(rtparam.register_conf_param(confname) < 0)\
    {\
        WRITE_LOG(UL_LOG_FATAL, "ovlexp register conf[%s] failed", confname);\
    }\
 
//merge OVLEXP && REGCFG API
#define OVLEXP_REGCFG_FLOAT(cf, confname, rtparam, fallback)    \
    do{\
        REGCFG_FLOAT(cf, confname, &rtparam, fallback);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_FLOAT_R(cf, confname, rtparam, fallback, range_min, range_max)    \
    do{\
        REGCFG_FLOAT_R(cf, confname, &rtparam, fallback, range_min, range_max);  \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_INT(cf, confname, rtparam, fallback)    \
    do{\
        REGCFG_INT(cf, confname, &rtparam, fallback);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_DOUBLE(cf, confname, rtparam, fallback)    \
    do{\
        REGCFG_DOUBLE(cf, confname, &rtparam, fallback);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_UINT(cf, confname, rtparam, fallback)    \
    do{\
        REGCFG_UINT(cf, confname, &rtparam, fallback);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_UINT_R(cf, confname, rtparam, fallback, range_min, range_max)    \
    do{\
        REGCFG_UINT_R(cf, confname, &rtparam, fallback, range_min, range_max);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

#define OVLEXP_REGCFG_LONG(cf, confname, rtparam, fallback)    \
    do{\
        REGCFG_LONG(cf, confname, &rtparam, fallback);    \
        OVLEXP_REG_PARAM(rtparam, confname);    \
    }while(0);

//END

#define PROTOBUF_REPEATED_FIELD_TO_STRING(repeatedPtrField, fieldName, stdString, delim) \
    do {    \
        int size = (repeatedPtrField).size(); \
        std::stringstream formatter; \
        for (int idx = 0; idx < size; idx++) {  \
            formatter << (repeatedPtrField).Get(idx).fieldName() << delim;    \
        }   \
        formatter >> stdString;   \
    }while(0)



/**
* @brief router string 结构
*
*/
class rt_string_t {
    char* buf;           /**<字符串指针*/
    int len;             /**<字符串长度*/
    int cur_idx;         /**<当前字符串下标*/
public:

    /**
     * @brief
     * 构造函数
     * @param [in/out] p   : char*
     * @param [in/out] l   : int
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:55
    **/
    rt_string_t(char* p = NULL, int l = 0) {
        set_buf(p, l);
    }


    /**
     * @brief
     * 析构函数
     * @param [in/out] p   : char*
     * @param [in/out] l   : int
     * @return  void
     * @retval
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:53
    **/
    void set_buf(char* p, int l) {
        buf = p;
        len = l;
        cur_idx = 0;
        if (buf)
        { *buf = 0; }
    }

    /**
     * @brief
     * 重置
     * @return  void
     * @retval
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:52
    **/
    void reset() {
        cur_idx = 0;
        if (buf)
        { *buf = 0; }
    }

    /**
     * @brief
     * 添加字符串
     * @param [in/out] fmt   : char*
     * @return  int
     * @retval
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:51
    **/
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

    /**
     * @brief
     * 获取长度
     * @return  int
     * @retval
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:50
    **/
    inline int length() {
        return cur_idx;
    }


    /**
     * @brief
     * 获取字符串指针
     * @return  char*
     * @retval
     * @see
     * @author sunyongyi
     * @date 2009/05/22 11:48:48
    **/
    inline char* c_str() {
        return buf;
    }
};

inline const char* null_to_text(const char* p_str)
{
    return p_str == NULL ? "" : p_str;
}

inline const char* get_ip(int fd, char* ipstr, size_t len)
{
    if (INET_ADDRSTRLEN > len) {
        return "";
    }

    in_addr in;
    sockaddr_in addr;
    socklen_t addr_len = sizeof(sockaddr_in);
    int ret;
    ret = ul_getpeername(fd, (sockaddr*)&addr, &addr_len);
    if (ret < 0) {
        WRITE_LOG(UL_LOG_WARNING, "getpeername failed, errno=%m");
        return "";
    }
    in.s_addr = addr.sin_addr.s_addr;
    if (inet_ntop(AF_INET, &in, ipstr, INET_ADDRSTRLEN) != NULL) {
        //在ipstr末尾加0，保证字符串打印等
        ipstr[INET_ADDRSTRLEN - 1] = 0;
        return ipstr;
    } else {
        WRITE_LOG(UL_LOG_WARNING, "get ip failed, errno=%m");
        return "";
    }
}

inline int get_host_ip(int fd, uint32_t* host_ip) {
    if (fd < 0) {
        WRITE_LOG(UL_LOG_WARNING, "fd[%d] is smaller than 0", fd);
        return -1;
    }

    if (host_ip == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "the point of host_ip is NULL");
        return -1;
    }

    sockaddr_in addr;
    socklen_t addr_len = sizeof(sockaddr_in);
    int ret = ul_getsockname(fd, (sockaddr*)&addr, &addr_len);
    if (ret < 0) {
        WRITE_LOG(UL_LOG_WARNING, "getsockname failed, errno=%m");
        return -1;
    }

    *host_ip = ntohl((uint32_t)addr.sin_addr.s_addr); 
    return 0;
}

template<typename T>
inline const char* array_items_to_string(int array_size, T* array, char* buff, size_t buflen,
        const char* format, const char spliter)
{
    if (buflen == 0) {
        return NULL;
    }

    if (array_size == 0) {
        *buff = '\0';
        return "";
    }

    char* ptr = buff;
    rt_string_t arr_str(ptr, buflen);
    for (int i = 0; i < array_size; i++) {
        arr_str.append(format, array[i]);
        if (i != array_size - 1) {
            arr_str.append("%c", spliter);
        }
    }

    return buff;
}

template<typename T>
inline const char* array_items_to_string(const std::vector<T>& array, char* buff, size_t buflen,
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

#include "el_container.h"

class imas_dedup_key_t {
public:
    u_int32 sign1;
    u_int32 sign2;
    u_int32 sign3;

public:
    bool operator == (const imas_dedup_key_t& p) const {
        if (p.sign1 != sign1) {
            return false;
        }

        if (p.sign2 != sign2) {
            return false;
        }

        if (p.sign3 != sign3) {
            return false;
        }

        return true;
    }
};
typedef HashTemplate<imas_dedup_key_t, bool> imas_userid_dedupdict_t;

inline bool is_userid_dedup(const imas_dedup_key_t& key, imas_userid_dedupdict_t* dict)
{
    if (dict->find(key) != dict->end()) {
        return true;
    } else {
        if (0 > dict->insert(key, false)) {
            WRITE_LOG(UL_LOG_WARNING, "fail to add node to dedup dict!");
        }

        return false;
    }
}

inline bool check_userid(const imas_dedup_key_t& key, imas_userid_dedupdict_t* dict)
{
    if (dict->find(key) != dict->end()) {
        return true;
    } else {
        return false;
    }
}

inline char* rt_strncpy(char* dest, const char* src, size_t n)
{
    *dest = 0;
    snprintf(dest, n, "%s", src);
    return dest;
}

inline bool is_empty_str(const char* str)
{
    return (NULL == str) || ('\0' == str[0]);
}

inline char* rt_trim_str(char* str)
{
    char* p = str;
    char* p1;
    if (is_empty_str(str))
    { return str; }
    p1 = p + strlen(str) - 1;
    while (*p && isspace(*p)) { p++; }
    while (p1 >= p && isspace(*p1)) { *p1-- = '\0'; }
    if (p == str)
    { return str; }
    p1 = str;
    while (*p != '\0') { *p1++ = *p++; }
    *p1 = '\0';
    return str;
}

inline int get_info_by_key(const char* str, const char* key, char* value, int val_len,
        char delim)
{ 
     if (!str || !key || !value || val_len <= 0) {
        WRITE_LOG(UL_LOG_WARNING, "get_info_by_key parameter error");
        return -1;
    }

    char* p = (char*)strstr(str, key);
    if (p == NULL) {
        WRITE_LOG(UL_LOG_DEBUG, "not find key[%s] in str[%s]", key, str);
        return -1;
    }

    p = p + strlen(key);

    int i = 0;
    while (p && *p != '\0' && *p != delim && i < val_len - 1) {	//最后一个字节用作'\0'
        value[i] = *p;
        p++;
        i++;
    }
    value[i] = '\0';
    WRITE_LOG(UL_LOG_DEBUG, "find key[%s] in str[%s] value[%s]", key, str, value);
    return 0;
}

inline int trans_to_gbk(char* psrc, char* pdes, int destlen)
{ 
    if (psrc == NULL || pdes == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "param is NULL");
        return -1;
    }

    if (strlen(psrc) <= 0) {
        return 0;
    }
 
    char decode_str[IMAS_LINE_SIZE] = {0};
    if (im_url_decode(decode_str, sizeof(decode_str), psrc) == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "im_url_decode[%s] fail", psrc);
        return -1;
    }
    int ret = ul_utf8_to_gbk(pdes, destlen, decode_str);
    if (ret < 0) {
        WRITE_LOG(UL_LOG_WARNING, "ul_utf8_to_gbk fail");
        return -1;
    }

    return 0;
}

inline int rt_parse_str_list(char* p_list, const int list_size,
        const int item_size, char* p_content, const char delim)
{
    if (0 >= list_size || NULL == p_content ||  NULL == p_list) {
        return -1;
    }

    if ('\0' == p_content[0]) {
        return 0;
    }

    int token_cnt = 0;
    char* tmp_ptr = p_content;
    char* start_ptr = NULL;
    while ((start_ptr = get_token(tmp_ptr, delim)) != NULL && token_cnt < list_size) {
        rt_strncpy(&p_list[token_cnt * item_size], start_ptr, item_size);
        rt_trim_str(&p_list[token_cnt * item_size]);
        if (p_list[token_cnt * item_size] == '\0')
        { continue; }
        token_cnt ++;
    }
    return token_cnt;
}

// 和v1的区别是,类似一个字符串1-2-3-4,如果list_size=3,会被解析为1,2,3-4
inline int rt_parse_str_list_v2(char* p_list, const int list_size,
        const int item_size, char* p_content, const char delim)
{
    if (0 >= list_size || NULL == p_content ||  NULL == p_list) {
        return -1;
    }

    if ('\0' == p_content[0]) {
        return 0;
    }

    int token_cnt = 0;
    char* tmp_ptr = p_content;
    char* start_ptr = NULL;
    while (token_cnt < (list_size -1) && (start_ptr = get_token(tmp_ptr, delim)) != NULL) {
        rt_strncpy(&p_list[token_cnt * item_size], start_ptr, item_size);
        rt_trim_str(&p_list[token_cnt * item_size]);
        if (p_list[token_cnt * item_size] == '\0')
        { continue; }
        token_cnt++;
    }

    if (start_ptr != NULL && tmp_ptr != NULL) {
        rt_strncpy(&p_list[token_cnt * item_size], tmp_ptr, item_size);
        rt_trim_str(&p_list[token_cnt * item_size]);
        if (p_list[token_cnt * item_size] != '\0') {
            token_cnt++;
        }
    }

    return token_cnt;
}

/*
inline static long time_diff(const struct timeval& s, const struct timeval& e)
{
    return (e.tv_sec - s.tv_sec) * 1000000 + e.tv_usec - s.tv_usec;
}
*/

/*
 * @brief       毫秒级的时间差, 会四舍五入
 */
/*
inline static long time_diff_ms(const timeval& s, const timeval& e)
{
    long tmp = time_diff(s, e);
    return tmp % 1000 < 500 ? tmp / 1000 : (tmp / 1000 + 1);
}
*/

/**
* @brief
* 对“<” “>” “&”这三个符号转义为“&lt;”,“&gt;”, “&amp;”
*
**/
inline int encode_htmlspecialchars(char* const str, int len_limit)
{
    if (str == NULL || len_limit <= 0) {
        return -1;
    }
    int ret = 0;
    int replaced_times = 0;

    // 转义 &
    ret = im_strrep::strstr_rep(str, SPEC_AND_SYM, HTML_SPEC_AND_SYM, len_limit);// &需最先转义
    replaced_times += ret > 0 ? ret : 0;

    // 转义 <
    ret = im_strrep::strstr_rep(str, SPEC_LT_SYM, HTML_SPEC_LT_SYM, len_limit);
    replaced_times += ret > 0 ? ret : 0;

    // 转义 >
    ret = im_strrep::strstr_rep(str, SPEC_GT_SYM, HTML_SPEC_GT_SYM, len_limit);
    replaced_times += ret > 0 ? ret : 0;

    return replaced_times;
}

/**
* @brief
* 将"&lt;"、"&gt;"、"&amp"解码为"<"、">"、"&"
*
**/
inline int decode_htmlspecialchars(char* const str, int len_limit)
{
    if (str == NULL || len_limit <= 0) {
        return -1;
    }
    int ret = 0;
    int replaced_times = 0;

    // 转义&lt;
    ret = im_strrep::strstr_rep(str, HTML_SPEC_LT_SYM, SPEC_LT_SYM, len_limit);
    replaced_times += ret > 0 ? ret : 0;

    // 转义&gt;
    ret = im_strrep::strstr_rep(str, HTML_SPEC_GT_SYM, SPEC_GT_SYM, len_limit);
    replaced_times += ret > 0 ? ret : 0;

    // 转义&amp;
    ret = im_strrep::strstr_rep(str, HTML_SPEC_AND_SYM, SPEC_AND_SYM, len_limit);
    replaced_times += ret > 0 ? ret : 0;

    return replaced_times;
}

void split_string_using_substr(const std::string str,
                               const std::string sub,
                               std::vector<std::string>* v);

// 直接使用gen_uint64_key_fmt(key, str) 可能导致core，需要用gen_uint64_key_fmt(key,"%s",str)
inline int gen_uint64_key_fmt(uint64_t& uint64_key, const char* fmt, ...) {
    if (fmt == NULL) {
        return -1;
    }
    va_list ap;
    va_start(ap, fmt);
    if (xbox::KeyList::format_key(fmt, ap, &uint64_key) < 0) {
        va_end(ap);
        return -1;
    }
    va_end(ap);

    return 0;
}

inline int gen_uint64_key(uint64_t& uint64_key, const char* str) {
    if (str == NULL) {
        return -1;
    }
    return gen_uint64_key_fmt(uint64_key, "%s", str);
}

void set_suicide_timeout(int timeout);

void suicide();

// @brief:字符串分割函数
// @param[in] src: 待分隔字符串
// @param[in] det: 分隔符
// @param[in] count: 最多分割多少份
// @param[out] ret: 分割后的结果
// @return: 成功返回0，失败返回-1
int split_to_vector_string(const bsl::string& src, 
        const bsl::string& det, 
        unsigned int count, 
        std::vector<bsl::string> &ret);

#endif /* ! TOOLS_H_INCLUDED */

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
