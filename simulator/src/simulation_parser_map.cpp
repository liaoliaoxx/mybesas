#include "com_log.h"
#include "ul_log.h"
#include "el_common.h"
#include "bsl/string.h"
#include "simulation_pblog.pb.h"
#include "simulator_common.h"
#include "simulation_evaluator_map.h"

namespace feed {
namespace feedas {
    __thread const char* _g_feedas_search_id;
}
}

class ParserMap{
public:
    int64_t setup() {
        return 0;
    }

    int parse_simulation_info(
            const baidu::feedas::SimulationPblog& simulation_pblog,
            bsl::string& simulation_query,
            bsl::string& simulation_info);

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

            // 将当前pb记录序列化输出
            bsl::string simulation_query;
            bsl::string simulation_info;
            bsl::string output;

            fprintf(stderr, "begin parse simulation log (query, advlist)\n");
            parse_simulation_info(simulation_pblog, simulation_query, simulation_info);
            fprintf(stderr, "simulation_query[%s], simulation_info[%s]\n",
                    simulation_query.c_str(), simulation_info.c_str());

            output.appendf("%s\t=\t%s", simulation_query.c_str(), simulation_info.c_str());
            emit(output.c_str(), strlen(output.c_str()), "", 0);
            fprintf(stderr, "simulation record output: len[%d], content[%s]",
                    strlen(output.c_str()), output.c_str());
        }
        return 0;
    }

    int64_t cleanup() {
        return 0;
    }
};

int main(int argc, char* argv[]) {

    ParserMap mapper;
    if (mapper.setup() < 0) {
        return -1;
    }

    while (true) {
        int map_ret = mapper.map();
        if (map_ret < 0) {
            break;
        }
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
    fprintf(stderr, "last_ad_info=%s", simulation_pblog.last_ad_ideaid_info().c_str());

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
        adv_info.appendf("feedctrq_for_flt=%u|=|", simulation_adv.feedctrq_for_flt());
        adv_info.appendf("scvr=%lu|=|", simulation_adv.scvr());
        adv_info.appendf("ori_scvr=%lu|=|", simulation_adv.ori_scvr());

        adv_info.appendf("eplayq=%u|=|", simulation_adv.eplayq());
        adv_info.appendf("eplayq_loss_cpm_delta=%f|=|", simulation_adv.eplayq_loss_cpm_delta());
        adv_info.appendf("ideaid_created_time=%u|=|", simulation_adv.ideaid_created_time());        
        adv_info.appendf("roiq=%u|=|", simulation_adv.roiq());
        adv_info.appendf("orig_roiq=%u|=|", simulation_adv.orig_roiq());
        adv_info.appendf("mt_id=%u|=|", simulation_adv.mt_id());
        adv_info.appendf("ocpc_level=%u|=|", simulation_adv.ocpc_level());
        adv_info.appendf("ocpc_bid=%u|=|", simulation_adv.ocpc_bid());
        adv_info.appendf("wconvq=%u|=|", simulation_adv.wconvq());
        adv_info.appendf("avg_wconvq=%u|=|", simulation_adv.avg_wconvq());
        adv_info.appendf("is_ocpc_cancel_1stage=%u|=|", simulation_adv.is_ocpc_cancel_1stage());
        adv_info.appendf("obr=%f|=|", simulation_adv.ocpc_bid_ratio());
        adv_info.appendf("r_a=%f|=|", simulation_adv.reach_adjust_coe());
        adv_info.appendf("p_a=%f|=|", simulation_adv.price_adjust_coe());
        adv_info.appendf("pay_type=%u|=|", simulation_adv.pay_type());
        adv_info.appendf("ubmq=%u|=|", simulation_adv.ubmq());
        adv_info.appendf("rrate=%f|=|", simulation_adv.rrate());
        adv_info.appendf("ocpc_feedback_type=%u|=|", simulation_adv.ocpc_feedback_type());
        adv_info.appendf("ori_reach_adjust_coe=%f|=|", simulation_adv.ori_reach_adjust_coe());
        adv_info.appendf("customer_center_reach_adjust_coe=%f|=|", simulation_adv.customer_center_reach_adjust_coe());
        adv_info.appendf("customer_center_cpa=%f|=|", simulation_adv.customer_center_cpa());
        adv_info.appendf("customer_center_ocpc_bid_avg=%f|=|", simulation_adv.customer_center_ocpc_bid_avg());
        adv_info.appendf("customer_center_convert_num=%u|=|", simulation_adv.customer_center_convert_num());
        
        adv_info.appendf("wctr=%f|=|", simulation_adv.wctr());
        adv_info.appendf("cpm_ue_thresh=%f|=|", simulation_adv.cpm_ue_thresh());
        adv_info.appendf("wclkq=%f|=|", simulation_adv.wclkq());
        adv_info.appendf("clkq_sort_t=%f|=|", simulation_adv.clkq_sort_t());
        adv_info.appendf("pricesort_clkq=%f|=|", simulation_adv.pricesort_clkq());
        adv_info.appendf("wdislikeq=%f|=|", simulation_adv.wdislikeq());
        adv_info.appendf("pricesort_dislikeq=%f|=|", simulation_adv.pricesort_dislikeq());
        adv_info.appendf("dislikeq_sort_t=%f|=|", simulation_adv.dislikeq_sort_t());
        adv_info.appendf("cold_boot_tag=%u|=|", simulation_adv.cold_boot_tag());
        adv_info.appendf("query_trigger=%s|=|", simulation_adv.query_trigger().c_str());
        
        adv_info.appendf("k12flq=%u|=|", simulation_adv.k12flq());
        adv_info.appendf("assistq=%u|=|", simulation_adv.assistq());
        adv_info.appendf("assistq_bid_ratio=%f|=|", simulation_adv.assistq_bid_ratio());

        if ((i + 1) == adv_num) {
            simulation_info.appendf("%s", adv_info.c_str());
        } else {
            simulation_info.appendf("%s#=#", adv_info.c_str());
        }
    }

    return 0;
}
