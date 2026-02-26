/***************************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
/**
 * @file redis_cluster_manager.h
 * @author keshuai(@baidu.com)
 * @date 2021/01/05 15:52:00
 * @brief redis 分集群解决方案，每一个RedisClusterClient代表一个集群，读写Channel可分别配置
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_REDIS_CLUSTER_MANAGER_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_REDIS_CLUSTER_MANAGER_H

#include <vector>
#include <memory>

#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include "bsl/string.h"

namespace feed {
namespace feedbs {

class RedisClusterClient {
public:
    RedisClusterClient() {}
    RedisClusterClient(const RedisClusterClient& lhs) = delete;
    ~RedisClusterClient() {}

    int initialize(
            const char* read_redis_bns, const char* write_redis_bns,
            const char* load_balancer_name, const baidu::rpc::ChannelOptions& options);

    int initialize(
            const char* redis_ip, uint32_t redis_port,
            const baidu::rpc::ChannelOptions& options);

    inline baidu::rpc::Channel* get_read_channel() {
        return &_read_redis_channel;
    }
    inline baidu::rpc::Channel* get_write_channel() {
        return &_write_redis_channel;
    }

private:
    baidu::rpc::Channel _read_redis_channel;
    baidu::rpc::Channel _write_redis_channel;
};

class RedisClusterManager {
public:
    ~RedisClusterManager() {}
    static RedisClusterManager* instance() {
        static RedisClusterManager singleton;
        return &singleton;
    }

    int initialize(const char* conf_path, const char* conf_file);
    //hmget_send 提供异步发送，结果在recv_response调用获取，
    //WARNING：注意返回值，返回false表示没有调用rpc，不能调用recv_response，否则会卡死当前线程
    bool hmget_send(
            const bsl::string& key,
            const std::vector<bsl::string>& hash_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            bool redis_cluster_async);
    //hgetall_send 提供异步发送，结果在recv_response调用获取，
    //WARNING：注意返回值，返回false表示没有调用rpc，不能调用recv_response，否则会卡死当前线程
    bool hgetall_send(
            const bsl::string& key,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            bool redis_cluster_async);
    //WARNING：必须确保controller被调用过，否则会卡死当前线程
    bool recv_response(
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            int64_t* elapsed_time);
    //hset 支持异步非阻塞，丢弃返回结果
    bool hset(const bsl::string& key,
            const std::vector<bsl::string>& hash_keys,
            const std::vector<bsl::string>& hash_values,
            uint32_t key_ttl,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            bool redis_cluster_async);
    //hgetall_send 提供异步发送，结果在recv_response调用获取，
    //WARNING：注意返回值，返回false表示没有调用rpc，不能调用recv_response，否则会卡死当前线程
    bool incr_and_expire_send(
            const bsl::string& key,
            const bsl::string& value,
            uint32_t key_ttl,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            bool redis_cluster_async);
    // get_send提供异步发送，结果在recv_response调用获取，
    // WARNING：注意返回值，返回false表示没有调用rpc，不能调用recv_response，否则会卡死当前线程
    bool get_send(
        const bsl::string& key,
        const bsl::string& pv_key,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async);

private:
    RedisClusterManager() : _redis_cluster_num(0), _redis_cluster_clients(nullptr) {}
    baidu::rpc::Channel* get_read_channel(const char* key);
    baidu::rpc::Channel* get_write_channel(const char* key);
    int32_t calc_bucket(const char* key);

    uint32_t _redis_cluster_num;
    std::unique_ptr<RedisClusterClient[]> _redis_cluster_clients;
};

} // namespace feedbs
} // namespace feed

#endif // APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_REDIS_CLUSTER_MANAGER_H
