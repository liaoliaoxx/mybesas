/***************************************************************************
 *
 * Copyright (c) 2012 Baidu.com, Inc. All Rights Reserved
 * $Id$
 *
 **************************************************************************/



/**
 * @file mixer_utils.h
 * @author liyuansong(liyuansong@baidu.com)
 * @date 2012/05/09 01:20:08
 * @version $Revision$
 * @brief
 *
 **/


#ifndef  __MIXER_UTILS_H_
#define  __MIXER_UTILS_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <el_common.h>

#include <vector>
#include <string>
#include <boost/algorithm/string.hpp>

#include "imas_lib.h"

# ifndef UINT32_MAX
#   define UINT32_MAX     (4294967295U)
# endif

# ifndef UINT64_MAX
#   define UINT64_MAX     (18446744073709551615ULL)
# endif

static inline int convert_to_uint32(const char* str, uint32_t* value,
        uint32_t VALUE_MIN = 0, uint32_t VALUE_MAX = UINT32_MAX)
{
    if (NULL == str || NULL == value) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint32 failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0] || '-' == str[0]) {
        // 这里单独判断负数的原因是: strtoul会转换负数(-1 -> 4294967295)
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint32 failed. str[%s]", str);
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
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint32 failed. "
                "errno[%d][%m], val[%lu][%u][%u], str[%p][%s], endptr[%p][%s].",
                errno, val, VALUE_MIN, VALUE_MAX, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<uint32_t>(val);

    return 0;
}

static inline int convert_to_uint64(const char* str, uint64_t* value,
        uint64_t VALUE_MIN = 0, uint64_t VALUE_MAX = UINT64_MAX)
{
    if (NULL == str || NULL == value) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint64 failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0] || '-' == str[0]) {
        // 这里单独判断负数的原因是: strtoul会转换负数(-1 -> 4294967295)
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint64 failed. str[%s]", str);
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
        WRITE_LOG(UL_LOG_WARNING, "convert_to_uint64 failed. "
                "errno[%d][%m], val[%lu][%lu][%lu], str[%p][%s], endptr[%p][%s].",
                errno, val, VALUE_MIN, VALUE_MAX, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<uint64_t>(val);

    return 0;
}

static inline int convert_to_float(const char* str, float* value)
{
    if (NULL == str || NULL == value) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_float failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0]) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_float failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    float val = strtof(str, &endptr);
    if ((ERANGE == errno)                           // overflow or underflow
            || (0 != errno)                             // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)) {                     // invalid character
        WRITE_LOG(UL_LOG_WARNING, "convert_to_float failed. "
                "errno[%d][%m], val[%f], str[%p][%s], endptr[%p][%s].",
                errno, val, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<float>(val);

    return 0;
}

static inline int convert_to_double(const char* str, double* value)
{
    if (NULL == str || NULL == value) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_double failed. "
                "str[%p] or value[%p] is null.", str, value);
        return -1;
    } else if ('\0' == str[0]) {
        WRITE_LOG(UL_LOG_WARNING, "convert_to_double failed. str[%s]", str);
        return -1;
    }

    errno = 0;
    char* endptr = NULL;
    double val = strtod(str, &endptr);
    if ((ERANGE == errno)                           // overflow or underflow
            || (0 != errno)                             // other error
            || (endptr == str)                          // no digits
            || ('\0' != *endptr)) {                     // invalid character
        WRITE_LOG(UL_LOG_WARNING, "convert_to_double failed. "
                "errno[%d][%m], val[%lf], str[%p][%s], endptr[%p][%s].",
                errno, val, str, str, endptr, endptr);
        return -1;
    }

    *value = static_cast<double>(val);

    return 0;
}

static inline uint32_t high_32bits(uint64_t value)
{
    return static_cast<uint32_t>(value >> 32);
}

static inline uint32_t low_32bits(uint64_t value)
{
    return static_cast<uint32_t>(value & 0xffffffff);
}

static inline int str_to_int_array(
    const std::string &conf_line, int column_size, const char* sep, std::vector<int> &array) 
{
    try {
        std::vector<std::string> temp_array;
        boost::split(temp_array, conf_line, boost::is_any_of(sep));
        
        for (size_t i = 0; i < temp_array.size(); i++) {
            array.push_back(boost::lexical_cast<int>(temp_array[i]));
        }
    } IMAS_EXCEPT_CATCH(-1)
    
    return (((size_t)column_size) == array.size()) ? 0 : -1;
}

static inline int str_to_uint32_array(
    const std::string &conf_line, const char& sep, std::vector<uint32_t> &array) 
{
    try {
        std::vector<std::string> temp_array;
        boost::split(temp_array, conf_line, boost::is_any_of(&sep));
        
        for (size_t i = 0; i < temp_array.size(); i++) {
            array.push_back(boost::lexical_cast<uint32_t>(temp_array[i]));
        }
    } IMAS_EXCEPT_CATCH(-1)
    
    return 0;
}

static inline int str_to_int_array(
    const std::string &conf_line, const char* sep, std::vector<int> &array) 
{
    try {
        std::vector<std::string> temp_array;
        boost::split(temp_array, conf_line, boost::is_any_of(sep));
        
        for (size_t i = 0; i < temp_array.size(); i++) {
            array.push_back(boost::lexical_cast<int>(temp_array[i]));
        }
    } IMAS_EXCEPT_CATCH(-1)
    
    return 0;
}

static inline int str_to_str_array(
    const std::string &conf_line, int column_size, const char* sep, 
    std::vector<std::string> &array) 
{
    try {
        boost::split(array, conf_line, boost::is_any_of(sep));
    } IMAS_EXCEPT_CATCH(-1)
    
    return (((size_t)column_size) == array.size()) ? 0 : -1;
}

static inline int str_to_double_array(
    const std::string &conf_line, int column_size, const char* sep, std::vector<double> &array) 
{
    try {
        std::vector<std::string> temp_arry;
        boost::split(temp_arry, conf_line, boost::is_any_of(sep));
        
        for (size_t i = 0; i < temp_arry.size(); i++) {
            double num = boost::lexical_cast<double>(temp_arry[i]);
            array.push_back(num);
        }
    } IMAS_EXCEPT_CATCH(-1)

    return (((size_t)column_size) == array.size()) ? 0 : -1;
}

static inline int str_to_bool_array(
    const std::string &conf_line, int column_size, const char* sep, std::vector<bool> &array) 
{
    try {
        std::vector<std::string> temp_arry;
        boost::split(temp_arry, conf_line, boost::is_any_of(sep));
        
        for (size_t i = 0; i < temp_arry.size(); i++) {
            array.push_back(boost::lexical_cast<bool>(temp_arry[i]));
        }
    } IMAS_EXCEPT_CATCH(-1)

    return (((size_t)column_size) == array.size()) ? 0 : -1;
}

#endif  //__MIXER_UTILS_H_

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
