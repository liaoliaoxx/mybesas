/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/cache_redis_client.h
 * @author hewu(hewu@baidu.com)
 * @date 2019-11-15 15:32:48
 * @brief redis client
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_NEW_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_NEW_H

#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include "feedas_defines.h"
#include "remix_pub.h"
#include "redis_info.pb.h"

namespace feed {
namespace feedas {

static const int IDC_MAX_NEW = 10;

class NewCacheRedisClient {
public:
    NewCacheRedisClient(const char* conf_path, const char* conf_file) {
        initialize(conf_path, conf_file);
    };
    NewCacheRedisClient();
    ~NewCacheRedisClient(){};
    

    int initialize(const char* conf_path, const char* conf_file);

    inline baidu::rpc::Channel* get_channel() {
        return &_redis_channel;
    }

    bool rm_key(bsl::string& redis_key,
        baidu::rpc::RedisResponse& redis_response);
    bool get(bsl::string redis_key,
            baidu::rpc::RedisResponse& redis_response);
    bool mget(const std::vector<bsl::string>& redis_key,
            baidu::rpc::RedisResponse& redis_response);
    bool setex(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool msetex(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, uint32_t key_ttl);
    bool msetex_v1(const std::vector<bsl::string>& redis_key,
            const std::vector<std::string>& redis_value, uint32_t key_ttl);
    bool async_setex(bsl::string redis_key,
            std::string redis_value, uint32_t key_ttl);
    bool async_msetex(const std::vector<bsl::string>& redis_key,
            const std::vector<bsl::string>& redis_value, uint32_t key_ttl);

    bool async_get_send(bsl::string& redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller);

    bool async_mget_send(const std::vector<bsl::string>& redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller);

    bool async_get_recv(baidu::rpc::Controller& controller,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            int64_t& elapsed_time);

    bool async_mget_send(const std::set<bsl::string>& redis_key,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            uint32_t* result);
    
    bool async_incr_and_expire_send(bsl::string& redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller,
            uint32_t key_ttl);

    bool NewCacheRedisClient::async_write_realtime_query(vector<std::string> redis_keys,
        std::string redis_value, uint32_t key_ttl);

    bool NewCacheRedisClient::async_get_realtime_query(const std::vector<std::string>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            redis::BesRealTimeQueryList* result);

    bool rm_key_v1(bsl::string& redis_key);

    bool async_setex_v1(bsl::string redis_key, std::string redis_value, uint32_t key_ttl);

    
    bool mrm_key(const std::vector<bsl::string>& redis_key);
    bool incr(bsl::string& redis_key, uint32_t key_ttl);

    bool async_mincr(const std::map<bsl::string, uint32_t>& redis_keys, uint32_t start_idc_index = 0);
    bool async_mset(const std::vector<bsl::string>& redis_keys, 
            const std::vector<std::string>& redis_values, uint32_t key_ttl);

    template<class _Fp, class ..._Args>
    bool async_mincr(const std::map<bsl::string, uint32_t>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            _Fp&& __f, _Args&&... __args) {
        if (!_is_initialized || redis_keys.empty() || !redis_req || !redis_response || !controller) {
            return false;
        }

        for (auto &pair: redis_keys) {
            const char* redis_key = pair.first.c_str();
            if (!redis_req->AddCommand("INCR %s", redis_key)) {
                CWARNING_LOG("redis request add command[INCR %s] fail", redis_key);
                return false;
            }

            if (!redis_req->AddCommand("EXPIRE %s %u", redis_key, pair.second)) {
                CWARNING_LOG("redis request add command[EXPIRE %s %u] fail", redis_key, pair.second);
                return false;
            }
        }
        
        for (uint32_t i = 0; i < _idc_size; i++) {
            if (_is_idc_initialized[i]) {
                baidu::rpc::Controller* p_cntl = controller;
                baidu::rpc::RedisResponse* p_response = redis_response;
                if (i != 0) {
                    p_cntl = new baidu::rpc::Controller;
                    p_response = new baidu::rpc::RedisResponse;
                }
                {
                    ::im::gst::QueryEnvCaptureGuard query_env;
                    _idc_redis_channel[i].CallMethod(NULL, p_cntl, redis_req, p_response, 
                            baidu::rpc::NewCallback(std::forward<_Fp>(__f), p_response, p_cntl, std::forward<_Args>(__args)...));
                }
                // CDEBUG_LOG("new async redis channel[%u] call method success", i);
            }
        }
        return true;
    }
    
    template<class _Fp, class ..._Args>
    bool NewCacheRedisClient::async_mget(const std::map<bsl::string, uint32_t>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            _Fp&& __f, _Args&&... __args) {
        if (!_is_initialized || redis_keys.empty() || !redis_req || !redis_response || !controller) {
            return false;
        }

        for (auto &[redis_key, _]: redis_keys) {
            if (!redis_key.empty()) {
                redis_req->AddCommand("GET %s", redis_key.c_str());
            }
        }
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            _redis_channel.CallMethod(NULL, controller, redis_req, redis_response, 
                baidu::rpc::NewCallback(std::forward<_Fp>(__f), redis_response, controller, std::forward<_Args>(__args)...));
        }
        return true;
    }


    template<class _Fp, class ..._Args>
    bool NewCacheRedisClient::async_mget(const std::vector<bsl::string>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            _Fp&& __f, _Args&&... __args) {
        if (!_is_initialized || redis_keys.empty() || !redis_req || !redis_response || !controller) {
            return false;
        }

        for (auto &redis_key: redis_keys) {
            if (!redis_key.empty()) {
                redis_req->AddCommand("GET %s", redis_key.c_str());
            }
        }
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            _redis_channel.CallMethod(NULL, controller, redis_req, redis_response, 
                baidu::rpc::NewCallback(std::forward<_Fp>(__f), redis_response, controller, std::forward<_Args>(__args)...));
        }
        return true;
    }

    bool async_mget_force_attribution_redis(const std::set<bsl::string>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            std::string* result, bool* force_attribution_recv);

    bool async_mget_force_attribution_redis_new(const std::set<bsl::string>& redis_keys,
            baidu::rpc::RedisRequest* redis_req,
            baidu::rpc::RedisResponse* redis_response,
            baidu::rpc::Controller* controller,
            std::set<std::string>* result, bsl::string* force_attribution_value_string, bool* force_attribution_recv);
              
private:

    // static void OnRPCDone(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl);
    // 通信channel
    baidu::rpc::Channel _redis_channel;
    baidu::rpc::Channel _write_redis_channel;
    baidu::rpc::Channel _read_redis_channel;
    baidu::rpc::Channel _idc_redis_channel[IDC_MAX_NEW];

    // 连接参数
    bsl::string _connection_type;
    uint32_t _timeout_ms;
    uint32_t _read_timeout_ms;
    uint32_t _write_timeout_ms;
    uint32_t _max_retry;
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
    bool _is_idc_initialized[IDC_MAX_NEW];
};

} // feedas
} // feed

#endif // APP_ECOM_FEED_FEEDAS_FEEDAS_CACHE_REDIS_CLIENT_H
