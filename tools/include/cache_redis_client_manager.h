/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/cache_redis_client_manager.h
 * @author xuxueyi(xuxueyi@baidu.com)
 * @date 2019-11-15 15:32:48
 * @brief redis client
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_MANAGER_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_MANAGER_H

#include "baidu/rpc/redis.h"
#include "feedas_defines.h"
#include "remix_pub.h"
#include "base/string_splitter.h"
#include "cache_redis_client_new.h"
#include "baidu/rpc/channel.h"
#include "feedas_process_data.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {


class CacheRedisClientManager {
public:
    static CacheRedisClientManager* instance() {
        static CacheRedisClientManager singleton;
        return &singleton;
    }
    int add_redis_client(std::string name, const char* conf_path, const char* conf_file);
    NewCacheRedisClient* get_redis_client(std::string name);
    
    ~CacheRedisClientManager();

    

private:
    CacheRedisClientManager(){};
    CacheRedisClientManager(const CacheRedisClientManager& obj);
    CacheRedisClientManager& operator = (const CacheRedisClientManager& obj);
    std::map<std::string, NewCacheRedisClient*> _redis_map;
    


};

} // feedas
} // feed

#endif // APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_H
