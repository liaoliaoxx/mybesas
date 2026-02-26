/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/cache_redis_client_manager.cpp
 * @author xuxueyi(hewu@baidu.com)
 * @date 2019-12-11 15:32:48
 * @brief redis client
 *  
 **/


#include "cache_redis_client_manager.h"

namespace feed {
namespace feedas {


int CacheRedisClientManager::add_redis_client(std::string name, const char* conf_path, const char* conf_file){
    if (conf_path == NULL || conf_file == NULL) {
        return -1;
    }
    NewCacheRedisClient* client = new NewCacheRedisClient(conf_path, conf_file);
    if (_redis_map.find(name) != _redis_map.end()) {
        NewCacheRedisClient* delete_clent = _redis_map[name];
        delete delete_clent;
        _redis_map[name] = NULL;        
    }
    _redis_map[name] = client;
    return 0;
}
NewCacheRedisClient* CacheRedisClientManager::get_redis_client(std::string name){
    if (_redis_map.find(name) != _redis_map.end()) {
        return _redis_map[name];
    }
    return NULL;
}
    
CacheRedisClientManager::~CacheRedisClientManager() {
    for (std::map<std::string, NewCacheRedisClient*>::iterator it = _redis_map.begin(); 
            it != _redis_map.end(); ++it){
        delete it->second;
    }
}

} // feedas
} // feed

