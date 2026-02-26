/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/cache_redis_client.h
 * @author hewu(hewu@baidu.com)
 * @date 2018-11-15 15:32:48
 * @brief redis client
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_H

#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include "feedas_defines.h"
#include "remix_pub.h"

namespace feed {
namespace feedas {

static const int IDC_MAX = 10;

class CacheRedisClient {
public:
    ~CacheRedisClient() {}
    
    static CacheRedisClient* instance() {
        static CacheRedisClient singleton;
        return &singleton;
    }

    static CacheRedisClient* autobid_cache_instance() {
        static CacheRedisClient autobid_cache_singleton;
        return &autobid_cache_singleton;
    }

    static CacheRedisClient* one_click_lift_instance() {
        static CacheRedisClient one_click_lift_singleton;
        return &one_click_lift_singleton;
    }

    int initialize(const char* conf_path, const char* conf_file);

    inline baidu::rpc::Channel* get_channel() {
        return &_redis_channel;
    }

    bool get(bsl::string redis_key,
            baidu::rpc::RedisResponse& redis_response);
    bool get_v1(bsl::string redis_key,
            baidu::rpc::RedisResponse& redis_response);
    bool mget(const std::vector<bsl::string>& redis_key,
            baidu::rpc::RedisResponse& redis_response);
    bool setex(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool setex_v1(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool incr(bsl::string redis_key,
            uint32_t key_ttl);
    bool rm_key(bsl::string& redis_key);
    bool msetex(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, uint32_t key_ttl);
    bool msetex_v1(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, const std::vector<uint32_t> key_ttls);
    bool async_setex(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool async_setex_v1(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool async_msetex(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, uint32_t key_ttl);
    bool async_msetex_v1(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, uint32_t key_ttl);
    bool semi_sync_mget_send(const std::vector<bsl::string>& redis_key,
            std::vector<bsl::string>& final_redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller);
    bool semi_sync_mget_recv(baidu::rpc::Controller& controller,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            int64_t& elapsed_time);

    bool async_get_send(bsl::string& redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller);

    bool async_get_recv(baidu::rpc::Controller& controller,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            int64_t& elapsed_time);

    bool incrby_expire_keys(const std::vector<bsl::string>& redis_key,
            const std::vector<uint32_t>& redis_value, uint32_t key_ttl);

private:
    CacheRedisClient();
    CacheRedisClient(const CacheRedisClient& obj);
    CacheRedisClient& operator = (const CacheRedisClient& obj);

    // static void OnRPCDone(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl);
    // 通信channel
    baidu::rpc::Channel _redis_channel;
    baidu::rpc::Channel _read_redis_channel;
    baidu::rpc::Channel _write_redis_channel;
    baidu::rpc::Channel _idc_redis_channel[IDC_MAX];

    // 连接参数
    bsl::string _connection_type;
    uint32_t _timeout_ms;
    uint32_t _read_timeout_ms;
    uint32_t _write_timeout_ms;
    uint32_t _max_retry;
    uint32_t _idc_max_retry;
    bsl::string _redis_bns;
    bsl::string _idc_redis_bns;
    bsl::string _load_balancer_name;
    uint32_t _idc_size;
    uint32_t _idc_timeout_ms;

    uint32_t _redis_conf_type;
    bsl::string _redis_ip;
    uint32_t _redis_port;

    //初始化成功标识
    bool _is_initialized;
    bool _is_idc_initialized[IDC_MAX];
};

} // feedas
} // feed

#endif // APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_H
