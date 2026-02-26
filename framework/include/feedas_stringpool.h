/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/feedas_stringpool.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/03 17:03:53
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_FEEDAS_STRINGPOOL_H
#define  APP_ECOM_FEED_FEEDAS_FEEDAS_STRINGPOOL_H

#include "remix_pub.h"
#include <bsl/pool/bsl_pool.h>

namespace feed {
namespace feedas {

class StringPool {
public:
    StringPool() : _mempool(NULL)
    {
    }

    ~StringPool(){}

    explicit StringPool(bsl::mempool *mempool) : _mempool(mempool)
    {
    }

    // 调用默认构造函数后, 需要使用initialize函数初始化mempool
    inline int initialize(bsl::mempool* mempool)
    {
        _mempool = mempool;
        return _mempool ? 0 : -1;
    }

    char *snprintf(size_t size, const char *format, ...) {
        if (!FLAGS_predictor_schema_parallel) {
            size += 1;
        }
        char *buffer = (char *)_mempool->malloc(size);
        if (buffer == NULL) {
            CFATAL_LOG("failed to malloc(%lu).", size);
            return "";
        }

        va_list args;
        va_start(args, format);
        int ret = vsnprintf(buffer, size, format, args);
        va_end(args);

        if (ret < 0) {
            CWARNING_LOG("vsnprintf err(%d).", ret);
            return "";
        } else {
            return buffer;
        }
    }

private:
    bsl::mempool* _mempool;
};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_FEEDAS_STRINGPOOL_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
