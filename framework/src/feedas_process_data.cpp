/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file src/feedas_process_data.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 12:17:56
 * @brief 
 *  
 **/
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_service.h"
#include "feedas_gflags.h"
#if GOOGLE_PROTOBUF_VERSION < 3018000
#include "b2log/b2log.h"
#endif
#include "libsfenc.h"
#include <string>
#include <openssl/pem.h>
#include <scwdef.h>
#include <cstdlib>
#include "feedas_fengsui.h"
#include "predictor_gst.h"
#include "cache_redis_client.h"
#include "feedas_utils.h"
#include "cache_redis_client_manager.h"
#include "pa_tear_predictor_schema.h"
#include "get_unionid_client.h"
#include "redis_cluster_manager.h"
#include "feedas_carrier.h"
#include "termination_listener.h"
#include <remix_config_api.h>
#include "flow_header/flow_header.h"
#include "besas_smart_flow.h"

namespace feed {
namespace feedas {
static const char* CACHE_REDIS_MANAGER_CONF_PATH = "cache_redis_manager.conf";
static const int CACHE_REDIS_NAME_LEN = 1024;
static const int CACHE_REDIS_CONF_NAME_LEN = 1024;

mesh_ecom::VersionedFlowHeader* flow_header_tls_handler() {
    if (!FLAGS_enable_flow_header) {
        return nullptr;
    }

    if (!thread_init_succ) {
        CWARNING_LOG("thread has not been init, can not get headers");
        return nullptr;
    }
    if (!thread_data_ptr) {
        CWARNING_LOG("thread_data_ptr is NULL, can not get headers");
        return nullptr;
    }
    if (!thread_data_ptr->enable_flow_header) {
        return nullptr;
    }
    CDEBUG_LOG("get versioned_flow_header from td: %p", &thread_data_ptr->versioned_flow_header);
    return &thread_data_ptr->versioned_flow_header;
}

int inject_headers(const std::string& transport_name, const std::map<std::string, std::string>** output_headers) {
    if (!FLAGS_enable_inject_headers) {
        return 0;
    }
    if (!thread_init_succ) {
        CWARNING_LOG("thread has not been init, can not get headers, transport_name[%s]", transport_name.c_str());
        return -1;
    }
    if (!thread_data_ptr) {
        CWARNING_LOG("thread_data_ptr is NULL, can not get headers, transport_name[%s]", transport_name.c_str());
        return -1;
    }
    std::map<std::string, std::string>& headers = thread_data_ptr->headers;
    *output_headers = &headers;
    CDEBUG_LOG("add ovlexp to headers, transport_name[%s]", transport_name.c_str());
    return 0;
}

ProcessData::ProcessData() {
    speed_model = NULL;
    _worddict = NULL;
    _self_isp[0] = '\0';
    _self_platform[0] = '\0';
    _self_offset = -1;
    _is_redis_inited = false;
}

ProcessData::~ProcessData() {
    if (speed_model != NULL) {
        delete speed_model;
        speed_model = NULL;
    }
    CDEBUG_LOG("destruct ProcessData");
}

int ProcessData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    CDEBUG_LOG("ProcessData init");
    CHECK_WARNING_RETURN(module_conf_unit);

    if (module_conf_unit->get_conf_cstr("PROCDATA_CONFIG_FILE",
                procdata_config_file, sizeof(procdata_config_file)) != 0) {
        CWARNING_LOG("failed to load PROCDATA_CONFIG_FILE");
        return -1;
    }
    monitor_item_set.clear();

    if (module_conf_unit->get_conf_cstr("WISE_RCV_URL_HEAD", 
                _wise_rcv_url_head, sizeof(_wise_rcv_url_head)) != 0) {
        CWARNING_LOG("failed to load WISE_RCV_URL_HEAD");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("CPM_RCV_URL_HEAD", 
                _cpm_rcv_url_head, sizeof(_cpm_rcv_url_head)) != 0) {
        CWARNING_LOG("failed to load CPM_RCV_URL_HEAD");
        return -1;
    }

    if (module_conf_unit->get_conf_cstr("b2log_conf",
                b2log_conf, sizeof(b2log_conf)) != 0) {
        CWARNING_LOG("failed to load b2log_conf");
        return -1;
    }

#if GOOGLE_PROTOBUF_VERSION < 3018000
    if (baidu::b2log::b2log_load(b2log_conf) != 0) {
        CWARNING_LOG("b2log_load b2log_conf[%s] fail", b2log_conf);
        return -1;
    }
#endif

    if (FLAGS_feedas_mri_log) {
        if (module_conf_unit->get_conf_cstr("mri_conf_name",
                    mri_conf_name, sizeof(mri_conf_name)) != 0) {
            CFATAL_LOG("failed to load mri_conf_name");
            return -1;
        }
        if (module_conf_unit->get_conf_cstr("mri_conf_path",
                    mri_conf_path, sizeof(mri_conf_path)) != 0) {
            CFATAL_LOG("failed to load mri_conf_path");
            return -1;
        }
        if (mri_proc_init(mri_conf_path, mri_conf_name) != 0) {
            CFATAL_LOG("failed to init mri_proc");
            return -1;
        }
    }

    {
        if (module_conf_unit->get_conf_cstr("speed_model_file",
                    speed_model_file, sizeof(speed_model_file)) != 0) {
            CWARNING_LOG("failed to load SPEED_MODEL_FILE");
            return -1;
        }
        if (module_conf_unit->get_conf_uint32("speed_model_fea_num",
                    speed_model_fea_num) != 0) {
            CWARNING_LOG("failed to load speed_model_fea_num"); 
            return -1;
        }
        if (module_conf_unit->get_conf_uint32("speed_model_pv_num",
                    speed_model_pv_num) != 0) {
            CWARNING_LOG("failed to load speed_model_pv_num"); 
            return -1;
        }
        if (module_conf_unit->get_conf_float("max_charge_speed",
                    max_charge_speed) != 0) {
            CWARNING_LOG("failed to load max_charge_speed"); 
            return -1;
        }
        if (module_conf_unit->get_conf_float("min_charge_speed",
                    min_charge_speed) != 0) {
            CWARNING_LOG("failed to load min_charge_speed"); 
            return -1;
        }

        // init speed model
        if (init_speed_model() < 0) {
            CWARNING_LOG("failed to init SPEED_MODEL_FILE");
            return -1;
        }
    }
        
    if (FLAGS_enc_fix) {
        if (enc_init("./conf/", "./libsfenc.conf", &logstat, NULL) != 0) {
            CWARNING_LOG("enc_init libsfenc.conf fail");
            return -1;
        }
        CDEBUG_LOG("enc_init libsfenc.conf success");
    }

    if (FLAGS_wordseg_lib) {
        if (module_conf_unit->get_conf_cstr("worddict_path",
                    worddict_path, sizeof(worddict_path)) != 0) {
            CWARNING_LOG("failed to load WORDDICT_PATA");
            return -1;
        }
        CDEBUG_LOG("worddict_path is [%s]", worddict_path);
        _worddict = ::scw_load_worddict(worddict_path);
        if (_worddict == NULL) {
            CFATAL_LOG("failed to load worddict[%s].", worddict_path);
            return -1;
        } 
        CDEBUG_LOG("worddict initialize success.");
        if (module_conf_unit->get_conf_int("worddict_maxterm",
                    worddict_maxterm) != 0) {
            CFATAL_LOG("failed to load worddict_maxterm"); 
            return -1;
        }
        CDEBUG_LOG("worddict maxterm=[%u].", worddict_maxterm);
        if (module_conf_unit->get_conf_uint32("worddict_segmode",
                    worddict_segmode) != 0) {
            CFATAL_LOG("failed to load worddict_segmode"); 
            return -1;
        }
        CDEBUG_LOG("worddict segmode=[%u].", worddict_segmode);
    }

    if (FLAGS_enable_gbdt_roiq_model) {
        if (module_conf_unit->get_conf_cstr("gbdt_roiq_model_path",
                    _gbdt_roiq_model_path, sizeof(_gbdt_roiq_model_path)) != 0) {
            CWARNING_LOG("failed to load GBDT_ROIQ_MODEL");
            return -1;
        }

        comcfg::Configure conf;
        if (0 != conf.load("conf", "gbdt_roiq_model.conf")) {
            CFATAL_LOG("Fail to load the configure file [conf/gbdt_roiq_model.conf].");
            return -1;
        }

        comcfg::ConfigUnit& models_conf = conf["models"];
        if (models_conf.selfType() != comcfg::CONFIG_ARRAY_TYPE) {
            CFATAL_LOG("gbdt_roiq_model conf [models] is not a group.");
            return -1;
        }
        for (uint32_t i = 0; i < models_conf.size(); i++) {
            CDEBUG_LOG("loading gbdt roiq model [%u/%u].", i + 1, models_conf.size());
            comcfg::ConfigUnit& curr_model_conf = models_conf[i];
            uint32_t model_id = curr_model_conf["model_id"].to_uint32();
            if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                CFATAL_LOG("gbdt_roiq_model conf [model_id] read failed. index[%u]", i);
                return -1;
            }
            uint32_t enable = curr_model_conf["enabled"].to_uint32();
            if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                CWARNING_LOG("gbdt_roiq_model conf [enabled] read failed. model_id[%u]", model_id);
                enable = 0;
            }
            CDEBUG_LOG("gbdt roiq model[%u] enable[%u].", model_id, enable);
            if (enable != 1) {
                CDEBUG_LOG("gbdt roiq model[%u] is disabled.", model_id);
                continue;
            }
            
            GbdtModel* curr_roiq_model = new(std::nothrow) GbdtModel("");
            if (curr_roiq_model == NULL) {
                CFATAL_LOG("new roi model failed");
                return -1;
            }
            std::stringstream ss;
            ss << model_id;
            std::string curr_model_file = std::string(_gbdt_roiq_model_path) + ss.str();
            CDEBUG_LOG("model_id[%u] curr_model_file[%s]", 
                            model_id, curr_model_file.c_str());
            if (curr_roiq_model->initialize(curr_model_conf, curr_model_file.c_str()) < 0) {
                CFATAL_LOG("failed to init gbdt roiq model[%u] model file[%s]", 
                            model_id, curr_model_file.c_str());
                return -1;
            }
            CDEBUG_LOG("init roi model[%u] success", model_id);
            if (curr_roiq_model->reload() < 0) {
                CFATAL_LOG("failed to reload roi model");
                return -1;
            }
            gbdt_roiq_model_map.insert(std::pair<uint32_t, GbdtModel*>(model_id, curr_roiq_model));
        }
        if (0 == gbdt_roiq_model_map.size()) {
            CFATAL_LOG("GBDT ROIQ MODEL load nothing");
            return -1;
        }
    }

    if (FLAGS_enable_gbdt_trueviewq_model) {
        if (module_conf_unit->get_conf_cstr("gbdt_trueviewq_model_path",
                    _gbdt_trueviewq_model_path, sizeof(_gbdt_trueviewq_model_path)) != 0) {
            CWARNING_LOG("failed to load GBDT_TRUEVIEWQ_MODEL");
            return -1;
        }

        comcfg::Configure conf;
        if (0 != conf.load("conf", "gbdt_trueviewq_model.conf")) {
            CFATAL_LOG("Fail to load the configure file [conf/gbdt_trueviewq_model.conf].");
            return -1;
        }

        comcfg::ConfigUnit& models_conf = conf["models"];
        if (models_conf.selfType() != comcfg::CONFIG_ARRAY_TYPE) {
            CFATAL_LOG("gbdt_trueviewq_model conf [models] is not a group.");
            return -1;
        }
        for (uint32_t i = 0; i < models_conf.size(); i++) {
            CDEBUG_LOG("loading gbdt trueviewq model [%u/%u].", i + 1, models_conf.size());
            comcfg::ConfigUnit& curr_model_conf = models_conf[i];
            uint32_t model_id = curr_model_conf["model_id"].to_uint32();
            if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                CFATAL_LOG("gbdt_trueviewq_model conf [model_id] read failed. index[%u]", i);
                return -1;
            }
            uint32_t enable = curr_model_conf["enabled"].to_uint32();
            if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                CWARNING_LOG("gbdt_trueviewq_model conf [enabled] read failed. model_id[%u]", model_id);
                enable = 0;
            }
            CDEBUG_LOG("gbdt trueviewq model[%u] enable[%u].", model_id, enable);
            if (enable != 1) {
                CDEBUG_LOG("gbdt trueviewq model[%u] is disabled.", model_id);
                continue;
            }
            
            GbdtModel* curr_trueviewq_model = new(std::nothrow) GbdtModel("");
            if (curr_trueviewq_model == NULL) {
                CFATAL_LOG("new trueview model failed");
                return -1;
            }
            char buffer[100];
            int n = snprintf(buffer, sizeof(buffer), "%u", model_id);
            std::string ss = buffer;
            std::string curr_model_file = std::string(_gbdt_trueviewq_model_path) + ss;
            CDEBUG_LOG("model_id[%u] curr_model_file[%s]", 
                            model_id, curr_model_file.c_str());
            if (curr_trueviewq_model->initialize(curr_model_conf, curr_model_file.c_str()) < 0) {
                CFATAL_LOG("failed to init gbdt trueviewq model[%u] model file[%s]", 
                            model_id, curr_model_file.c_str());
                return -1;
            }
            CDEBUG_LOG("init trueview model[%u] success", model_id);
            if (curr_trueviewq_model->reload() < 0) {
                CFATAL_LOG("failed to reload trueview model");
                return -1;
            }
            gbdt_trueviewq_model_map.insert(std::pair<uint32_t, GbdtModel*>(model_id, curr_trueviewq_model));
        }
        if (0 == gbdt_trueviewq_model_map.size()) {
            CFATAL_LOG("GBDT TRUEVIEWQ MODEL load nothing");
            return -1;
        }
    }

    if (FLAGS_enable_gbdt_scvrq) {
        if (module_conf_unit->get_conf_cstr("gbdt_scvrq_model_path",
                    _gbdt_scvrq_model_path, sizeof(_gbdt_scvrq_model_path)) != 0) {
            CWARNING_LOG("failed to load GBDT_SCVRQ_MODEL");
            return -1;
        }

        comcfg::Configure conf;
        if (0 != conf.load("conf", "gbdt_scvrq_model.conf")) {
            CFATAL_LOG("Fail to load the configure file [conf/gbdt_scvrq_model.conf].");
            return -1;
        }
        try{
            comcfg::ConfigUnit& models_conf = conf["models"];
            if (models_conf.selfType() != comcfg::CONFIG_ARRAY_TYPE) {
                CFATAL_LOG("gbdt_scvrq_model conf [models] is not a group.");
                return -1;
            }
            for (uint32_t i = 0; i < models_conf.size(); i++) {
                CDEBUG_LOG("loading gbdt scvrq model [%u/%u].", i + 1, models_conf.size());
                comcfg::ConfigUnit& curr_model_conf = models_conf[i];
                uint32_t model_id = curr_model_conf["model_id"].to_uint32();
                if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                    CFATAL_LOG("gbdt_scvrq_model conf [model_id] read failed. index[%u]", i);
                    return -1;
                }
                uint32_t enable = curr_model_conf["enabled"].to_uint32();
                if (models_conf.selfType() == comcfg::CONFIG_ERROR_TYPE) {
                    CWARNING_LOG("gbdt_scvrq_model conf [enabled] read failed. model_id[%u]",
                            model_id);
                    enable = 0;
                }
                CDEBUG_LOG("gbdt scvrq model[%u] enable[%u].", model_id, enable);
                if (enable != 1) {
                    CDEBUG_LOG("gbdt scvrq model[%u] is disabled.", model_id);
                    continue;
                }
                GbdtModel* curr_scvrq_model = new(std::nothrow) GbdtModel("");
                if (curr_scvrq_model == NULL) {
                    CFATAL_LOG("new scvrq model failed");
                    return -1;
                }
                char curr_model_file[MAX_MODEL_PATH_LEN] = {0};
                snprintf(curr_model_file, MAX_MODEL_PATH_LEN, "%s%u",
                        _gbdt_scvrq_model_path, model_id);
                CDEBUG_LOG("model_id[%u] curr_model_file[%s]", model_id, curr_model_file);
                if (curr_scvrq_model->initialize(curr_model_conf, curr_model_file) < 0) {
                    CFATAL_LOG("failed to init gbdt scvrq model[%u] model file[%s]",
                            model_id, curr_model_file);
                    return -1;
                }
                CDEBUG_LOG("init scvrq model[%u] success", model_id);
                if (curr_scvrq_model->reload() < 0) {
                    CFATAL_LOG("failed to reload gbdt scvrq model");
                    return -1;
                }
                gbdt_scvrq_model_map.insert(
                        std::pair<uint32_t, GbdtModel*>(model_id, curr_scvrq_model));
            }
        } catch (comcfg::ConfigException& e) {
            CFATAL_LOG("parse gbdt scvrq model conf with exception:%s", e.what());
            return -1;
        }
        if (0 == gbdt_scvrq_model_map.size()) {
            CFATAL_LOG("GBDT SCVRQ MODEL load nothing");
            return -1;
        }
    }

    if (FLAGS_feedas_isp) {
        comcfg::Configure conf;
        if (conf.load("conf", "platform.conf") == 0) {
            comcfg::ConfigUnit& feedas_isp = conf["feedas_isp"];
            if (feedas_isp.selfType() != comcfg::CONFIG_ERROR_TYPE) {
                if (feedas_isp.get_cstr(_self_isp, sizeof(_self_isp)) != comcfg::OK) {
                    CWARNING_LOG("get feedas isp failed");
                }
                CDEBUG_LOG("get feedas isp[%s] success", _self_isp);
            }

            if (FLAGS_feedas_instance_info) {
                comcfg::ConfigUnit& instance_platform = conf["platform"];
                if (instance_platform.selfType() != comcfg::CONFIG_ERROR_TYPE) {
                    if (instance_platform.get_cstr(_self_platform,
                                sizeof(_self_platform)) != comcfg::OK) {
                        CWARNING_LOG("get feedas platform failed");
                    } else {
                        CDEBUG_LOG("get feedas platform[%s] success", _self_platform);
                    }
                }

                comcfg::ConfigUnit& instance_offset = conf["offset"];
                if (instance_offset.selfType() != comcfg::CONFIG_ERROR_TYPE) {
                    if (instance_offset.get_int32(&_self_offset) != comcfg::OK) {
                        CWARNING_LOG("get feedas instance offset failed");
                    } else {
                        CDEBUG_LOG("get feedas instance offset[%d] success", _self_offset);
                    }
                }
            }
        }
    }

    if (FLAGS_enable_titleq) {
        if (module_conf_unit->get_conf_cstr("title_vector_xbox_tablename",
                    title_vector_xbox, sizeof(title_vector_xbox)) != 0) {
            CWARNING_LOG("failed to load title_vector_xbox");
            return -1;
        }
        title_vector_xbox_tablename = title_vector_xbox;
        CDEBUG_LOG("title_vector_xbox_tablename=[%s]", title_vector_xbox_tablename.c_str());
    }

    if (FLAGS_enable_predictor_gst) {
        CHECK_FUNC(PredictorGst::proc_init("conf/", "predictor_transport.conf"), -1,
                "failed to initialize PredictorTransport");
    }

    if (FLAGS_enable_redis) {
        CacheRedisClient* cache_redis_client = CacheRedisClient::instance();
        if (cache_redis_client == NULL) {
            _is_redis_inited = false;
            CFATAL_LOG("fail to get redis client instance");
            return -1;
        }

        if (cache_redis_client->initialize("conf", "redis_client.conf") < 0) {
            _is_redis_inited = false;
            CWARNING_LOG("fail to initialize redis client");
            //redis 鍒濆?嬪寲澶辫触锛屼笉褰卞搷鏈嶅姟姝ｅ父杩愯?岋紝鍙?鏄?鏃犳硶鑾峰彇缂撳瓨鍐呭??
        } else {
            _is_redis_inited = true;
            CDEBUG_LOG("success to initialize redis client");
        }
        //BES_REDIS_CLIENT
        if (FLAGS_enable_redis_new) {
            CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
            if (cache_redis_client_manager == NULL) {
                CFATAL_LOG("fail to get redis client manager instance");
                return -1;
            }
            if (cache_redis_client_manager->add_redis_client(BES_REDIS_CLIENT, "conf", "bes_redis_client.conf") < 0) {
                CWARNING_LOG("fail to initialize bes redis client");
                //redis 鍒濆?嬪寲澶辫触锛屼笉褰卞搷鏈嶅姟姝ｅ父杩愯?岋紝鍙?鏄?鏃犳硶鑾峰彇缂撳瓨鍐呭??
            } else {
                CWARNING_LOG("success to initialize bes redis client");
            }
            if (FLAGS_nl_open_redis) {
                if (cache_redis_client_manager->add_redis_client(NL_REDIS_CLIENT, "conf", "nl_redis_client.conf") < 0) {
                    CWARNING_LOG("fail to initialize nl redis client");
                    //redis 鍒濆?嬪寲澶辫触锛屼笉褰卞搷鏈嶅姟姝ｅ父杩愯?岋紝鍙?鏄?鏃犳硶鑾峰彇缂撳瓨鍐呭??
                } else {
                    CWARNING_LOG("success to initialize nl redis client");
                }
            }
            if (FLAGS_buy_sell_interact_with_redis) {
                if (cache_redis_client_manager->add_redis_client(BUY_SELL_REDIS_CLIENT, 
                        "conf", "buy_sell_redis_client.conf") < 0) {
                    CWARNING_LOG("fail to initialize buy sell redis client");
                } else {
                    CWARNING_LOG("success to initialize buy sell redis client");
                }
            }

            if (FLAGS_enable_realtime_redis) {
                if (cache_redis_client_manager->add_redis_client(REALTIME_CONTROL_REDIS_CLIENT, 
                        "conf", "realtime_control_redis_client.conf") < 0) {
                    CWARNING_LOG("fail to initialize realtime control redis client");
                } else {
                    CWARNING_LOG("success to initialize realtime control redis client");
                }
            }

            if (FLAGS_enable_force_attribution) {
                if (cache_redis_client_manager->add_redis_client(FORCE_ATTRIBUTION_REDIS_CLIENT, 
                        "conf", "force_attribution_redis_client.conf") < 0) {
                    CWARNING_LOG("fail to initialize force_attribution redis client");
                } else {
                    CWARNING_LOG("success to initialize force_attribution redis client");
                }
            }

            if (FLAGS_enable_redis_manager_conf) {
                comcfg::Configure config;
                if (config.load("./conf", CACHE_REDIS_MANAGER_CONF_PATH) != 0) {
                    IM_GST_FATAL("failed to load configure file[%s]", CACHE_REDIS_MANAGER_CONF_PATH);
                    return -1;
                }
                size_t redis_configs_size = config["RedisConfig"].size();
                CWARNING_LOG("[Cache Redis Manager] start to add cache clients, size[%lu]",
                        redis_configs_size);
                for (size_t r_idx = 0; r_idx < redis_configs_size; ++r_idx) {
                    auto& redis_config = config["RedisConfig"][r_idx];
                    char redis_name[CACHE_REDIS_NAME_LEN];
                    char redis_conf_name[CACHE_REDIS_CONF_NAME_LEN];
                    if (redis_config["redis_name"].get_cstr(redis_name, sizeof(redis_name)) != 0) {
                        CFATAL_LOG("get redis_name failed");
                        return -1;
                    }
                    if (redis_config["redis_conf_name"].get_cstr(redis_conf_name, sizeof(redis_conf_name)) != 0) {
                        CFATAL_LOG("get redis_conf_name failed");
                        return -1;
                    }
                    if (cache_redis_client_manager->add_redis_client(redis_name, "conf", redis_conf_name) < 0) {
                        CFATAL_LOG("fail to initialize cache redis client, name[%s], conf[%s]",
                                redis_name, redis_conf_name);
                        return -1;
                    } else {
                        CWARNING_LOG("[Cache Redis Manager] add Redis, name[%s], conf[%s]",
                                redis_name, redis_conf_name);
                    }
                }
            }
        }
    }

    if (FLAGS_budget_autobid) {
        //loading cache's conf
        if (0 != CacheRedisClient::autobid_cache_instance()->initialize("./conf", "autobid_redis_client.conf")) {
            CFATAL_LOG("autobid-product init autobid redis client conf failed");
            return -1;
        }
    }

    if (FLAGS_enable_one_click_lift) {
        if (0 != CacheRedisClient::one_click_lift_instance()->initialize("./conf", "one_click_lift_redis_client.conf")) {
            CFATAL_LOG("one click lift init redis client conf failed");
            return -1;
        }
    }

    if (FLAGS_enable_redis_cluster) {
        if (0 != feed::feedbs::RedisClusterManager::instance()->initialize("./conf", "redis_cluster.conf")) {
            CFATAL_LOG("init rta redis cluster client conf failed");
            return -1;
        }
    }
    
    if (FLAGS_get_union_id) {
        GetUnionIdClient* get_unionid_client = GetUnionIdClient::getInstance();
        if (get_unionid_client == NULL) {
            CFATAL_LOG("fail to get get_unionid_client instance");
            return -1;
        }
        if (0 != get_unionid_client->load_conf("./conf", "unionid_server.conf")) {
            CFATAL_LOG("unionid_server load conf failed");
            return -1;
        }
        if (0 != get_unionid_client->init()) {
            CFATAL_LOG("gey_unionid_client init failed");
            return -1;
        }
        
    }

    if (FLAGS_enable_pa_predictor) {
        if (DspAsTearPredictorSchema::initialize() < 0) {
            CFATAL_LOG("pa predictor schema initialize failed. ");
                return -1;
            }
          
        if (im::tear::TearPredictor::proc_init() < 0) {
            CFATAL_LOG("pa predictor init failed. ");
            return -1;
        }
    }   

    const char* str = std::getenv("CONTAINER_ID");
    if (str != NULL) {
        _container_id.assign(str);
    }

    if (FLAGS_enable_customercenter) {
        CHECK_FUNC(CustomerCenterClient::proc_init("./conf/customercenter_gstransport.conf"), -1,
                "CustomerCenterClient proc_init fail");
    }
    if (FLAGS_enable_smallapp_judge) {
        CHECK_FUNC(SmallappJudgeClient::proc_init("./conf/smallapp_judge_gstransport.conf"), -1,
                "SmallappJudgeClient proc_init fail");
    }
    CHECK_FUNC(feed::rtaserverclient::RtaserverClient::proc_init(
                "./conf/rtaserver_gstransport.conf", "Rtaserver"), -1,
                "RtaserverClient proc_init fail");
    if (FLAGS_enable_cputime_trace) {
        CHECK_FUNC(init_feedas_carrier(), -1, "fail to init feedas carrier");
    }

    if (FLAGS_enable_antiService) {
        CHECK_FUNC(AntiServiceClient::proc_init("./conf/gstransport.conf"), -1,
                "AntiServiceClient proc_init fail");
    }

    if (FLAGS_terminal_listener) {
        TerminationListener::instance()->start();
        CDEBUG_LOG("start terminal_listener");
    }
    
    if (FLAGS_use_request_dispatcher) {
        REGCFG_ITEM("REQUEST_DISPATCHER_WORKER_NUM", &_request_dispatcher_worker_num, CFG_INT);
        REGCFG_ITEM("REQUEST_DISPATCHER_PREINIT_TD_NUM", &_request_dispatcher_preinit_td_num, CFG_INT);
        REGCFG_ITEM("REQUEST_DISPATCHER_MAX_WAIT_NUM", &_request_dispatcher_max_wait_num, CFG_INT);
        _request_dispatcher = new RequestDispatcher;
    }

    return 0;
}

int ProcessData::finalize() {
    CDEBUG_LOG("ProcessData finalize");
    CHECK_FUNC(PredictorGst::proc_finalize(), -1,
                "failed to finalize PredictorTransport");
    monitor_item_set.clear();
    if (speed_model != NULL) {
        speed_model = NULL;
    }
    if (FLAGS_enc_fix) {
        enc_destroy();
        CDEBUG_LOG("finalize enc_destroy");
    }
    if (FLAGS_wordseg_lib) {
        if (_worddict) {
            scw_destroy_worddict(_worddict);
            _worddict = NULL;
        }
    }

    if (FLAGS_enable_gbdt_roiq_model) {
        if (0 < gbdt_roiq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_roiq_model_map.begin();
            for (;it != gbdt_roiq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                GbdtModel* p_model = it->second;
                if (p_model != NULL) {
                    delete p_model;
                    p_model = NULL;
                }
            }
        gbdt_roiq_model_map.clear();
        }
    }

    if (FLAGS_enable_gbdt_trueviewq_model) {
        if (0 < gbdt_trueviewq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_trueviewq_model_map.begin();
            for (;it != gbdt_trueviewq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                GbdtModel* p_model = it->second;
                if (p_model != NULL) {
                    delete p_model;
                    p_model = NULL;
                }
            }
        gbdt_trueviewq_model_map.clear();
        }
    }

    if (FLAGS_enable_gbdt_scvrq) {
        if (0 < gbdt_scvrq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_scvrq_model_map.begin();
            for (;it != gbdt_scvrq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                GbdtModel* p_model = it->second;
                if (p_model != NULL) {
                    delete p_model;
                    p_model = NULL;
                }
            }
            gbdt_scvrq_model_map.clear();
        }
    }

    if (FLAGS_enable_customercenter) {
        CHECK_FUNC(CustomerCenterClient::proc_finalize(), -1,
                "CustomerCenterClient proc_finalize fail");
    }
    if (FLAGS_enable_smallapp_judge) {
        CHECK_FUNC(SmallappJudgeClient::proc_finalize(), -1,
                "SmallappJudgeClient proc_finalize fail");
    }

    if (FLAGS_enable_antiService) {
        CHECK_FUNC(AntiServiceClient::proc_finalize(), -1, 
                "AntiServiceClient proc_finalize fail");
    }

    if (FLAGS_terminal_listener) {
        TerminationListener::instance()->stop();
        CDEBUG_LOG("stop terminal_listener");
    }
    
    if (FLAGS_use_request_dispatcher) {
        if (_request_dispatcher != NULL) {
            delete _request_dispatcher;
            _request_dispatcher = NULL;
        }
        _request_dispatcher_worker_num = 0;
        _request_dispatcher_preinit_td_num = 0;
        _request_dispatcher_max_wait_num = 0;
    }

    CHECK_FUNC(feed::rtaserverclient::RtaserverClient::proc_finalize(), -1,
            "RtaserverClient proc_finalize fail");
    return 0;
}

int ProcessData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    CHECK_WARNING_RETURN(module_conf_unit);
    if (FLAGS_enable_gbdt_roiq_model) {
        if (0 < gbdt_roiq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_roiq_model_map.begin();
            for (;it != gbdt_roiq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                if (it->second->reload() < 0) {
                    CFATAL_LOG("gbdt roiq model[%u] reload failed.", model_id);
                }
            }
            CDEBUG_LOG("gbdt roiq model reload success.");
        }
    }

    if (FLAGS_enable_gbdt_trueviewq_model) {
        if (0 < gbdt_trueviewq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_trueviewq_model_map.begin();
            for (;it != gbdt_trueviewq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                if (it->second->reload() < 0) {
                    CFATAL_LOG("gbdt trueviewq model[%u] reload failed.", model_id);
                }
            }
            CDEBUG_LOG("gbdt trueviewq model reload success.");
        }
    }

    if (FLAGS_enable_gbdt_scvrq) {
        if (0 < gbdt_scvrq_model_map.size()) {
            std::map<uint32_t, GbdtModel*>::iterator it = gbdt_scvrq_model_map.begin();
            for (;it != gbdt_scvrq_model_map.end(); ++it) {
                uint32_t model_id = it->first;
                if (it->second->reload() < 0) {
                    CFATAL_LOG("gbdt scvrq model[%u] reload failed.", model_id);
                }
            }
            CDEBUG_LOG("gbdt scvrq model reload success.");
        }
    }

    if (FLAGS_enable_pa_predictor) {
        if (im::tear::TearPredictor::proc_reload() < 0) {
            CFATAL_LOG("reload pa predictor failed. ");
        }
        CDEBUG_LOG("reload pa predictor succ. ");
    }
    
    if (FLAGS_borrow_query_context_in_pool) {
        auto s = SessionPool<im::remix::QueryContext>::instance()->stat();
        auto info = base::describe_objects<advt_data_t>();
        std::stringstream ss;
        ss << info;

        info = base::describe_objects<bes::proxy::AdvData>();
        std::stringstream ss1;
        ss1 << info;
        com_writelog("MATRIX_DIAGNOSE", "QueryContext create:%d free:%d\nadvt_data_t info:\n%s\nbes::proxy::AdvData:\n%s", 
                s.ncreated, s.nfree, ss.str().c_str(), ss1.str().c_str());
    }

    return 0;
}

int ProcessData::mri_proc_init(const char* mri_conf_path, const char* mri_conf_name) {
    // 填充鹰眼采集库option
    im::mri::CentralManager::Options options;
    // 设置模块id。新模块接入，需要在
    // http://icode.baidu.com/repos/baidu/im-mri/interface/blob/master:src/module_id.h中
    // 定义一个新的ModuleId
    if (FLAGS_is_besas) {
        options.module_id = im::mri::ModuleId::BESAS;
    } else {
        options.module_id = im::mri::ModuleId::FEEDAS;
    }
    // 设置鹰眼B2log日志的配置路径与配置文件名
    options.b2log_conf_path = mri_conf_path;
    options.b2log_conf_name = mri_conf_name;
    // 用于采集库内部性能统计，关闭不影响使用。可使用gflag控制开闭。
    options.report_mode = true;
    options.ovlexp_split_char = '_';
    im::mri::CentralManager* cm = im::mri::CentralManager::instance();
    // 使用option初始化采集库进程对象
    if (cm->set_options(options) < 0) {
        CFATAL_LOG("mri Fail to set-option for CentralManager.");
        return -1;
    }
    // 检测是否完成启动
    if (!cm->running()) {
        CFATAL_LOG("mri CentralManager doesn't run for some reason after set-option successfully.");
        return -1;
    }
    CDEBUG_LOG("finish mri_proc_init");
    return 0;
}

int ProcessData::init_speed_model() {
    speed_model = new(std::nothrow) GbdtModel("SPEED MODEL");
    if (speed_model == NULL) {
        CFATAL_LOG("failed to creat speed_model");
        return -1;
    }
    
    uint32_t fea_num = PD()->speed_model_fea_num;
    uint32_t pv_num = PD()->speed_model_pv_num;
    CDEBUG_LOG("fea_num %d, pv_num %d", fea_num, pv_num);
    if (speed_model->init(speed_model_file, fea_num, pv_num) < 0) {
        CFATAL_LOG("failed to init speed_model");
        return -1;
    }

    return 0;
}

uint32_t ProcessData::program_remove_xbox_and_ee(uint32_t src_id) {
    const ProgSrcInfo* prog_src_info = PD()->get_prog_src_info(src_id);
    if (prog_src_info && prog_src_info->has_remove_xbox_and_ee()) {
        return prog_src_info->remove_xbox_and_ee();
    } 
    
    return PD()->program_conf->program_params().remove_xbox_and_ee();
}

const MtInfoExperInfo* ProcessData::get_src_mt_newstyle_conf(uint32_t src_id) {
    int get_src_mt_newstyle_size = src_mt_newstyle_conf->src_mt_newstyle_info_size();
    if (get_src_mt_newstyle_size <= 0) {
        CDEBUG_LOG("src_mt_newstyle_conf get_src_mt_newstyle size is empty");
        return NULL;
    }
    for (int i = 0; i < get_src_mt_newstyle_size; ++i) {
        if (src_id == src_mt_newstyle_conf->src_mt_newstyle_info(i).src_id()) {
            CDEBUG_LOG("src_mt_newstyle_conf search src_id[%d] success", src_id);
            const SrcMtNewstyleInfo* src_mt_newstyle_info = &src_mt_newstyle_conf->src_mt_newstyle_info(i);
            return get_src_mt_newstyle_conf(src_mt_newstyle_info);
        }
    }
    return NULL;
}

const MtInfoExperInfo* ProcessData::get_src_mt_newstyle_conf(
        const SrcMtNewstyleInfo* src_mt_newstyle_info) {
    CHECK_STAT(src_mt_newstyle_info != NULL, NULL, "empty src_mt_newstyle_conf");
    uint32_t select_exper = 
        src_mt_newstyle_info->has_select_exper() ? src_mt_newstyle_info->select_exper() : 0;
    int exper_size = src_mt_newstyle_info->exper_size();
    for (int i = 0; i < exper_size; ++i) {
        if (select_exper == src_mt_newstyle_info->exper(i).exper_id()) {
            CDEBUG_LOG("src_mt_newstyle_info search select_exper[%d] sussess", select_exper);
            return &src_mt_newstyle_info->exper(i);
        }
    }
    for (int i = 0; i < exper_size; ++i) {
        if (0 == src_mt_newstyle_info->exper(i).exper_id()) {
            CDEBUG_LOG("src_mt_newstyle_info search select_exper[%d] sussess for default",
                    select_exper);
            return &src_mt_newstyle_info->exper(i);
        }
    }
    return NULL;
}

const MtInfo* ProcessData::get_mt_info(const MtInfoExperInfo* exper_info, uint32_t mt_id) {
    if (exper_info == NULL) {
        return NULL;
    }
    uint32_t mt_info_size = exper_info->mt_info_size();
    for (int i = 0; i < mt_info_size; ++i) {
        if (mt_id == exper_info->mt_info(i).mt_id()) {
            return &exper_info->mt_info(i);
        }
    }
    return NULL;
}

const ShowSrcExpConf* ProcessData::get_show_control_src_exp_conf(uint32_t src_id) {
    int show_src_exp_conf_size = show_control_exp_conf->show_src_exp_conf_size();
    if (show_src_exp_conf_size <= 0) {
        CWARNING_LOG("show_control_exp_conf show_src_exp_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < show_src_exp_conf_size; ++i) {
        if (src_id == show_control_exp_conf->show_src_exp_conf(i).src_id()) {
            CDEBUG_LOG("show_control_exp_conf search src_id[%d] success", src_id);
            const ShowSrcExpDesc* show_src_exp_desc = &show_control_exp_conf->show_src_exp_conf(i);
            return get_show_control_src_exp_conf(show_src_exp_desc);
        }
    }
    for (int i = 0; i < show_src_exp_conf_size; ++i) {
        if (0 == show_control_exp_conf->show_src_exp_conf(i).src_id()) {
            CDEBUG_LOG("show_control_exp_conf search src_id[%d] success for default", src_id);
            const ShowSrcExpDesc* show_src_exp_desc = &show_control_exp_conf->show_src_exp_conf(i);
            return get_show_control_src_exp_conf(show_src_exp_desc);
        }
    }
    return NULL;
}

const ShowSrcExpDesc* ProcessData::get_show_control_src_exp_desc(uint32_t src_id) {
    int show_src_exp_conf_size = show_control_exp_conf->show_src_exp_conf_size();
    if (show_src_exp_conf_size <= 0) {
        CWARNING_LOG("show_control_exp_conf show_src_exp_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < show_src_exp_conf_size; ++i) {
        if (src_id == show_control_exp_conf->show_src_exp_conf(i).src_id()) {
            CDEBUG_LOG("show_control_exp_conf search src_id[%d] success", src_id);
            return &show_control_exp_conf->show_src_exp_conf(i);
        }
    }
    for (int i = 0; i < show_src_exp_conf_size; ++i) {
        if (0 == show_control_exp_conf->show_src_exp_conf(i).src_id()) {
            CDEBUG_LOG("show_control_exp_conf search src_id[%d] success for default", src_id);
            return &show_control_exp_conf->show_src_exp_conf(i);
        }
    }
    return NULL;
}
const ShowSrcExpConf* ProcessData::get_show_control_src_exp_conf(
        const ShowSrcExpDesc* show_src_exp_desc) {
    CHECK_STAT(show_src_exp_desc != NULL, NULL, "empty show_src_exp_desc");
    uint32_t select_exper = 
        show_src_exp_desc->has_select_exper() ? show_src_exp_desc->select_exper() : 0;
    int exper_size = show_src_exp_desc->exper_size();
    for (int i = 0; i < exper_size; ++i) {
        if (select_exper == show_src_exp_desc->exper(i).exper_id()) {
            CDEBUG_LOG("show_src_exp_desc search select_exper[%d] sussess", select_exper);
            return &show_src_exp_desc->exper(i);
        }
    }
    for (int i = 0; i < exper_size; ++i) {
        if (0 == show_src_exp_desc->exper(i).exper_id()) {
            CDEBUG_LOG("show_src_exp_desc search select_exper[%d] sussess for default",
                    select_exper);
            return &show_src_exp_desc->exper(i);
        }
    }
    return NULL;
}

const CBDesc* ProcessData::get_cibao_desc_conf(uint32_t type_id) {
    int cibao_desc_size = cibao_control_conf->cibao_desc_size();
    if (cibao_desc_size <= 0) {
        CWARNING_LOG("cibao_control_conf cibao_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < cibao_desc_size; ++i) {
        if (type_id == cibao_control_conf->cibao_desc(i).type_id()) {
            CDEBUG_LOG("cibao_control_conf search type_id[%d] success", type_id);
            return &cibao_control_conf->cibao_desc(i);
        }
    }
    for (int i = 0; i < cibao_desc_size; ++i) {
        if (0 == cibao_control_conf->cibao_desc(i).type_id()) {
            CDEBUG_LOG("cibao_control_conf search type_id[%d] success", type_id);
            return &cibao_control_conf->cibao_desc(i);
        }
    }
    return NULL;
}

const MtDesc* ProcessData::get_mt_desc_conf(uint32_t mt_id) {
    int mt_desc_size = newstyle_show_control_conf->mt_desc_size();
    if (mt_desc_size <= 0) {
        CWARNING_LOG("newstyle_show_control_conf mt_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < mt_desc_size; ++i) {
        if (mt_id == newstyle_show_control_conf->mt_desc(i).mt_id()) {
            CDEBUG_LOG("newstyle_show_control_conf search mt_id[%d] success", mt_id);
            return &newstyle_show_control_conf->mt_desc(i);
        }
    }
    return NULL;
}

const AdvancedMtProcessInfo* ProcessData::get_advanced_mt_desc(uint32_t mt_id) {
    int mt_desc_size = advanced_mt_conf->advanced_mt_info_size();
    if (mt_desc_size <= 0) {
        CWARNING_LOG("advanced_mt_info mt_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < mt_desc_size; ++i) {
        if (mt_id == advanced_mt_conf->advanced_mt_info(i).mt_id()) {
            CDEBUG_LOG("advanced_mt_conf search mt_id[%d] success", mt_id);
            return &advanced_mt_conf->advanced_mt_info(i);
        }
    }
    return NULL;
}

const AnimationMtInfo* ProcessData::get_animation_mt_desc(uint32_t mt_id) {
    int mt_desc_size = animation_mt_conf->animation_mt_info_size();
    if (mt_desc_size <= 0) {
        CWARNING_LOG("animation_mt_info mt_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < mt_desc_size; ++i) {
        if (mt_id == animation_mt_conf->animation_mt_info(i).mt_id()) {
            CDEBUG_LOG("animation_mt_conf search mt_id[%u] success", mt_id);
            return &animation_mt_conf->animation_mt_info(i);
        }
    }
    return NULL;
}

const NewStyleDesc* ProcessData::get_newstyle_desc_conf(
        const MtDesc* mt_desc, uint32_t newstyle_id) {
    CHECK_STAT(mt_desc != NULL, NULL, "empty mt_desc");
    int newstyle_desc_size = mt_desc->newstyle_desc_size();
    for (int i = 0; i < newstyle_desc_size; ++i) {
        if (newstyle_id == mt_desc->newstyle_desc(i).newstyle_id()) {
            CDEBUG_LOG("mt_desc search newstyle_id[%d] sussess", newstyle_id);
            return &mt_desc->newstyle_desc(i);
        }
    }
    return NULL;
}

const GlobalSrcIdConf* ProcessData::get_global_params_src_conf(uint32_t src_id) {
    int global_src_conf_size = global_srcid_params_conf->global_srcid_conf_size();
    if (global_src_conf_size <= 0) {
        CWARNING_LOG("global_srcid_params_conf src_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < global_src_conf_size; ++i) {
        if (src_id == global_srcid_params_conf->global_srcid_conf(i).src_id()) {
            CDEBUG_LOG("global_srcid_params_conf search src_id[%d] success", src_id);
            return &global_srcid_params_conf->global_srcid_conf(i);
        }
    }
    for (int i = 0; i < global_src_conf_size; ++i) {
        if (0 == global_srcid_params_conf->global_srcid_conf(i).src_id()) {
            CDEBUG_LOG("global_srcid_params_conf search src_id[%d] success for default", src_id);
            return &global_srcid_params_conf->global_srcid_conf(i);
        }
    }
    return NULL;
}

const MtProcessInfo* ProcessData::get_mt_info_conf(uint32_t mt_id) {
    int mt_info_conf_size = mt_info_conf->mt_info_size();
    if (mt_info_conf_size <= 0) {
        CWARNING_LOG("mt_info_conf mt_info size is empty");
        return NULL;
    }
    for (int i = 0; i < mt_info_conf_size; ++i) {
        if (mt_id == mt_info_conf->mt_info(i).mt_id()) {
            CDEBUG_LOG("mt_info_conf search mt_id[%d] success", mt_id);
            return &mt_info_conf->mt_info(i);
        }
    }
    for (int i = 0; i < mt_info_conf_size; ++i) {
        if (0 == mt_info_conf->mt_info(i).mt_id()) {
            CDEBUG_LOG("mt_info_conf search mt_id[%d] success for default", mt_id);
            return &mt_info_conf->mt_info(i);
        }
    }
    return NULL;
}

const MtExperInfo* ProcessData::get_mt_exper_info(
        const MtProcessInfo* mt_info) {

    if (!mt_info) {
        CWARNING_LOG("empty mt process info");
        return NULL;
    }

    uint32_t select_exper = 
        mt_info->has_select_exper() ? mt_info->select_exper() : 0;
    int exper_num = mt_info->exper_size();
    for (int idx = 0; idx < exper_num; ++idx) {
        if (mt_info->exper(idx).exper_id() == select_exper) {
            CDEBUG_LOG("mt_exper_info get select_exper[%d] success", select_exper);
            return &(mt_info->exper(idx));
        }
    }
    for (int idx = 0; idx < exper_num; ++idx) {
        if (mt_info->exper(idx).exper_id() == 0) {
            CDEBUG_LOG("mt_exper_info get select_exper[%d] for default", select_exper);
            return &(mt_info->exper(idx));
        }
    }

    return NULL;
}

const MtTranferInfo* ProcessData::get_mt_transfer_info(
        const MtProcessInfo* mt_info, int cmatch) {

    if (!mt_info) {
        CWARNING_LOG("empty mt process info");
        return NULL;
    }

    uint32_t transfer_exper_size = mt_info->transfer_exper_size();
    for (int idx = 0; idx < transfer_exper_size; idx++) {
        if (mt_info->transfer_exper(idx).cmatch() == cmatch) {
            CDEBUG_LOG("mt_transfer_info get transfer_exper[%d] success", cmatch);
            return &(mt_info->transfer_exper(idx));
        }
    }

    return NULL;
}

const SrcInfoDesc* ProcessData::get_src_info_conf(int32_t src_id) {
    int src_conf_size = src_info_conf->src_infos_size();
    if (src_conf_size <= 0) {
        CWARNING_LOG("src_info_conf src_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < src_conf_size; ++i) {
        if (src_id == src_info_conf->src_infos(i).src_id()) {
            CDEBUG_LOG("src_info_conf search src_id[%d] success", src_id);
            return &src_info_conf->src_infos(i);
        }
    }
    return NULL;
}

const SrcConf* ProcessData::get_freq_control_src_conf(uint32_t src_id) {
    int src_conf_size = freq_control_conf->src_conf_size();
    if (src_conf_size <= 0) {
        CWARNING_LOG("freq_control_conf src_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < src_conf_size; ++i) {
        if (src_id == freq_control_conf->src_conf(i).src_id()) {
            CDEBUG_LOG("freq_control_conf search src_id[%d] success", src_id);
            return &freq_control_conf->src_conf(i);
        }
    }
    for (int i = 0; i < src_conf_size; ++i) {
        if (0 == freq_control_conf->src_conf(i).src_id()) {
            CDEBUG_LOG("freq_control_conf not search src_id[%d], use default", src_id);
            return &freq_control_conf->src_conf(i);
        }
    }
    return NULL;
}

const MiningTypeRelCtrRatio* ProcessData::get_mining_type_rel_ctr_ratio(uint32_t src_id, uint32_t mining_type_id) {
    int src_conf_size = mining_type_rel_ctr_ratio_conf->mining_type_rel_ctr_src_conf_size();
    if (src_conf_size <= 0) {
        CWARNING_LOG("mining_type_rel_ctr_ratio_conf src_conf size is empty");
        return NULL;
    }
    for (int i = 0; i < src_conf_size; ++i) {
        if (src_id == mining_type_rel_ctr_ratio_conf->mining_type_rel_ctr_src_conf(i).src_id()) {
            int mining_type_relevance_size =
                    mining_type_rel_ctr_ratio_conf->mining_type_rel_ctr_src_conf(i).mining_type_rel_ctr_ratio_size();
            CDEBUG_LOG("mining_type_rel_ctr_ratio_conf search src_id[%d] success "
                       "mining_type_relevance_size[%u]",
                       src_id, mining_type_relevance_size);
            if (mining_type_relevance_size <= 0) {
                CWARNING_LOG("mining_type_rel_ctr_ratio_conf src_id[%u] mining_type_relevance size is "
                             "empty", src_id);
                return NULL;
            }
            for (int j = 0; j < mining_type_relevance_size; ++j) {
                if (mining_type_id ==
                        mining_type_rel_ctr_ratio_conf->mining_type_rel_ctr_src_conf(i).mining_type_rel_ctr_ratio(j).mining_type_id())
                {
                    CDEBUG_LOG("mining_type_rel_ctr_ratio_conf search src_id[%u] mining_type_id[%u] "
                               "success", src_id, mining_type_id);
                    return
&mining_type_rel_ctr_ratio_conf->mining_type_rel_ctr_src_conf(i).mining_type_rel_ctr_ratio(j);
                }
            }
        }
    }
    return NULL;
}

const OcpcTranstypeInfo* ProcessData::get_ocpc_transtype_info(uint32_t src_id, uint32_t trans_type) {
    int src_conf_size = ocpc_transtype_conf->src_ocpc_transtype_conf_size();
    if (src_conf_size == 0) {
        CWARNING_LOG("src_ocpc_bidratio_conf is empty");
        return NULL;
    }
    for (int i = 0; i < src_conf_size; i++ ) {
        if (src_id == ocpc_transtype_conf->src_ocpc_transtype_conf(i).src_id()) {
            CDEBUG_LOG("get_ocpc_transtype_info search src_id[%u] succeeds", src_id);
            const SrcOcpcTranstypeConf* cur_src_conf = &ocpc_transtype_conf->src_ocpc_transtype_conf(i);
            if (cur_src_conf == NULL)
                continue;
            int transtype_conf_size = cur_src_conf->ocpc_transtype_conf_size();
            int default_idx = -1;
            for (int j = 0; j < transtype_conf_size; j++) {
                if (cur_src_conf->ocpc_transtype_conf(j).trans_type() == trans_type) {
                    CDEBUG_LOG("get_ocpc_transtype_info search trans_type[%u] succeeds", trans_type);
                    return &cur_src_conf->ocpc_transtype_conf(j);
                } else if (cur_src_conf->ocpc_transtype_conf(j).trans_type() == 0) {
                    default_idx = j;
                }
            }
            if (default_idx != -1) {
                CDEBUG_LOG("get_ocpc_transtype_info search trans_type[%u] failed, using default instead", trans_type);
                return &cur_src_conf->ocpc_transtype_conf(default_idx);
            }
        }
    }
    CDEBUG_LOG("get_ocpc_transtype_conf search src_id[%u] trans_type[%u] failed", src_id, trans_type);
    return NULL;
}

const OcpcDeepTranstypeInfo* ProcessData::get_ocpc_deep_transtype_info(uint32_t src_id, uint32_t deep_trans_type) {
    int src_conf_size = ocpc_deep_transtype_conf->src_ocpc_deep_transtype_conf_size();
    if (src_conf_size == 0) {
        CWARNING_LOG("src_ocpc_deep_bid_ratio_conf is empty");
        return NULL;
    }
    for (int i = 0; i < src_conf_size; i++ ) {
        if (src_id == ocpc_deep_transtype_conf->src_ocpc_deep_transtype_conf(i).src_id()) {
            CDEBUG_LOG("get_ocpc_deep_transtype_info search src_id[%u] succeeds", src_id);
            const SrcOcpcDeepTranstypeConf* cur_src_conf = &ocpc_deep_transtype_conf->src_ocpc_deep_transtype_conf(i);
            if (cur_src_conf == NULL)
                continue;
            int deep_transtype_conf_size = cur_src_conf->ocpc_deep_transtype_conf_size();
            int default_idx = -1;
            for (int j = 0; j < deep_transtype_conf_size; j++) {
                if (cur_src_conf->ocpc_deep_transtype_conf(j).deep_trans_type() == deep_trans_type) {
                    CDEBUG_LOG("get_ocpc_deep_transtype_info search deep_trans_type[%u] succeeds", deep_trans_type);
                    return &cur_src_conf->ocpc_deep_transtype_conf(j);
                } else if (cur_src_conf->ocpc_deep_transtype_conf(j).deep_trans_type() == 0) {
                    default_idx = j;
                }
            }
            if (default_idx != -1) {
                CDEBUG_LOG("get_ocpc_deep_transtype_info search deep_trans_type[%u] failed, using default instead", deep_trans_type);
                return &cur_src_conf->ocpc_deep_transtype_conf(default_idx);
            }
        }
    }
    CDEBUG_LOG("get_ocpc_deep_transtype_conf search src_id[%u] deep_trans_type[%u] failed", src_id, deep_trans_type);
    return NULL;
}

const MonitorDesc* ProcessData::get_monitor_desc(const char* name) {
    int monitor_desc_size = monitor_control_conf->monitor_desc_size();
    if (monitor_desc_size <= 0) {
        CWARNING_LOG("monitor_control_conf monitor_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < monitor_desc_size; ++i) {
        if (0 == strcmp(name, monitor_control_conf->monitor_desc(i).name().c_str())) {
            return &monitor_control_conf->monitor_desc(i);
        }
    }
    return NULL;
}

const SrcDesc* ProcessData::get_monitor_src_desc(
        const MonitorDesc* monitor_desc, 
        const char* src_id) {
    int src_desc_size = monitor_desc->src_desc_size();
    if (src_desc_size <= 0) {
        return NULL;
    }
    for (int i = 0; i < src_desc_size; ++i) {
        if (0 == strcmp(src_id, monitor_desc->src_desc(i).src_id().c_str())) {
            return &monitor_desc->src_desc(i);
        }
    }
    return NULL;
}

const RefreshStateParamDesc* ProcessData::get_refresh_state_param_desc(const std::string& refresh_state) {
    int refersh_state_param_desc_size = refresh_state_param_conf->refresh_state_param_size();
    if (refersh_state_param_desc_size <= 0) {
        CWARNING_LOG("refresh_state_param_conf refresh_state_param size is empty");
        return NULL;
    }
    for (int i = 0; i < refersh_state_param_desc_size; ++i) {
        if (refresh_state == refresh_state_param_conf->refresh_state_param(i).refresh_state()) {
            return &refresh_state_param_conf->refresh_state_param(i);
        }
    }
    return NULL;
}

const SrcGeedDesc* ProcessData::get_src_geed_desc(int src_id) {
    int src_geed_size = src_geed_control->src_geed_desc_size();
    if (src_geed_size <= 0) {
        CWARNING_LOG("src_geed_control desc size is empty");
        return NULL;
    }
    for (int i = 0; i < src_geed_size; ++i) {
        if (src_id == src_geed_control->src_geed_desc(i).src_id()) {
            CDEBUG_LOG("find src_id=[%d] geed contrl desc", src_id);
            return &src_geed_control->src_geed_desc(i);
        }
    }
    //濡傛灉娌℃湁鐨勮瘽锛屼娇鐢╯rc_id绛変簬0鐨勯厤缃?锛岄粯璁ょ??涓�涓猻rc_id绛変簬0
    if (src_geed_control->src_geed_desc(0).src_id() == 0) {
        CDEBUG_LOG("cannot find src_id=[%d], use default src_id=0 geed control desc", src_id);
        return &src_geed_control->src_geed_desc(0);
    }
    return NULL;
}


const MtInfoDesc* ProcessData::get_src_mt_info_desc(int src_id, uint32_t mt_id) {
    int src_mt_info_desc_size = src_mt_info_conf->src_mt_info_size();
    if (src_mt_info_desc_size <= 0) {
        CDEBUG_LOG("src_mt_info_conf src_mt_info size is empty");
        return NULL;
    }
    for (int i = 0; i < src_mt_info_desc_size; ++i) {
        if (src_id == src_mt_info_conf->src_mt_info(i).src_id()) {
            int mt_info_desc_size = src_mt_info_conf->src_mt_info(i).mt_info_size();
            CDEBUG_LOG("src_mt_info_conf search src_id[%u] success mt_info_size[%u]", src_id,
                    mt_info_desc_size);
            if (mt_info_desc_size <= 0) {
                CWARNING_LOG("src_mt_info_conf src_id[%u] mt_info size is empty", src_id);
                return NULL;
            }
            for (int j = 0; j < mt_info_desc_size; ++j) {
                if (mt_id == src_mt_info_conf->src_mt_info(i).mt_info(j).mt_id()) {
                    CDEBUG_LOG("src_mt_info_conf search src_id[%u] mt_id[%u] success", 
                            src_id, mt_id);
                    return &src_mt_info_conf->src_mt_info(i).mt_info(j);
                }
            }
        }
    }
    return NULL;
}

const SrcParamsDesc* ProcessData::get_src_params_desc(int src_id) {
    int src_params_desc_size = src_params_conf->src_params_size();
    if (src_params_desc_size <= 0) {
        CWARNING_LOG("src_params_conf src_params_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < src_params_desc_size; ++i) {
        if (src_id == src_params_conf->src_params(i).src_id()) {
            return &src_params_conf->src_params(i);
        }
    }
    return NULL;
}

const SrcParamsOcpcDesc* ProcessData::get_src_params_ocpc_desc(int src_id) {
    int src_params_ocpc_desc_size = src_params_ocpc_conf->src_params_ocpc_size();
    if (src_params_ocpc_desc_size <= 0) {
        CWARNING_LOG("src_params_ocpc_conf src_params_ocpc_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < src_params_ocpc_desc_size; ++i) {
        if (src_id == src_params_ocpc_conf->src_params_ocpc(i).src_id()) {
            return &src_params_ocpc_conf->src_params_ocpc(i);
        }
    }
    return NULL;
}

const SrcParamsOcpcDesc* ProcessData::get_src_params_ocpc_desc_with_flow_level(int src_id, 
        uint32_t flow_level) {
    int src_params_ocpc_desc_size = src_params_ocpc_conf->src_params_ocpc_size();
    if (src_params_ocpc_desc_size <= 0) {
        CWARNING_LOG("src_params_ocpc_conf src_params_ocpc_desc size is empty");
        return NULL;
    }
    for (int i = 0; i < src_params_ocpc_desc_size; ++i) {
        if (is_src_in_config(src_params_ocpc_conf->src_params_ocpc(i).srcid_list(), src_id) && 
                is_src_in_config(src_params_ocpc_conf->src_params_ocpc(i).flow_level_list(), flow_level)) {
            CDEBUG_LOG("src_id[%d] & flow_level[%u] found in src_params_ocpc[%d]", src_id,
                flow_level, i);
            return &src_params_ocpc_conf->src_params_ocpc(i);
        }
    }
    return NULL;
}

const NewstyleDesc* ProcessData::get_src_mt_newstyle_info_desc(int src_id, uint32_t mt_id, uint32_t newstyle_id) {
    int src_mt_info_desc_size = src_mt_info_conf->src_mt_info_size();
    if (src_mt_info_desc_size <= 0) {
        return NULL;
    }
    for (int i = 0; i < src_mt_info_desc_size; ++i) {
        if (src_id == src_mt_info_conf->src_mt_info(i).src_id()) {
            int mt_info_desc_size = src_mt_info_conf->src_mt_info(i).mt_info_size();
            CDEBUG_LOG("src_mt_info_conf search src_id[%u] success mt_info_size[%u]", src_id,
                    mt_info_desc_size);
            if (mt_info_desc_size <= 0) {
                return NULL;
            }
            for (int j = 0; j < mt_info_desc_size; ++j) {
                if (mt_id == src_mt_info_conf->src_mt_info(i).mt_info(j).mt_id()) {
                    CDEBUG_LOG("src_mt_info_conf search src_id[%u] mt_id[%u] success", 
                            src_id, mt_id);
                    int newstyle_info_size = src_mt_info_conf->src_mt_info(i).mt_info(j).newstyle_info_size();
                    CDEBUG_LOG("src_mt_info_conf search src_id[%u] success newstyle_info_size[%u]", src_id,
                            newstyle_info_size);
                    if (newstyle_info_size <= 0) {
                        return NULL;
                    }
                    for (int k = 0; k < newstyle_info_size; ++k) {
                        if (newstyle_id == src_mt_info_conf->src_mt_info(i).mt_info(j).newstyle_info(k).newstyle_mt_id()) {
                            CDEBUG_LOG("src_mt_info_conf search src_id[%u] mt_id[%u] newstyle_id[%u] success", 
                                    src_id, mt_id, newstyle_id);

                            return &src_mt_info_conf->src_mt_info(i).mt_info(j).newstyle_info(k); 
                        }
                    }
                }
            }
        }
    }
    return NULL;
}

const NewSeparateModelConf* ProcessData::get_predictor_model_conf(const char* phase_name, const char* model_name) {
    if (phase_name == NULL || model_name == NULL) {
        CFATAL_LOG("phase_name or model_name is NULL");
        return NULL;
    }

    size_t phase_size = PD()->new_predictor_conf->new_predict_phases_size();
    for (size_t p_idx = 0; p_idx < phase_size; ++p_idx) {
        const NewPredictPhase* phase = &(PD()->new_predictor_conf->new_predict_phases(p_idx));
        if (phase->phase_name() == phase_name) {
            const NewSeparateModelConf* model = phase->get_models_by_key(model_name);
            CDEBUG_LOG("get phase_name[%s] model_name[%s] conf", phase_name, model_name);
            return model;
        }
    }
    return NULL;
};

const MtInfoDesc* ProcessData::get_src_ori_mt_info_desc(int src_id, uint32_t ori_mt_id, 
uint32_t mt_id) {
    int src_mt_info_desc_size = src_mt_info_conf->src_mt_info_size();
    if (src_mt_info_desc_size <= 0) {
        CWARNING_LOG("src_mt_info_conf src_mt_info size is empty in fn_ori_mt");
        return NULL;
    }
    for (int i = 0; i < src_mt_info_desc_size; ++i) {
        if (src_id == src_mt_info_conf->src_mt_info(i).src_id()) {
            int ori_mt_info_desc_size = src_mt_info_conf->src_mt_info(i).ori_mt_info_size();
            CDEBUG_LOG("search src_id[%u] success mt_info_size[%u] in fn_ori_mt",
                src_id, ori_mt_info_desc_size);
            if (ori_mt_info_desc_size <= 0) {
                CDEBUG_LOG("src_ori_mt_info_conf src_id[%u] mt_info size is empty", src_id);
                return NULL;
            }
            for (int j = 0; j < ori_mt_info_desc_size; ++j) {
                if (ori_mt_id == src_mt_info_conf->src_mt_info(i).ori_mt_info(j).ori_mt_id() 
                    && mt_id == src_mt_info_conf->src_mt_info(i).ori_mt_info(j).mt_id()) {
                    CDEBUG_LOG("search src_id[%u] ori_mt_id[%u] success return fn_ori_mt",
                        src_id, ori_mt_id);
                    return &src_mt_info_conf->src_mt_info(i).ori_mt_info(j);
                }
            }
        }
    }
    return NULL;
}

const UseridCategoryDesc* ProcessData::get_userid_category_desc(uint32_t userid_category) {
    int userid_category_size = userid_category_conf->userid_category_size();
    if (userid_category_size <= 0) {
        CWARNING_LOG("userid_category_conf userid_category size is empty");
        return NULL;
    }
    for (int i = 0; i < userid_category_size; ++i) {
        if (userid_category == userid_category_conf->userid_category(i).category()) {
            return &userid_category_conf->userid_category(i);
        }
    }
    return NULL;
}

int ProcessData::get_monitor_src(
        const char* name,
        std::vector<bsl::string>& src_vector) {
    const MonitorDesc* monitor_desc = get_monitor_desc(name);
    CHECK_STAT((monitor_desc != NULL), -1, "module[%s] monitor desc is null", name);
    char src_list[FEEDAS_MAX_LINE_SIZE] = {0};
    snprintf(src_list, sizeof(src_list), "%s", monitor_desc->src_list().c_str());
    if (0 != strcmp("", src_list)) {
        boost::split(src_vector, src_list, boost::is_any_of(","));
    } else {
        CDEBUG_LOG("module[%s] monitor desc src_list[%s] is empty", name, src_list); 
    } 
    return 0;
}
int ProcessData::get_monitor_dimension(const char* name) {
    const MonitorDesc* monitor_desc = get_monitor_desc(name);
    CHECK_STAT((monitor_desc != NULL), -1, "module[%s] monitor desc is null", name);
    return monitor_desc->dimension();
}

const FeedSrcConf* ProcessData::get_feed_src_conf(uint32_t src_id) {
    int feed_src_conf_size = feed_src_info_conf->feed_src_conf_size();
    if (feed_src_conf_size <= 0) {
        CDEBUG_LOG("feed src conf is empty");
        return NULL;
    }

    for (int i = 0; i < feed_src_conf_size; i++) {
        if (src_id == feed_src_info_conf->feed_src_conf(i).src_id()) {
            CDEBUG_LOG("return feed src conf for src_id[%u]", src_id);
            return &feed_src_info_conf->feed_src_conf(i);
        }
    }

    CDEBUG_LOG("src id[%u] not in feed src conf", src_id);
    return NULL;
}

const CmatchInfoDesc* ProcessData::get_pic_3to1_cmatch_info_desc(uint32_t cmatch_id) {
    int pic_3to1_cmatch_info_desc_size = pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info_size();
    if (pic_3to1_cmatch_info_desc_size <= 0) {
        CDEBUG_LOG("pic_3to1_cmatch_info_conf pic_3to1_cmatch_info size is empty");
        return NULL;
    }  

    for (int i = 0; i < pic_3to1_cmatch_info_desc_size; ++i) {
        std::string pic_3to1_cmatch_id = pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(i).pic_3to1_cmatch_id();
        if (pic_3to1_cmatch_id.empty()) {
            CDEBUG_LOG("pic 3to1 cmatch id is empty");
            return NULL;
        }

        int cmatch_info_desc_size = pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(i).cmatch_info_size();
        if (cmatch_info_desc_size <= 0) {
            CDEBUG_LOG("cmatch_info_desc size is empty");
            return NULL;
        }
        for (int j = 0; j < cmatch_info_desc_size; ++j) {
            if (cmatch_id == pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(i).cmatch_info(j).cmatch_id()) {
                CDEBUG_LOG("pic_3to1_cmatch_info_conf search cmatch_id[%u] sucess", cmatch_id);
                return &pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(i).cmatch_info(j);
            }
        }
    }
    return NULL;
}

const StrategyInfoDesc* ProcessData::get_pic_3to1_strategy_info_desc (
        uint32_t cmatch_id, const char* target_strategy_name) {
    const CmatchInfoDesc* cmatch_info_desc = get_pic_3to1_cmatch_info_desc(cmatch_id);
    if (cmatch_info_desc == NULL) {
        CDEBUG_LOG("cmatch_info_desc is empty");
        return NULL;
    } 
    int strategy_info_size = cmatch_info_desc->strategy_info_size();
    if (strategy_info_size <= 0) {
        CDEBUG_LOG("strategy info size is empty");
        return NULL;
    } 

    for (int i = 0; i < strategy_info_size; ++i) {
        std::string strategy_name = cmatch_info_desc->strategy_info(i).strategy_name();
        if (strategy_name.empty()) {
            CDEBUG_LOG("strategy name is empty");
            return NULL;
        }

        if (strategy_name.compare(target_strategy_name) == 0) {
            CDEBUG_LOG("pic_3to1_cmatch_info_conf search cmatch_id[%u] and strategy name[%s] sucess",
                    cmatch_id, target_strategy_name);
            return &cmatch_info_desc->strategy_info(i);
        }
    }

    return NULL; 
}

const MtSizeInfoDesc* ProcessData::get_mtid_size_info(uint32_t mt_id) {
    int mtid_size_info_len = mt_size_info_conf->mt_size_info_size();
    if (mtid_size_info_len <= 0) {
        CWARNING_LOG("mtid_info_size mt_size_info size is [%d], error!", mtid_size_info_len);
        return NULL;
    }
    for (int i = 0; i < mtid_size_info_len; ++i) {
        if (mt_id == mt_size_info_conf->mt_size_info(i).mt_id()) {
            CDEBUG_LOG("mt_id conf search mt_id[%u] success", mt_id);
            return &(mt_size_info_conf->mt_size_info(i));
        }
    }
    return NULL;
}

const IntentServiceReq* ProcessData::get_intentservice_req_conf(uint32_t intent_id) {
    uint32_t req_conf_size = intentservice_req_conf->intentservice_req_size();
    if (req_conf_size < 1) {
        CWARNING_LOG("intentservice_req_conf is empty");
        return NULL;
    }
    for (uint32_t idx = 0; idx < req_conf_size; ++idx) {
        if (intent_id == intentservice_req_conf->intentservice_req(idx).intent_id()) {
            CDEBUG_LOG("intentservice_req_conf search intent_id[%u] success", intent_id);
            return &intentservice_req_conf->intentservice_req(idx);
        }
    }
    for (uint32_t idx = 0; idx < req_conf_size; ++idx) {
        if (0 == intentservice_req_conf->intentservice_req(idx).intent_id()) {
            CDEBUG_LOG("intentservice_req_conf search default intent_id[0] success");
            return &intentservice_req_conf->intentservice_req(idx);
        }
    }
    return NULL;
}

const LogControlConf* ProcessData::get_whole_log_conf(uint32_t cmatch) {
    uint32_t log_conf_size = whole_log_conf->log_conf_size();
    if (log_conf_size == 0) {
        CWARNING_LOG("whole_log_conf is empty");
        return nullptr;
    }
    for (int i = 0; i < log_conf_size; ++i) {
        if (cmatch == whole_log_conf->log_conf(i).cmatch()) {
            CDEBUG_LOG("whole_log_conf search cmatch[%u] success", cmatch);
            return &whole_log_conf->log_conf(i);
        }
    }
    for (int i = 0; i < log_conf_size; ++i) {
        if (0 == whole_log_conf->log_conf(i).cmatch()) {
            CDEBUG_LOG("whole_log_conf search cmatch[%u] for default", cmatch);
            return &whole_log_conf->log_conf(i);
        }
    }
    return nullptr;
}

const RealtimeRedisMeta* ProcessData::get_realtime_redis_conf(const std::string& redis_name) {
    uint32_t log_conf_size = realtime_redis_conf->realtime_redis_conf_size();
    for (int i = 0; i < log_conf_size; ++i) {
        if (redis_name == realtime_redis_conf->realtime_redis_conf(i).redis_name()) {
            CDEBUG_LOG("realtime_redis_conf search redis_name[%s] success", redis_name.c_str());
            return &realtime_redis_conf->realtime_redis_conf(i);
        }
    }
    return nullptr;
}

bool ProcessData::hit_program_mt_whtlist(int valid_srcid, uint32_t mt_id) {
    const PCSrcidInfoDesc* pc_srcid_info = get_ord_program_srcid_info_desc(valid_srcid);
    if (pc_srcid_info == NULL) {
        CDEBUG_LOG("pc_srcid_info is null");
        return false;
    }  

    std::string valid_mt_id = pc_srcid_info->program_mt_whtlist();
    if (valid_mt_id.empty()) {
        CDEBUG_LOG("programmatic creative mt_id is empty");
        return false;
    }
    try {
        std::vector<std::string> mt_vector;
        boost::split(mt_vector, valid_mt_id, boost::is_any_of(","));
        for (size_t k = 0; k < mt_vector.size(); ++k) {
            if (mt_id == boost::lexical_cast<uint32_t>(mt_vector[k].c_str())) {
                CDEBUG_LOG("ord_program search mt_id[%u] with srcid[%d] sucess", mt_id, valid_srcid);
                return true;
            }
        }
    } catch(...) {
        CWARNING_LOG("fail to trans string to uint32_t");
        return false;
    }
    return false; 
}

bool ProcessData::hit_valid_mtid(int valid_srcid, uint32_t mt_id) {
    const PCSrcidInfoDesc* pc_srcid_info = get_ord_program_srcid_info_desc(valid_srcid);
    if (pc_srcid_info == NULL) {
        CDEBUG_LOG("pc_srcid_info is null");
        return false;
    }  

    std::string valid_mt_id = pc_srcid_info->valid_mt_list();
    if (valid_mt_id.empty()) {
        CDEBUG_LOG("programmatic creative mt_id is empty");
        return false;
    }
    CDEBUG_LOG("vlid_mt_id is %s", valid_mt_id.c_str());
    std::vector<std::string> mt_vector;
    boost::split(mt_vector, valid_mt_id, boost::is_any_of(","));
    for (size_t k = 0; k < mt_vector.size(); ++k) {
        uint32_t cur_mt_id = 0;
        try {
            cur_mt_id = boost::lexical_cast<uint32_t>(mt_vector[k].c_str());
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }
        CDEBUG_LOG("cur_mt_id[%u] and target_mt_id[%u]", cur_mt_id, mt_id);
        if (mt_id == cur_mt_id) {
            CDEBUG_LOG("ord_program search mt_id[%u] with srcid[%d] sucess", mt_id, valid_srcid);
            return true;
        }
    }
    return false; 
}

float ProcessData::get_prog_material_element_score(int valid_srcid, uint32_t etype) {
    const PCSrcidInfoDesc* pc_srcid_info = get_ord_program_srcid_info_desc(valid_srcid);
    if (pc_srcid_info == NULL) {
        CDEBUG_LOG("pc_srcid_info is null");
        return 0;
    }
    
    uint32_t etype_size = pc_srcid_info->material_weight_desc_size();
    for (uint32_t i = 0; i < etype_size; i++) {
        uint32_t cur_etype = pc_srcid_info->material_weight_desc(i).etype();
        if (etype == pc_srcid_info->material_weight_desc(i).etype()) {
            CDEBUG_LOG("cur_etype[%u] and target_etype[%u] and score[%f]", cur_etype, etype, 
                    pc_srcid_info->material_weight_desc(i).score());
            return pc_srcid_info->material_weight_desc(i).score();
        }
    }

    return 0.01;
}

const PhaseParamsDesc* ProcessData::get_phase_params_desc_by_src(
        const char* _phase_name, int src_id) {
    CHECK_STAT(_phase_name != NULL, NULL, "phase_name is NULL");
    const ProgSrcInfo* ProgSrcInfo = get_prog_src_info(src_id);
    CHECK_STAT(ProgSrcInfo != NULL, NULL, "ProgSrcInfo is NULL");
    int phase_size = ProgSrcInfo->phase_size();
    CHECK_STAT(phase_size > 0, NULL, "phase_size invalid");
    for (int i = 0; i < phase_size; ++i) {
        std::string phase_name = ProgSrcInfo->phase(i).phase_name();
        if (phase_name.compare(_phase_name) == 0) {
            CDEBUG_LOG("success get phase with name [%s] by src[%d]", 
                    phase_name.c_str(), src_id);
            return &ProgSrcInfo->phase(i).phase_params();
        }
    }

    CDEBUG_LOG("get phase[%s] failed by src[%d]", _phase_name, src_id);
    return NULL;
}

// get program idea params by srcid
const ProgSrcInfo* ProcessData::get_prog_src_info(int src_id) {
    if (!program_conf->has_program_params()) {
        CDEBUG_LOG("program_conf invalid!");
        return NULL;
    }
    const ProgramDesc& program_params = program_conf->program_params();
    uint32_t prog_src_info_size = program_params.prog_src_info_size();
    for (uint32_t i = 0; i < prog_src_info_size; ++i) {
        if (!program_params.prog_src_info(i).has_src_id()) {
            CDEBUG_LOG("[%u]th prog_src_info invalid!", i);
            continue;
        }
        try {
             uint32_t config_src_id = program_params.prog_src_info(i).src_id();
             if (config_src_id == src_id) {
                CDEBUG_LOG("get prog_src_info success with srcid[%d]", src_id);
                return &(program_params.prog_src_info(i));
             }
        
        } catch(...) {
            CDEBUG_LOG("get prog_src_info catch error with src_id[%d]!", src_id);
            return NULL;
        }
    }

    CDEBUG_LOG("get prog_src_info failed with srcid[%d]", src_id);
    return NULL;
}

const PhaseParamsDesc* ProcessData::get_phase_params_desc(
        const char* _phase_name) {
    CHECK_STAT(_phase_name != NULL, NULL, "phase_name is NULL");
    if (!program_conf->has_program_params()) {
        CDEBUG_LOG("program_params is NULL");
        return NULL;
    }
    const ProgramDesc* program_params = &program_conf->program_params();
    CHECK_STAT(program_params != NULL, NULL, "program_prams is NULL");

    int phase_size = program_params->phase_size();
    if (phase_size <= 0) {
        CDEBUG_LOG("the size of phase for program conf less than 0");
        return NULL;

    }
    for (int i = 0; i < phase_size; ++i) {
        std::string phase_name = program_params->phase(i).phase_name();
        if (phase_name.compare(_phase_name) == 0) {
            CDEBUG_LOG("success get phase with name [%s]", phase_name.c_str());
            return &program_params->phase(i).phase_params();
        }
    }
    CDEBUG_LOG("does not get phase [%s]", _phase_name);
    return NULL;
}

const OrdAdvStrategyInfoDesc* ProcessData::get_ord_program_strategy_info_desc(
        int src_id, std::string strategy_name) {
    const PCSrcidInfoDesc* pc_srcid_info = get_ord_program_srcid_info_desc(src_id);
    if (pc_srcid_info == NULL) {
        CDEBUG_LOG("srcid[%d] pc_srcid_info is null", src_id);
        return NULL;
    }
    int strategy_info_size = pc_srcid_info->strategy_info_size();
    if (strategy_info_size <= 0) {
        CDEBUG_LOG("srcid[%d] strategy_info_size is 0", src_id);
        return NULL;
    }
    for (int i = 0; i < strategy_info_size; ++i) {
        if (strategy_name.compare(pc_srcid_info->strategy_info(i).strategy_name()) == 0) {
            CDEBUG_LOG("srcid[%d] get strategy_name_info with strategy name[%s]", src_id, strategy_name.c_str());
            return &(pc_srcid_info->strategy_info(i));
        }
    }
    CDEBUG_LOG("srcid[%d] not match any strategy_info", src_id);
    return NULL;
}

const PCSrcidInfoDesc* ProcessData::get_ord_program_srcid_info_desc(int src_id){
    if (!ord_adv_program_conf->has_ord_adv_program_info()) {
        CDEBUG_LOG("ord_adv_program_info invalid!");
        return NULL;
    }
    std::string valid_srcid_list =
        ord_adv_program_conf->ord_adv_program_info().valid_srcid_list();
    if (valid_srcid_list.empty()) {
        CDEBUG_LOG("valid srcid list is empty");
        return NULL;
    }

    int srcid_info_desc_size =
        ord_adv_program_conf->ord_adv_program_info().srcid_info_size();
    if (srcid_info_desc_size <= 0) {
        CDEBUG_LOG("srcid_info_desc_size is empty");
        return NULL;
    }
    for (int j = 0; j < srcid_info_desc_size; ++j) {
        int srcid_size = ord_adv_program_conf->ord_adv_program_info().srcid_info(j).srcid_size();
        if (srcid_size <= 0) {
            CDEBUG_LOG("srcid_size less than 0");
            return NULL;
        }
        try{
            for (int srcid_idx = 0; srcid_idx < srcid_size; ++srcid_idx) {
                if (src_id ==
                        boost::lexical_cast<uint32_t>(ord_adv_program_conf->ord_adv_program_info().srcid_info(j).srcid(srcid_idx))) {
                    CDEBUG_LOG("get_ord_program_conf_desc search src_id[%d] sucess", src_id);
                    return 
                        &ord_adv_program_conf->ord_adv_program_info().srcid_info(j);
                }
            } 
        }catch(...) {
            CDEBUG_LOG("srcid[%d] get_ord_program_conf_desc fail", src_id);
            return NULL;
        }
    }
    CDEBUG_LOG("fail to search conf file with srcid[%d]", src_id);
    return NULL;
}

const PCCmatchInfoDesc* ProcessData::get_programmatic_creative_cmatch_mt_info_desc(uint32_t cmatch_id,
uint32_t mt_id) {
    int programmatic_creative_cmatch_mt_info_desc_size =
programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info_size();
    if (programmatic_creative_cmatch_mt_info_desc_size <= 0) {
        CDEBUG_LOG("programmatic_creative_cmatch_mt_info_conf programmatic_creative_cmatch_mt_info size is empty");
        return NULL;
    }  

    for (int i = 0; i < programmatic_creative_cmatch_mt_info_desc_size; ++i) {
        std::string valid_cmatch_id =
programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info(i).valid_cmatch_list();
        if (valid_cmatch_id.empty()) {
            CDEBUG_LOG("programmatic creative cmatch id is empty");
            return NULL;
        }

        int cmatch_info_desc_size =
programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info(i).cmatch_info_size();
        if (cmatch_info_desc_size <= 0) {
            CDEBUG_LOG("cmatch_info_desc size is empty");
            return NULL;
        }
        for (int j = 0; j < cmatch_info_desc_size; ++j) {
            if (cmatch_id ==
programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info(i).cmatch_info(j).cmatch_id()) {
                std::string valid_mt_id =
programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info(i).cmatch_info(j).valid_mt_list();
                CDEBUG_LOG("cmatch[%u] match", cmatch_id);
                if (valid_mt_id.empty()) {
                    CDEBUG_LOG("programmatic creative mt_id is empty");
                    return NULL;
                }
                std::vector<std::string> mt_vector;
                boost::split(mt_vector, valid_mt_id, boost::is_any_of(","));
                for (size_t k = 0; k < mt_vector.size(); ++k) {
                    try {
                        if (mt_id == boost::lexical_cast<uint32_t>(mt_vector[k].c_str())) {
                            CDEBUG_LOG("programmatic_creative_cmatch_mt_info_conf search cmatch_id[%u] mt[%u] sucess", 
                                    cmatch_id, mt_id);
                            return 
                                &programmatic_creative_cmatch_mt_info_conf->programmatic_creative_cmatch_mt_info(i).cmatch_info(j);
                        }
                    } catch (const boost::bad_lexical_cast &e) {
                        CFATAL_LOG("exception:%s", e.what());
                        continue;
                    }
                }
            }
        }
    }
    CDEBUG_LOG("cmatch[%u] and mt_id[%u] not match", cmatch_id, mt_id);
    return NULL;
}

const PCStrategyInfoDesc* ProcessData::get_programmatic_creative_strategy_info_desc (
        uint32_t cmatch_id,
        uint32_t mt_id, 
        const char* target_strategy_name) {
    const PCCmatchInfoDesc* cmatch_info_desc =
get_programmatic_creative_cmatch_mt_info_desc(cmatch_id, mt_id);
    if (cmatch_info_desc == NULL) {
        CDEBUG_LOG("cmatch_info_desc is empty");
        return NULL;
    }

    int strategy_info_size = cmatch_info_desc->strategy_info_size();
    if (strategy_info_size <= 0) {
        CDEBUG_LOG("strategy info size is empty");
        return NULL;
    } 

    for (int i = 0; i < strategy_info_size; ++i) {
        std::string strategy_name = cmatch_info_desc->strategy_info(i).strategy_name();
        if (strategy_name.empty()) {
            CDEBUG_LOG("strategy name is empty");
            return NULL;
        }

        if (strategy_name.compare(target_strategy_name) == 0) {
            CDEBUG_LOG("programmatic_creative_cmatch_info_conf search cmatch_id[%u] and strategy name[%s] sucess",
                    cmatch_id, target_strategy_name);
            return &cmatch_info_desc->strategy_info(i);
        }
    }

    return NULL; 
}

const FeaSchemasDesc* ProcessData::get_proq_fea_schemas_desc(const char* target_fea_type) {
    int proq_fea_size = proq_fea_conf->proq_fea_size();
    if (proq_fea_size <= 0) {
        CDEBUG_LOG("proq_fea_conf is empty!");
        return NULL;
    }

    for (int i = 0; i < proq_fea_size; ++i) {
        std::string fea_type = proq_fea_conf->proq_fea(i).fea_type();
        if (fea_type.empty()) {
            CDEBUG_LOG("fea_type is empty!");
            return NULL;
        }

        if (fea_type.compare(target_fea_type) != 0) {
            continue;
        }
        
        CDEBUG_LOG("get fea_schemas_desc");
        return &proq_fea_conf->proq_fea(i).fea_schemas();
    }

    CDEBUG_LOG("not find target_Fea_type");

    return NULL;
}

const MtStrategyDesc* ProcessData::get_mt_strategy_desc(const char* name) {
    int mt_strategy_size = mt_strategy_conf->mt_strategy_size();

    if (mt_strategy_size <= 0) {
        CWARNING_LOG("mt_strategy_conf mt_strategy size is empty");
        return NULL;
    }

    for (int i = 0; i < mt_strategy_size; ++i) {
        if (0 == strcmp(name, mt_strategy_conf->mt_strategy(i).name().c_str())) {
            CDEBUG_LOG("mt strategy conf search mt_id[%s] success", name);
            return &mt_strategy_conf->mt_strategy(i);
        }
    }
    return NULL;
}

const NewstyleMtInfoDesc* ProcessData::get_newstyle_mt_info_desc(const uint32_t mt_id) {
    int newstyle_mt_info_size = newstyle_mt_info_conf->newstyle_mt_info_size();

    if (newstyle_mt_info_size <= 0) {
        CWARNING_LOG("newstyle_mt_info_conf newstyle_mt_info size is empty");
        return NULL;
    }

    for (int i = 0; i < newstyle_mt_info_size; ++i) {
        if (mt_id == newstyle_mt_info_conf->newstyle_mt_info(i).mt_id()) {
            CDEBUG_LOG("newstyle_mt_info conf search mt_id[%u] success", mt_id);
            return &newstyle_mt_info_conf->newstyle_mt_info(i);
        }
    }
    return NULL;
}

const SrcAppTimeoutDesc* ProcessData::get_src_app_timeout(
        const char* module, int src_id, const char* app_sid) {

    int info_size = connection_timeout_conf->connection_timeout_info_size();
    if (info_size <= 0) {
        CWARNING_LOG("connection_timeout_conf module size is empty");
        return NULL;
    }
    char srcid_appsid[FEEDAS_MAX_LINE_SIZE] = {0};
    for (int i = 0; i < info_size; ++i) {
        if (0 == strcmp(module, connection_timeout_conf->connection_timeout_info(i).module().c_str())) {
            int src_app_size = connection_timeout_conf->connection_timeout_info(i).src_app_timeout_size();
            CDEBUG_LOG("connection_timeout_conf search module[%s] success module_size[%d]", module,
                     info_size);
            if (src_app_size <= 0) {
                CWARNING_LOG("connection_timout_conf module[%s] params size is empty", module);
                return NULL;
            }
            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_app_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_app_list(),
                        src_id, app_sid)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] app_sid[%s] true", src_id, app_sid);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
        }
    }
    return NULL;
}

const SrcAppTimeoutDesc* ProcessData::get_src_app_timeout(
        const char* module, int src_id, const char* app_sid, const char* tu) {

    int info_size = connection_timeout_conf->connection_timeout_info_size();
    if (info_size <= 0) {
        CWARNING_LOG("connection_timeout_conf module size is empty");
        return NULL;
    }
    //char srcid_appsid[FEEDAS_MAX_LINE_SIZE] = {0};
    for (int i = 0; i < info_size; ++i) {
        if (0 == strcmp(module, connection_timeout_conf->connection_timeout_info(i).module().c_str())) {
            int src_app_size = connection_timeout_conf->connection_timeout_info(i).src_app_timeout_size();
            CDEBUG_LOG("connection_timeout_conf search module[%s] success module_size[%d]", module,
                     info_size);
            if (src_app_size <= 0) {
                CWARNING_LOG("connection_timout_conf module[%s] params size is empty", module);
                return NULL;
            }
            // 浼樺厛绾э細tu_list > src_app_list > src_list
            for (int j = 0; j < src_app_size; ++j) {
                if (is_string_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).tu_list(), tu)) {
                    CDEBUG_LOG("config_src_id, tu[%s] in tu_list", tu);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_app_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_app_list(),
                        src_id, app_sid)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] app_sid[%s] in src_app_list", src_id, app_sid);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_list(), src_id)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] in src_list", src_id);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
        }
    }
    return NULL;
}

const SrcAppTimeoutDesc* ProcessData::get_src_app_timeout(
        const char* module, int src_id, const char* app_sid, const char* tu, const char* cur_isp) {

    int info_size = connection_timeout_conf->connection_timeout_info_size();
    if (info_size <= 0) {
        CWARNING_LOG("connection_timeout_conf module size is empty");
        return NULL;
    }
    //char srcid_appsid[FEEDAS_MAX_LINE_SIZE] = {0};
    for (int i = 0; i < info_size; ++i) {
        if (0 == strcmp(module, connection_timeout_conf->connection_timeout_info(i).module().c_str())) {
            int src_app_size = connection_timeout_conf->connection_timeout_info(i).src_app_timeout_size();
            CDEBUG_LOG("connection_timeout_conf search module[%s] success module_size[%d]", module,
                     info_size);
            if (src_app_size <= 0) {
                CWARNING_LOG("connection_timout_conf module[%s] params size is empty", module);
                return NULL;
            }
            // 浼樺厛绾э細tu_list > src_appt > src_isp > src_list
            for (int j = 0; j < src_app_size; ++j) {
                if (is_string_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).tu_list(), tu)) {
                    CDEBUG_LOG("config_src_id, tu[%s] in tu_list", tu);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_app_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_app_list(),
                        src_id, app_sid)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] app_sid[%s] in src_app_list", src_id, app_sid);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
            
            // timeout priority: [isp+src_id] > [src_id only]
            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_in_config(
                            connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_list(), src_id)
                            && (strcmp(connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).isp().c_str(), cur_isp) == 0)) {

                    CDEBUG_LOG("config_src_id, src_id[%d] in src_list and isp[%s] equal", src_id, cur_isp);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }

            for (int j = 0; j < src_app_size; ++j) {
                if (is_src_in_config(
                        connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j).src_list(), src_id)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] in src_list", src_id);
                    return &connection_timeout_conf->connection_timeout_info(i).src_app_timeout(j);
                }
            }
        }
    }
    return NULL;
}

const SrcConditionTimeoutDesc* ProcessData::get_src_condition_timeout(
        const char* module, int src_id, const char* condition) {

    int info_size = connection_timeout_conf->connection_timeout_info_size();
    if (info_size <= 0) {
        CWARNING_LOG("connection_timeout_conf module size is empty");
        return NULL;
    }
    for (int i = 0; i < info_size; ++i) {
        if (0 == strcmp(module, connection_timeout_conf->connection_timeout_info(i).module().c_str())) {
            int src_condition_size = connection_timeout_conf->connection_timeout_info(i).src_condition_timeout_size();
            CDEBUG_LOG("connection_timeout_conf search module[%s] success module_size[%d]", module,
                     info_size);
            if (src_condition_size <= 0) {
                CWARNING_LOG("connection_timout_conf module[%s] params size is empty", module);
                return NULL;
            }
            for (int j = 0; j < src_condition_size; ++j) {
                if (is_src_in_config(
                            connection_timeout_conf->connection_timeout_info(i).src_condition_timeout(j).src_list(), src_id)
                        && connection_timeout_conf->connection_timeout_info(i).src_condition_timeout(j).condition() 
                        == std::string(condition)) {
                    CDEBUG_LOG("config_src_id, src_id[%d] in src_list and condition[%s] equal", src_id, condition);
                    return &connection_timeout_conf->connection_timeout_info(i).src_condition_timeout(j);    
                }
            }
        }
    }
    return NULL;
}


bool ProcessData::is_src_app_in_config(std::string src_app_list, int src_id, const char* app_sid) {
    if (!app_sid) {
        return false;
    }
    CDEBUG_LOG("is_srcid_appsid_in_config : %s, src_id[%d] app_sid[%s]", src_app_list.c_str(), src_id, app_sid);
    if (src_app_list.empty()) {
        CDEBUG_LOG("in param src_app_list is empty");
        return false;
    }
    try {
        std::vector<std::string> src_vector;
        boost::split(src_vector, src_app_list, boost::is_any_of(","));
        char srcid_appsid[FEEDAS_MAX_LINE_SIZE] = {0};
        for (size_t i = 0; i < src_vector.size(); ++i) {
            CDEBUG_LOG("index[%d], element[%s]", (int)i, src_vector[i].c_str());
            srcid_appsid[0] = '\0';
            if (app_sid[0] != '\0') {
                snprintf(srcid_appsid, FEEDAS_MAX_LINE_SIZE, "%d_%s", src_id, app_sid);
            } else {
                snprintf(srcid_appsid, FEEDAS_MAX_LINE_SIZE, "%d", src_id);
            }

            if (0 == strcmp(srcid_appsid, src_vector[i].c_str())) {
                CDEBUG_LOG("config_src_id[%s], src_id[%d], app_sid[%s] true", src_app_list.c_str(), src_id, app_sid);
                return true;
            } else {
                CDEBUG_LOG("config_src_id[%s], src_id[%d], app_sid[%s]  not equal", src_app_list.c_str(), src_id, app_sid);
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return false;
}

const UasDataSourceProduct* ProcessData::get_uas_data_source_product(uint32_t flow_type, uint32_t product_type) {
    int uas_data_source_conf_size = uas_data_source_conf->data_source_flow_size();
    if (uas_data_source_conf_size < 1) {
        CWARNING_LOG("uas_data_source_conf is empty");
        return NULL;
    }
    for (int i = 0; i < uas_data_source_conf_size; ++i){
        if (flow_type == uas_data_source_conf->data_source_flow(i).flow_type()){
            int uas_data_source_product_size = uas_data_source_conf->data_source_flow(i).data_source_product_size();
            if (uas_data_source_product_size < 1) {
                CWARNING_LOG("uas_data_source_conf flow_type[%u] is empty", flow_type);
                return NULL;
            }
            for (int j = 0; j < uas_data_source_product_size; ++j){
                if (product_type == uas_data_source_conf->data_source_flow(i).data_source_product(j).product_type()) {
                    CDEBUG_LOG("uas_data_source_conf match flow_type[%u] product_type[%u]",flow_type,product_type);
                    return &uas_data_source_conf->data_source_flow(i).data_source_product(j);
                }
            }
        }
    }
    CWARNING_LOG("uas_data_source_conf not match flow_type[%u] product_type[%u]",flow_type,product_type);
    return NULL;
}

//bes 娴侀噺鐢ㄨ?锋眰鐧藉悕鍗曡繘琛屽厹搴?
bool ProcessData::get_show_mt_bes(int src_id, std::set<uint32_t>& mt_set, const std::vector<uint32_t>& mt_whitelist) {
    const ShowSrcExpDesc* show_src_exp_conf_all = get_show_control_src_exp_desc(src_id);
    if (!show_src_exp_conf_all) {
        CWARNING_LOG("get show_mt_bes for src_id[%d] fail", src_id);
        return false;
    }
    CDEBUG_LOG("get show_mt_bes, src_id[%d]", src_id);
    for (uint32_t i = 0; i < mt_whitelist.size(); ++i) {
        uint32_t mt_id = mt_whitelist[i];
        if (is_filter_id_in_config(show_src_exp_conf_all->program_mt_blacklist(), mt_id)) {
            CDEBUG_LOG("get_show_mt_bes program_mt_blacklist filter [%u]", mt_id);
            continue;
        }
        if (mt_set.find(mt_id) == mt_set.end()) {
            mt_set.insert(mt_id);
            CDEBUG_LOG("get_show_mt_bes srcid[%d] insert mtid[%u]", src_id, mt_id);
        }
    }
    return true;
}

bool ProcessData::get_kfield_keys_info_map(std::map<std::string, kfield_keys_info_t>& kfield_keys_info_map) {
	int kfield_keys_info_size = kfield_keys_info_conf->kfield_keys_info_size();
    if (kfield_keys_info_size < 1) {
        return false;
    }
    for (int i = 0; i < kfield_keys_info_size; ++i) {
        kfield_keys_info_t kfield_keys_info;
        kfield_keys_info.max_value_length = kfield_keys_info_conf->kfield_keys_info(i).max_value_length();
        kfield_keys_info.kfield_flow_type = kfield_keys_info_conf->kfield_keys_info(i).kfield_flow_type();
        kfield_keys_info_map[kfield_keys_info_conf->kfield_keys_info(i).key()] = kfield_keys_info;
        CDEBUG_LOG("get kfield_keys_info success! key[%s]", kfield_keys_info_conf->kfield_keys_info(i).key().c_str());
    }
    return true;
}

// 鏍￠獙schema鏄?鍚﹂噸澶嶇殑涓存椂鏂规??
int ProcessData::check_schema_key_unique(const NewSchemaSet& schema_conf) {
    int schema_size = schema_conf.schemas_size();
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    std::set<std::string> check_schema_set;
    for (int i = 0; i < schema_size; ++i) {
        const std::string& schema_name = schema_conf.schemas(i);
        // 1. get sign
        uint64_t sign = 0;
        if (schema_manager->generate_key_sign(schema_name.c_str(), &sign) < 0) {
            CFATAL_LOG("failed to generate_key_sign for key[%s]", schema_name.c_str());
            return -1;
        }
        const char* schema_key = schema_manager->find_schema_key(sign);
        if (schema_key == NULL) {
            CFATAL_LOG("failed to find schema-key for [%s]", schema_name.c_str());
            return -1;
        }
        if (check_schema_set.insert(schema_key).second == false) {
            CFATAL_LOG("schema_key[%s] is repeated, plz check the conf", schema_key);
            return -1;
        }
    }
    return 0;
}

int ProcessData::register_query_schema_from_reflection() {
    CDEBUG_LOG("register_query_schema_from_reflection start");
    for (int i = 0; i < intent_session_framework_conf->fields_size(); ++i) {
        auto& field_conf = intent_session_framework_conf->fields(i);
        if (field_conf.has_field_name() && field_conf.has_schema_name()) {
            const std::string& field_name = field_conf.field_name();
            const std::string& schema_name = field_conf.schema_name();
            if (schema_field_map.count(schema_name)) {
                CFATAL_LOG("schema_name[%s] exsisted! insert global map failed", 
                        schema_name.c_str());
                return -1;
            } else {
                schema_field_map.insert({schema_name, field_name});
                CDEBUG_LOG("schema_name[%s]:field_name[%s] insert global map succ", 
                        schema_name.c_str(), field_name.c_str());
            }
        }
    }
    return 0;
}

const std::unordered_map<std::string, std::string>& ProcessData::get_schema_field_map() const {
    return schema_field_map;
}

int ProcessData::data_prepare_stra_sf_build() {
    im::smart_flow::SmartFlowOptions options("");
    if (DataPrepareStraSmartFlow::init_options(&options) < 0) {
        CFATAL_LOG("init data prepare stra smart_flow options failed");
        return -1;
    }

    _data_prepare_stra_smart_flow = new im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>(options);
    if (_data_prepare_stra_smart_flow == nullptr) {
        CFATAL_LOG("create data prepare stra SmartFlow failed");
        return -1;
    }

    if (DataPrepareStraSmartFlow::register_lineage(_data_prepare_stra_smart_flow) < 0) {
        CFATAL_LOG("register data prepare stra smart_flow lineage failed");
        return -1;
    }

    if (DataPrepareStraSmartFlow::register_point(_data_prepare_stra_smart_flow) < 0) {
        CFATAL_LOG("register data prepare stra smart_flow point failed");
        return -1;
    }

    if (DataPrepareStraSmartFlow::add_node(_data_prepare_stra_smart_flow) < 0) {
        CFATAL_LOG("add data prepare stra smart_flow node failed");
        return -1;
    }

    if (DataPrepareStraSmartFlow::register_outviews(_data_prepare_stra_smart_flow) < 0) {
        CFATAL_LOG("register data prepare stra smart_flow outviews failed");
        return -1;
    }

    if (DataPrepareStraSmartFlow::is_main_smart_flow && (_data_prepare_stra_smart_flow->build() < 0)) {
        CFATAL_LOG("data prepare stra smart_flow build failed");
        return -1;
    }

    CDEBUG_LOG("build data prepare stra smart_flow sucess");
    return 0;
}

int ProcessData::besas_main_sf_build() {
    im::smart_flow::SmartFlowOptions options("");
    if (BesasMainSmartFlow::init_options(&options) < 0) {
        CFATAL_LOG("init besas main smart_flow options failed");
        return -1;
    }

    _besas_main_smart_flow = new im::smart_flow::SmartFlow<QueryContextMsg, AdMsg>(options);
    if (_besas_main_smart_flow == nullptr) {
        CFATAL_LOG("create besas main SmartFlow failed");
        return -1;
    }

    if (BesasMainSmartFlow::register_lineage(_besas_main_smart_flow) < 0) {
        CFATAL_LOG("register besas main smart_flow lineage failed");
        return -1;
    }

    if (BesasMainSmartFlow::register_point(_besas_main_smart_flow) < 0) {
        CFATAL_LOG("register besas main smart_flow point failed");
        return -1;
    }

    if (BesasMainSmartFlow::add_node(_besas_main_smart_flow) < 0) {
        CFATAL_LOG("add besas main smart_flow node failed");
        return -1;
    }

    if (BesasMainSmartFlow::register_outviews(_besas_main_smart_flow) < 0) {
        CFATAL_LOG("register besas main smart_flow outviews failed");
        return -1;
    }

    if (BesasMainSmartFlow::is_main_smart_flow && (_besas_main_smart_flow->build() < 0)) {
        CFATAL_LOG("besas main smart_flow build failed");
        return -1;
    }

    CDEBUG_LOG("build besas main smart_flow sucess");
    return 0;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
