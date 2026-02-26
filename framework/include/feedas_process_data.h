/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file include/feedas_process_data.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 11:14:54
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_FEEDAS_PROCESS_DATA_H
#define  APP_ECOM_FEED_FEEDAS_FEEDAS_PROCESS_DATA_H

#include <api/downstream.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/evp.h>
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "remix_pub.h"
#include "remix_conf.h"
#include "gbdt_model.h"
#include "dyn_switches.yacl.h"
#include "index_name.pb.h"
#include "func_translate.yacl.h"
#include "process_data_conf.yacl.h"
#include "predictor_model_conf.yacl.h"
#include "new_predictor_model_conf.yacl.h"
#include "freq_control.yacl.h"
#include "monitor_control.yacl.h"
#include "pamixer.yacl.h"
#include "pa_adrest_conf.yacl.h"
#include "store_adrest_conf.yacl.h"
#include "pa_opt_imgurl_replace_conf.yacl.h"
#include "pa_use_ori_prod_info_conf.yacl.h"
#include "pa_prod_opt_info_conf.yacl.h"
#include "pa_huishi_video_conf.yacl.h"
#include "pa_image_render_conf.yacl.h"
#include "pa_mt_trans_conf.yacl.h"
#include "pa_mt_conf.yacl.h"
#include "pa_idea_dync_title_conf.yacl.h"
#include "pa_url_template_white_name_conf.yacl.h"
#include "pa_image_dedup_conf.yacl.h"
#include "pa_huitu_video_conf.yacl.h"
#include "pa_title_check_replace_conf.yacl.h"
#include "pa_program_idea_conf.yacl.h"
#include "store_mt_comp_conf.yacl.h"
#include "src_mt_info_conf.yacl.h"
#include "global_params.yacl.h"
#include "global_srcid_params.yacl.h"
#include "feed_src_info.yacl.h"
#include "src_info_conf.yacl.h"
#include "src_mt_newstyle_conf.yacl.h"
#include "mt_info.yacl.h"
#include "show_control_exp.yacl.h"
#include "newstyle_show_control.yacl.h"
#include "image_replace.yacl.h"
#include "otpa_conf.yacl.h"
#include "query_process_conf.yacl.h"
#include "intent_level_conf.yacl.h"
#include "kissrandom.h"
#include "pic_3to1_cmatch_info_conf.yacl.h"
#include "ann_search_conf.yacl.h"
#include "cibao_control.yacl.h"
#include "cibao_wildcard.yacl.h"
#include "intent_xq.yacl.h"
#include "fengsui_log.h"
#include "fea_sign_conf.yacl.h"
#include "image_fea_sign_conf.yacl.h"
#include "adcpm_fea_sign_conf.yacl.h"
#include "programmatic_creative_cmatch_mt_info_conf.yacl.h"
#include "program.yacl.h"
#include "mt_strategy_conf.yacl.h"
#include "newstyle_mt_info_conf.yacl.h"
#include "title_normalize.yacl.h"
#include "userid_category.yacl.h"
#include "mining_type_rel_ctr_ratio_conf.yacl.h"
#include "connection_timeout_conf.yacl.h"
#include "advanced_mt_info.yacl.h"
#include "proq_fea_conf.yacl.h"
#include "feedbes_xbox_conf.yacl.h"
#include "ord_adv_program_conf.yacl.h"
#include "uas_data_source_conf.yacl.h"
#include "ocpc_transtype.yacl.h"
#include "ocpc_deep_transtype.yacl.h"
#include "redis.yacl.h"
#include "bes_level_strategy_conf.yacl.h"
#include "trochi_index_conf.yacl.h"
#include "cache_type_strategy_conf.yacl.h"
#include "flow_level_strategy_conf.yacl.h"
#include "refresh_state_param_conf.yacl.h"
#include "src_geed_control.yacl.h"
#include "src_params_conf.yacl.h"
#include "src_params_ocpc_conf.yacl.h"
#include "iad_applist_conf.yacl.h"
#include "mt_size_info.yacl.h"
#include "animation_mt_info.yacl.h"
#include "intentservice_conf.yacl.h"
#include "kfield_keys_info.yacl.h"
#include "wildcard_from_afd.yacl.h"
#include "iad_app_trade_list_conf.yacl.h"
#include "bank_account_conf.yacl.h"
#include "pa_adslot_conf.yacl.h"
#include "pa_ex_rt_conf.yacl.h"
#include "pa_exrt_prod_rec_conf.yacl.h"
#include "pa_bes_device_enc_conf.yacl.h"
#include "predictor_client_conf.yacl.h"
#include "client_option_conf.yacl.h"
#include "pa_rt_conf.yacl.h"
#include "feedpat_conf.yacl.h"
#include "feedroiq_transtype_control.yacl.h"
#include "bes_framework_conf.yacl.h"
#include "gst_brpc_switches.yacl.h"
#include "mri/trace.h"
#include "rta_exp_info_conf.yacl.h"
#include "rtaserver_client.h"
#include "q_name_mapping_conf.yacl.h"
#include "request_dispatcher.h"
#include "intent_session_framework.yacl.h"
#include "quote_conf.yacl.h"
#include "flow_control.yacl.h"
#include <smart_flow.h>
#include "whole_log.yacl.h"
#include "realtime_redis_conf.yacl.h"

typedef struct SCW_WORDDICT_T scw_worddict_t;

namespace im {
namespace predictor_api {
class PredictorApi;
}
}

namespace baidu {
namespace paddle_serving {
namespace sdk_cpp {
class PredictorApi;
}
}
}

namespace mesh_ecom {
class VersionedFlowHeader;
}

namespace feed {
namespace feedas {

struct kfield_keys_info_t {
    kfield_keys_info_t() {
        max_value_length = 0;
        kfield_flow_type = 0;
    }
    int max_value_length;
    int kfield_flow_type;
};

typedef struct predictor_idx_name {
public:
    predictor_idx_name() {
        model_name = "";
        m_idx = 0;
    }
    std::string model_name;
    size_t m_idx;
} predictor_idx_name_t;

const char BES_REDIS_CLIENT[] = "bes_redis_client";
const char BUY_SELL_REDIS_CLIENT[] = "buy_sell_redis_client";
const char NL_REDIS_CLIENT[] = "nl_redis_client";
const char NORES_CACHE_PREFIX[] = "nr";
const char FORCE_ATTRIBUTION_REDIS_CLIENT[] = "force_attribution_redis_client";
const char REALTIME_CONTROL_REDIS_CLIENT[] = "realtime_control_redis_client";

int inject_headers(const std::string& transport_name, const std::map<std::string, std::string>** output_headers);
mesh_ecom::VersionedFlowHeader *flow_header_tls_handler();

class QueryContextMsg;
class AdMsg;

/* Feedas的进程数据结构，全局唯一 */
class ProcessData {

// 公共函数声明区域
public:
    int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    int finalize();
    const std::unordered_map<std::string, std::string>& get_schema_field_map() const;
    int register_query_schema_from_reflection();
    int reload(const im::remix::RemixConfUnit *module_conf_unit);
    const SrcConf* get_freq_control_src_conf(uint32_t src_id);
    const SrcInfoDesc* get_src_info_conf(int32_t src_id);
    const FeedSrcConf* get_feed_src_conf(uint32_t src_id);
    const MtInfoExperInfo* get_src_mt_newstyle_conf(uint32_t src_id);
    const MtInfoExperInfo* get_src_mt_newstyle_conf(const SrcMtNewstyleInfo* src_mt_newstyle_info);
    const MtInfo* get_mt_info(const MtInfoExperInfo* exper_info, uint32_t mt_id);
    const ShowSrcExpConf* get_show_control_src_exp_conf(uint32_t src_id);
    const ShowSrcExpConf* get_show_control_src_exp_conf(const ShowSrcExpDesc* show_src_exp_desc);
    const ShowSrcExpDesc* get_show_control_src_exp_desc(uint32_t src_id);
    const MtDesc* get_mt_desc_conf(uint32_t mt_id);
    const NewStyleDesc* get_newstyle_desc_conf(const MtDesc*, uint32_t newstyle_id);
    const CBDesc* get_cibao_desc_conf(uint32_t type_id);
    const GlobalSrcIdConf* get_global_params_src_conf(uint32_t src_id);
    const MtProcessInfo* get_mt_info_conf(uint32_t mt_id);
    const MtExperInfo* get_mt_exper_info(const MtProcessInfo* mt_info);
    const MtTranferInfo* get_mt_transfer_info(const MtProcessInfo* mt_info, int cmatch);
    const MonitorDesc* get_monitor_desc(const char* name);
    const MtStrategyDesc* get_mt_strategy_desc(const char* name);
    const NewstyleMtInfoDesc* get_newstyle_mt_info_desc(const uint32_t mt_id);
    const SrcDesc* get_monitor_src_desc(
            const MonitorDesc* monitor_desc, 
            const char* src_id);
    const MtInfoDesc* get_src_mt_info_desc(int src_id, uint32_t mt_id);
    const SrcParamsDesc* get_src_params_desc(int src_id);
    const SrcParamsOcpcDesc* get_src_params_ocpc_desc(int src_id);
    const SrcParamsOcpcDesc* get_src_params_ocpc_desc_with_flow_level(int src_id, 
            uint32_t flow_level);
    const NewstyleDesc* get_src_mt_newstyle_info_desc(int src_id, uint32_t mt_id, uint32_t newstyle_id);
    const NewSeparateModelConf* get_predictor_model_conf(const char* phase_name, const char* model_name);
    const MtInfoDesc* get_src_ori_mt_info_desc(int src_id, uint32_t ori_mt_id, uint32_t mt_id);
    const MiningTypeRelCtrRatio* get_mining_type_rel_ctr_ratio(uint32_t src_id, uint32_t
            mining_type_id);
    const OcpcTranstypeInfo* get_ocpc_transtype_info(uint32_t src_id, uint32_t trans_type);
    const OcpcDeepTranstypeInfo* get_ocpc_deep_transtype_info(uint32_t src_id, uint32_t deep_trans_type);
    uint32_t program_remove_xbox_and_ee(uint32_t src_id);
    const CmatchInfoDesc* get_pic_3to1_cmatch_info_desc(uint32_t cmatch_id);
    const StrategyInfoDesc* get_pic_3to1_strategy_info_desc(uint32_t cmatch_id, const char* target_strategy_name);
    const UseridCategoryDesc* get_userid_category_desc(uint32_t userid_category);
    const PCCmatchInfoDesc*
get_programmatic_creative_cmatch_mt_info_desc(uint32_t cmatch_id, uint32_t mt_id);
    const PCSrcidInfoDesc*
get_ord_program_srcid_info_desc(int src_id);
    const OrdAdvStrategyInfoDesc*
        get_ord_program_strategy_info_desc(int src_id, std::string strategy_name);
    bool hit_program_mt_whtlist(int srcid, uint32_t mt_id);
    bool hit_valid_mtid(int srcid, uint32_t mt_id);
    float get_prog_material_element_score(int valid_srcid, uint32_t etype);
    const PCStrategyInfoDesc* get_programmatic_creative_strategy_info_desc(uint32_t cmatch_id,
uint32_t mt_id, const
char* strategy_name);
    const PhaseParamsDesc* get_phase_params_desc(const char* _phase_name);
    const SrcAppTimeoutDesc* get_src_app_timeout(const char* module, 
            int src_id, const char* app_sid);
    const SrcAppTimeoutDesc* get_src_app_timeout(const char* module, 
            int src_id, const char* app_sid, const char* tu);
    const SrcAppTimeoutDesc* get_src_app_timeout(const char* module,
            int src_id, const char* app_sid, const char* tu, const char* cur_isp);
    const SrcConditionTimeoutDesc* get_src_condition_timeout(
            const char* module, int src_id, const char* condition);
    const AdvancedMtProcessInfo* get_advanced_mt_desc(uint32_t mt_id); 
    const AnimationMtInfo* get_animation_mt_desc(uint32_t mt_id); 
    const FeaSchemasDesc* get_proq_fea_schemas_desc(const char* fea_type);
    bool is_src_app_in_config(std::string src_app_list, int src_id, const char* app_sid);
    const UasDataSourceProduct* get_uas_data_source_product(uint32_t flow_type, uint32_t product_type);
    bool get_show_mt_bes(int src_id, std::set<uint32_t>& mt_set, 
            const std::vector<uint32_t>& mt_whitelist);
    bool get_kfield_keys_info_map(std::map<std::string, kfield_keys_info_t>& kfield_keys_info_map);
    const RefreshStateParamDesc* get_refresh_state_param_desc(const std::string& refresh_state);
    const SrcGeedDesc* get_src_geed_desc(int src_id);

    // program
    const ProgSrcInfo* get_prog_src_info(int src_id);
    const MtSizeInfoDesc* get_mtid_size_info(uint32_t mt_id);
    const PhaseParamsDesc* get_phase_params_desc_by_src(const char* _phase_name, int src_id);
    int get_monitor_src(
        const char* name,
        std::vector<bsl::string>& src_vector);

    int get_monitor_dimension(const char* name);
    const IntentServiceReq* get_intentservice_req_conf(uint32_t intent_id);

    const LogControlConf* get_whole_log_conf(uint32_t cmatch);

    const RealtimeRedisMeta* get_realtime_redis_conf(const std::string& redis_name);

    int check_schema_key_unique(const NewSchemaSet& schema_conf);

    int init_speed_model();
    int mri_proc_init(const char* mri_conf_path, const char* mri_conf_name);

    yacl::YaclConfPtr<conf::PredictorConf>& get_predictor_client_conf() {
        return predictor_client_conf;
    }

    bool is_redis_inited() {
        return _is_redis_inited;
    }

    scw_worddict_t* get_worddict() {
        return _worddict;
    }

    int get_worddict_maxterm() {
        return worddict_maxterm;
    }

    uint32_t get_worddict_segmode() {
        return worddict_segmode;
    }

    const char* get_title_vector_xbox_tablename() {
        return title_vector_xbox_tablename.c_str();
    }

    const char* self_isp() {
        return _self_isp;
    }

    const char* self_platform() {
        return _self_platform;
    }

    int32_t self_offset() {
        return _self_offset;
    }
    
    const char* wise_rcv_url_head() {
        return _wise_rcv_url_head;
    }
    const char* cpm_rcv_url_head() {
        return _cpm_rcv_url_head;
    }

    const string& container_id() const {
        return _container_id;
    }

    RequestDispatcher* request_dispatcher(void) {
        return _request_dispatcher;
    }

    uint32_t request_dispatcher_worker_num(void) {
        return _request_dispatcher_worker_num;
    }

    uint32_t request_dispatcher_preinit_td_num(void) {
        return _request_dispatcher_preinit_td_num;
    }

    uint32_t request_dispatcher_max_wait_num(void) {
        return _request_dispatcher_max_wait_num;
    }

    int data_prepare_stra_sf_build();

    int besas_main_sf_build();

    im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>* data_prepare_stra_smart_flow() {
        return _data_prepare_stra_smart_flow;
    }

    im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>* besas_main_smart_flow() {
        return _besas_main_smart_flow;
    }

// 数据成员声明区域
public:

    // 配置文件名
    char procdata_config_file[MAX_FILE_NAME_LEN];
    char b2log_conf[MAX_FILE_NAME_LEN];
    char mri_conf_name[MAX_FILE_NAME_LEN];
    char mri_conf_path[MAX_FILE_NAME_LEN];
    char enc_conf[MAX_FILE_NAME_LEN];
    ul_logstat_t logstat;
    std::set<bsl::string> monitor_item_set; 
    
    // 消费速度预估模型
    GbdtModel* speed_model;
    char speed_model_file[MAX_FILE_NAME_LEN];
    uint32_t speed_model_fea_num;
    uint32_t speed_model_pv_num;
    float max_charge_speed;
    float min_charge_speed;

    // ann

    // GBDT ROIQ模型
    std::map<uint32_t, GbdtModel*> gbdt_roiq_model_map;
    // GBDT SCVRQ MODEL
    std::map<uint32_t, GbdtModel*> gbdt_scvrq_model_map;
    // GBDT TRUEVIEWQ MODEL
    std::map<uint32_t, GbdtModel*> gbdt_trueviewq_model_map;

    std::vector<predictor_idx_name_t> sf_data_prepare_predictor_models_name;
// 全局使用的词表和配置声明区域
// module单独使用的请勿必添加到各自的cpp中
public:

// ====== 全局使用的词表在此定义 ======






// ====== 全局使用的配置在此定义 ======
    // 全局开关的配置
    yacl::YaclConfPtr<FeedAsSwitchesConf> switches_conf;
    // 指标名称配置
    feed::feedas::IndexNameConf index_name_conf;
    yacl::YaclConfPtr<FuncTranslateConf> _funcTranslateConf;
    //ProcessData使用的配置文件
    yacl::YaclConfPtr<ProcessDataConf> process_data_conf;
    //请求观星使用的配置
    yacl::YaclConfPtr<NewPredictorModelConf> new_predictor_conf;
    yacl::YaclConfPtr<conf::PredictorConf> predictor_client_conf;
    //观星请求api
    baidu::paddle_serving::sdk_cpp::PredictorApi* new_predictor_api;

    yacl::YaclConfPtr<FreqControlConf> freq_control_conf;
    yacl::YaclConfPtr<IntentLevelConf> intent_level_conf;

    yacl::YaclConfPtr<SrcMtNewstyleConf> src_mt_newstyle_conf;

    yacl::YaclConfPtr<ShowControlExpConf> show_control_exp_conf;

    yacl::YaclConfPtr<NewStyleShowControlConf> newstyle_show_control_conf;

    yacl::YaclConfPtr<CBControlConf> cibao_control_conf;

    yacl::YaclConfPtr<CBWildcardConf> cibao_wildcard_conf;

    yacl::YaclConfPtr<MonitorControlConf> monitor_control_conf;

    yacl::YaclConfPtr<PaMixerConfig> pamixer_conf;

    yacl::YaclConfPtr<PaAdrestConfig> pa_adrest_conf;
    
    yacl::YaclConfPtr<StoreAdrestConfig> store_adrest_conf;
    
    yacl::YaclConfPtr<PaOptImgurlReplaceConf> pa_opt_imgurl_replace_conf;
    
    yacl::YaclConfPtr<PaUseOriProdInfoConf> pa_use_ori_prod_conf;
    
    yacl::YaclConfPtr<PaProdOptInfoConf> pa_prod_opt_info_conf;
    
    yacl::YaclConfPtr<PaHuishiVideoConf> pa_huishi_video_conf;
    
    yacl::YaclConfPtr<PaImageRenderConf> pa_image_render_conf;
    
    yacl::YaclConfPtr<PaMtTransConf> pa_mt_trans_conf;
    
    yacl::YaclConfPtr<PaMtConf> pa_mt_conf;
     
    yacl::YaclConfPtr<PaIdeaDyncTitleConf> pa_idea_dync_title_conf;
    
    yacl::YaclConfPtr<PaUrlTemplateWhiteNameConf> pa_url_template_white_name_conf;

    yacl::YaclConfPtr<PaImageDedupConf> pa_image_dedup_conf; 
    
    yacl::YaclConfPtr<PaHuituVideoConf> pa_huitu_video_conf;

    yacl::YaclConfPtr<PaTitleCheckReplaceConf> pa_title_check_replace_conf;

    yacl::YaclConfPtr<PaProgramIdeaConf> pa_program_idea_conf;
    
    yacl::YaclConfPtr<StoreMtCompConf> store_mt_comp_conf;

    yacl::YaclConfPtr<SrcMtInfoConf> src_mt_info_conf;

    yacl::YaclConfPtr<SrcParamsConf> src_params_conf;
    
    yacl::YaclConfPtr<SrcParamsOcpcConf> src_params_ocpc_conf;

    yacl::YaclConfPtr<MtStrategyConf> mt_strategy_conf;
    
    yacl::YaclConfPtr<NewstyleMtInfoConf> newstyle_mt_info_conf;

    yacl::YaclConfPtr<IntentXQConf> intent_xq_conf;

    yacl::YaclConfPtr<GlobalParamsConf> global_params_conf;
    
    yacl::YaclConfPtr<GlobalSrcParamsConf> global_srcid_params_conf;

    yacl::YaclConfPtr<FeedSrcInfo> feed_src_info_conf;

    yacl::YaclConfPtr<SrcInfoConf> src_info_conf;

    yacl::YaclConfPtr<MtInfoConf> mt_info_conf;

    yacl::YaclConfPtr<ImagePluginParams> image_replace_conf;

    yacl::YaclConfPtr<OtpaConfig> otpa_conf;

    yacl::YaclConfPtr<conf::QueryProcessConf> query_process_conf;
    
    yacl::YaclConfPtr<MiningTypeRelCtrRatioConf> mining_type_rel_ctr_ratio_conf;

    yacl::YaclConfPtr<OcpcTranstypeConf> ocpc_transtype_conf;
    
    yacl::YaclConfPtr<OcpcDeepTranstypeConf> ocpc_deep_transtype_conf;

    yacl::YaclConfPtr<Pic3to1CmatchInfoConf> pic_3to1_cmatch_info_conf;

    yacl::YaclConfPtr<conf::AnnSearchConf> ann_search_conf;
    
    yacl::YaclConfPtr<FeaSignConf> ubmq_fea_sign_conf;

    yacl::YaclConfPtr<ImageFeaSignConf> imageq_fea_sign_conf;

    yacl::YaclConfPtr<AdcpmFeaSignConf> adcpm_fea_sign_conf;

    yacl::YaclConfPtr<ProgrammaticCreativeCmatchMtInfoConf>
programmatic_creative_cmatch_mt_info_conf;

    yacl::YaclConfPtr<OrdAdvProgramConf> ord_adv_program_conf;

    yacl::YaclConfPtr<TitleNormalizeConf> title_normalize_conf;

    yacl::YaclConfPtr<UseridCategoryConf> userid_category_conf;

    yacl::YaclConfPtr<ConnectionTimeoutConf> connection_timeout_conf;

    yacl::YaclConfPtr<AdvancedMtInfoConf> advanced_mt_conf;
    
    yacl::YaclConfPtr<AnimationMtInfoConf> animation_mt_conf;

    yacl::YaclConfPtr<KfieldKeysInfoConf> kfield_keys_info_conf;
    
    yacl::YaclConfPtr<WildcardFromAfdConf> wildcard_from_afd_conf;

    yacl::YaclConfPtr<ProqFeaConf> proq_fea_conf;

    yacl::YaclConfPtr<ProgramConf> program_conf;
    
    yacl::YaclConfPtr<FeedbesXboxConf> feedbes_xbox_conf;

    yacl::YaclConfPtr<UasDataSourceConf> uas_data_source_conf;

    yacl::YaclConfPtr<RedisConf> redis_conf;
    
    yacl::YaclConfPtr<BesLevelStrategyConf> bes_level_strategy_conf;
    
    yacl::YaclConfPtr<CacheTypeStrategyConf> cache_type_strategy_conf;
    
    yacl::YaclConfPtr<FlowLevelStrategyConf> flow_level_strategy_conf;

    yacl::YaclConfPtr<RefreshStateParamConf> refresh_state_param_conf;

    yacl::YaclConfPtr<SrcGeedControl> src_geed_control;

    yacl::YaclConfPtr<IadApplistConf> iad_applist_conf;

    yacl::YaclConfPtr<MtSizeInfoConf> mt_size_info_conf;

    yacl::YaclConfPtr<IntentServiceReqConf> intentservice_req_conf;

    yacl::YaclConfPtr<IadAppTradeListConf> iad_app_trade_list_conf;
    
    yacl::YaclConfPtr<WholeLogConf> whole_log_conf;

    yacl::YaclConfPtr<RealtimeRedisConf> realtime_redis_conf;

    yacl::YaclConfPtr<BankAccountConf> bank_account_conf;

    yacl::YaclConfPtr<pa::dsp::util::ClientOptionConf> pa_client_option_conf;
    
    yacl::YaclConfPtr<ExRtConf> pa_ex_rt_conf;

    yacl::YaclConfPtr<BesDeviceEncConf> bes_device_enc_conf;

    yacl::YaclConfPtr<ExrtProdRecConf> exrt_prod_rec_conf;
 
    yacl::YaclConfPtr<PaRtConf> pa_rt_conf;
    
    yacl::YaclConfPtr<PaAdSlotConf> pa_adslot_conf;
     
    yacl::YaclConfPtr<PaAdSlotConf> store_adslot_conf;

    yacl::YaclConfPtr<FeedpatConf> feedpat_conf;

    yacl::YaclConfPtr<FeedroiqTranstypeControlConf> feedroiq_transtype_control_conf;

    yacl::YaclConfPtr<BesFrameWorkConf> bes_framework_conf;

    yacl::YaclConfPtr<TrochiFrameworkConf> trochi_framework_conf;

    yacl::YaclConfPtr<RtaExpInfoConf> rta_exp_info_conf;

    yacl::YaclConfPtr<GstBrpcSwitches> gst_brpc_switches;
    // for predictor_cache
    yacl::YaclConfPtr<QNameMappings> q_name_mappings;

    yacl::YaclConfPtr<IntentSessionFrameworkConf> intent_session_framework_conf;

    yacl::YaclConfPtr<QuoteConfParam> quote_conf;

    // 流控设计
    yacl::YaclConfPtr<FlowControlConf> flow_control_conf;
// =============================================================
public:
    static ProcessData* instance() {
        static ProcessData _instance;
        return &_instance;
    }

    ~ProcessData();

protected:
    ProcessData();
    ProcessData(const ProcessData& );
    ProcessData& operator=(const ProcessData& );

private:
    //worddict
    char worddict_path[MAX_FILE_NAME_LEN];
    scw_worddict_t* _worddict;
    int worddict_maxterm;
    uint32_t worddict_segmode;
    char title_vector_xbox[MAX_FILE_NAME_LEN];
    std::string title_vector_xbox_tablename;

    char _gbdt_roiq_model_path[MAX_FILE_NAME_LEN];
    char _gbdt_trueviewq_model_path[MAX_MODEL_PATH_LEN];
    char _gbdt_scvrq_model_path[MAX_MODEL_PATH_LEN];

    // 当前实例所在机房
    char _self_isp[MAX_FILE_NAME_LEN] = {0};
    char _self_platform[MAX_FILE_NAME_LEN] = {0};
    int32_t _self_offset;

    // redis初始化成功标识
    bool _is_redis_inited;
    
    // 主计费串的head的最大长度,区分wise和pc不同的head
    char _wise_rcv_url_head[RCV_URL_HEAD_LEN] = {0};
    char _cpm_rcv_url_head[RCV_URL_HEAD_LEN] = {0};

    // 请求观星增加 upstream 字段，填入 CONTAINER_ID
    std::string _container_id;

    RequestDispatcher* _request_dispatcher {nullptr};
    uint32_t _request_dispatcher_worker_num {0};
    uint32_t _request_dispatcher_preinit_td_num {0};
    uint32_t _request_dispatcher_max_wait_num {0};
    std::unordered_map<std::string, std::string> schema_field_map;

    // SmartFlow
    im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>* _data_prepare_stra_smart_flow = nullptr;
    im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>* _besas_main_smart_flow = nullptr;
};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_FEEDAS_PROCESS_DATA_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
