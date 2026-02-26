#ifndef  STUB_JSON_GETTER_H_
#define  STUB_JSON_GETTER_H_

#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include "bsl/var/Int32.h"
#include "bsl/var/IVar.h"
#include "bsl/pool/bsl_xcompool.h"
#include "bsl/ResourcePool.h"
#include "bsl/var/JsonDeserializer.h"
#include "bsl/pool/bsl_xmempool.h"
#include "compack/buffer.h"
#include "compack/compack.h"
#include "mcpack_idl.h"
#include "el_common.h"
#include <im_common.h>
#include "bsl/var/GbkJsonDeserializer.h"

namespace jgt {

class JsonGet {
public:
    JsonGet() {
        p_pool = new(std::nothrow) bsl::xcompool();
        p_pool->create(1 << 20);
        p_rp = new(std::nothrow) bsl::ResourcePool(*p_pool);
        jd = new(std::nothrow) bsl::var::GBKJsonDeserializer(*p_rp);
    }
    ~JsonGet() {
        if (jd) {
            delete jd;
        }
        if (p_rp) {
            delete p_rp;
        }
        if (p_pool) {
            delete p_pool;
        }
    }

    bsl::var::IVar& setjson(const char* line, int& ret) {
        if (line == NULL || line[0] == 0) {
            WRITE_LOG(UL_LOG_WARNING, "setjson get wrong param.");
            ret = -1;
            return bsl::var::Null::null;
        }
        try {
            ret = 0;
            return jd->deserialize(line);
        } catch (bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "setjson failed at line[%s],err_msg:%s.", line, e.what());
            ret = -1;
            return bsl::var::Null::null;
        }
        ret = -1;
        WRITE_LOG(UL_LOG_WARNING, "Can't get here.");
        return bsl::var::Null::null;
    }

    template <typename T> int get_value(const char* path, T& leftv, bsl::var::IVar& _res_ivar) {
        strncpy(_tmp, path, MAX_PATH_LEN);
        _tmp[MAX_PATH_LEN - 1] = 0;

        //generate path info
        bzero(&_path_info, sizeof(_path_info));
        parse_path_to_array(_tmp, _path_info);
        build_cur_path(_path_info, _path_info.cur_level);

        //get value
        return _get_by_path<T>(_path_info, leftv, _res_ivar);
    }

    int get_array_size(const char* path, bsl::var::IVar& _res_ivar) {
        strncpy(_tmp, path, MAX_PATH_LEN);
        _tmp[MAX_PATH_LEN - 1] = 0;

        //generate path info
        bzero(&_path_info, sizeof(_path_info));
        parse_path_to_array(_tmp, _path_info);
        build_cur_path(_path_info, _path_info.cur_level);

        return _get_array_size(_path_info, _res_ivar);
    }

    static const int MAX_VPATH_LEVEL =	8;
    static const int MAX_PATH_LEN = 128;

private:

    //data
    struct vpath_info_t {
        uint32_t	path_level;			/**< 总路径深度，从1开始 > */
        uint32_t	cur_level;				/**<  当前路径深度,从0开始  > */
        char	cur_vpath[MAX_VPATH_LEVEL][MAX_PATH_LEN];	/**<  各个深度下的完整vpath路径     */
        char	arr_path_name[MAX_VPATH_LEVEL][MAX_PATH_LEN]; /* 各级路径下的名称  */
        int		arr_path_iter[MAX_VPATH_LEVEL];
    } _path_info;

    char _tmp[MAX_PATH_LEN];

    bsl::ResourcePool* p_rp;
    bsl::xcompool* p_pool;
    bsl::var::GBKJsonDeserializer* jd;

    inline int parse_path_to_array(char* path, vpath_info_t& path_info) {
        char* p_tmp = path;
        path_info.arr_path_name[0][0] = '\0';
        uint32_t& path_level = path_info.path_level;
        path_level = 0;
        char* value;
        while (value = get_token(p_tmp, '.')) {
            char* tmp = strchr(value, '[');
            if (tmp != NULL) {
                *tmp = 0;
                char* end;
                path_info.arr_path_iter[path_level] = strtol(tmp + 1, &end, 10);
                if ((*end) != ']' || path_info.arr_path_iter[path_level] < 0) {
                    path_info.arr_path_iter[path_level] = 0;
                }
            }
            snprintf(path_info.arr_path_name[path_level++], MAX_PATH_LEN, "%s", value);
            //		printf("NOTICE:\tlevel %d: %s[%d]\n", path_level - 1, path_info.arr_path_name[path_level - 1],
            //				path_info.arr_path_iter[path_level - 1]);
        }
        return path_level;
    }


    /**
     * @brief 打印日志用
     *
     * @param [in/out] path_info   : vpath_info_t&
     * @param [in/out] path_level   : uint32_t
     * @param [in/out] is_arr   : bool
     * @return  void
     * @retval
     * @see
     * @note
     * @author tengzhipeng
     * @date 2011/06/22 14:47:41
     **/
    inline void build_cur_path(vpath_info_t& path_info, uint32_t path_level, bool is_arr = false) {
        //非0级
        if (path_level > 0) {
            //array,填上下标
            if (is_arr) {
                snprintf(path_info.cur_vpath[path_level], sizeof(path_info.cur_vpath),
                        "%s[%d].%s", path_info.cur_vpath[path_level - 1],
                        path_info.arr_path_iter[path_level - 1], path_info.arr_path_name[path_level]);
            } else {

                snprintf(path_info.cur_vpath[path_level], sizeof(path_info.cur_vpath),
                        "%s.%s", path_info.cur_vpath[path_level - 1],
                        path_info.arr_path_name[path_level]);
            }
            //		printf("[cur level %d]%s\n", path_level, path_info.cur_vpath[path_level]);
            return;
        }
        //0级
        snprintf(path_info.cur_vpath[path_level], sizeof(path_info.cur_vpath),
                "%s", path_info.arr_path_name[path_level]);
        //	printf("[cur level %d]%s\n", path_level, path_info.cur_vpath[path_level]);
        return;
    }

    int _get_array_size(vpath_info_t& vpath_info, bsl::var::IVar& cur_var) {
        try {
            bsl::var::IVar& xvar = cur_var[vpath_info.arr_path_name[vpath_info.cur_level]];
            //末级
            if (vpath_info.cur_level == (vpath_info.path_level - 1)) {
                if (xvar.is_array()) {
                    return (int)xvar.size();
                } else {
                    WRITE_LOG(UL_LOG_WARNING, "[Type Error]parse vpath: %s error,"
                            "It's not an array.",
                            vpath_info.cur_vpath[vpath_info.cur_level]);
                    return -1;
                }
                //非末级,dict
            } else if (xvar.is_dict()) {
                WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is a dict.",
                        vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level]);
                vpath_info.cur_level ++;
                build_cur_path(vpath_info, vpath_info.cur_level);
                return _get_array_size(vpath_info, xvar);
                //非末级,array
            } else if (xvar.is_array()) {
                WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is an array, get iter[%d].",
                        vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                        vpath_info.arr_path_iter[vpath_info.cur_level]);
                vpath_info.cur_level++;
                build_cur_path(vpath_info, vpath_info.cur_level, true);
                if (vpath_info.arr_path_iter[vpath_info.cur_level - 1] >= 0 &&
                        vpath_info.arr_path_iter[vpath_info.cur_level - 1] < (int)xvar.size()) {
                    return _get_array_size(vpath_info, xvar[vpath_info.arr_path_iter[vpath_info.cur_level - 1]]);
                } else {
                    WRITE_LOG(UL_LOG_WARNING, "parse vpath level[%d] %s is an array, get iter[%d] out of bound.",
                            vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                            vpath_info.arr_path_iter[vpath_info.cur_level]);
                    return -2;
                }
            } else {
                WRITE_LOG(UL_LOG_WARNING, "[Unkown Type]parse vpath: %s error.",
                        vpath_info.cur_vpath[vpath_info.cur_level]);
                return -1;
            }
        } catch (bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "[Exception]parse vpath:%s error."
                    "err_msg:%s.", vpath_info.cur_vpath[vpath_info.cur_level], e.what());
            return -1;
        }
        return 0;
    }

private:

    template <typename T> const char* wtype() {
        return "number";
    }

    template <typename T> bool is_type(bsl::var::IVar& xvar) {
        return xvar.is_number();
    }

    template <typename T> T to_type(bsl::var::IVar& xvar) {
        return 0;
    }

    template <typename T> int _get_by_path(vpath_info_t& vpath_info, T& leftv,
            bsl::var::IVar& cur_var) {
        try {
            bsl::var::IVar& xvar = cur_var[vpath_info.arr_path_name[vpath_info.cur_level]];
            //末级
            if (vpath_info.cur_level == (vpath_info.path_level - 1)) {
                if (is_type<T>(xvar)) {
                    WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is a %s.",
                            vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level], wtype<T>());
                    //				return xvar.to_double();
                    leftv = to_type<T>(xvar);
                    return 0;
                } else if (xvar.is_array()) {
                    WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is an array, get iter[%d].",
                            vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                            vpath_info.arr_path_iter[vpath_info.cur_level]);
                    if (vpath_info.arr_path_iter[vpath_info.cur_level] < (int)xvar.size() &&
                            vpath_info.arr_path_iter[vpath_info.cur_level] >= 0) {
                        leftv = to_type<T>(xvar[vpath_info.arr_path_iter[vpath_info.cur_level]]);
                        return 0;
                    } else {
                        WRITE_LOG(UL_LOG_WARNING, "parse vpath level[%d] %s is an array, get iter[%d] out of bound.",
                                vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                                vpath_info.arr_path_iter[vpath_info.cur_level]);
                        return -2;
                    }
                } else {
                    if (xvar.is_string()) {
                        WRITE_LOG(UL_LOG_WARNING, "xvar:[%s] string", xvar.c_str());
                        leftv = to_type<T>(xvar);
                        return 0;
                    } else {
                        WRITE_LOG(UL_LOG_WARNING, "[Type Error]parse vpath: %s error,"
                                "It's not a %s or array.",
                                vpath_info.cur_vpath[vpath_info.cur_level], wtype<T>());
                        return -1;
                    }
                }
                //非末级,dict
            } else if (xvar.is_dict()) {
                WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is a dict.",
                        vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level]);
                vpath_info.cur_level ++;
                build_cur_path(vpath_info, vpath_info.cur_level);
                return _get_by_path<T>(vpath_info, leftv, xvar);
                //非末级,array
            } else if (xvar.is_array()) {
                WRITE_LOG(UL_LOG_DEBUG, "parse vpath level[%d] %s is an array, get iter[%d].",
                        vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                        vpath_info.arr_path_iter[vpath_info.cur_level]);
                vpath_info.cur_level++;
                build_cur_path(vpath_info, vpath_info.cur_level, true);
                if (vpath_info.arr_path_iter[vpath_info.cur_level - 1] >= 0 &&
                        vpath_info.arr_path_iter[vpath_info.cur_level - 1] < (int)xvar.size()) {
                    return _get_by_path<T>(vpath_info, leftv, xvar[vpath_info.arr_path_iter[vpath_info.cur_level - 1]]);
                } else {
                    WRITE_LOG(UL_LOG_WARNING, "parse vpath level[%d] %s is an array, get iter[%d] out of bound.",
                            vpath_info.cur_level, vpath_info.cur_vpath[vpath_info.cur_level],
                            vpath_info.arr_path_iter[vpath_info.cur_level]);
                    return -2;
                }
            } else {
                WRITE_LOG(UL_LOG_WARNING, "[Unkown Type]parse vpath: %s error.",
                        vpath_info.cur_vpath[vpath_info.cur_level]);
                return -1;
            }
        } catch (bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "[Exception]parse vpath:%s error."
                    "err_msg:%s.", vpath_info.cur_vpath[vpath_info.cur_level], e.what());
            return -1;
        }
        return 0;
    }


};

template <>
const char* JsonGet::wtype<const char*>()
{
    return "string";
}

template <>
uint16_t JsonGet::to_type<uint16_t>(bsl::var::IVar& xvar)
{
    return xvar.to_uint16();
}

template <>
int16_t JsonGet::to_type<int16_t>(bsl::var::IVar& xvar)
{
    return xvar.to_int16();
}

template <>
uint8_t JsonGet::to_type<uint8_t>(bsl::var::IVar& xvar)
{
    return xvar.to_uint8();
}

template <>
int8_t JsonGet::to_type<int8_t>(bsl::var::IVar& xvar)
{
    return xvar.to_int8();
}

template <>
double JsonGet::to_type<double>(bsl::var::IVar& xvar)
{
    return xvar.to_double();
}

template <>
float JsonGet::to_type<float>(bsl::var::IVar& xvar)
{
    return xvar.to_float();
}

template <>
const char* JsonGet::to_type<const char*>(bsl::var::IVar& xvar)
{
    return xvar.c_str();
}

template <>
uint32_t JsonGet::to_type<uint32_t>(bsl::var::IVar& xvar)
{
    return xvar.to_uint32();
}

template <>
int32_t JsonGet::to_type<int32_t>(bsl::var::IVar& xvar)
{
    return xvar.to_int32();
}

//@author:chenwenjuan @fuction:支持读取64位数据
template <>
int64_t JsonGet::to_type<int64_t>(bsl::var::IVar& xvar)
{
    return xvar.to_int64();
}

template <>
uint64_t JsonGet::to_type<uint64_t>(bsl::var::IVar& xvar)
{
    return xvar.to_uint64();
}

template <>
bool JsonGet::is_type<const char*>(bsl::var::IVar& xvar)
{
    return xvar.is_string();
}

}

#define GET_V(type, name, dft, cur, fmt, args...) do{                  \
        type name;                                                     \
        sprintf(path, fmt, ##args);                                    \
        if ((ret = jg->get_value<type>(path, name, ivar)) < 0)         \
        {                                                              \
            name = dft;                                                \
        }                                                              \
	cur->set_##name(name);                                         \
    }while(0)


#define GET_V_I(type, name, dft, cur, idx, fmt, args...) do{           \
        type name;                                                     \
        sprintf(path, fmt, ##args);                                    \
        if ((ret = jg->get_value<type>(path, name, ivar)) < 0)         \
        {                                                              \
            name = dft;                                                \
        }                                                              \
	cur->set_##name(idx, name);                                    \
    }while(0)

#define GET_V_RAW(type, name, dft, cur, fmt, args...)                   \
         do{                                                            \
             sprintf(path, fmt, ##args);                                \
             if ((ret = jg->get_value<type>(path, name, ivar)) < 0)     \
                 {                                                      \
                     name = dft;                                        \
                 }                                                      \
        }while(0)


#endif  //STUB_JSON_GETTER_H_

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
