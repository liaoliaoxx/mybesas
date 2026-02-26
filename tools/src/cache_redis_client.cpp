/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file src/cache_redis_client.cpp
 * @author hewu(hewu@baidu.com)
 * @date 2018-11-15 15:32:48
 * @brief redis client
 *  
 **/

#include "base/string_splitter.h"
#include "cache_redis_client.h"
#include "baidu/rpc/channel.h"
#include "baidu/rpc/callback.h"
#include "feedas_process_data.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {

enum RedisConfType {
    REDIS_CONF_BNS = 1,
    REDIS_CONF_IP_PORT = 2,
};

static const char* CONF_KEY_CONNECTION_TYPE = "connection_type";
static const char* CONF_KEY_TIMEOUT_MS = "timeout_ms";
static const char* CONF_KEY_READ_TIMEOUT_MS = "read_timeout_ms";
static const char* CONF_KEY_WRITE_TIMEOUT_MS = "write_timeout_ms";
static const char* CONF_KEY_MAX_RETRY = "max_retry";
static const char* CONF_KEY_IDC_MAX_RETRY = "idc_max_retry";
static const char* CONF_KEY_REDIS_BNS = "redis_bns";
static const char* CONF_KEY_LOAD_BALANCER_NAME = "load_balancer_name";
static const char* CONF_KEY_REDIS_CONF_TYPE = "redis_conf_type";
static const char* CONF_KEY_REDIS_IP = "redis_ip";
static const char* CONF_KEY_REDIS_PORT = "redis_port";
static const char* CONF_KEY_IDC_REDIS_BNS = "idc_redis_bns";
static const char* CONF_KEY_IDC_TIMEOUT_MS = "idc_timeout_ms";

static void OnRPCDone(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl) {
    std::unique_ptr<baidu::rpc::RedisResponse> response_guard(response);
    std::unique_ptr<baidu::rpc::Controller> cntl_guard(cntl);
    if (cntl->Failed()) {
        CWARNING_LOG("single redis channel interact fail[%s], msg[%s]",
            base::endpoint2str(cntl->remote_side()).c_str(), cntl->ErrorText().c_str());
    } else {
        CDEBUG_LOG("single redis succ");
    }
}


int CacheRedisClient::initialize(const char* conf_path, const char* conf_file) {
    if (NULL == conf_path || NULL == conf_file) {
        CFATAL_LOG("invalid conf_path[%p] or conf_file[%p]", conf_path, conf_file);
        return -1;
    } else {
        CDEBUG_LOG("start to load conf_path[%s] conf_file[%s]", conf_path, conf_file);
    }
    _is_initialized = false;

    comcfg::Configure conf;
    if (conf.load(conf_path, conf_file) != 0) {
        CFATAL_LOG("Fail to load the configure file [%s/%s]", conf_path, conf_file);
        return -1;
    }

    if (conf[CONF_KEY_CONNECTION_TYPE].get_bsl_string(&_connection_type) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_CONNECTION_TYPE);
        return -1;
    }
    if (conf[CONF_KEY_TIMEOUT_MS].get_uint32(&_timeout_ms) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_TIMEOUT_MS);
        return -1;
    }
    if (FLAGS_redis_write_read_split) {
        if (conf[CONF_KEY_READ_TIMEOUT_MS].get_uint32(&_read_timeout_ms) != 0) {
            CFATAL_LOG("load conf[%s] failed.", CONF_KEY_READ_TIMEOUT_MS);
            return -1;
        }
        if (conf[CONF_KEY_WRITE_TIMEOUT_MS].get_uint32(&_write_timeout_ms) != 0) {
            CFATAL_LOG("load conf[%s] failed.", CONF_KEY_WRITE_TIMEOUT_MS);
            return -1;
        }
        if (conf[CONF_KEY_IDC_MAX_RETRY].get_uint32(&_idc_max_retry) != 0) {
            CFATAL_LOG("load conf[%s] failed.", CONF_KEY_IDC_MAX_RETRY);
            return -1;
        }
    }

    if (conf[CONF_KEY_MAX_RETRY].get_uint32(&_max_retry) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_MAX_RETRY);
        return -1;
    }
    if (conf[CONF_KEY_REDIS_BNS].get_bsl_string(&_redis_bns) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_REDIS_BNS);
        return -1;
    }
    if (conf[CONF_KEY_LOAD_BALANCER_NAME].get_bsl_string(&_load_balancer_name) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_LOAD_BALANCER_NAME);
        return -1;
    }
    if (conf[CONF_KEY_REDIS_CONF_TYPE].get_uint32(&_redis_conf_type) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_REDIS_CONF_TYPE);
        return -1;
    }
    if (conf[CONF_KEY_REDIS_IP].get_bsl_string(&_redis_ip) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_REDIS_IP);
        return -1;
    }
    if (conf[CONF_KEY_REDIS_PORT].get_uint32(&_redis_port) != 0) {
        CFATAL_LOG("load conf[%s] failed.", CONF_KEY_REDIS_PORT);
        return -1;
    }
    if (FLAGS_enable_idc_redis) {
        CDEBUG_LOG("initialize redis client idc");
        if (conf[CONF_KEY_IDC_REDIS_BNS].get_bsl_string(&_idc_redis_bns) != 0) {
            CFATAL_LOG("load conf[%s] failed.", CONF_KEY_IDC_REDIS_BNS);
            return -1;
        }
        if (conf[CONF_KEY_IDC_TIMEOUT_MS].get_uint32(&_idc_timeout_ms) != 0) {
            CFATAL_LOG("load conf[%s] failed.", CONF_KEY_IDC_TIMEOUT_MS);
            return -1;
        }
        CDEBUG_LOG("initialize redis client idc %s", _idc_redis_bns.c_str());
    }

    CDEBUG_LOG("initialize redis client, connection_type[%s] timeout_ms[%u] "
            "max_retry[%u] redis_bns[%s] load_balancer_name[%s] "
            "redis_conf_type[%u] redis_ip[%s] redis_port[%u] idc_redis_bns[%s] "
            "idc_timeout_ms[%u]",
            _connection_type.c_str(), _timeout_ms,
            _max_retry, _redis_bns.c_str(), _load_balancer_name.c_str(),
            _redis_conf_type, _redis_ip.c_str(), _redis_port, _idc_redis_bns.c_str(),
            _idc_timeout_ms);

    // baidu-rpc channel options
    baidu::rpc::ChannelOptions options;
    options.protocol = baidu::rpc::PROTOCOL_REDIS;
    options.connection_type = _connection_type.c_str();
    options.timeout_ms = _timeout_ms;
    options.max_retry = _max_retry;

    // 初始化通信channel
    if (_redis_conf_type == REDIS_CONF_BNS) {
        if (_redis_channel.Init(_redis_bns.c_str(),
                    _load_balancer_name.c_str(), &options) != 0) {
            CWARNING_LOG("fail to init redis channel with server[%s]",
                    _redis_bns.c_str());
            return -1;
        }
        CDEBUG_LOG("success to init redis channel with server[%s]",
                _redis_bns.c_str());
    } else if (_redis_conf_type == REDIS_CONF_IP_PORT) {
        if (_redis_channel.Init(_redis_ip.c_str(), _redis_port, &options) != 0) {
            CWARNING_LOG("fail to init redis channel with server[%s:%u]",
                    _redis_ip.c_str(), _redis_port);
            return -1;
        }
        CDEBUG_LOG("success to init redis channel with server[%s:%u]",
                _redis_ip.c_str(), _redis_port);
    } else {
        CWARNING_LOG("fail to init redis channel with invalid conf type[%u]",
                _redis_conf_type);
        return -1;
    }
    if (FLAGS_redis_write_read_split) {
        options.timeout_ms = _read_timeout_ms;
        if (_redis_conf_type == REDIS_CONF_BNS) {
            if (_read_redis_channel.Init(_redis_bns.c_str(),
                        _load_balancer_name.c_str(), &options) != 0) {
                CWARNING_LOG("fail to init redis channel with server[%s]",
                        _redis_bns.c_str());
                return -1;
            }
            CDEBUG_LOG("success to init redis channel with server[%s]",
                    _redis_bns.c_str());
        } else if (_redis_conf_type == REDIS_CONF_IP_PORT) {
            if (_read_redis_channel.Init(_redis_ip.c_str(), _redis_port, &options) != 0) {
                CWARNING_LOG("fail to init redis channel with server[%s:%u]",
                        _redis_ip.c_str(), _redis_port);
                return -1;
            }
            CDEBUG_LOG("success to init redis channel with server[%s:%u]",
                    _redis_ip.c_str(), _redis_port);
        } else {
            CWARNING_LOG("fail to init redis channel with invalid conf type[%u]",
                    _redis_conf_type);
            return -1;
        }
        options.timeout_ms = _write_timeout_ms;
        if (_redis_conf_type == REDIS_CONF_BNS) {
            if (_write_redis_channel.Init(_redis_bns.c_str(),
                        _load_balancer_name.c_str(), &options) != 0) {
                CWARNING_LOG("fail to init redis channel with server[%s]",
                        _redis_bns.c_str());
                return -1;
            }
            CDEBUG_LOG("success to init redis channel with server[%s]",
                    _redis_bns.c_str());
        } else if (_redis_conf_type == REDIS_CONF_IP_PORT) {
            if (_write_redis_channel.Init(_redis_ip.c_str(), _redis_port, &options) != 0) {
                CWARNING_LOG("fail to init redis channel with server[%s:%u]",
                        _redis_ip.c_str(), _redis_port);
                return -1;
            }
            CDEBUG_LOG("success to init redis channel with server[%s:%u]",
                    _redis_ip.c_str(), _redis_port);
        } else {
            CWARNING_LOG("fail to init redis channel with invalid conf type[%u]",
                    _redis_conf_type);
            return -1;
        }
    }

    if (FLAGS_enable_idc_redis) {
        base::StringSplitter sp(_idc_redis_bns.c_str(), ',');
        _idc_size = 0;
        while (sp) {
            std::string idc_bns(sp.field(), sp.length());
            CDEBUG_LOG("get bns %s", idc_bns.c_str());
            if (FLAGS_redis_write_read_split) {
                options.max_retry = _idc_max_retry;
            }
            options.timeout_ms = _idc_timeout_ms;
            if (_redis_conf_type == REDIS_CONF_BNS) {
                if (_idc_redis_channel[_idc_size].Init(idc_bns.c_str(),
                            _load_balancer_name.c_str(), &options) != 0) {
                    CWARNING_LOG("fail to init redis channel with server[%s]",
                            idc_bns.c_str());
                    return -1;
                }
                _is_idc_initialized[_idc_size] = true;
                _idc_size++;
                CDEBUG_LOG("success to init redis channel with server[%s]",
                        idc_bns.c_str());
            } else if (FLAGS_redis_write_read_split && _redis_conf_type == REDIS_CONF_IP_PORT) {
                if (_idc_redis_channel[_idc_size].Init(_redis_ip.c_str(), _redis_port, &options) != 0) {
                    CWARNING_LOG("fail to init redis channel with server[%s]",
                            idc_bns.c_str());
                    return -1;
                }
                _is_idc_initialized[_idc_size] = true;
                _idc_size++;
                CDEBUG_LOG("success to init redis channel with server[%s]",
                        idc_bns.c_str());
            
            } else {
                CWARNING_LOG("fail to init redis channel with invalid conf type[%u]",
                        _redis_conf_type);
            }
            ++sp;
        }
    }

    _is_initialized = true;
    CDEBUG_LOG("success to init redis channel");
    return 0;
}

CacheRedisClient::CacheRedisClient() {
    //_redis_channel留到initialize时初始化
    _connection_type.clear();
    _timeout_ms = 0;
    _max_retry = 0;
    _redis_bns.clear();
    _idc_redis_bns.clear();
    _load_balancer_name.clear();
    _is_initialized = false;
    _redis_conf_type = 2;
    _redis_ip.clear();
    _redis_port = 6379;
    _idc_size = 0;
    _idc_timeout_ms = 0;
}

bool CacheRedisClient::get(bsl::string redis_key,
        baidu::rpc::RedisResponse& redis_response) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    if (!redis_req.AddCommand("GET %s", redis_key.c_str())) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command GET %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    // redis-server工作的基本前提就是response和request按序一一对应
    if (redis_response.reply_size() == 0 ||
            redis_response.reply_size() != redis_req.command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response.reply_size(), redis_req.command_size());
        return false;
    }
    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response.reply_size(), redis_req.command_size());
    return true;
}

bool CacheRedisClient::get_v1(bsl::string redis_key,
        baidu::rpc::RedisResponse& redis_response) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    if (!redis_req.AddCommand("GET %s", redis_key.c_str())) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command GET %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _read_redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    // redis-server工作的基本前提就是response和request按序一一对应
    if (redis_response.reply_size() == 0 ||
            redis_response.reply_size() != redis_req.command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response.reply_size(), redis_req.command_size());
        return false;
    }
    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response.reply_size(), redis_req.command_size());
    return true;
}

bool CacheRedisClient::mget(const std::vector<bsl::string>& redis_key,
        baidu::rpc::RedisResponse& redis_response) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }
    baidu::rpc::RedisRequest redis_req;
    for (size_t idx = 0; idx  < redis_key.size(); ++idx) {
        if (redis_key[idx].empty() || !redis_req.AddCommand("GET %s", redis_key[idx].c_str())) {
            continue;
        }
        CDEBUG_LOG("add redis command[%zu] GET %s", idx, redis_key[idx].c_str());
    }

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    // redis-server工作的基本前提就是response和request按序一一对应
    if (redis_response.reply_size() == 0 ||
            redis_response.reply_size() != redis_req.command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response.reply_size(), redis_req.command_size());
        return false;
    }
    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response.reply_size(), redis_req.command_size());
    return true;
}

bool CacheRedisClient::incr(bsl::string redis_key,
        uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (!redis_req.AddCommand("INCR %s EX %u",
                redis_key.c_str(),
                key_ttl)) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command INCR %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    return true;
}

bool CacheRedisClient::setex(bsl::string redis_key,
        std::string redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (!redis_req.AddCommand("SET %s %b EX %u",
                redis_key.c_str(),
                redis_value.c_str(),
                redis_value.size(),
                key_ttl)) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command SET %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    return true;
}

bool CacheRedisClient::setex_v1(bsl::string redis_key,
        std::string redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (!redis_req.AddCommand("SET %s %b EX %u",
                redis_key.c_str(),
                redis_value.c_str(),
                redis_value.size(),
                key_ttl)) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command SET %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _write_redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    return true;
}

bool CacheRedisClient::msetex_v1(const std::vector<bsl::string>& redis_key,
        const std::vector<bsl::string>& redis_value, const std::vector<uint32_t> key_ttls) {
    if (!_is_initialized || redis_key.empty() || redis_key.size() != redis_value.size() || 
            redis_key.size() != key_ttls.size()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty || key_size != val_size");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    for (size_t idx = 0; idx < redis_key.size(); ++idx) {
        if (!redis_req.AddCommand("SET %s %b EX %u",
                    redis_key[idx].c_str(),
                    redis_value[idx].c_str(),
                    redis_value[idx].size(),
                    key_ttls[idx])) {
            continue;
        }
        CDEBUG_LOG("add redis command[%zu] SET %s", idx, redis_key[idx].c_str());
    }

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");
    return true;
}

bool CacheRedisClient::incrby_expire_keys(const std::vector<bsl::string>& redis_key,
        const std::vector<uint32_t>& redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty() || redis_key.size() != redis_value.size()) {
        CWARNING_LOG("redis client is not initialized || redis_key empty || key_size != val_size");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    for (size_t idx = 0; idx < redis_key.size(); ++idx) {
        if (!redis_req.AddCommand("INCRBY %s %u",
                    redis_key[idx].c_str(),
                    redis_value[idx])) {
            continue;
        }
        if (!redis_req.AddCommand("EXPIRE %s %u",
                    redis_key[idx].c_str(),
                    key_ttl)) {
            continue;
        }
        CDEBUG_LOG("add autobid redis INCRBY key[%s] value[%u]", redis_key[idx].c_str(), redis_value[idx]);
    }

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    return true;
}

bool CacheRedisClient::msetex(const std::vector<bsl::string>& redis_key,
        const std::vector<bsl::string>& redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty() || redis_key.size() != redis_value.size()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty || key_size != val_size");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    for (size_t idx = 0; idx < redis_key.size(); ++idx) {
        if (!redis_req.AddCommand("SET %s %b EX %u",
                    redis_key[idx].c_str(),
                    redis_value[idx].c_str(),
                    redis_value[idx].size(),
                    key_ttl)) {
            continue;
        }
        CDEBUG_LOG("add redis command[%zu] SET %s", idx, redis_key[idx].c_str());
    }

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    return true;
}

bool CacheRedisClient::async_setex(bsl::string redis_key,
        std::string redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (!redis_req.AddCommand("SET %s %b EX %u",
                redis_key.c_str(),
                redis_value.c_str(),
                redis_value.size(),
                key_ttl)) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("async add redis command SET %s", redis_key.c_str());

    for (uint32_t i = 0; i < _idc_size; i++) {
        if (_is_idc_initialized[i]) {
            baidu::rpc::Controller cntl;
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                _idc_redis_channel[i].CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
            }
            if (cntl.Failed()) {
                CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                        base::endpoint2str(cntl.remote_side()).c_str(),
                        cntl.ErrorText().c_str());
                continue;
            }
            CDEBUG_LOG("async set %s", redis_value.c_str());
        }
    }

    return true;
}

bool CacheRedisClient::async_setex_v1(bsl::string redis_key,
        std::string redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (!redis_req.AddCommand("SET %s %b EX %u",
                redis_key.c_str(),
                redis_value.c_str(),
                redis_value.size(),
                key_ttl)) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("async add redis command SET %s", redis_key.c_str());

    CDEBUG_LOG("add redis command SET %s", redis_key.c_str());
    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _write_redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
    }
    CDEBUG_LOG("redis channel call method success");
    for (uint32_t i = 0; i < _idc_size; i++) {
        if (_is_idc_initialized[i]) {
            baidu::rpc::Controller* cntl = new baidu::rpc::Controller;
            baidu::rpc::RedisResponse* redis_response_ptr = new baidu::rpc::RedisResponse;
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                _idc_redis_channel[i].CallMethod(NULL, cntl, &redis_req, redis_response_ptr, 
                    baidu::rpc::NewCallback(OnRPCDone, redis_response_ptr, cntl));
            }
            CDEBUG_LOG("async idx:%u set %s", i, redis_value.c_str());
        }
    }


    return true;
}
bool CacheRedisClient::rm_key(bsl::string& redis_key) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }
    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    if (redis_key.empty() || !redis_req.AddCommand("del %s", redis_key.c_str())) {
        return false;
    }
    CDEBUG_LOG("async add redis command SET %s", redis_key.c_str());

    baidu::rpc::Controller cntl;
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _write_redis_channel.CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
    }
    if (cntl.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(cntl.remote_side()).c_str(),
                cntl.ErrorText().c_str());
    }
    CDEBUG_LOG("redis channel call method success");
    for (uint32_t i = 0; i < _idc_size; i++) {
        if (_is_idc_initialized[i]) {
            baidu::rpc::Controller* cntl = new baidu::rpc::Controller;
            baidu::rpc::RedisResponse* redis_response_ptr = new baidu::rpc::RedisResponse;
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                _idc_redis_channel[i].CallMethod(NULL, cntl, &redis_req, redis_response_ptr, 
                    baidu::rpc::NewCallback(OnRPCDone, redis_response_ptr, cntl));
            }
            CDEBUG_LOG("async rm key idx:%u", i);
        }
    }
    return true;
}

bool CacheRedisClient::async_msetex(const std::vector<bsl::string>& redis_key,
        const std::vector<bsl::string>& redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty() || redis_key.size() != redis_value.size()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty || key_size != val_size");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    baidu::rpc::RedisResponse redis_response;
    for (size_t idx = 0; idx < redis_key.size(); ++idx) {
        if (!redis_req.AddCommand("SET %s %b EX %u",
                    redis_key[idx].c_str(),
                    redis_value[idx].c_str(),
                    redis_value[idx].size(),
                    key_ttl)) {
            continue;
        }
        CDEBUG_LOG("async add redis command[%zu] SET %s", idx, redis_key[idx].c_str());
    }

    for (uint32_t i = 0; i < _idc_size; i++) {
        if (_is_idc_initialized[i]) {
            baidu::rpc::Controller cntl;
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                _idc_redis_channel[i].CallMethod(NULL, &cntl, &redis_req, &redis_response, NULL);
            }
            if (cntl.Failed()) {
                CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                        base::endpoint2str(cntl.remote_side()).c_str(),
                        cntl.ErrorText().c_str());
                continue;
            }
            CDEBUG_LOG("async redis channel[%u] call method success", i);
        }
    }

    return true;
}
bool CacheRedisClient::async_msetex_v1(const std::vector<bsl::string>& redis_key,
        const std::vector<bsl::string>& redis_value, uint32_t key_ttl) {
    if (!_is_initialized || redis_key.empty() || redis_key.size() != redis_value.size()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty || key_size != val_size");
        return false;
    }

    baidu::rpc::RedisRequest redis_req;
    for (size_t idx = 0; idx < redis_key.size(); ++idx) {
        if (!redis_req.AddCommand("SET %s %b EX %u",
                    redis_key[idx].c_str(),
                    redis_value[idx].c_str(),
                    redis_value[idx].size(),
                    key_ttl)) {
            continue;
        }
        CDEBUG_LOG("async add redis command[%zu] SET %s", idx, redis_key[idx].c_str());
    }
    for (uint32_t i = 0; i < _idc_size; i++) {
        if (_is_idc_initialized[i]) {
            baidu::rpc::Controller* cntl = new baidu::rpc::Controller;
            baidu::rpc::RedisResponse* redis_response = new baidu::rpc::RedisResponse;
            {
                ::im::gst::QueryEnvCaptureGuard query_env;
                _idc_redis_channel[i].CallMethod(NULL, cntl, &redis_req, redis_response, 
                    baidu::rpc::NewCallback(OnRPCDone, redis_response, cntl));
            }
            CDEBUG_LOG("async redis channel[%u] call method success", i);
        }
    }


    return true;
}

// 半同步发送mget请求
bool CacheRedisClient::semi_sync_mget_send(
        const std::vector<bsl::string>& redis_key,
        std::vector<bsl::string>& final_redis_key,
        baidu::rpc::RedisRequest& redis_req,
        baidu::rpc::RedisResponse& redis_response,
        baidu::rpc::Controller& controller) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized or redis_key empty");
        return false;
    }

    for (size_t idx = 0; idx  < redis_key.size(); ++idx) {
        if (redis_key[idx].empty() || !redis_req.AddCommand("GET %s", redis_key[idx].c_str())) {
            continue;
        }
        CDEBUG_LOG("semi_sync_mget_send add redis command[%zu] GET %s",
                idx, redis_key[idx].c_str());
        final_redis_key.emplace_back(redis_key[idx]);
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _redis_channel.CallMethod(NULL, &controller, &redis_req, &redis_response, baidu::rpc::DoNothing());
    }
    CDEBUG_LOG("semi_sync_mget_send req command size[%d]", redis_req.command_size());
    return true;
}

//半同步接收mget返回
bool CacheRedisClient::semi_sync_mget_recv(
        baidu::rpc::Controller& controller,
        baidu::rpc::RedisRequest& redis_req,
        baidu::rpc::RedisResponse& redis_response,
        int64_t& elapsed_time) {
    if (!_is_initialized) {
        CDEBUG_LOG("redis client is not initialized");
        return false;
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(controller.call_id());
    }
    
    elapsed_time = controller.latency_us();

    if (controller.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(controller.remote_side()).c_str(),
                controller.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    if (redis_response.reply_size() == 0 ||
            redis_response.reply_size() != redis_req.command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response.reply_size(), redis_req.command_size());
        return false;
    }

    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response.reply_size(), redis_req.command_size());
    return true;
}

bool CacheRedisClient::async_get_send(bsl::string& redis_key,
            baidu::rpc::RedisRequest& redis_req,
            baidu::rpc::RedisResponse& redis_response,
            baidu::rpc::Controller& controller) {
    if (!_is_initialized || redis_key.empty()) {
        CDEBUG_LOG("redis client is not initialized || redis_key empty");
        return false;
    }
    
    if (!redis_req.AddCommand("GET %s", redis_key.c_str())) {
        CWARNING_LOG("redis request add command[%s] fail", redis_key.c_str());
        return false;
    }
    CDEBUG_LOG("add redis command GET %s", redis_key.c_str());

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _read_redis_channel.CallMethod(NULL, &controller, &redis_req, &redis_response, baidu::rpc::DoNothing());
    }
    return true;
}

bool CacheRedisClient::async_get_recv(baidu::rpc::Controller& controller,
        baidu::rpc::RedisRequest& redis_req,
        baidu::rpc::RedisResponse& redis_response,
        int64_t& elapsed_time) {
    if (!_is_initialized) {
        CDEBUG_LOG("redis client is not initialized");
        return false;
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(controller.call_id());
    }
    elapsed_time = controller.latency_us();

    if (controller.Failed()) {
        CWARNING_LOG("redis channel interact fail[%s], msg[%s]",
                base::endpoint2str(controller.remote_side()).c_str(),
                controller.ErrorText().c_str());
        return false;
    }
    CDEBUG_LOG("redis channel call method success");

    if (redis_response.reply_size() == 0 ||
            redis_response.reply_size() != redis_req.command_size()) {
        CWARNING_LOG("response size[%d] isn't equal to request size[%d]",
                redis_response.reply_size(), redis_req.command_size());
        return false;
    }

    CDEBUG_LOG("redis response size[%d], req command size[%d]",
            redis_response.reply_size(), redis_req.command_size());
    return true;
}

} // feedas
} // feed
