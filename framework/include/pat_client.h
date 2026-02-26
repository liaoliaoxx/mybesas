#ifndef APP_ECOM_FEED_FEEDAS_PAT_CLIENT_H
#define APP_ECOM_FEED_FEEDAS_PAT_CLIENT_H

#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "feed_service.pb.h"
#include "feedpat.pb.h"
#include "feedpat_common.pb.h"
#include "common_data_struct.h"
#include "upin_process_module.h"
#include "feedas_defines.h"

namespace feed {
namespace feedas {

const static uint32_t MAX_PAT_SHARD_NUM = 4;

struct Talk {
    Talk():is_use(false), status(false) {}
    void clear() {
        is_use = false;
        status = false;
    }
    bool is_use;
    bool status;
};


class PatClientCtx {
public:
    PatClientCtx();
    ~PatClientCtx() {}
    int init_context();
    int clear();
    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* q_ctx, const im::remix::timer_t& mod_query_time);

    std::vector<std::string> _pat_ip_list;
    uint32_t shard_num;
    // 记录哪些分库请求成功
    uint32_t pat_send_status;
    // 记录哪些分库接收成功
    uint32_t pat_recv_status;
    Talk talks[MAX_PAT_SHARD_NUM];
    friend class PatClient;
};

class ThreadData;
class PatClient{
public:
    PatClient() {};
    ~PatClient() {};

    im::remix::remix_ret_t prepare_request(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx,
                im::remix::PbrpcModQueryContext* curr_ctx,
                const std::string& request_message_name,
                const std::string& response_message_name);

    im::remix::remix_ret_t make_pat_request(
                im::feedpat::interface::FeedpatRequest* pat_request,
                im::remix::QueryContext *q_ctx);

    im::remix::remix_ret_t handle_response(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx,
                im::remix::PbrpcModQueryContext* curr_ctx);

    im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx,
            im::remix::PbrpcModQueryContext* module_ctx,
            const std::string& service_name);

    int  parse_pat_response(
            im::feedpat::interface::FeedpatResponse* response);

    void set_device_info(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::DeviceInfo* device_info);

    void set_user_info(
            im::remix::QueryContext* q_ctx,
            UpinProcessQueryCtx* upin_ctx,
            im::feedpat::interface::UserInfo* user_info);

    void set_network_info(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::NetworkInfo* network_info);

    void set_ad_filter(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::FeedpatRequest* pat_request);

    void add_ad_filter(
            im::remix::QueryContext* q_ctx);

    void add_shown_adinfo(
            im::remix::QueryContext* q_ctx);

    void set_shown_adinfo(
            pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad, 
            ShownAdInfo& adinfo);

    void set_content_info(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::ContentInfo* content_info);

    void set_kt_keywords(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::FeedpatRequest* pat_request);

    void set_trans_data(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::FeedpatRequest* pat_request);

    void set_exrt_to_pat(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::AsTransData* trans_data,
            uint32_t rt_feature_limit);

    static int expect_run_time(const std::string& service_name);
    
    static im::remix::remix_ret_t init_monitor_item();


    ::google::protobuf::Message* get_response(size_t idx,
            ::google::protobuf::RpcController** cntl,
            im::remix::PbrpcModQueryContext* curr_ctx);

    bool add_request(im::remix::QueryContext *q_ctx, 
            ::google::protobuf::RpcController* cntl,
            ::google::protobuf::Message* request,
            im::remix::PbrpcModQueryContext* curr_ctx,
            const std::string& response_message_name,
            const int part_idx);
    
    PatClientCtx* get_self_context();

    void clear();

    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

    PatClientCtx _pat_client_ctx;

};

} // namespace feedas
} // namespace feed

#endif  // APP_ECOM_FEED_FEEDAS_PAT_CLIENT_H
