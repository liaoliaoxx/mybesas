#include "feedas_process_data.h"
#include "feedas_gflags.h"
#include "pa_bdrp_device_updater.h"
#include <pb_to_json.h>
#include <baidu/rpc/policy/hasher.h>
#include "feedas_bvar.h"
#include <time.h>

namespace feed {
namespace feedas {

class MutGuard {
public:
    inline MutGuard(std::mutex *mut) : _mut(mut) {
        _mut->lock();
    }
    inline ~MutGuard() {
        _mut->unlock();
    }
private:
    std::mutex *_mut;
};

ExrtDevUpdater::~ExrtDevUpdater() {
    stop_update();
}

bool ExrtDevUpdater::start_update() {
    if (!eval_updater_conf()) {
        return false;
    }

    if (!init_hash_ring()) {
        CFATAL_LOG("init exrt device updater fail !");
        return false;
    }
    // start service update thread
    pthread_create(&_tid, NULL, run_self, this);
    // start device update thread
    int thread_num = PD()->pa_ex_rt_conf->exrt_update_thread_num();
    for (int i = 0; i < thread_num; ++i) {
        Updater *updater = new Updater(this, _hasher);

        pthread_t tid;
        pthread_create(&tid, NULL, Updater::run_self, updater);
        updater->set_tid(tid);

        _updater_list.push_back(updater);
    }
    return true;
}
void ExrtDevUpdater::stop_update() {
    for (Updater *updater : _updater_list) {
        updater->stop();
    }

    _alive = false;
    pthread_join(_tid, NULL);
}

void ExrtDevUpdater::push(DeviceInfo &device) {
    MutGuard gd(&_fifo_mtx);

    auto it = find_hash_node(device);
    uint32_t node_device_num_limit = PD()->pa_ex_rt_conf->node_device_num_limit();
    if (it->to_update.size() < node_device_num_limit) {
        // 强制更新时间从第一条记录插入开始计算
        if (it->to_update.size() == 0) {
            it->last_update_ts = get_timestamp();
        }

        size_t orig_size = it->to_update.size();
        it->to_update.insert(device);
        if (it->to_update.size() != orig_size) {
            ++_device_num;
        }
        WINDOW_AVG_BVAR(device_fifo_full_times_of_1000) << 0;

        // 更新达到更新基准的HashNode
        uint32_t updateble_device_num = PD()->pa_ex_rt_conf->updateble_device_num();
        if (!it->should_update && it->to_update.size() > updateble_device_num) {
            _toupdate_nodes.push(it);
            it->should_update = true;
            CDEBUG_LOG("hash node need update by size[node: %llu]", (uint64_t) it->hash);
            return;
        }
    } else {
        WINDOW_ADDER_BVAR(device_fifo_full_times) << 1;
        WINDOW_AVG_BVAR(device_fifo_full_times_of_1000) << 1000;
    }
    // 更新对超时的HashNode
    // 只有HashNode中数据满了才会插入失败，无需检查是否有数据
    uint32_t update_time_period = PD()->pa_ex_rt_conf->update_time_period();
    if (!it->should_update
            && it->last_update_ts + update_time_period < get_timestamp()) {
        _toupdate_nodes.push(it);
        it->should_update = true;
        CDEBUG_LOG("hash node need update by time[node: %llu]", (uint64_t) it->hash);
    }
}

size_t ExrtDevUpdater::pop(std::set<DeviceInfo> &out) {
    if (out.size() > 0) {
        out.clear();
    }
    if (_toupdate_nodes.empty()) {
        return 0;
    }

    MutGuard gd(&_fifo_mtx);

    if (_toupdate_nodes.empty()) {
        return 0;
    }

    auto it = _toupdate_nodes.front();
    _toupdate_nodes.pop();
    it->last_update_ts = get_timestamp();
    it->should_update = false;
    it->to_update.swap(out);
    _device_num -= out.size();

    return out.size();
}

void ExrtDevUpdater::run() {
    _alive = true;
    time_t last_update_time = time(NULL);
    while (_alive) {
        // 睡眠提前，否则更新失败时不会睡眠
        // sleep for xxx ms
        uint32_t naming_update_period = PD()->pa_ex_rt_conf->naming_update_period(); // ms
        if (naming_update_period > 0) {
            usleep(naming_update_period * 1000);
        }

        if (!update_hash_ring()) {
            if ((time(NULL) - last_update_time > PD()->pa_ex_rt_conf->update_fatal_time())) {
                CFATAL_LOG("update hash ring failed !");
            }
            continue;
        }
        last_update_time = time(NULL);
    }
}
void *ExrtDevUpdater::run_self(void *self) {
    ((ExrtDevUpdater *) self)->run();
    return NULL;
}

bool ExrtDevUpdater::update_hash_ring() {
    _server_node_list.clear();
    time_t start_getserver_time = time(NULL);
    while (_naming_service.GetServers(_bns_addr.c_str(), &_server_node_list)) {
        if (time(NULL) - start_getserver_time > PD()->pa_ex_rt_conf->update_retry_time()) {
            return false;
        }

        uint32_t naming_update_period = PD()->pa_ex_rt_conf->naming_update_period(); // ms
        if (naming_update_period > 0) {
            usleep(naming_update_period * 1000);
        }
    }

    _cur_ep_set.clear();
    for (auto &sn : _server_node_list) {
        _cur_ep_set.insert(base::endpoint2str(sn.addr).c_str());
    }

    _added_ep_set.clear();
    _removed_ep_set.clear();
    get_added_item(_last_ep_set, _cur_ep_set, _added_ep_set);
    get_added_item(_cur_ep_set, _last_ep_set, _removed_ep_set);

    if (_added_ep_set.empty() && _removed_ep_set.empty()) {
        // not need update hash ring
        CDEBUG_LOG("hash ring not need update");
        return true;
    }

    CDEBUG_LOG("update hash ring, added[%zd] removed[%zd]", _added_ep_set.size(), _removed_ep_set.size());
    // need to update, lock mutex
    MutGuard gd(&_fifo_mtx);

    // update hash ring
    for (auto added = _added_ep_set.begin(); added != _added_ep_set.end(); ++added) {
        add_hash_node(*added);
    }
    for (auto removed = _removed_ep_set.begin(); removed != _removed_ep_set.end(); ++removed) {
        remove_hash_node(*removed);
    }
    std::sort(_hash_ring.begin(), _hash_ring.end());

    // reset to update nodes
    std::queue<std::vector<HashNode>::iterator> empty_que;
    _toupdate_nodes.swap(empty_que);
    for (auto it = _hash_ring.begin(); it != _hash_ring.end(); ++it) {
        if (it->should_update) {
            _toupdate_nodes.push(it);
        }
    }

    _last_ep_set.swap(_cur_ep_set);
    return true;
}
bool ExrtDevUpdater::init_hash_ring() {
    return update_hash_ring();
}

std::vector<ExrtDevUpdater::HashNode>::iterator ExrtDevUpdater::find_hash_node(uint32_t hash) {
    auto it = std::lower_bound(_hash_ring.begin(), _hash_ring.end(), hash);
    if (it == _hash_ring.end()) {
        it = _hash_ring.begin();
    }
    return it;
}
std::vector<ExrtDevUpdater::HashNode>::iterator ExrtDevUpdater::find_hash_node(const DeviceInfo &device) {
    return find_hash_node(_hasher(device.key, strlen(device.key)));
}
void ExrtDevUpdater::get_hash_list(const std::string &endpoint, std::vector<uint32_t> &hash_out) {
    if (_hasher == nullptr) {
        CFATAL_LOG("_hasher is nullptr");
        return;
    }
    char host[32];
    uint32_t consis_hash_virtual_node_num = PD()->pa_ex_rt_conf->virtual_node_num_per_serv();
    for (uint32_t i = 0; i < consis_hash_virtual_node_num; ++i) {
        int len = snprintf(host, sizeof(host), "%s-%lu", endpoint.c_str(), i);
        if (len <= 0 || len >= sizeof(host)) {
            CFATAL_LOG("snprintf [%s-%lu] to host[%s] failed, ret[%d]", endpoint.c_str(), i, host, len);           
            continue;
        }
        uint32_t hash = _hasher(host, len);
        hash_out.push_back(hash);
    }
    std::sort(hash_out.begin(), hash_out.end());
}
void ExrtDevUpdater::add_hash_node(const std::string &endpoint) {
    std::vector<uint32_t> hash_list;
    get_hash_list(endpoint, hash_list);
    for (uint32_t hash : hash_list) {
        add_hash_node(endpoint, hash);
    }
}
void ExrtDevUpdater::remove_hash_node(const std::string &endpoint) {
    std::vector<uint32_t> hash_list;
    get_hash_list(endpoint, hash_list);
    for (uint32_t hash : hash_list) {
        remove_hash_node(endpoint, hash);
    }
}
// ExRT不会频繁添加或删除实例，不转移设备号只会造成瞬时少量重复
void ExrtDevUpdater::add_hash_node(const std::string &endpoint, uint32_t hash) {
    _hash_ring.push_back(HashNode(hash));
}
// 删除节点有可能造成设备号被丢弃，还是需要转移一下设备号
void ExrtDevUpdater::remove_hash_node(const std::string &endpoint, uint32_t hash) {
    auto to_rm = find_hash_node(hash);
    auto to_add = find_hash_node(to_rm->hash + 1);

    to_add->last_update_ts = std::min(to_add->last_update_ts, to_rm->last_update_ts);
    for (auto device = to_rm->to_update.begin(); device != to_rm->to_update.end(); ++device) {
        to_add->to_update.insert(*device);
    }

    if (to_add->to_update.size() > 0) {
        uint32_t update_time_period = PD()->pa_ex_rt_conf->update_time_period();
        uint32_t updateble_device_num = PD()->pa_ex_rt_conf->updateble_device_num();
        if (to_add->to_update.size() > updateble_device_num ||
                to_add->last_update_ts + update_time_period > get_timestamp()) {
            to_add->should_update = true;
        }
    }
    _hash_ring.erase(to_rm);
}

bool ExrtDevUpdater::eval_updater_conf() {
    _bns_addr = PD()->pa_ex_rt_conf->proxy_bns_addr();
    _hasher = NULL;
    if (strcmp(PD()->pa_ex_rt_conf->hasher_name().c_str(), "c_murmurhash") == 0) {
        _hasher = ::baidu::rpc::policy::MurmurHash32;
    } else if (strcmp(PD()->pa_ex_rt_conf->hasher_name().c_str(), "c_md5") == 0) {
        _hasher = ::baidu::rpc::policy::MD5Hash32;
    } else {
        CFATAL_LOG("unrecognized hasher name: %s", PD()->pa_ex_rt_conf->hasher_name().c_str());
        return false;
    }

    return true;
}

bool ExrtDevUpdater::Updater::init() {
    if (!_owner->_jd_proxy_client.init("jd_proxy", PD()->pa_client_option_conf->client_option())) {
        CFATAL_LOG("Init pa jd_proxy client failed");
        return false;
    }
    _proxy_stub = new (std::nothrow) pa::dsp::interface::JdProxyService_Stub(_owner->jd_proxy_client().get_default_channel());
    return true;
}
void ExrtDevUpdater::Updater::reset() {
    PROTOBUF_CLEAR(pa::dsp::interface::JdProxyRequest, _proxy_request);
    PROTOBUF_CLEAR(pa::dsp::interface::JdProxyResponse, _proxy_response);
}
void ExrtDevUpdater::Updater::sleep() {
    uint32_t ms = PD()->pa_ex_rt_conf->exrt_update_interval();
    usleep(ms * 1000);
}
void ExrtDevUpdater::Updater::run() {
    _alive = true;
    if (! init()) {
        CFATAL_LOG("init updater failed");
        return;
    }

    std::set<DeviceInfo> update_set;
    while (_alive) {
        WINDOW_AVG_BVAR(device_fifo_size) << _owner->get_device_num();
        update_set.clear();
        if (_owner->pop(update_set) > 0) {
            reset();
            WINDOW_ADDER_BVAR(device_updated_count) << 1;
            WINDOW_AVG_BVAR(device_updated_count_of_1000) << 1000;
            // 构造请求
            for (auto dev = update_set.begin(); dev != update_set.end(); ++dev) {
                pa::dsp::interface::JdProxyRequest_Device* device = _proxy_request.add_devices();
                if (device == nullptr) {
                    CFATAL_LOG("device null ptr");
                    continue;
                }
                device->set_type(static_cast<pa::dsp::interface::DeviceIdType>(dev->type));
                device->set_id(dev->id);
                device->set_sign(dev->sign);
                device->set_flow_type(dev->jd_flow_type);
                device->set_last_update_time(dev->last_update_time);
                device->set_idea_binding_size(dev->idea_binding_size);
                device->set_install_jd(dev->install_jd);
                device->set_gs_activity(dev->gs_activity);
                device->set_exp_id(dev->exp_id);
                device->set_cust_id(static_cast<pa::dsp::interface::ExrtCust>(dev->cust_id));
                if (g_switches_on(enable_pa_rta_trigger)) {
                    for (int i = 0; i < dev->rec_prod_num; ++i) {
                        pa::dsp::interface::JdProxyRequest_RecProd* rec_prod = device->add_prods();
                        if (rec_prod == nullptr) {
                            CFATAL_LOG("JdProxyRequest_RecProd null ptr.");
                            continue;
                        }
                        rec_prod->set_outerid(dev->rec_prods[i]);
                    }
                }
                if (g_switches_on(enable_pa_bdrp_jd_new_interface) && dev->ip[0] != '\0') {
                    device->set_ip(dev->ip);
                }
                if (g_switches_on(enable_pa_rta_support_sid)) {
                    device->set_sid(dev->sid);
                }
                if (g_switches_on(pa_rta_collect_ori_deviceid)) {
                    device->set_ori_device_id(dev->ori_id);
                }
                if (FLAGS_enable_pa_bdrp_split) {
                    device->set_bdrp_split(dev->bdrp_split);
                }

                if (FLAGS_enable_exrt_pass_extra_info) {
                    device->set_media_id(dev->media_id);
                    device->set_src_id(dev->src_id);
                    if (dev->tu[0]) {
                        device->add_tu(dev->tu);
                    }
                    if (dev->app_identifier_md5[0]) {
                        device->set_app_identifier_md5(dev->app_identifier_md5);
                    }
                    for (int i = 0; i < dev->app_num; ++i) {
                        device->add_installed_app_list(dev->installed_app_list[i]);
                    }
                }

                if (FLAGS_pa_exrt_trans_oaid) {
                    if (dev->oaid[0]) {
                        device->set_oaid(dev->oaid);
                    }
                    if (dev->oaid_md5[0]) {
                        device->set_oaid_md5(dev->oaid_md5);
                    }
                }
            }
            CDEBUG_LOG("send %zd devices to proxy", update_set.size());

            if (com_log_enabled(COMLOG_DEBUG)) {
                std::string dump_request;
                ProtoMessageToJson(_proxy_request, &dump_request);
                CDEBUG_LOG("proxy request: [%s]", dump_request.c_str());
            }

            // 发起请求
            ::baidu::rpc::Controller controller;
            auto hash_dev = update_set.begin();
            controller.set_request_code(_owner->_hasher(hash_dev->key, strlen(hash_dev->key)));
            _proxy_stub->update_device(&controller, &_proxy_request, &_proxy_response, NULL);

            // 请求结果
            if (controller.Failed()) {
                if (controller.ErrorCode() == baidu::rpc::ERPCTIMEDOUT) {
                    WINDOW_ADDER_BVAR(jd_proxy_timeout_times) << 1;
                    WINDOW_AVG_BVAR(jd_proxy_timeout_times_of_1000) << 1000;
                } else {
                    WINDOW_AVG_BVAR(jd_proxy_timeout_times_of_1000) << 0;
                }
                CWARNING_LOG("request jd_proxy failed:%s, server:%s", 
                        controller.ErrorText().c_str(),  base::endpoint2str(controller.remote_side()).c_str());
                WINDOW_ADDER_BVAR(jd_proxy_fail_times) << 1;
                WINDOW_AVG_BVAR(jd_proxy_fail_times_of_1000) << 1000;
            } else {
                CDEBUG_LOG("proxy return(%d)", _proxy_response.err_code());
                WINDOW_AVG_BVAR(jd_proxy_fail_times_of_1000) << 0;
                WINDOW_AVG_BVAR(jd_proxy_timeout_times_of_1000) << 0;
            }
        }

        sleep();
    }
}
void *ExrtDevUpdater::Updater::run_self(void *self) {
    ((ExrtDevUpdater::Updater *) self)->run();
    return NULL;
}
void ExrtDevUpdater::Updater::stop() {
    _alive = false;
    pthread_join(_tid, NULL);
}

} // namespace feed
} // namespace feedas
