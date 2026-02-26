#include "bsl/string.h"
#include "com_log.h"
#include "yacl.h"
#include "simulation_pblog.pb.h"
#include "feedas_thread_data.h"
#include "feedas_gflags.h"
#include "simulator_common.h"
#include "simulation_evaluator_map.h"

#include "budget_control.cpp"
#include "data_prepare.cpp"
#include "dedup.cpp"
#include "filter.cpp"
#include "gbdt_model.cpp"
#include "prepare.cpp"
#include "price.cpp"
#include "smart_bid.cpp"
#include "truncate.cpp"

using namespace feed::feedas;

static const size_t MAX_SEARCHID_LEN = 128;

namespace feed {
namespace feedas {
    extern __thread const char* _g_feedas_search_id;
    ThreadData td_simulation;
}
}
yacl::YaclManager yacl_manager;
ProcessData* pd;
StrategyPluginManager* plugin_manager;

enum simulator_output_type {
    ALL = 1,
    ONLINE = 2,
    SIMULATOR = 3,
    ONLY_QUOTA = 4
};

class ParserMap{
    public:
        int64_t setup() {
/*            if (com_loadlog("./", "simulator.conf") < 0) {
                fprintf(stderr, "com_loadlog fail");
                return -1;
            }*/
            fprintf(stderr, "level %d\n", _el_log_level);

            // 初始化PD配置
            if (yacl_manager.init() < 0) {
                CWARNING_LOG("yacl_manager init fail");
                return -1;
            }
            pd = ProcessData::instance();
            pd->switches_conf.set_conf_file_info("./", "switches.conf");
            pd->process_data_conf.set_conf_file_info("./", "process_data.conf");
            pd->freq_control_conf.set_conf_file_info("./", "freq_control.conf");
            pd->src_mt_info_conf.set_conf_file_info("./", "src_mt_info.conf");
            pd->show_control_exp_conf.set_conf_file_info("./", "show_control_exp.conf");
            pd->monitor_control_conf.set_conf_file_info("./", "monitor_control.conf");
            pd->pamixer_conf.set_conf_file_info("./", "pamixer.conf");
            pd->global_params_conf.set_conf_file_info("./", "global_params.conf");
            pd->global_srcid_params_conf.set_conf_file_info("./", "global_srcid_params.conf");
            pd->feed_src_info_conf.set_conf_file_info("./", "feed_src_info.conf");
            pd->src_info_conf.set_conf_file_info("./", "src_info.conf");
            pd->mt_info_conf.set_conf_file_info("./", "mt_info.conf");
            pd->image_replace_conf.set_conf_file_info("./", "image_replace.conf");
            pd->otpa_conf.set_conf_file_info("./", "otpa.conf");
            pd->predictor_conf.set_conf_file_info("./", "predictor_models.conf");
            pd->new_predictor_conf.set_conf_file_info("./", "new_predictor_models.conf");
            pd->query_process_conf.set_conf_file_info("./", "query_process.conf");

            yacl_manager.regist_conf(&pd->switches_conf);
            yacl_manager.regist_conf(&pd->process_data_conf);
            yacl_manager.regist_conf(&pd->freq_control_conf);
            yacl_manager.regist_conf(&pd->src_mt_info_conf);
            yacl_manager.regist_conf(&pd->show_control_exp_conf);
            yacl_manager.regist_conf(&pd->monitor_control_conf);
            yacl_manager.regist_conf(&pd->pamixer_conf);
            yacl_manager.regist_conf(&pd->global_params_conf);
            yacl_manager.regist_conf(&pd->global_srcid_params_conf);
            yacl_manager.regist_conf(&pd->feed_src_info_conf);
            yacl_manager.regist_conf(&pd->src_info_conf);
            yacl_manager.regist_conf(&pd->mt_info_conf);
            yacl_manager.regist_conf(&pd->image_replace_conf);
            yacl_manager.regist_conf(&pd->otpa_conf);
            yacl_manager.regist_conf(&pd->predictor_conf);
            yacl_manager.regist_conf(&pd->new_predictor_conf);
            yacl_manager.regist_conf(&pd->query_process_conf);

            // 初始化TD
            if (td_simulation.initialize() < 0) {
                CWARNING_LOG("td initialize fail");
                return -1;
            }

            // 初始化插件管理类
            plugin_manager = StrategyPluginManager::instance();
            plugin_manager->strategy_plugin_conf().set_conf_file_info("./", "strategy_plugin.conf");
            yacl_manager.regist_conf(&plugin_manager->strategy_plugin_conf());
            return 0;
        }

        int parse_simulation_info(
                const baidu::feedas::SimulationPblog& simulation_pblog,
                bsl::string& simulation_query,
                bsl::string& simulation_info);

        int simulate_handle_data(
                const baidu::feedas::SimulationPblog& simulation_pblog);

        int collect_simulation_res(bsl::string& simulation_res);

        int64_t map() {

            //处理bistreaming输入数据格式
            BistreamingInput input;
            if (input.initialize() < 0) {
                return -1;
            }

            int32_t value_size = 0;
            const void* value_data = input.value(value_size);
            baidu::feedas::SimulationPblog simulation_pblog;
            if (simulation_pblog.ParseFromArray((char*)value_data, value_size)) {
                td_simulation.clear();

                // 本次模拟输出数据
                bsl::string simulation_query;
                bsl::string simulation_info;
                bsl::string simulation_res;
                bsl::string output;

                parse_simulation_info(simulation_pblog, simulation_query, simulation_info);
                simulate_handle_data(simulation_pblog);
                fprintf(stderr, "debug info before run_all_plugins: simulation_query[%s],"
                        "simulation_info[%s]\n", simulation_query.c_str(), simulation_info.c_str());

                // 策略模拟
                if (FLAGS_simulator) {
                    im::remix::QueryContext* q_ctx = new im::remix::QueryContext();
                    if (plugin_manager->run_all_plugins(q_ctx, td_simulation.gid, td_simulation.original_advlist) != 0) {
                        CWARNING_LOG("run_all_plugins fail");
                        return -1;
                    }

                    uint32_t src_id = td_simulation.aspreq_data.src_id[0];
                    if (plugin_manager->run_src_plugins(q_ctx, src_id, td_simulation.original_advlist) != 0) {
                        CWARNING_LOG("run_src_plugins fail");
                        return -1;
                    }

                    collect_simulation_res(simulation_res);
                }
                fprintf(stderr, "debug info after run_all_plugins: simulation_res[%s]\n",
                        simulation_res.c_str());

                if (FLAGS_simulator_output_type == ALL) {
                    output.appendf("%s\t=\t%s\t=\t%s", simulation_query.c_str(), simulation_info.c_str(), simulation_res.c_str());
                } else if (FLAGS_simulator_output_type == ONLINE){
                    output.appendf("%s\t=\t%s", simulation_query.c_str(), simulation_info.c_str());
                } else if (FLAGS_simulator_output_type == SIMULATOR) {
                    output.appendf("%s\t=\t%s", simulation_query.c_str(), simulation_res.c_str());
                } else {
                    output.appendf("%s\t=\t%s\t=\t%s", simulation_query.c_str(), simulation_info.c_str(), simulation_res.c_str());
                }
                if (FLAGS_simulator_output_type != ONLY_QUOTA) {
                    emit(output.c_str(), strlen(output.c_str()), "", 0);
                    fprintf(stderr, "debug output,len[%d], content[%s]", strlen(output.c_str()), output.c_str());
                }
            }
            return 0;
        }

        int64_t cleanup() {
            return 0;
        }
};

int main(int argc, char* argv[]) {
    google::SetCommandLineOption("flagfile", "gflags.conf");
    int ret = google::ParseCommandLineFlags(&argc, &argv, true);  
    fprintf(stderr, "LOG: gflags init ret:%d\n", ret);
    fprintf(stderr, "FLAGS_simulator %d\n", FLAGS_simulator);
    fprintf(stderr, "FLAGS_simulator_log_level %d\n", FLAGS_simulator_log_level);
    fprintf(stderr, "FLAGS_simulator_output_type %d\n", FLAGS_simulator_output_type);
    _el_log_level = FLAGS_simulator_log_level;

    ParserMap mapper;
    if (mapper.setup() < 0) {
        return -1;
    }
    EvaluatorMap evaluator_map;
    evaluator_map.reset();

    while (true) {
        int map_ret = mapper.map();
        if (map_ret < 0) {
            break;
        } else {
            evaluator_map.add_to_map(td_simulation);
        }
    }
    if (ONLY_QUOTA == FLAGS_simulator_output_type) {
        evaluator_map.print_to_string();
    }
    return 0;
}

int ParserMap::simulate_handle_data(
                const baidu::feedas::SimulationPblog& simulation_pblog) {
    // search_id, gid
    _g_feedas_search_id = 
        td_simulation.stringpool.snprintf(MAX_SEARCHID_LEN, "%s", simulation_pblog.common().logid().c_str());
    td_simulation.aspreq_data.search_id = 
        td_simulation.stringpool.snprintf(MAX_SEARCHID_LEN, "%s", simulation_pblog.common().logid().c_str());
    td_simulation.gid = simulation_pblog.gid();
    
    // src_info
    uint32_t src_num = simulation_pblog.src_id_size();
    for (uint32_t i = 0; i < src_num; ++i) {
        td_simulation.aspreq_data.src_id[i] = simulation_pblog.src_id(i);  
        td_simulation.aspreq_data.cmatch[i] = simulation_pblog.cmatch(i);  
        td_simulation.aspreq_data.req_num[i] = simulation_pblog.req_num(i);   
    }
    td_simulation.aspreq_data.src_num = src_num;  
    // aspreq_data
    td_simulation.age_id = simulation_pblog.dt_age_id();
    td_simulation.gender_id = simulation_pblog.dt_gender_id();

    td_simulation.aspreq_data.nettype = simulation_pblog.nettype();
    td_simulation.aspreq_data.os_id = simulation_pblog.os_id();

    td_simulation.aspreq_data.region_idx[0] = simulation_pblog.pid();
    td_simulation.aspreq_data.region_idx[0] = simulation_pblog.cid();

    // calc_data
    td_simulation.aspreq_data.pre_pv_win_ratio = simulation_pblog.pre_pv_win_ratio();
    
    // last_ad_ideaid 
    td_simulation.last_ad_ideaid_info = simulation_pblog.last_ad_ideaid_info().c_str();

    uint32_t adv_num = simulation_pblog.simulation_adv_size();
    for (uint32_t i = 0; i < adv_num; ++i) {
        advt_data_t* adv = td_simulation.adv_pool.allocate();
        if (adv == NULL) {
            CFATAL_LOG("adv pool allocate return null");
            return -1;
        }

        const baidu::feedas::SimulationAdv& simulation_adv = 
                simulation_pblog.simulation_adv(i);

        // online_bs
        adv->user_id = simulation_adv.user_id();
        adv->plan_id = simulation_adv.plan_id();
        adv->unit_id = simulation_adv.unit_id();
        adv->winfo_id = simulation_adv.winfo_id();
        adv->idea_id = simulation_adv.idea_id();
        adv->word_id = simulation_adv.word_id();
        adv->bid = simulation_adv.bid();
        adv->ori_bid = simulation_adv.ori_bid();
        adv->bsq_value = simulation_adv.bsq_value();
        adv->is_authentic_q = simulation_adv.is_authentic_q();
        adv->match_type = simulation_adv.match_type();
        adv->word_type = simulation_adv.word_type();
        adv->ad_flag = (feed::feedas::AdFlag)simulation_adv.ad_flag();
        adv->word = simulation_adv.word();
        snprintf(adv->target_url, sizeof(adv->target_url),"%s", simulation_adv.target_url().c_str());       
        adv->title = simulation_adv.title().c_str();
        adv->desc1 = simulation_adv.desc1().c_str();
        adv->desc2 = simulation_adv.desc2().c_str();
        adv->com_idea_id = simulation_adv.com_idea_id();
        
        // online_dict
        adv->ctrq = simulation_adv.ctrq();
        adv->orig_ctrq = simulation_adv.orig_ctrq();
        adv->bid_ratio = simulation_adv.bid_ratio();
        adv->minbid = simulation_adv.minbid();
        adv->blacklist_status = simulation_adv.blacklist_status();
        adv->roi_status = simulation_adv.roi_status();

        //ocpc_info
        adv->bid_type = simulation_adv.bid_type();
        adv->ocpc_level = simulation_adv.ocpc_level();
        adv->max_roiq = simulation_adv.max_roiq();
        adv->ocpc_bid_ratio = simulation_adv.ocpc_bid_ratio();
        adv->ocpc_bid = simulation_adv.ocpc_bid();
        adv->ocpc_plus_strategy_type = simulation_adv.ocpc_plus_strategy_type();
        adv->roiq = simulation_adv.roiq();
        adv->orig_roiq = simulation_adv.orig_roiq();
        adv->reach_adjust_coe = simulation_adv.reach_adjust_coe();
        adv->price_adjust_coe = simulation_adv.price_adjust_coe();
    
        // online_budget
        adv->delivery_status = (DeliveryStatus)simulation_adv.delivery_status();    
        adv->user_feed_budget = simulation_adv.user_feed_budget();    
        adv->user_total_consume = simulation_adv.user_total_consume();    
        adv->plan_feed_budget = simulation_adv.plan_feed_budget();    
        adv->plan_total_consume = simulation_adv.plan_total_consume();    
//        adv->pass_consume_ratio = simulation_adv.pass_consume_ratio();
//        adv->all_day_consume_ratio = simulation_adv.all_day_consume_ratio();    

        // offline set
        // transfer_ratio, ctr_thr, cpm_thr, coefficient_a, punish_price_ratio
        td_simulation.original_advlist.insert_adv(adv);
    }
    return 0;
}
int ParserMap::parse_simulation_info(
                const baidu::feedas::SimulationPblog& simulation_pblog,
                bsl::string& simulation_query,
                bsl::string& simulation_info) {

            // ==== query info ====================
            simulation_query.appendf("%s|=|", simulation_pblog.common().logid().c_str());
            simulation_query.appendf("%ld|=|", simulation_pblog.common().timestamp());
            
            bsl::string src_info;
            uint32_t src_num = simulation_pblog.src_id_size();
            for (uint32_t i = 0; i < src_num; ++i) {
                src_info.appendf("%d#", simulation_pblog.src_id(i));
            }
            simulation_query.appendf("%s|=|", src_info.c_str());

            src_info.clear();
            for (uint32_t i = 0; i < src_num; ++i) {
                src_info.appendf("%d#", simulation_pblog.cmatch(i));
            }
            simulation_query.appendf("%s|=|", src_info.c_str());

            src_info.clear();
            for (uint32_t i = 0; i < src_num; ++i) {
                src_info.appendf("%d#", simulation_pblog.req_num(i));
            }
            simulation_query.appendf("%s|=|", src_info.c_str());
            
            bsl::string ovlexp_id_info;
            uint32_t ovlexp_id_num = simulation_pblog.ovlexp_id_list_size();
            for (uint32_t i = 0; i < ovlexp_id_num; ++i) {
                ovlexp_id_info.appendf("%s#", simulation_pblog.ovlexp_id_list(i).c_str());
            }
            simulation_query.appendf("%s|=|", ovlexp_id_info.c_str());
            simulation_query.appendf("%u|=|", simulation_pblog.dt_age_id());
            simulation_query.appendf("%u|=|", simulation_pblog.dt_gender_id());
            simulation_query.appendf("%u|=|", simulation_pblog.pid());
            simulation_query.appendf("%u|=|", simulation_pblog.cid());
            simulation_query.appendf("%u|=|", simulation_pblog.nettype());
            simulation_query.appendf("%u|=|", simulation_pblog.os_id());
            simulation_query.appendf("%u|=|", simulation_pblog.res_num());
            simulation_query.appendf("%s|=|", simulation_pblog.refresh_count().c_str());
            simulation_query.appendf("%s|=|", simulation_pblog.refresh_state().c_str());
            simulation_query.appendf("%s|=|", simulation_pblog.cuid_info().c_str());
            simulation_query.appendf("func_time=%s|=|", simulation_pblog.func_time().c_str());
            simulation_query.appendf("last_ad_info=%s", simulation_pblog.last_ad_ideaid_info().c_str());
            CDEBUG_LOG("last_ad_info=%s", simulation_pblog.last_ad_ideaid_info().c_str());

            // ==== adv info ====================
            uint32_t adv_num = simulation_pblog.simulation_adv_size();
            for (uint32_t i = 0; i < adv_num; ++i) {
                const baidu::feedas::SimulationAdv& simulation_adv = 
                    simulation_pblog.simulation_adv(i);
                bsl::string adv_info;
                adv_info.appendf("%u|=|", simulation_adv.user_id());
                adv_info.appendf("%lu|=|", simulation_adv.plan_id());
                adv_info.appendf("%lu|=|", simulation_adv.unit_id());
                adv_info.appendf("%lu|=|", simulation_adv.winfo_id());
                adv_info.appendf("idea=%lu|=|", simulation_adv.idea_id());
                adv_info.appendf("com_idea=%lu|=|", simulation_adv.com_idea_id());
                adv_info.appendf("%lu|=|", simulation_adv.word_id());
                adv_info.appendf("bid=%u|=|", simulation_adv.bid());
                adv_info.appendf("minbid=%u|=|", simulation_adv.minbid());
                adv_info.appendf("ori_bid=%u|=|", simulation_adv.ori_bid());
                adv_info.appendf("%u|=|", simulation_adv.bsq_value());
                adv_info.appendf("%u|=|", simulation_adv.is_authentic_q());
                adv_info.appendf("ctrq=%u|=|", simulation_adv.ctrq());
                adv_info.appendf("orig_ctrq=%u|=|", simulation_adv.orig_ctrq());
                adv_info.appendf("psq=%lu|=|", simulation_adv.pricesort_q());
                adv_info.appendf("price=%u|=|vcg=0|=|", simulation_adv.price());
                adv_info.appendf("rank=%u|=|", simulation_adv.rank());
                adv_info.appendf("mtype=%u|=|", simulation_adv.match_type());
                adv_info.appendf("%u|=|", simulation_adv.word_type());
                adv_info.appendf("%u|=|", simulation_adv.ad_flag());
                adv_info.appendf("flt=%u|=|", simulation_adv.filter_id());
                adv_info.appendf("%s|=|", simulation_adv.word().c_str());
                adv_info.appendf("%s|=|", simulation_adv.target_url().c_str());
                adv_info.appendf("%s|=|", simulation_adv.title().c_str());
                adv_info.appendf("%s|=|", simulation_adv.desc1().c_str());
                adv_info.appendf("%s|=|", simulation_adv.desc2().c_str());

                adv_info.appendf("bid_ratio=%f|=|", simulation_adv.bid_ratio());
                adv_info.appendf("%u|=|", simulation_adv.blacklist_status());
                adv_info.appendf("%u|=|", simulation_adv.roi_status());

                adv_info.appendf("%u|=|", simulation_adv.delivery_status());
                adv_info.appendf("%lu|=|", simulation_adv.user_feed_budget());
                adv_info.appendf("%u|=|", simulation_adv.user_total_consume());
                adv_info.appendf("%lu|=|", simulation_adv.plan_feed_budget());
                adv_info.appendf("%u|=|", simulation_adv.plan_total_consume());
                adv_info.appendf("%u|=|", simulation_adv.is_hit_delivery_plan_exp_dict());

                adv_info.appendf("transfer_ratio=%f|=|", simulation_adv.transfer_ratio());
                adv_info.appendf("ctr_thr=%f|=|", simulation_adv.ctr_thr());
                adv_info.appendf("cpm_thr=%f|=|", simulation_adv.cpm_thr());
                adv_info.appendf("%f|=|", simulation_adv.coefficient_a());
                adv_info.appendf("%f|=|", simulation_adv.punish_price_ratio());
                adv_info.appendf("bid_type=%u|=|", simulation_adv.bid_type());
                adv_info.appendf("mining_type=%u|=|", simulation_adv.mining_type());
                adv_info.appendf("charge_mode=%u|=|", simulation_adv.charge_mode());
                adv_info.appendf("last_ad_ctrq_info=%s|=|", simulation_adv.last_ad_ideaid_ctrq_info().c_str());
                CDEBUG_LOG("last_ad_ctrq_info=%s", simulation_adv.last_ad_ideaid_ctrq_info().c_str());
                adv_info.appendf("feedctrq_for_flt=%u|=|", simulation_adv.feedctrq_for_flt());
                adv_info.appendf("scvr=%lu|=|", simulation_adv.scvr());
                adv_info.appendf("ori_scvr=%lu|=|", simulation_adv.ori_scvr());
                if ((i + 1) == adv_num) {
                    simulation_info.appendf("%s", adv_info.c_str());
                } else {
                    simulation_info.appendf("%s#=#", adv_info.c_str());
                }
            }

            return 0;
}

int ParserMap::collect_simulation_res(bsl::string& simulation_res) {
    adv_list_t* advlist = &td_simulation.original_advlist;    
    for (adv_list_t::iterator iter = advlist->begin(); 
            iter != advlist->end(); ++iter) {
        bsl::string adv_info;
        adv_info.appendf("%u|=|", (*iter)->user_id);
        adv_info.appendf("%lu|=|", (*iter)->plan_id);
        adv_info.appendf("%lu|=|", (*iter)->unit_id);
        adv_info.appendf("%lu|=|", (*iter)->winfo_id);
        adv_info.appendf("idea=%lu|=|", (*iter)->idea_id);
        adv_info.appendf("com_idea=%lu|=|", (*iter)->com_idea_id);
        adv_info.appendf("%lu|=|", (*iter)->word_id);
        adv_info.appendf("bid=%u|=|", (*iter)->bid());
        adv_info.appendf("minbid=%u|=|", (*iter)->minbid);
        adv_info.appendf("ori_bid=%u|=|", (*iter)->ori_bid);
        adv_info.appendf("%u|=|", (*iter)->bsq_value);
        adv_info.appendf("%u|=|", (*iter)->is_authentic_q);
        adv_info.appendf("ctrq=%u|=|", (*iter)->ctrq);
        adv_info.appendf("orig_ctrq=%u|=|", (*iter)->orig_ctrq);
        adv_info.appendf("psq=%lu|=|", (*iter)->pricesort_q);
        adv_info.appendf("price=%u|=|vcg=0|=|", (*iter)->price());
        adv_info.appendf("rank=%u|=|", (*iter)->rank);
        adv_info.appendf("mtype=%u|=|", (*iter)->match_type);
        adv_info.appendf("%u|=|", (*iter)->word_type);
        adv_info.appendf("%u|=|", (*iter)->ad_flag);
        adv_info.appendf("flt=%u|=|", (*iter)->filter_id);
        adv_info.appendf("%s|=|", (*iter)->word.c_str());
        adv_info.appendf("%s|=|", (*iter)->target_url);
        adv_info.appendf("%s|=|", (*iter)->title.c_str());
        adv_info.appendf("%s|=|", (*iter)->desc1.c_str());
        adv_info.appendf("%s", (*iter)->desc2.c_str());

        adv_info.appendf("bid_ratio=%f|=|", (*iter)->bid_ratio);
        adv_info.appendf("%u|=|", (*iter)->blacklist_status);
        adv_info.appendf("%u|=|", (*iter)->roi_status);

        adv_info.appendf("%u|=|", (*iter)->delivery_status);
        adv_info.appendf("%lu|=|", (*iter)->user_feed_budget);
        adv_info.appendf("%u|=|", (*iter)->user_total_consume);
        adv_info.appendf("%lu|=|", (*iter)->plan_feed_budget);
        adv_info.appendf("%u|=|0|=|", (*iter)->plan_total_consume);

        adv_info.appendf("transfer_ratio=%f|=|", (*iter)->transfer_ratio);
        adv_info.appendf("ctr_thr=%f|=|", (*iter)->ctr_thr);
        adv_info.appendf("cpm_thr=%f|=|", (*iter)->cpm_thr);
        adv_info.appendf("%f|=|", (*iter)->coefficient_a);
        adv_info.appendf("%f|=|", (*iter)->punish_price_ratio);
        //ocpc_info
        adv_info.appendf("bt=%u|=|", (*iter)->bid_type);
        adv_info.appendf("ol=%u|=|", (*iter)->ocpc_level);
        adv_info.appendf("mq=%u|=|", (*iter)->max_roiq);
        adv_info.appendf("obr=%f|=|", (*iter)->ocpc_bid_ratio);
        adv_info.appendf("obid=%u|=|", (*iter)->ocpc_bid);
        adv_info.appendf("opst%u|=|", (*iter)->ocpc_plus_strategy_type);
        adv_info.appendf("r=%u|=|", (*iter)->roiq);
        adv_info.appendf("o_r=%u|=|", (*iter)->orig_roiq);
        adv_info.appendf("r_a=%f|=|", (*iter)->reach_adjust_coe);
        adv_info.appendf("p_a=%f|=|", (*iter)->price_adjust_coe);
        adv_info.appendf("can=%u", (*iter)->is_ocpc_cancel_1stage);
        adv_info.appendf("bsr=%u|=|", (*iter)->bsqroiq);
        adv_info.appendf("cvrq=%u|=|", (*iter)->ctcvrq_value);
        adv_info.appendf("cpm_transfer=%lu|=|", (*iter)->cpm_transfer);
        adv_info.appendf("mtype_p=%u|=|", (*iter)->matchtype_priority);
        simulation_res.appendf("%s#=#", adv_info.c_str());
    }
    return 0;
}
