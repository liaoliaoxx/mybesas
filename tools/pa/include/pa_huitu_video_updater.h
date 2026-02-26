#ifndef BAIDU_PA_DSP_AS_HUITU_VIDEO_UPDATER_H
#define BAIDU_PA_DSP_AS_HUITU_VIDEO_UPDATER_H

#include <mutex>
#include <vector>
#include <unordered_map>
#include <memory.h>
#include <string.h>
#include <pthread.h>
#include <cm_utility/singleton.h>
#include <baidu/rpc/channel.h>
#include "feedas_process_data.h"
#include "pa_rpc_conf_parser.h"

namespace feed {
namespace feedas {

// 慧图视频生成URL缓冲区
// 对于每个URL会记录miss掉的个数
class PaHuituVideoCache {
public:
    PaHuituVideoCache() {}
    virtual ~PaHuituVideoCache() {}

public:
    int put(std::string & video_url);
    int get(std::unordered_map<std::string, uint32_t>* p_videos_map, uint32_t cnt);
    uint32_t size() {
        return _video_url_map.size();
    }

private:
    std::unordered_map<std::string, uint32_t> _video_url_map;
    std::mutex _mtx;
};

class PaHuituVideoUpdateWorker {
public:
    friend class PaHuituVideoUpdater;
    PaHuituVideoUpdateWorker(): _p_channel(NULL) {}
    ~PaHuituVideoUpdateWorker() {}
    static void* schedule(void*);

private:
    int init();
    int reset();
    int run();
    void sleep();
    
    void set_channel(BaiduRpcClient& client) {
        _p_channel = client.get_default_channel();
    };

private:
    pthread_t _tid;
    baidu::rpc::Channel * _p_channel;
};

class PaHuituVideoUpdater {
public:
    friend class PaHuituVideoUpdateWorker;
    friend class cm_utility::Singleton<PaHuituVideoUpdater>;
    static PaHuituVideoUpdater * get_instance() {
        return cm_utility::Singleton<PaHuituVideoUpdater>::get();
    }
private:
    PaHuituVideoUpdater() {};
    virtual ~PaHuituVideoUpdater();

public:
    bool initialize();
    // 收集生成视频URL
    int collect(std::string video_url);
    // 通知慧图video server,根据提供的视频URL合成视频
    int start_update();
    void stop_update();

private:
    BaiduRpcClient _video_huitu_client;

    PaHuituVideoCache _video_cache;
    std::vector<PaHuituVideoUpdateWorker*> _workers;
};

} // namespace feedas
} // namespace feed

#endif
