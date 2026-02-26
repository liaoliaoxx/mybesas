/***************************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
/**
 * @file redis_cluster_manager.cpp
 * @author keshuai(@baidu.com)
 * @date 2021/01/05 16:50:00
 * @brief 
 *  
 **/

#include "redis_cluster_manager.h"

#include "bsl/string.h"
#include "ul_sign.h"
#include "Configure.h"
#include "query_env.h"
enum RedisConfType {
    REDIS_CONF_BNS = 1,
    REDIS_CONF_IP_PORT = 2,
};

namespace feed {
namespace feedbs {

int RedisClusterClient::initialize(
        const char* read_redis_bns, const char* write_redis_bns,
        const char* load_balancer_name, const baidu::rpc::ChannelOptions& options) {

    if (_read_redis_channel.Init(read_redis_bns, load_balancer_name, &options) != 0) {
        CFATAL_LOG("fail to init read_redis_channel with server[%s]", read_redis_bns);
        return -1;
    }

    if (_write_redis_channel.Init(write_redis_bns, load_balancer_name, &options) != 0) {
        CFATAL_LOG("fail to init write_redis_channel with server[%s]", write_redis_bns);
        return -1;
    }

    CWARNING_LOG("init read_redis_channel[%s] & write_redis_channel[%s]", read_redis_bns, write_redis_bns);
    return 0;
}

int RedisClusterClient::initialize(
        const char* redis_ip, uint32_t redis_port,
        const baidu::rpc::ChannelOptions& options) {

    if (_read_redis_channel.Init(redis_ip, redis_port, &options) != 0) {
        CFATAL_LOG("fail to init read_redis_channel with server[%s:%u]", redis_ip, redis_port);
        return -1;
    }

    if (_write_redis_channel.Init(redis_ip, redis_port, &options) != 0) {
        CFATAL_LOG("fail to init write_redis_channel with server[%s:%u]", redis_ip, redis_port);
        return -1;
    }

    CWARNING_LOG("init read_redis_channel[%s] & write_redis_channel[%s] with redis_port[%u]",
            redis_ip, redis_ip, redis_port);
    return 0;
}

int RedisClusterManager::initialize(const char* conf_path, const char* conf_file) {
    if (NULL == conf_path || NULL == conf_file) {
        CFATAL_LOG("invalid conf_path[%p] or conf_file[%p]", conf_path, conf_file);
        return -1;
    }

    comcfg::Configure conf;
    if (conf.load(conf_path, conf_file) != 0) {
        CFATAL_LOG("fail to load the configure file [%p/%p]", conf_path, conf_file);
        return -1;
    }

    // baidu-rpc channel options
    baidu::rpc::ChannelOptions options;
    options.protocol = baidu::rpc::PROTOCOL_REDIS;

    try {
        // load the config of redis channel options
        bsl::string connection_type =  conf["connection_type"].to_cstr();
        uint32_t timeout_ms= conf["timeout_ms"].to_uint32();
        uint32_t max_retry = conf["max_retry"].to_uint32();
        options.connection_type = connection_type.c_str();
        options.timeout_ms = timeout_ms;
        options.max_retry = max_retry;

        CDEBUG_LOG("initialize redis client by option, connection_type[%s], timeout_ms[%u], max_retry[%u]",
                connection_type.c_str(), timeout_ms, max_retry);

        uint32_t redis_conf_type = conf["redis_conf_type"].to_uint32();
        bsl::string load_balancer = conf["load_balancer_name"].to_cstr();
        comcfg::ConfigUnit& cluster_confs = conf["redis_cluster"];
        if (cluster_confs.selfType() != comcfg::CONFIG_ARRAY_TYPE) {
            CFATAL_LOG("conf[redis_cluster] is not a group.");
            return -1;
        }

        _redis_cluster_num = cluster_confs.size();
        _redis_cluster_clients.reset(new RedisClusterClient[_redis_cluster_num]);
        if (nullptr == _redis_cluster_clients) {
            CFATAL_LOG("failed to allocate _redis_cluster_clients with size[%u]", _redis_cluster_num);
            return -1;
        }

        for (int i = 0; i < _redis_cluster_num; ++i) {
            comcfg::ConfigUnit& curr_cluster_conf = cluster_confs[i];
            RedisClusterClient& client = _redis_cluster_clients[i];
            if (redis_conf_type == REDIS_CONF_BNS) {
                if (client.initialize(
                            curr_cluster_conf["read_redis_bns"].to_cstr(),
                            curr_cluster_conf["write_redis_bns"].to_cstr(),
                            load_balancer.c_str(),
                            options) < 0) {
                    return -1;
                }
            } else if (redis_conf_type == REDIS_CONF_IP_PORT) {
                if (client.initialize(
                            curr_cluster_conf["test_redis_ip"].to_cstr(),
                            curr_cluster_conf["test_redis_port"].to_uint32(),
                            options) < 0) {
                    return -1;
                }
            } else {
                CWARNING_LOG("fail to init redis channel with invalid conf type[%u]", redis_conf_type);
                return -1;
            }
            CWARNING_LOG("succ init redis cluster client[%ld]", i);
        }
        CWARNING_LOG("succ init redis cluster clients[%ld]", _redis_cluster_num);

    } catch (bsl::Exception& e) {
        CFATAL_LOG("catch exception when loading redis.conf. msg[%s]", e.what());
        return -1;
    } catch (...) {
        CFATAL_LOG("catch unknown exception when loading [%s, %s]", conf_path, conf_file);
        return -1;
    }

    CWARNING_LOG("init RedisClusterClient by config[%s, %s]", conf_path, conf_file);
    return 0;
}

int32_t RedisClusterManager::calc_bucket(const char* key) {
    if (0 == _redis_cluster_num) {
        CFATAL_LOG("cache redis_cluster_num is zero");
        return -1;
    }
    uint32_t tmp[2];
    creat_sign_fs64(const_cast<char*>(key), strlen(key), &tmp[0], &tmp[1]);
    uint64_t output = (((uint64_t)tmp[0]) << 32) | tmp[1];
    return output % _redis_cluster_num;
}

baidu::rpc::Channel* RedisClusterManager::get_read_channel(const char* key) {
    int32_t bucket = calc_bucket(key);
    if (bucket < 0) {
        return nullptr;
    }
    CDEBUG_LOG("redis bucket[%u]", bucket);
    return _redis_cluster_clients[bucket].get_read_channel();
}

baidu::rpc::Channel* RedisClusterManager::get_write_channel(const char* key) {
    int32_t bucket = calc_bucket(key);
    if (bucket < 0) {
        return nullptr;
    }
    return _redis_cluster_clients[bucket].get_write_channel();
}

// 发送 hmget 请求
bool RedisClusterManager::hmget_send(
        const bsl::string& key,
        const std::vector<bsl::string>& hash_keys,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async) {

    if (redis_req == nullptr || redis_response == nullptr || controller == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }
    redis_req->Clear();
    redis_response->Clear();
    controller->Reset();
    if (hash_keys.empty() || key.empty()) {
        CDEBUG_LOG("redis key[%s] or hash keys[%lu] size is zero", key.c_str(), hash_keys.size());
        return false;
    }

    baidu::rpc::Channel* redis_channel = get_read_channel(key.c_str());
    if (redis_channel == nullptr) {
        CFATAL_LOG("failed to get redis_channel for key[%s]", key.c_str());
        return false;
    }

    bsl::string command = "HMGET";
    command.appendf(" '%s'", key.c_str());
    for (int i = 0; i < hash_keys.size(); ++i) {
        command.appendf(" '%s'", hash_keys[i].c_str());
    }

    if (redis_req->AddCommand(command.c_str())) {
        CDEBUG_LOG("add redis command[%s]", command.c_str());
        if (redis_cluster_async) {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, baidu::rpc::DoNothing());
            }
            return true;
        } else {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, NULL);
            }
            if (controller->Failed()) {
                CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                        base::endpoint2str(controller->remote_side()).c_str(),
                        controller->ErrorText().c_str());
                return false;
            }
            return true;
        }
        return false;
    }

    CWARNING_LOG("failed to add command[HGETALL %s]", key.c_str());
    return false;
}

// 发送 hgetall 请求
bool RedisClusterManager::hgetall_send(
        const bsl::string& key,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async) {

    if (redis_req == nullptr || redis_response == nullptr || controller == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }
    redis_req->Clear();
    redis_response->Clear();
    controller->Reset();

    if (key.empty()) {
        CDEBUG_LOG("hgetall_send redis key is empty");
        return false;
    }
    baidu::rpc::Channel* redis_channel = get_read_channel(key.c_str());
    if (redis_channel == nullptr) {
        CFATAL_LOG("failed to get redis_channel for key[%s]", key.c_str());
        return false;
    }

    if (redis_req->AddCommand("HGETALL %s", key.c_str())) {
        CDEBUG_LOG("add redis command[HGETALL %s]", key.c_str());
        if (redis_cluster_async) {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, baidu::rpc::DoNothing());
            }
            return true;
        } else {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, NULL);
            }
            if (controller->Failed()) {
                CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                        base::endpoint2str(controller->remote_side()).c_str(),
                        controller->ErrorText().c_str());
                return false;
            }
            return true;
        }
        return false;
    }
    CWARNING_LOG("failed to add command[HGETALL %s]", key.c_str());
    return false;
}

// 发送 get_send 请求
bool RedisClusterManager::get_send(
        const bsl::string& key,
        const bsl::string& pv_key,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async) {

    if (redis_req == nullptr || redis_response == nullptr || controller == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }
    redis_req->Clear();
    redis_response->Clear();
    controller->Reset();

    if (key.empty() || pv_key.empty()) {
        return false;
    }
    baidu::rpc::Channel* redis_channel = get_read_channel(key.c_str());
    if (redis_channel == nullptr) {
        CFATAL_LOG("failed to get redis_channel for key[%s]", key.c_str());
        return false;
    }

    if (redis_req->AddCommand("GET %s", pv_key.c_str())) {
        if (redis_cluster_async) {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, baidu::rpc::DoNothing());
            }
            return true;
        } else {
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                redis_channel->CallMethod(NULL, controller, redis_req, redis_response, NULL);
            }
            if (controller->Failed()) {
                CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                        base::endpoint2str(controller->remote_side()).c_str(),
                        controller->ErrorText().c_str());
                return false;
            }
            return true;
        }
        return false;
    }
    CWARNING_LOG("failed to add command[GET %s]", key.c_str());
    return false;
}
// 发送 incr_and_expire_send 请求
bool RedisClusterManager::incr_and_expire_send(
        const bsl::string& key,
        const bsl::string& value,
        uint32_t key_ttl,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async) {
    if (redis_req == nullptr || redis_response == nullptr || controller == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }
    redis_req->Clear();
    redis_response->Clear();
    controller->Reset();

    if (key.empty() || value.empty()) {
        CDEBUG_LOG("incr_and_expire_send redis key is empty");
        return false;
    }
    baidu::rpc::Channel* redis_channel = get_read_channel(key.c_str());
    if (redis_channel == nullptr) {
        CFATAL_LOG("failed to get redis_channel for key[%s]", key.c_str());
        return false;
    }

    if (!redis_req->AddCommand("INCR %s", value.c_str())) {
        CWARNING_LOG("failed to add redis command[INCR %s %u]", value.c_str(), key_ttl);
        return false;
    }
    if (!redis_req->AddCommand("EXPIRE %s %u", value.c_str(), key_ttl)) {
        CWARNING_LOG("failed to add redis command[EXPIRE %s %u]", value.c_str(), key_ttl);
        return false;
    }
    if (redis_cluster_async) {
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            redis_channel->CallMethod(NULL, controller, redis_req, redis_response, baidu::rpc::DoNothing());
        }
        return true;
    } else {
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            redis_channel->CallMethod(NULL, controller, redis_req, redis_response, NULL);
        }
        if (controller->Failed()) {
            CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                    base::endpoint2str(controller->remote_side()).c_str(),
                    controller->ErrorText().c_str());
            return false;
        }
        return true;
    }
    CWARNING_LOG("failed to add redis command[INCR EXPIRE %s %u]", key.c_str(), key_ttl);
    return false;
}
// 接收结果
bool RedisClusterManager::recv_response(
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        int64_t* elapsed_time) {

    if (redis_req == nullptr || redis_response == nullptr
            || controller == nullptr || elapsed_time == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(controller->call_id());
    }

    *elapsed_time = controller->latency_us();

    if (controller->Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(controller->remote_side()).c_str(),
                controller->ErrorText().c_str());
        return false;
    }

    CDEBUG_LOG("redis channel call method success");

    if (redis_response->reply_size() == 0
            || redis_response->reply_size() != redis_req->command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response->reply_size(), redis_req->command_size());
        return false;
    }
    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response->reply_size(), redis_req->command_size());
    return true;
}

//不处理redis结果
static void OnRPCDone(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl) {
    std::unique_ptr<baidu::rpc::RedisResponse> response_guard(response);
    std::unique_ptr<baidu::rpc::Controller> cntl_guard(cntl);
}

// 发送 hset 请求
bool RedisClusterManager::hset(
        const bsl::string& key,
        const std::vector<bsl::string>& hash_keys,
        const std::vector<bsl::string>& hash_values,
        uint32_t key_ttl,
        baidu::rpc::RedisRequest* redis_req,
        baidu::rpc::RedisResponse* redis_response,
        baidu::rpc::Controller* controller,
        bool redis_cluster_async) {
    if (redis_req == nullptr || redis_response == nullptr || controller == nullptr) {
        CFATAL_LOG("invalid params");
        return false;
    }
    if (key.empty() || hash_keys.empty() || hash_keys.size() != hash_values.size()) {
        CFATAL_LOG("key.size[%u] || hash_key is empty || key_size[%u] != val_size[%u]",
                key.size(), hash_keys.size(), hash_values.size());
        return false;
    }
    redis_req->Clear();
    redis_response->Clear();
    controller->Reset();
    baidu::rpc::Channel* write_channel = get_write_channel(key.c_str());
    if (write_channel == nullptr) {
        CFATAL_LOG("failed to get write_channel for key[%s]", key.c_str());
        return false;
    }

    for (int i = 0; i < hash_keys.size(); ++i) {
        if (hash_keys[i].empty() || !redis_req->AddCommand("HSET %s %s %b",
                    key.c_str(),
                    hash_keys[i].c_str(),
                    hash_values[i].c_str(),
                    hash_values[i].size())) {
            CDEBUG_LOG("skip to add redis command[%d][HSET %s %s]",
                    i, key.c_str(), hash_keys[i].c_str());
            continue;
        }
        CDEBUG_LOG("add redis command[%zu][HSET %s %s]", i, key.c_str(), hash_keys[i].c_str());
    }

    if (!redis_req->AddCommand("EXPIRE %s %u", key.c_str(), key_ttl)) {
        CWARNING_LOG("failed to add redis command[EXPIRE %s %u]", key.c_str(), key_ttl);
        return false;
    }
    if (redis_cluster_async) {
        baidu::rpc::RedisResponse* redis_response_ptr = new baidu::rpc::RedisResponse;
        baidu::rpc::Controller* cntl = new baidu::rpc::Controller;
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            write_channel->CallMethod(NULL, cntl, redis_req, redis_response_ptr, 
                baidu::rpc::NewCallback(OnRPCDone, redis_response_ptr, cntl));
        }
    } else {
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            write_channel->CallMethod(NULL, controller, redis_req, redis_response, NULL);
        }
        if (controller->Failed()) {
            CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                    base::endpoint2str(controller->remote_side()).c_str(),
                    controller->ErrorText().c_str());
            return false;
        }
    }

    CDEBUG_LOG("redis channel call method success");
    return true;
}

} // namespace feedbs
} // namespace feed
