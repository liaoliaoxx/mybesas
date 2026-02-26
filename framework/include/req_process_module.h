#ifndef APP_ECOM_FEED_FEEDAS_REQ_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_REQ_PROCESS_MODULE_H

#include "remix_pub.h"
#include "filter_base_module.h"
#include "im_protocol.h"
//#include "asp-interface/asp_if.idl.h"
#include "feedas-proto/asp_if.idl.h"
#include "common_data_struct.h"
#include "data_manager_module.h"

#include <limits>

namespace feed {
namespace feedas {

enum {
    GPS_SOURCE_DFT      =   0,  //默认,无gps数据
    GPS_SOURCE_ADAPTER  =   1,  //gps来源于上游适配
    GPS_SOURCE_BDAPP    =   2,  //gps来源于百度框或百度浏览器
    GPS_SOURCE_MOPLUS   =   3,  //gps来源于moplus
};

const int ASP_REQUEST_LEN = 2 * 1024 * 1024;
const int MAX_TRAFFIC_RATE = 10000;
const int DEFAULT_PROG_FLOW_LEVEL = 0;

class ReqProcessProcData : public im::remix::ModBaseProcData {
public:
//===== 词表、配置、各种进程级别数据成员定义区域====
    uint32_t _time_interval;


public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);

};

class ReqProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
//===== 数据成员定义区域 ====
    //itp-reader for asp_req_idl which is stored in TD
    itp::req_reader_t<feedas_feed::asp_req_t>* _asp_req_reader;




public:
    virtual int init_context() {
        _p_pool = new bsl::xcompool();
        if (_p_pool == NULL) {
            CFATAL_LOG("_p_pool is null");
            return -1;
        }
        if (_p_pool->create(1 << 20) != 0) {
            CWARNING_LOG("create _p_pool fail");
            return -1;
        }
        _p_pool->clear();
        _p_resource_pool = new bsl::ResourcePool(*_p_pool);
        if (_p_resource_pool == NULL) {
            CFATAL_LOG("_p_resource_pool is null");
            return -1;
        }
        _p_resource_pool->reset();
        evp_ctx = EVP_MD_CTX_create();

        clear();
        return 0;
    }

    virtual int clear() {
        ModBaseQueryContext::clear();

        _p_resource_pool->reset();
        _p_pool->clear();
        _freq_control_trade2_set.clear();
        _showninfo_trade2_dedup_set.clear();
        _showninfo_winfo_dedup_set.clear();
        _showninfo_title_sign_dedup_set.clear();
        _showninfo_brand_sign_dedup_set.clear();
        _showninfo_ideaid_dedup_set.clear();
        _showninfo_user_dedup_set.clear();
        _showninfo_fdmcid_dedup_set.clear();
        _showninfo_video_sign_dedup_set.clear();
        _showninfo_csid_dedup_set.clear();
        _user_dislike_idea_dedup_set.clear();
        _user_dislike_idea_for_entity_dedup_set.clear();
        _user_dislike_userid_dedup_set.clear();
        _user_dislike_advlist.clear();
        _user_dislike_time_vector.clear();
        _user_dislike_high_trade_table.clear();
        _user_dislike_trade1_table.clear();
        _user_dislike_meg_trade1_table.clear();
        _userid_freq_control_set.clear();
        _iqiyi_url_sign_freq_control_set.clear();
        _user_dislike_freq = 0;
        _showninfo_time_interval = 0;
        _showninfo_trade2_dedup_table.clear();
        _showninfo_winfo_dedup_table.clear();
        _showninfo_ideaid_dedup_table.clear();
        _showninfo_title_sign_dedup_table.clear();
        _showninfo_brand_sign_dedup_table.clear();
        _showninfo_user_dedup_table.clear();
        _showninfo_fdmcid_dedup_table.clear();
        _showninfo_video_sign_dedup_table.clear();
        _showninfo_csid_dedup_table.clear();
        _showninfo_user_dedup_freq = 0;
        _showninfo_winfo_dedup_freq = 0;
        _showninfo_ideaid_dedup_freq = 0;
        _showninfo_fdmcid_dedup_freq = 0;
        _showninfo_title_sign_dedup_freq = 0;
        _showninfo_brand_sign_dedup_freq = 0;
        _showninfo_trade2_dedup_freq = 0;
        _showninfo_video_sign_dedup_freq = 0;
        _showninfo_csid_dedup_freq = 0;
        _showninfo_user_freq_time_interval = 0;
        _showninfo_title_sign_freq_time_interval = 0;
        _showninfo_brand_sign_freq_time_interval = 0;
        _showninfo_winfo_freq_time_interval = 0;
        _showninfo_ideaid_freq_time_interval = 0;
        _showninfo_is_use_front_chain_time = 0;
        _showninfo_trade2_freq_time_interval = 0;
        _showninfo_video_sign_freq_time_interval = 0;
        _showninfo_csid_freq_time_interval = 0;
        _shown_adinfo_list.clear();
        _vertical_info_vec.clear();
        _metainfo_id_vec.clear();
        return 0;
    }

    bsl::ResourcePool* get_p_resource_pool() {
        return im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>();
        //return _p_resource_pool;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_winfo_dedup_table() {
        return _showninfo_winfo_dedup_table;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_ideaid_dedup_table() {
        return _showninfo_ideaid_dedup_table;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_title_sign_dedup_table() {
        return _showninfo_title_sign_dedup_table;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_brand_sign_dedup_table() {
        return _showninfo_brand_sign_dedup_table;
    }

    std::map<uint32_t, uint32_t>& get_showninfo_user_dedup_table() {
        return _showninfo_user_dedup_table;
    }

    std::map<std::string, uint32_t>& get_showninfo_fdmcid_dedup_table() {
        return _showninfo_fdmcid_dedup_table;
    }

    std::map<uint32_t, uint32_t>& get_showninfo_trade2_dedup_table() {
        return _showninfo_trade2_dedup_table;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_video_sign_dedup_table() {
        return _showninfo_video_sign_dedup_table;
    }

    std::map<uint64_t, uint32_t>& get_showninfo_csid_dedup_table() {
        return _showninfo_csid_dedup_table;
    }

    std::set<uint32_t>& get_freq_control_trade2_set() {
        return _freq_control_trade2_set;
    }
    std::set<uint32_t>& get_showninfo_trade2_dedup_set() {
        return _showninfo_trade2_dedup_set;
    }
    
    std::set<uint64_t>& get_showninfo_winfo_dedup_set() {
        return _showninfo_winfo_dedup_set;
    }
    
    std::set<uint32_t>& get_showninfo_user_dedup_set() {
        return _showninfo_user_dedup_set;
    }

    std::set<uint64_t>& get_showninfo_title_sign_dedup_set() {
        return _showninfo_title_sign_dedup_set;
    }
    
    std::set<uint64_t>& get_showninfo_brand_sign_dedup_set() {
        return _showninfo_brand_sign_dedup_set;
    }

    std::set<uint64_t>& get_showninfo_ideaid_dedup_set() {
        return _showninfo_ideaid_dedup_set;
    }

    std::set<uint64_t>& get_showninfo_video_sign_dedup_set() {
        return _showninfo_video_sign_dedup_set;
    }

    std::set<uint64_t>& get_showninfo_csid_dedup_set() {
        return _showninfo_csid_dedup_set;
    }
    
    uint32_t get_showninfo_time_interval() {
        return _showninfo_time_interval;
    }
    uint32_t get_showninfo_trade2_dedup_freq() {
        return _showninfo_trade2_dedup_freq;
    }
    uint32_t get_showninfo_user_dedup_freq() {
        return _showninfo_user_dedup_freq;
    }
    uint32_t get_showninfo_winfo_dedup_freq() {
        return _showninfo_winfo_dedup_freq;
    }
    uint32_t get_showninfo_ideaid_dedup_freq() {
        return _showninfo_ideaid_dedup_freq;
    }
    uint32_t get_showninfo_fdmcid_dedup_freq() {
        return _showninfo_fdmcid_dedup_freq;
    }
    uint32_t get_showninfo_title_sign_dedup_freq() {
        return _showninfo_title_sign_dedup_freq;
    }
    uint32_t get_showninfo_brand_sign_dedup_freq() {
        return _showninfo_brand_sign_dedup_freq;
    }
    uint32_t get_showninfo_video_sign_dedup_freq() {
        return _showninfo_video_sign_dedup_freq;
    }
    uint32_t get_showninfo_csid_dedup_freq() {
        return _showninfo_csid_dedup_freq;
    }
    uint32_t get_showninfo_trade2_freq_time_interval() {
        return _showninfo_trade2_freq_time_interval;
    }
    uint32_t get_showninfo_user_freq_time_interval() {
        return _showninfo_user_freq_time_interval;
    }
    uint32_t get_showninfo_title_sign_freq_time_interval() {
        return _showninfo_title_sign_freq_time_interval;
    }
    uint32_t get_showninfo_brand_sign_freq_time_interval() {
        return _showninfo_brand_sign_freq_time_interval;
    }
    uint32_t get_showninfo_winfo_freq_time_interval() {
        return _showninfo_winfo_freq_time_interval;
    }
    
    uint32_t get_showninfo_ideaid_freq_time_interval() {
        return _showninfo_ideaid_freq_time_interval;
    }

    uint32_t get_showninfo_is_use_front_chain_time() {
        return _showninfo_is_use_front_chain_time;
    }

    uint32_t get_showninfo_video_sign_freq_time_interval() {
        return _showninfo_video_sign_freq_time_interval;
    }

    uint32_t get_showninfo_csid_freq_time_interval() {
        return _showninfo_csid_freq_time_interval;
    }

    std::set<std::string>& get_showninfo_fdmcid_dedup_set() {
        return _showninfo_fdmcid_dedup_set;
    }

    void set_showninfo_time_interval(uint32_t time_interval) {
        _showninfo_time_interval = time_interval;
    }
    void set_showninfo_user_dedup_freq(uint32_t freq) {
        _showninfo_user_dedup_freq = freq;
    }
    void set_showninfo_winfo_dedup_freq(uint32_t freq) {
        _showninfo_winfo_dedup_freq = freq;
    }
    void set_showninfo_ideaid_dedup_freq(uint32_t freq) {
        _showninfo_ideaid_dedup_freq = freq;
    }
    void set_showninfo_fdmcid_dedup_freq(uint32_t freq) {
        _showninfo_fdmcid_dedup_freq = freq;
    }
    void set_showninfo_brand_sign_dedup_freq(uint32_t freq) {
        _showninfo_brand_sign_dedup_freq = freq;
    }
    void set_showninfo_title_sign_dedup_freq(uint32_t freq) {
        _showninfo_title_sign_dedup_freq = freq;
    }
    void set_showninfo_trade2_dedup_freq(uint32_t freq) {
        _showninfo_trade2_dedup_freq = freq;
    }
    void set_showninfo_video_sign_dedup_freq(uint32_t freq) {
        _showninfo_video_sign_dedup_freq = freq;
    }
    void set_showninfo_csid_dedup_freq(uint32_t freq) {
        _showninfo_csid_dedup_freq = freq;
    }
    
    void set_showninfo_trade2_freq_time_interval(uint32_t time_interval) {
        _showninfo_trade2_freq_time_interval = time_interval;
    }

    void set_showninfo_user_freq_time_interval(uint32_t time_interval) {
        _showninfo_user_freq_time_interval = time_interval;
    }
    
    void set_showninfo_winfo_freq_time_interval(uint32_t time_interval) {
        _showninfo_winfo_freq_time_interval = time_interval;
    }
    void set_showninfo_title_sign_freq_time_interval(uint32_t time_interval) {
        _showninfo_title_sign_freq_time_interval = time_interval;
    }
    void set_showninfo_brand_sign_freq_time_interval(uint32_t time_interval) {
        _showninfo_brand_sign_freq_time_interval = time_interval;
    }

    void set_showninfo_ideaid_freq_time_interval(uint32_t time_interval) {
        _showninfo_ideaid_freq_time_interval = time_interval;
    }

    void set_showninfo_is_use_front_chain_time(uint32_t time_interval) {
        _showninfo_is_use_front_chain_time  = time_interval;
    }

    void set_showninfo_video_sign_freq_time_interval(uint32_t time_interval) {
        _showninfo_video_sign_freq_time_interval = time_interval;
    }

    void set_showninfo_csid_freq_time_interval(uint32_t time_interval) {
        _showninfo_csid_freq_time_interval = time_interval;
    }

    std::set<uint64_t>& get_userid_freq_control_set() {
        return _userid_freq_control_set;
    }

    std::set<uint64_t>& get_iqiyi_url_sign_freq_control_set() {
        return _iqiyi_url_sign_freq_control_set;
    }

    std::set<uint64_t>& get_user_dislike_idea_dedup_set() {
        return _user_dislike_idea_dedup_set;
    }

    std::set<uint64_t>& get_user_dislike_idea_for_entity_dedup_set() {
        return _user_dislike_idea_for_entity_dedup_set;
    }

    std::map<std::string, std::vector<uint32_t> >& get_user_dislike_high_trade_table() {
        return _user_dislike_high_trade_table;
    }

    std::set<uint32_t>& get_user_dislike_userid_dedup_set() {
        return _user_dislike_userid_dedup_set;
    }

    std::vector<DislikeAdvItem>& get_user_dislike_advlist() {
        return _user_dislike_advlist;
    }
    std::vector<uint64_t>& get_user_dislike_time_vector() {
        return _user_dislike_time_vector;
    }

    std::map<uint32_t, DislikeTrade1Item>& get_user_dislike_trade1_table() {
        return _user_dislike_trade1_table;
    }

    std::map<uint32_t, DislikeTrade1Item>& get_user_dislike_meg_trade1_table() {
        return _user_dislike_meg_trade1_table;
    }
    
    uint32_t get_user_dislike_freq() {
        return _user_dislike_freq;
    }
    
    void set_user_dislike_freq(uint32_t dislike_freq) {
        _user_dislike_freq = dislike_freq;
    }
    
    std::vector<ShownAdInfo>& get_shown_adinfo_list() {
        return _shown_adinfo_list;
    }

    std::vector<vertical_info_t>& get_vertical_info_vec() {
        return _vertical_info_vec;
    }

    std::vector<bsl::string>& get_metainfo_id_vec() {
        return _metainfo_id_vec;
    }

    EVP_MD_CTX* get_evp_ctx() {
        return evp_ctx;
    }

    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* qctx);
    // 记录monitor监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

private:
    bsl::xcompool* _p_pool;
    bsl::ResourcePool* _p_resource_pool;
    
    std::set<uint32_t> _freq_control_trade2_set;
    std::set<uint32_t> _showninfo_trade2_dedup_set;
    std::set<uint64_t> _showninfo_winfo_dedup_set;
    std::set<uint64_t> _showninfo_brand_sign_dedup_set;
    std::set<uint64_t> _showninfo_title_sign_dedup_set;
    std::set<uint32_t> _showninfo_user_dedup_set;
    std::set<uint64_t> _showninfo_ideaid_dedup_set;
    std::set<std::string> _showninfo_fdmcid_dedup_set;
    std::set<uint64_t> _showninfo_video_sign_dedup_set;
    std::set<uint64_t> _showninfo_csid_dedup_set;
    std::set<uint64_t> _user_dislike_idea_dedup_set;
    std::set<uint64_t> _user_dislike_idea_for_entity_dedup_set;
    std::set<uint32_t> _user_dislike_userid_dedup_set;
    std::vector<DislikeAdvItem> _user_dislike_advlist;
    std::vector<uint64_t> _user_dislike_time_vector;
    std::map<uint32_t, DislikeTrade1Item> _user_dislike_trade1_table;
    std::map<uint32_t, DislikeTrade1Item> _user_dislike_meg_trade1_table;
    std::map<std::string, std::vector<uint32_t> > _user_dislike_high_trade_table;
    // for iqiyi
    std::set<uint64_t> _userid_freq_control_set;
    std::set<uint64_t> _iqiyi_url_sign_freq_control_set;

    uint32_t _user_dislike_freq;
    
    std::map<uint32_t, uint32_t> _showninfo_trade2_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_winfo_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_ideaid_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_title_sign_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_brand_sign_dedup_table;
    std::map<uint32_t, uint32_t> _showninfo_user_dedup_table;
    std::map<std::string, uint32_t> _showninfo_fdmcid_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_video_sign_dedup_table;
    std::map<uint64_t, uint32_t> _showninfo_csid_dedup_table;

    uint32_t _showninfo_time_interval;
    uint32_t _showninfo_trade2_dedup_freq;
    uint32_t _showninfo_user_dedup_freq;
    uint32_t _showninfo_winfo_dedup_freq;
    uint32_t _showninfo_ideaid_dedup_freq;
    uint32_t _showninfo_fdmcid_dedup_freq;
    uint32_t _showninfo_title_sign_dedup_freq;
    uint32_t _showninfo_brand_sign_dedup_freq;
    uint32_t _showninfo_video_sign_dedup_freq;
    uint32_t _showninfo_csid_dedup_freq;

    uint32_t _showninfo_trade2_freq_time_interval;
    uint32_t _showninfo_user_freq_time_interval;
    uint32_t _showninfo_title_sign_freq_time_interval;
    uint32_t _showninfo_brand_sign_freq_time_interval;
    uint32_t _showninfo_winfo_freq_time_interval;
    uint32_t _showninfo_ideaid_freq_time_interval;
    uint32_t _showninfo_video_sign_freq_time_interval;
    uint32_t _showninfo_csid_freq_time_interval;
    
    uint32_t _showninfo_is_use_front_chain_time;

    std::vector<ShownAdInfo> _shown_adinfo_list;
    std::vector<vertical_info_t> _vertical_info_vec;
    std::vector<bsl::string> _metainfo_id_vec;

    friend class ReqData;
    friend class GoldengateData;

    EVP_MD_CTX* evp_ctx = nullptr; // 加密用

};

class ReqProcessModule : public im::remix::FilterModule { 
public:
    // 读取上游请求并反序列化
    int read_request_idl(im::remix::QueryContext* qctx); 
    // 保存实验的lvlexp和ovlexp信息
    int parse_exp_info(im::remix::Environment *env, im::remix::QueryContext* qctx);
    int parse_epvq(im::remix::Environment *env, im::remix::QueryContext* qctx);
private:
// =========== 自定义函数区域 =============

    // 读取itp中的debugpf头部，判定当前请求是否是debugpf请求
    int parse_itp_req_info(im::remix::QueryContext* q_ctx);
    // parse flow header from upstream
    void parse_upstream_flow_header(im::remix::QueryContext *qctx);
    // 保存上游router信息
    int parse_router_info(im::remix::Environment *env, im::remix::QueryContext* qctx);
    // 保存透传的asp的信息
    int parse_aspreq_data(im::remix::Environment *env, im::remix::QueryContext* qctx);

    // 解析下传的数据源信息
    int parse_src_info(im::remix::QueryContext* qctx);
    // 解析shown_info信息频次控制
    int parse_shown_info(im::remix::QueryContext* qctx);

    // 解析aspreq_data传递的pass_through信息
    int parse_pass_through_data(im::remix::QueryContext* q_ctx);

    // 解析chargelog_field字段
    int parse_chargelog_field(im::remix::QueryContext* q_ctx);
    int parse_multi_chargelog(im::remix::QueryContext* q_ctx);

    //解析是否为新用户字段
    int parse_new_user(im::remix::QueryContext* qctx);
    //解析情景识别字段
    int parse_motion_scene(im::remix::QueryContext* qctx);
    //解析是否是异步请求字段
    int parse_feed_async_ad(im::remix::QueryContext* qctx);
    // 解析user_dislike_ad
    int parse_user_dislike_ad(im::remix::QueryContext* qctx);

    // 解析用户第一次点击资讯时间
    int parse_first_click_time(im::remix::QueryContext* qctx);
    // 解析用户历史活跃天数
    int parse_feed_active_day(im::remix::QueryContext* qctx);
    // 解析用户最近10次活跃时间
    int parse_last_active_time(im::remix::QueryContext* qctx);

    // bes_level分级策略框架
    int parse_tu_bes_level_dict(im::remix::QueryContext* qctx);
    int parse_strategy_tag(im::remix::QueryContext* q_ctx, uint32_t bes_level);
    // bes_level映射成高中低三个quality_level用于预算控制
    int parse_quality_level(im::remix::QueryContext* q_ctx, uint32_t bes_level);
    int set_ignore_proxymodule(im::remix::QueryContext* q_ctx, 
        const IgnoreProxymoduleParams& ig_p_params);
    int set_ignore_downstream(im::remix::QueryContext* q_ctx, 
        const IgnoreDownstreamParams& ig_d_params);
    int set_config_params(im::remix::QueryContext* q_ctx, 
        const ConfigParams& conf_params);
    int set_ignore_bs_trigger_params(im::remix::QueryContext* q_ctx, 
        const IgnoreBsTriggerParams& ig_bt_params);
    int set_module_timeout_params(im::remix::QueryContext* q_ctx, 
        const ModuleTimeoutParams& md_to_params);
    int set_strategy_gid_params(im::remix::QueryContext* q_ctx, 
        const StrategyGidParams& stra_gid_params);

    // flow_level分级策略框架，在bes_Level分级框架的基础上升级，支持更多场景
    int parse_flow_level(im::remix::QueryContext* q_ctx);
    int set_flow_level(im::remix::QueryContext* q_ctx, uint32_t flow_level_tag, 
        const FlowLevelConf& flow_level_conf);
    int set_flow_level(im::remix::QueryContext* q_ctx, uint32_t flow_level_tag);
    int set_ignore_params(im::remix::QueryContext* q_ctx, 
        const IgnoreParams& ig_params);

    // add by lixingdong ,copied from mixer::function_aspif_t::wise_parse_req_print
    int wise_parse_req_print(im::remix::QueryContext* q_ctx);
    int parse_mob_gps(aspreq_data_t& aspreq_data);
    int parse_mob_moplus_gps(aspreq_data_t& aspreq_data);
    int parse_mob_json_gps(aspreq_data_t& aspreq_data);
    int decode_mob_cuid(im::remix::QueryContext* q_ctx);
    int parse_tieba_transfer_info(im::remix::QueryContext* q_ctx);
    int parse_openscreen_transfer_info(im::remix::QueryContext* q_ctx);
    bool get_general_trans_value(
        const bsl::hashmap<bsl::string, bsl::string> &general_trans_value_map,
        const char* key,
        char* value,
        size_t max_len);
    bool get_general_trans_list(
        const bsl::hashmap<bsl::string, std::vector<im::trans_data::Pair> > &general_trans_list_map,
        const char* key,
        std::vector<im::trans_data::Pair> &value_list);
    int parse_general_trans_data(
            im::remix::QueryContext* q_ctx); 
    int parse_general_trans_data_map(im::remix::QueryContext* q_ctx);
    void config_flow_info(im::remix::QueryContext* q_ctx, uint32_t src_id);

    //贴吧idfa设备号追踪
    int parse_client_idfa(im::remix::QueryContext* qctx);
   
    //用户的刷新状态和刷新次数
    void parse_user_refresh_info(im::remix::QueryContext* q_ctx);

    // 手百列表页刷新吸顶状态
    void parse_user_refresh_ceiling_state(im::remix::QueryContext* q_ctx);
    
    //手百device_id追踪
    int parse_shoubai_device_id(im::remix::QueryContext* qctx);

    //merge手百和贴吧流量的idfa|imei|imei_md5字段
    int parse_idfa_and_imei(im::remix::QueryContext* q_ctx);
    
    void parse_caid(im::remix::QueryContext* q_ctx);
    void parse_paid(im::remix::QueryContext* q_ctx);
    void parse_caid_in_bes(im::remix::QueryContext* q_ctx);

    int parse_xiaopindao_querycate(im::remix::QueryContext* q_ctx);
    //mac 
    void parse_user_device_mac(im::remix::QueryContext* q_ctx); 
    
    //oaid
    void parse_android_oaid(im::remix::QueryContext* q_ctx); 

    //是否追加ck域标记
    void parse_anti_ck_flag(im::remix::QueryContext* q_ctx);
    
    //blocked ads ids过滤
    void parse_blocked_ads_ids_filter(im::remix::QueryContext* q_ctx);

    //爱奇艺-实时数据-解析
    void parse_iqiyi_data(im::remix::QueryContext* q_ctx);

    // liveroom
    void parse_liveroom_showlist(im::remix::QueryContext* q_ctx);

    //iqiyi url sign过滤
    void parse_iqiyi_url_sign_filter(im::remix::QueryContext* q_ctx);

    //mt 过滤
    void parse_mt_filter(im::remix::QueryContext* q_ctx);

    //mt whitelist
    void parse_mt_whitelist(im::remix::QueryContext* q_ctx);

    //query trade list 混排下发的行业id列表
    void parse_query_trade_list(im::remix::QueryContext* q_ctx);

    //解析触发阅后推橱窗的点击的广告的信息
    int parse_clicked_adv_info(im::remix::QueryContext* q_ctx);

    //解析手百经纬度
    void parse_shoubai_coordinate(im::remix::QueryContext* q_ctx);

    //闪投deeplink相关信息
    void parse_deeplink_info(im::remix::QueryContext* q_ctx);

    // 计算版本号是否命中前缀
    bool hit_os_version_prefix(std::string os_version_prefix, std::string os_version);
    void parse_os_version_info(im::remix::QueryContext* q_ctx);

    //解析获取渠道ID,广告位ID,频道ID
    void parse_charge_monitor_field(im::remix::QueryContext* q_ctx);

    //手百详情页相关信息
    void parse_shoubai_news_content(im::remix::QueryContext* q_ctx);
    void parse_shoubai_video_content(im::remix::QueryContext* q_ctx);
    void parse_shoubai_video_detailed_info(im::remix::QueryContext* q_ctx);
    void parse_feed_video_tag(im::remix::QueryContext* q_ctx);
    uint32_t get_trade2(uint32_t userid);
    void parse_feed_category_info(im::remix::QueryContext* q_ctx);

    //SSP 媒体保护信息
    void parse_ssp_protection(im::remix::QueryContext* q_ctx);
    
    void select_remove_title_wildcard_product(im::remix::QueryContext* q_ctx);
    //填充aspreq_url_wildcard_map
    void fill_aspreq_url_wildcard_map(im::remix::QueryContext* q_ctx);

    //解析闪投内容页相关信息
    void parse_pa_content_page_info(im::remix::QueryContext* q_ctx);
    // 运营商和机型信息
    void parse_mod_and_operator(im::remix::QueryContext* q_ctx);
    // App 探测
    void parse_app_deeplink(im::remix::QueryContext* q_ctx);
    void parse_common_req_info(im::remix::QueryContext* q_ctx);
    void parse_gr_logid_info(im::remix::QueryContext* q_ctx);
    void parse_passport_user_id_ums(im::remix::QueryContext* q_ctx);
    void parse_video_bd265_params(im::remix::QueryContext* q_ctx);
    
    //解析汇川游戏中间页的rewrite query请求
    void parse_vertical_info(im::remix::QueryContext* q_ctx);

    // raw_sid
    void parse_raw_sid_info(im::remix::QueryContext* q_ctx);
    //location
    void parse_afd_location_info(im::remix::QueryContext* q_ctx);
    //dislike_no_dsp
    void parse_dislike_no_dsp_info(im::remix::QueryContext* q_ctx);
    //dislike_info_go_personalized
    void parse_dislike_info_go_personalized(im::remix::QueryContext* q_ctx);
    
    // 激励视频透传信息
    void parse_encourage_video(im::remix::QueryContext* q_ctx);
    void parse_encourage_video_duration(im::remix::QueryContext* q_ctx);
    void parse_encourage_video_file_size(im::remix::QueryContext* q_ctx);

    // 阿拉丁/德雷克/m站 app请求信息
    void parse_fc_app_req_info(im::remix::QueryContext* q_ctx);

    // 检查该流量是否需要将半角转为全角
    void check_flow_for_full_width_title(im::remix::QueryContext* q_ctx);

    // 分媒体文件大小和时长
    void parse_encourage_video_duration_file_dict(im::remix::QueryContext* q_ctx);
    
    // 激励视频结构化触发
    void parse_encourage_video_structured(im::remix::QueryContext* q_ctx);
    
    //huichuan 激励视频fei bes流量 add tu
    void parse_tu(im::remix::QueryContext* q_ctx);

    //激励视频非bes流量 add app_sid
    void parse_app_sid(im::remix::QueryContext* q_ctx);

    // 解析激励视频流量中百度阅读流量的相关字段,2018-12-18,add by hengleike
    // 解析目的:接受百度阅读APP中激励视频场景中的小说或文章的相关属性，用来做相关相似性触发
    void parse_reward_video_baiduyuedu_fields(im::remix::QueryContext* q_ctx);
    
    // 将百度阅读传递的相关特征字段从请求中解析出来然后送入结构化触发触发中
    void parse_reward_video_baiduyuedu_fields_to_structured_trigger(im::remix::QueryContext* q_ctx);

    //小程序page_content_page
    void parse_smart_program_page_content(im::remix::QueryContext* q_ctx);

    //小游戏宿主id
    void parse_mini_app_hostid_info(im::remix::QueryContext* q_ctx);
    void parse_mini_name_info(im::remix::QueryContext* q_ctx);

    // parse bes req pic size
    void parse_bes_req_size(im::remix::QueryContext* q_ctx);
    void parse_bes_media_level(im::remix::QueryContext* q_ctx);
    void parse_timeout_conf(im::remix::QueryContext* q_ctx);
    
    //媒体对微信调起支持情况
    void parse_media_support_wechat(im::remix::QueryContext* q_ctx);
    //sdk版本
    void parse_sdk_version(im::remix::QueryContext* q_ctx);
    // iaa特殊逻辑
    void buy_sell_logic(im::remix::QueryContext* q_ctx);
    // iap特殊逻辑
    void iap_logic(im::remix::QueryContext* q_ctx);
    // 解析端智能字段
    void parse_mt_comp_conf(im::remix::QueryContext* q_ctx);
    
    // parse baidulite
    void parse_baidulite(im::remix::QueryContext* q_ctx);
    
    //parse 1361 tag/page_trade1/page_trade2/pre_query/keyword
    void parse_zhidao_field_analysis(im::remix::QueryContext* q_ctx);
    
    //parse translate cmatch(1405/1407/1408) tag
    void parse_translate_field_analysis(im::remix::QueryContext* q_ctx);
    
    //parse nov chapter cmatch
    void parse_nov_chapter_analysis(im::remix::QueryContext* q_ctx);

    // parse beid
    void parse_beid(im::remix::QueryContext* q_ctx);
    
    // parse location_type
    void parse_location_type(im::remix::QueryContext* q_ctx);

    // parse_cuid_visit_mode
    int parse_cuid_visit_mode(im::remix::QueryContext* q_ctx);

    void parse_flow_package_ids(im::remix::QueryContext* q_ctx);

    void parse_crowd_package_ids(im::remix::QueryContext* q_ctx);
    
    // parse_crowdpackage_appinfo
    void parse_crowdpackage_appinfo(im::remix::QueryContext* q_ctx);
    
    // parse float blue word list
    void parse_float_blue_word_list(im::remix::QueryContext* q_ctx);
    
    // 设置详情页信息
    void set_detail_page_info(im::remix::QueryContext* q_ctx);
    
    // parse beid
    void parse_sensitive_package(im::remix::QueryContext* q_ctx);
    
    // judge is_request_lite_kaiwu by src
    void judge_is_request_lite_kaiwu_by_src(im::remix::QueryContext* q_ctx);
    
    // judge is_request_lite_kaiwu by tu
    void judge_is_request_lite_kaiwu_by_tu(im::remix::QueryContext* q_ctx);
    
    // parse adx jifang
    void parse_adx_jifang(im::remix::QueryContext* q_ctx);
    
    // 针对vivo流量的tu如果命中字典，则不访问闪投
    void vivo_flow_pamixer_filter(im::remix::QueryContext* q_ctx);

    // 判断改流量是否允许模块并行收和模块发送顺序调整
    void set_allow_sync_recv_and_send_reverse(im::remix::QueryContext* q_ctx);

    // cache准入判断
    void judge_hit_cache(im::remix::QueryContext* q_ctx);

    // 针对联盟缓存，命中白名单才访问缓存
    void judge_tu_hit_bes_cache_dict(im::remix::QueryContext* q_ctx);
    
    //读词表，通过mt_id , height，weight 查询对应的image_type
    bool judge_bes_pc_pic_transform_image_type(im::remix::QueryContext* q_ctx);

    // 针对联盟缓存，在src_id列表才访问缓存
    void judge_in_cache_srcid_list(im::remix::QueryContext* q_ctx);
    
    void judge_hit_nores_cache(im::remix::QueryContext* q_ctx);

    // 针对七猫流量的tu如果命中字典，则获取其优先级等信息
    void get_qimao_tu_info(im::remix::QueryContext* q_ctx);

    // parse itc_limit_app
    void parse_itc_limit_miniapp(im::remix::QueryContext* q_ctx);

    //解析 小程序流量入口场景参数
    void parse_mini_program_scene(im::remix::QueryContext* q_ctx);
    
    //解析二级行业屏蔽列表
    void parse_trade2_block_list(im::remix::QueryContext* q_ctx);
    
    // parse action for pamixer deeplink
    void parse_action_type(im::remix::QueryContext* q_ctx);
    
    //bes详情页相关信息
    void parse_bes_article_content(im::remix::QueryContext* q_ctx);
    void parse_bes_arti_fields(im::remix::QueryContext* q_ctx);

    //parse min_cpm
    void parse_min_cpm(im::remix::QueryContext* q_ctx);

    //parse device_type
    void parse_device_type(im::remix::QueryContext* q_ctx);
    
    //parse gd info
    void parse_gd_request_info(im::remix::QueryContext* q_ctx);

    //解析 afd_log_id
    void parse_afd_log_id(im::remix::QueryContext* q_ctx);

    //parse feed_upload_list
    void parse_feed_upload_list(im::remix::QueryContext* q_ctx);

    //parse feed_upload_list_async
    void parse_feed_upload_list_async(im::remix::QueryContext* q_ctx);

    //parse news_show_clk
    void parse_news_show_clk(im::remix::QueryContext* q_ctx);

    //parse async next req
    void parse_async_next_req(im::remix::QueryContext* q_ctx);

    // parse oppo_cat
    void parse_oppo_cat(im::remix::QueryContext* q_ctx);

    // for huawei store
    void parse_media_attribute(im::remix::QueryContext* q_ctx);
    void parse_huawei_search_info(im::remix::QueryContext* q_ctx);
    void merge_huawei_search_info_pkg_whitelist(
        std::unordered_set<std::string>& pkg_whitelist,
        std::unordered_set<std::string>& search_info_pkg_whitelist);
    void parse_kw_direct_relevance(im::remix::QueryContext* q_ctx);
    void parse_huawei_search_info_v2(im::remix::QueryContext* q_ctx);
    void parse_kw_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx);
    void parse_original_query_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx);
    void parse_pkg_whitelist_hierarchy_trigger_signals(im::remix::QueryContext* q_ctx);
    void parse_pkg_whitelist_hierarchy_pos_signal(im::remix::QueryContext* q_ctx);

    void parse_trade_list(im::remix::QueryContext* q_ctx);

    // parse ideaid_blacklist
    void parse_ideaid_blacklist(im::remix::QueryContext* q_ctx);

    //互动插屏直出透传判断
    void parse_bes_hd_chaping(im::remix::QueryContext* q_ctx);

    //计算query签名
    int create_query_sign(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    //计算cmatch
    int compute_cmatch(im::remix::Environment *env, im::remix::QueryContext *q_ctx);

    //相当于一个data_prepare,解析完请求后可以在这里进行一些逻辑计算
    int req_data_prepare(im::remix::Environment *env, im::remix::QueryContext *q_ctx); 
    
    //加载处理程序化创意相关的配置
    int prepare_program_conf(im::remix::QueryContext *q_ctx);
    int prepare_smart_title_conf(im::remix::QueryContext *q_ctx);
    int set_program_status(
            im::remix::QueryContext* qctx,
            const ProgramDesc& program_params,
            int valid_srcid);
    int set_program_status_by_src(
            im::remix::QueryContext* qctx,
            const ProgSrcInfo* prog_src_info,
            int valid_srcid);
    int set_program_status_by_multi_src(
            im::remix::QueryContext* qctx,
            const ProgramDesc& program_params);
    //获取视频时长过滤阈值
    int get_video_length_filter_thr(im::remix::QueryContext* qctx);
    //获取尺寸过滤信息
    int get_aspect_ratio(im::remix::QueryContext *q_ctx);
    //获取建筑大师策略
    int judge_architecture_master_strategy(im::remix::QueryContext* qctx);
    //获取程序化创意流量级别
    int get_prog_flow_level(im::remix::QueryContext* q_ctx);

    //查询bes_tu_image_type_dict词表逻辑
    int get_bes_pic_image_type_list(im::remix::QueryContext* q_ctx, char* pic_width, char* pic_height);

    // 根据click_area字段获取image_type
    int set_image_type_by_click_area(im::remix::QueryContext *q_ctx);
    
    //查找bes图片转置的词典获取tu禁止的转置类型，用下发的尺寸查找图片类型
    int set_bes_mt_transform_dicts(im::remix::QueryContext *q_ctx);

    //设置是否转置类型，传给bs
    int set_bes_mt_transform_type(im::remix::QueryContext *q_ctx);

    // 在不影响原转置类型的情况下，对指定流量补充转置类型
    int set_bes_mt_transform_type_new(im::remix::QueryContext *q_ctx);

    //解析手百列表页异步请求参数
    void parse_feed_async_info(im::remix::QueryContext* q_ctx);

    //解析设备特性和滑动信息
    void parse_device_charac(im::remix::QueryContext* q_ctx);

    //为模型处理设备滑动信息
    void parse_device_scroll(im::remix::QueryContext* q_ctx);

    //解析 new_eid 参数
    void parse_new_eid(im::remix::QueryContext* q_ctx);

    // bes media package
    int parse_media_package_tag_version(im::remix::QueryContext* q_ctx);

    // bes media package use mediaid as key
    int parse_media_package_tag_version_use_mediaid(im::remix::QueryContext* q_ctx);
    
    //解析融合中间页的多query ：rh_mul_qry字段
    void parse_ronghe_multi_query(im::remix::QueryContext* q_ctx);

    //transform tu to media_id
    void set_media_id_by_tu(im::remix::QueryContext* q_ctx);

    //transform tu to media_id function update
    int set_media_id_by_tu_update(im::remix::QueryContext* q_ctx);

    //parse mt_id with mulit size
    int parse_mt_multi_size(im::remix::QueryContext* q_ctx);

    // bes mt whitelist
    void set_bes_mt_group_info(im::remix::QueryContext* q_ctx);

    //parse user_source and get cuid_tag
    void parse_user_source_and_cuid_tag(im::remix::QueryContext* q_ctx);

    //解析小说单章价格
    void parse_chapter_price_info(im::remix::QueryContext* q_ctx);

    //huichuan parse app trade
    void parse_huichuan_media_info(im::remix::QueryContext* q_ctx);

    // parse media cate
    void parse_media_cate(im::remix::QueryContext* q_ctx);

    // parse huawei supid
    int parse_huawei_supid(im::remix::QueryContext* q_ctx);

    // parse supid to deviceid
    int parse_supid_to_deviceid(im::remix::QueryContext* q_ctx);
    
    // 使用oaid代替device_id
    int use_oaid_cover_deviceid(im::remix::QueryContext* q_ctx);

    // 联盟device_id 用上游adx下发的 raw_oaid/raw_oaid_md5/raw_imei_md5/raw_idfa 赋值
    int cover_deviceid_raw_ids(im::remix::QueryContext* q_ctx);

    // 解析竞价dsp信息
    int parse_competition_info(im::remix::QueryContext* q_ctx);

    // 解析分成系数
    int parse_ori_fc_ratio(im::remix::QueryContext* q_ctx);

    // 解析下载链路信息
    int parse_mobads_info(im::remix::QueryContext* q_ctx);

    // 商店increase_ratios信息
    void parse_shop_increase_ratio(im::remix::QueryContext* q_ctx);
    
    // parse dmp info data
    int parse_dmp_info_data(im::remix::QueryContext* q_ctx);

    // parse adx blacklist info
    int parse_adx_blacklist_info(im::remix::QueryContext* q_ctx);

    // 联盟非厂商流量，复用上游adx跟随intent数据下发的uas数据
    int parse_adx_uas_info(im::remix::QueryContext *q_ctx);

    // parse_extension
    int parse_extension(im::remix::QueryContext* q_ctx);

    //appsid+tu粒度的标题控制逻辑，将读取阈值存入td数据结构title_trunc_bottom/top_num
    int parse_appsid_tu_title_trunc(im::remix::QueryContext* q_ctx);

    //灰产行业ID解析
    int parse_allowed_product_category(im::remix::QueryContext* q_ctx);

    //灰产行业ID解析
    int parse_crowd_tags_from_adx(im::remix::QueryContext* q_ctx);

    //输入法sug
    void parse_inputting_sug(im::remix::QueryContext* q_ctx);

    //激励视频特征
    int parse_appsid_pay_categorize(im::remix::QueryContext* q_ctx);
    
    //parse bes mobile info
    int parse_bes_mobile_info(im::remix::QueryContext* q_ctx);

    //parse bes new_trade profile
    int parse_bes_new_trade_profile(im::remix::QueryContext* q_ctx);

    // 设置视频explore参数
    int set_video_explore_params(im::remix::QueryContext* q_ctx);

    //
    int parse_feed_async_rank(im::remix::QueryContext* q_ctx);
    
    //
    int parse_feed_async_layout(im::remix::QueryContext* q_ctx);
    
    //
    int parse_feed_async_position_step(im::remix::QueryContext* q_ctx);

    // 主列表页上次pv最后一条广告后的自然资讯条数解析
    int parse_feed_prev_fc(im::remix::QueryContext* q_ctx);
        
    // 首屏露出高度
    int parse_content_area_height(im::remix::QueryContext* q_ctx);

    // 付费调起用户
    int parse_is_external_invoke(im::remix::QueryContext* q_ctx);

    // 用户侧用户分类(沉默用户、敏感用户等)
    int parse_feed_gr_user_type(im::remix::QueryContext* q_ctx);
        
    // 用户侧允许的（列表页首屏）广告最高展现楼层
    int parse_feed_gr_highest_allow_pos(im::remix::QueryContext* q_ctx);
        
    // 用户侧是否允许pv内展现广告标识
    int parse_feed_gr_allow_ads_flag(im::remix::QueryContext* q_ctx);

    // 分成系数和价格标签解析
    int parse_flow_bid_layer_info(im::remix::QueryContext* q_ctx);
    void set_bes_cpm_thr_list(im::remix::QueryContext* q_ctx);

    // 主列表页各细分场景的浏览时长
    int parse_usa(im::remix::QueryContext* q_ctx);

    // pd媒体是否优先使用adx模块下发的保价门槛-诺曼底统一保价
    void parse_enable_expected_cpm(im::remix::QueryContext* q_ctx);

    // 解析上游下发的enable_bidding_adcpm和bidding_adcpm_ratio字段
    void parse_enable_bidding_adcpm(im::remix::QueryContext* q_ctx);

    // 解析上游adx下发的realtime_control_label字段
    void parse_realtime_control_label(im::remix::QueryContext* q_ctx);

    // 解析上游adx下发的realtime_mt_comp_bid字段
    void parse_realtime_mt_comp_bid(im::remix::QueryContext* q_ctx);

    // 媒体期望最小ecpm
    void parse_expected_min_cpm(im::remix::QueryContext* q_ctx);

    // 视频广告是否自动播放
    int set_video_autoplay(im::remix::QueryContext* q_ctx);
    
    // 解析bes流量场景
    void parse_bes_scene(im::remix::QueryContext* q_ctx);

    // 解析tieba下发字段
    void parse_tieba_context(std::vector<im::trans_data::Pair> &value_list, std::vector<std::string> &context_list);
    
    // 解析dmp下发的raw data list字段，主要用于pc网盟流量触发
    void parse_dmp_raw_data_list(im::remix::QueryContext* q_ctx);

    // 解析aiqiyi下发的tag字段，主要用于aiqiyi流量触发
    void parse_video_aiqiyi_tag_list(im::remix::QueryContext* q_ctx);
    
    // 解析好看沉浸式控制字段
    int parse_chenjin_control(im::remix::QueryContext* q_ctx);

    // 解析小程序首次广告打开时间
    int parse_xiaochengxu_ad_first_clk_time(im::remix::QueryContext* q_ctx);
    
    // 解析汇川中间页fenlei字段
    void parse_huichuan_fenlei(im::remix::QueryContext* q_ctx);

    // 解析udwid
    void parse_udwid(im::remix::QueryContext* q_ctx);

    // 近线修改aspreq_data
    void nearline_adjust_aspreq_data(im::remix::QueryContext* q_ctx);

    void get_bes_third_adx_adcpm_ratio(im::remix::QueryContext* q_ctx);
    void get_bes_adv_adcpm_ratio(im::remix::QueryContext* q_ctx);

    void get_eshow_media_groupid(im::remix::QueryContext* q_ctx);

    int32_t realtime_redis_data_prepare(im::remix::QueryContext* q_ctx);
    
    // 解析历史广告曝光信息字段
    void parse_history_ad_infos(im::remix::QueryContext* q_ctx);

    // 解析历史广告曝光信息字段
    void parse_video_context(im::remix::QueryContext* q_ctx);

    // 解析上下文视频资讯播放状态
    void parse_video_context_status(im::remix::QueryContext* q_ctx);

    // 解析好看上下文视频资讯播放状态
    void parse_haokan_video_context_status(im::remix::QueryContext* q_ctx);

    // 解析短视频和小视频入口的区分字段
    void parse_entry_video_type(im::remix::QueryContext* q_ctx);

    void parse_union_flow_type(im::remix::QueryContext* q_ctx);

    void parse_bes_huawei_sug_bid_price(im::remix::QueryContext* q_ctx);

    void parse_unionflowtype_trigger(im::remix::QueryContext* q_ctx);

    // 解析好看调起来源字段
    void parse_scheme_from(im::remix::QueryContext* q_ctx);

    // 解析好看新用户标识
    void parse_is_haokan_new_user(im::remix::QueryContext* q_ctx);

    // 解析上游下发的激励图集信息
    void parse_encourage_pics_num(im::remix::QueryContext* q_ctx);

    // 解析上游下发的控制信息
    int parse_elastic_params(im::remix::Environment *env, im::remix::QueryContext* qctx);

    void go_enforce_elastic_timeout(ThreadData& td);
    bool judge_enforce_elastic_timeout(ThreadData& td);

    // 解析上游下发的epvq，需要在merge_yacl前获取epvq的值用于yacl set_condition
    int parse_osbranch_and_submatrix(im::remix::QueryContext* q_ctx);
    int parse_epvq_flow_degraded_param(im::remix::QueryContext* q_ctx);

    // 设置pid和cid
    int set_pid_and_cid(im::remix::QueryContext* q_ctx);

    // 根据请求mt和请求尺寸获取size_id,用于请求开屏裁剪适配xbox物料
    int get_bes_open_screen_size_id(im::remix::QueryContext *q_ctx);

    // 解析topview曝光标记
    void parse_topview_eshow(im::remix::QueryContext* q_ctx);

    // 将路由匹配相关信息存入td.headers
    void add_information_to_headers(im::remix::QueryContext* q_ctx);

    // 解析 bes_device_id_info
    int parse_bes_device_id_info(im::remix::QueryContext* q_ctx);

    int parse_device_prices_info(im::remix::QueryContext* q_ctx);
    
    // 解析 media_back_info
    void parse_media_back_info(im::remix::QueryContext* q_ctx);
    
    // 解析sonar trace上下文
    int parse_sonar_trace_context(im::remix::QueryContext* q_ctx);

    // 判断是否需要请求eplay_convq，前置到这里，是为了避免后续多次判断逻辑
    void set_is_eplay_convq_req(im::remix::QueryContext* q_ctx);

    void _normalize_device_id(im::remix::QueryContext* q_ctx, 
                              std::string& normalized_device_id, 
                              uint32_t& device_id_type);
    int _encrypt_device_id(im::remix::QueryContext* q_ctx,
                           const std::string& normalized_device_id,
                           std::string& md5_device_id,
                           std::string& base64_device_id);


public:
    ReqProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(ReqProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(ReqProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* ctx);

    // 使用adx下发uas的条件：
    //      1) 联盟流量
    //      2) 上游adx请求了意图中台的uas数据（adx请求意图中台设置is_uas_required），
    //         即下发有has_user_profile_response
    bool use_adx_trans_uas(const aspreq_data_t& aspreq_data) const {
        return aspreq_data.adx_trans_req.has_is_intent_feature()
            && aspreq_data.adx_trans_req.is_intent_feature()
            && aspreq_data.adx_trans_req.has_intent_all_response()
            && aspreq_data.adx_trans_req.intent_all_response().has_user_profile_response();
    }
private:
// =============请勿定义数据成员==========

};

} // namespace feedas
} // namespace feed


#endif
