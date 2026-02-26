#pragma once

#include <set>
#include <string>
#include <mutex>
#include <queue>
#include <vector>
#include <memory.h>
#include <string.h>
#include <pthread.h>
#include <cm_utility/singleton.h>
#include <baidu/rpc/policy/baidu_naming_service.h>
#include <baidu/rpc/naming_service.h>
#include "feedas_utils.h"
#include "jd_rt.pb.h"
#include "pa_rpc_conf_parser.h"

namespace feed {
namespace feedas {

typedef uint32_t(*Hasher)(const void *, size_t);

struct DeviceInfo {
    // 1: idfa; 2: imei; 3: idfa_md5; 4: imei_md5;
    // 5: idfa_md5_b64; 6: imei_md5_b64
    uint8_t type;
    // 发送给jd的id
    static const uint32_t MAX_ID_LEN = 40;
    static const uint32_t MAX_ORI_ID_LEN = 512;
    static const uint32_t MAX_REC_PROD_NUM = 500;
    static const uint32_t MAX_IP_LEN = 40;
    static const uint32_t MAX_IAD_LEN = 10;
    char id[MAX_ID_LEN + 1];
    char key[MAX_ID_LEN + 1];
    char ori_id[MAX_ORI_ID_LEN + 1];
    char oaid[MAX_ORI_ID_LEN + 1];
    char oaid_md5[MAX_ID_LEN + 1];

    // id签名
    uint64_t sign;
    // for jd flow type identifying
    pa::dsp::interface::JdFlowType jd_flow_type;
    // 最近更新的时间戳
    uint64_t last_update_time;
    // 当前绑定的创意数
    uint32_t idea_binding_size;
    // 安装京东
    bool install_jd;
    // 手百活跃度
    uint32_t gs_activity;
    // exp
    uint32_t exp_id;
    // 用户ID
    uint32_t cust_id;

    // RTA 推荐商品列表
    uint64_t rec_prods[MAX_REC_PROD_NUM];
    int rec_prod_num;

    char ip[MAX_IP_LEN + 1];
    // 流量searchid
    uint64_t sid;
    // bdrp集群id 
    uint32_t bdrp_split;

    // 媒体信息
    uint64_t media_id;
    char tu[MAX_ID_LEN + 1];
    char app_identifier_md5[NORMAL_BUFFER_LEN + 1];
    // src_id
    uint64_t src_id;
    // iad_ex
    uint64_t installed_app_list[MAX_IAD_LEN];
    int app_num;

    DeviceInfo() {
        memset(this, 0, sizeof(*this));
    }
    inline bool operator<(const struct DeviceInfo& rhs) const {
        bool ret = strcmp(this->id, rhs.id) < 0;
        if (ret) {
            return ret;
        }
        if (this->jd_flow_type != rhs.jd_flow_type) {
            return this->jd_flow_type > rhs.jd_flow_type;
        }
        return this->cust_id > rhs.cust_id;
    }
};

class ExrtDevUpdater {
private:
    class Updater {
    public:
        Updater(ExrtDevUpdater *owner, Hasher hasher) :
            _owner(owner), _hasher(hasher) {}
        ~Updater() {
            if (_proxy_stub) {
                delete _proxy_stub;
            }
        }

        void run();
        static void *run_self(void *self);

        void stop();

    private:
        bool init();
        void reset();
        void sleep();

    public:
        inline void set_tid(pthread_t tid) {
            _tid = tid;
        }

    private:
        pthread_t _tid;
        bool _alive;

        ExrtDevUpdater *_owner;
        Hasher _hasher;
        pa::dsp::interface::JdProxyService_Stub* _proxy_stub;
        pa::dsp::interface::JdProxyRequest       _proxy_request;
        pa::dsp::interface::JdProxyResponse      _proxy_response;
    };

    struct HashNode {
        HashNode(uint32_t h) :
            hash(h),
            last_update_ts(get_timestamp()),
            should_update(false) {}

        uint32_t hash;
        uint32_t last_update_ts;
        bool should_update;
        std::set<DeviceInfo> to_update;

        inline bool operator<(const HashNode &rhs) const {
            return hash < rhs.hash;
        }
        inline bool operator<(const uint32_t code) const {
            return hash < code;
        }
    };

public:
    friend class cm_utility::Singleton<ExrtDevUpdater>;
    static ExrtDevUpdater* get_instance() {
        return cm_utility::Singleton<ExrtDevUpdater>::get();
    }
private:
    ExrtDevUpdater() : _device_num(0) {}
    ~ExrtDevUpdater();

// updater
public:
    bool start_update();
    void stop_update();
private:
    void run();
    static void *run_self(void *self);
    bool eval_updater_conf();
    std::vector<Updater *> _updater_list;

// fifo
public:
    void push(DeviceInfo &device);
private:
    size_t pop(std::set<DeviceInfo> &out);
    inline size_t get_device_num() {
        return _device_num;
    }
private:
    std::mutex _fifo_mtx;
    size_t _device_num;


public:
    BaiduRpcClient& jd_proxy_client() {
        return _jd_proxy_client;
    }
private:
    BaiduRpcClient _jd_proxy_client;

// hash ring
private:
    std::vector<HashNode>::iterator find_hash_node(uint32_t hash);
    std::vector<HashNode>::iterator find_hash_node(const DeviceInfo &device);
private:
    Hasher _hasher;
    std::vector<HashNode> _hash_ring;
    std::queue<std::vector<HashNode>::iterator> _toupdate_nodes;

// naming service
private:
    bool update_hash_ring();
    bool init_hash_ring();

    void add_hash_node(const std::string &endpoint);
    void remove_hash_node(const std::string &endpoint);

    void add_hash_node(const std::string &endpoint, uint32_t hash);
    void remove_hash_node(const std::string &endpoint, uint32_t hash);

    void get_hash_list(const std::string &endpoint, std::vector<uint32_t> &hash_out);

private:
    pthread_t _tid;
    bool _alive;

    std::string _bns_addr;
    std::vector<::baidu::rpc::ServerNode> _server_node_list;
    ::baidu::rpc::policy::BaiduNamingService _naming_service;

    std::set<std::string> _last_ep_set, _cur_ep_set;
    std::set<std::string> _added_ep_set, _removed_ep_set;

// util
private:
    template<typename _tItem>
    inline static void get_added_item(std::set<_tItem> &front, std::set<_tItem> &next,
            std::set<_tItem> &added_out) {
        for (auto &item : next) {
            if (front.find(item) == front.end()) {
                added_out.insert(item);
            }
        }
    }

};

} // namespace feed
} // namespace feedas

