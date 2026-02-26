#include "pa_huitu_video_updater.h"
#include "feedas_defines.h"

#include "bsl/var/IVar.h"
#include "bsl/var/Int32.h"
#include "bsl/var/Dict.h"
#include "bsl/var/JsonSerializer.h"
#include "bsl/ResourcePool.h"

// #include <unistd.h>

namespace feed {
namespace feedas {

int PaHuituVideoCache::put(std::string & video_url) {
    if (size() >= PD()->pa_huitu_video_conf->max_buffer_size()) {
        CWARNING_LOG("ignore video_url(%s) because buffer is full",
            video_url.c_str());
        return -1;
    }
    _mtx.lock();
    _video_url_map[std::move(video_url)] += 1;
    _mtx.unlock();
    return 0;
}

int PaHuituVideoCache::get(
    std::unordered_map<std::string, uint32_t> * p_videos_map,
    uint32_t cnt) {
    if (size() == 0 || cnt == 0) {
        CDEBUG_LOG("huitu video cache is empty");
        return 0;
    }
    _mtx.lock();
    int n = 0;
    while (n < cnt && size() > 0) {
        auto iter = _video_url_map.begin();
        (*p_videos_map)[iter->first] = iter->second;
        _video_url_map.erase(iter);
        ++n;
    }
    _mtx.unlock();
    return n;
}

PaHuituVideoUpdater::~PaHuituVideoUpdater() {
    stop_update();
}

bool PaHuituVideoUpdater::initialize() {
    if (!_video_huitu_client.init("video_huitu", 
            PD()->pa_client_option_conf->client_option())) {
        CFATAL_LOG("init pa video huitu client failed");
        return false;
    }
    return true;
}

int PaHuituVideoUpdater::collect(std::string video_url) {
    CDEBUG_LOG("collect one video_url:%s", video_url.c_str());
    if (_video_cache.put(video_url) == 0) {
        return 0;
    } else {
        CDEBUG_LOG("collect video_url:[%s] failed", video_url.c_str());
        return -1;
    }
}

int PaHuituVideoUpdater::start_update() {
    if (!initialize()) {
        return -1;
    }

    for (int i = 0; i < PD()->pa_huitu_video_conf->thread_num(); i++) {
        PaHuituVideoUpdateWorker* worker = new PaHuituVideoUpdateWorker();
        worker->set_channel(_video_huitu_client);

        pthread_t tid;
        pthread_create(&tid, NULL, PaHuituVideoUpdateWorker::schedule, worker);
        worker->_tid = tid;
        _workers.emplace_back(worker);
    }
    return 0;
}

void PaHuituVideoUpdater::stop_update() {
    for (auto iter = _workers.begin(); iter != _workers.end(); iter++) {
        PaHuituVideoUpdateWorker* worker = *iter;
        pthread_t tid = worker->_tid;
        pthread_cancel(tid);
        pthread_join(tid, NULL);
        delete worker;
    }
    _workers.clear();
}

void* PaHuituVideoUpdateWorker::schedule(void* arg) {
    PaHuituVideoUpdateWorker* worker = reinterpret_cast<PaHuituVideoUpdateWorker*>(arg);
    if (!worker) {
        return NULL;
    }
    if (worker->init() != 0) {
        return NULL;
    }
    while (1) {
        worker->reset();
        worker->run();
        worker->sleep();
    }
    return NULL;
}

int PaHuituVideoUpdateWorker::init() {
    if (_p_channel != NULL) {
        CDEBUG_LOG("PaHuituVideoUpdateWorker init success");
        return 0;
    }
    CDEBUG_LOG("PaHuituVideoUpdateWorker init failed");
    return -1;
}

int PaHuituVideoUpdateWorker::reset() {
    return 0;
}

void PaHuituVideoUpdateWorker::sleep() {
    uint32_t ms = PD()->pa_huitu_video_conf->update_interval_ms();
    usleep(ms * 1000);
}

int PaHuituVideoUpdateWorker::run() {
    // 记录缓冲区视频URL个数
    // WINDOW_AVG_BVAR(huitu_video_cache_size) << PaHuituVideoUpdater::get_instance()->_video_cache.size();
    uint32_t dcnt = PD()->pa_huitu_video_conf->max_item_per_time();
    std::unordered_map<std::string, uint32_t> dest;
    uint32_t dn = PaHuituVideoUpdater::get_instance()->_video_cache.get(&dest, dcnt);
    if (dn > 0) {
        // DEFINE_BVAR_LATENCY_NO_CMATCH_GUARD(huitu_video);
        // 准备请求数据
        // 数据为如下json
        // {
        //  "VIDEO_URL1": COUNT1,
        //  "VIDEO_URL2": COUNT2,
        // }
        bsl::ResourcePool rp;
        bsl::var::JsonSerializer js;
        bsl::AutoBuffer buf;
        rp.reset();
        bsl::var::IVar & video_dict = rp.create<bsl::var::Dict>();
        for (auto iter = dest.begin(); iter != dest.end(); iter++) {
            video_dict[iter->first.c_str()] = rp.create<bsl::var::Int32>(iter->second);
        }
        js.serialize(video_dict, buf);
        CDEBUG_LOG("PaHuituVideoUpdateWorker send %u video_urls to huitu_video_server, json:%s",
            dn, buf.c_str());

        baidu::rpc::Controller controller;
        controller.http_request().uri() =
            PD()->pa_huitu_video_conf->path();
        controller.http_request().set_method(baidu::rpc::HTTP_METHOD_POST);
        controller.request_attachment().append(buf.c_str());
        // 不设置回调
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            _p_channel->CallMethod(NULL, &controller, NULL, NULL, NULL);
        }
        // 监控 TODO 
        if (controller.Failed()) {
            /*
            if (controller.ErrorCode() == baidu::rpc::ERPCTIMEDOUT) {
                WINDOW_ADDER_BVAR(huitu_video_timeout_times) << 1;
                WINDOW_AVG_BVAR(huitu_video_timeout_times_of_1000) << 1000;
            } else {
                WINDOW_AVG_BVAR(huitu_video_timeout_times_of_1000) << 0;
            }
            WINDOW_ADDER_BVAR(huitu_video_fail_times) << 1;
            WINDOW_AVG_BVAR(huitu_video_fail_times_of_1000) << 1000;
            */
            CWARNING_LOG("request huitu_video failed!");
            return -1;
        } else {
            CDEBUG_LOG("huitu_video return:%d", controller.ErrorCode());
            /*
            WINDOW_AVG_BVAR(huitu_video_fail_times_of_1000) << 0;
            WINDOW_AVG_BVAR(huitu_video_timeout_times_of_1000) << 0;
            */
        }
    }
    return 0;
}

} // namespace feedas
} // namespace feed
