#include "price.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "req_process_module.h"
#include "usercenter_process_module.h"
#include "upin_process_module.h"
#include "strategy_process_module.h"
#include "time.h"
#include "upin_data.h"
#include "feedas_gflags.h"
#include "predictor_api.h"
#include "feedas_dict.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include "predictor_gst.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "title_sign_entity_sign_dict.pb.h"
#include "feedproxy_process_module.h"
#include "predict_schema_defines.h"
#include "calc_score.h"
#include "filter.h"
#include "feedas_process_data.h"


namespace feed {
namespace feedas {
using im::remix::QueryContext;

static const int MAX_FEA_KEY = 1024;
static const uint BANK_ACCOUNT_MULTIPLY_COE_DIVISOR = 10000;
static const uint32_t BANK_ACCOUNT_BUDGET_ID_DEFAULT = 0;
static const uint32_t BANK_ACCOUNT_BUDGET_ID_TOTAL = 1;

extern const char* POSITIONQ_NAME;
extern const char* POSITIONQ_UE_NAME;
extern const char* POSITIONQ_ESHOW_NAME;
extern const char* USQ_NAME;
extern const char* EXAMQ_NAME;

static const uint32_t SDK_WINQ_MODEL_TAG = 1;
static const uint32_t ADX_WINQ_MODEL_TAG = 2;

bool refresh_cpm_compare(advt_data_t* const & left, advt_data_t* const & right) {
    
    // cpm from high to low
    if (left->multarget_pricesort_score * left->refresh_cpm_decay_factor != 
            right->multarget_pricesort_score * right->refresh_cpm_decay_factor) {
        return left->multarget_pricesort_score * left->refresh_cpm_decay_factor > 
                right->multarget_pricesort_score * right->refresh_cpm_decay_factor;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}

bool multarget_cpm_compare(advt_data_t* const & left, advt_data_t* const & right) {
    if (g_switches_on(expand_asn_fix_v1)) {
        if (left->is_filtered_forward ^ right->is_filtered_forward) {
            // 排序时如果有一条是应被过滤的广告，则将未被过滤的排到前面
            // 否则正常排序
            return right->is_filtered_forward;
        }
    }
    // cpm from high to low
    if (left->multarget_pricesort_score != right->multarget_pricesort_score) {
        return left->multarget_pricesort_score > right->multarget_pricesort_score;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}

bool adcpm_compare(advt_data_t* const & left, advt_data_t* const & right) {
    if (g_switches_on(expand_asn_fix_v1)) {
        if (left->is_filtered_forward ^ right->is_filtered_forward) {
            // 排序时如果有一条是应被过滤的广告，则将未被过滤的排到前面
            // 否则正常排序
            return right->is_filtered_forward;
        }
    }
    // cpm from high to low
    if (left->ad_cpm != right->ad_cpm) {
        return left->ad_cpm > right->ad_cpm;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}

bool cpm_compare_without_assist(advt_data_t* const & left, advt_data_t* const & right) {

    float left_assistq_ratio = left->bes_assistq_bid_ratio;
    float right_assistq_ratio = right->bes_assistq_bid_ratio;

    if (g_switches_on(bes_assistq_bidratio_leftslope)) {
        if (left->bes_assistq_bid_ratio <= 1e-6 || right->bes_assistq_bid_ratio <= 1e-6) {
            left_assistq_ratio = 1.0;
            right_assistq_ratio = 1.0;
        }
    } else {
        if (left_assistq_ratio < 1.0) {
            left_assistq_ratio = 1.0;
        }
        if (right_assistq_ratio < 1.0) {
            right_assistq_ratio = 1.0;
        }
    }

    uint32_t left_bid = (uint32_t)(left->bid / left_assistq_ratio);
    uint32_t right_bid = (uint32_t)(right->bid / right_assistq_ratio);

    uint64_t left_pricesort_score = left->pricesort_q * left_bid;
    uint64_t right_pricesort_score = right->pricesort_q * right_bid;

    if (left_pricesort_score != right_pricesort_score) {
        return left_pricesort_score > right_pricesort_score;
    }
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}
bool ctrq_roiq_compare(advt_data_t* const & left, advt_data_t* const & right) {
    // 对于ocpc广告比较展现转化率，如果相同??
    // 则比较ctrq，如果依然相同；
    // 按照ideaid从小到大排序
    if (left->bid_type == OCPC_BID_TYPE && right->bid_type == OCPC_BID_TYPE) {
        uint64_t left_eshow_convs_r = left->roiq * left->ctrq;
        uint64_t right_eshow_convs_r = right->roiq * right->ctrq;
        if (left_eshow_convs_r != right_eshow_convs_r) {
            return left_eshow_convs_r > right_eshow_convs_r;
        }
    }

    if (left->ctrq != right->ctrq) {
        return left->ctrq > right->ctrq;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }

    return false;
}

int generate_winq_bucket(int x){
    int res = 0;
    int tmp_res1 = int(WINQ_ADCPM_LOW_BOUND * WINQ_CPM_TAC / 1000.0 / WINQ_ADCPM_BIN_INTERVAL1) - 1;
    int tmp_res2 = int(WINQ_ADCPM_LOW_BOUND * WINQ_CPM_TAC / 1000.0 / WINQ_ADCPM_BIN_INTERVAL2) - 1;

    if (x < WINQ_ADCPM_LOW_BOUND){
        res =  int(x * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL1);
    } else if ( x < WINQ_ADCPM_MID_BOUND){
        res = tmp_res1 + int(x * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL2) - tmp_res2;
    } else if ( x < WINQ_ADCPM_HIGH_BOUND){
        res = tmp_res1 + int(WINQ_ADCPM_MID_BOUND * WINQ_CPM_TAC / 1000 / WINQ_ADCPM_BIN_INTERVAL2) - tmp_res2;
    } else {
        res = WINQ_CPM_FEATURE_BUCKET_NUMS - 1;
    }
    return res;
}

char BES_WINQ_ADX_BRAND_BUCKET_DICT[] = "bes_winq_adx_brand_bucket_dict";
int generate_winq_bucket_adx(int x, const std::string & winq_adx_brand, 
        int winq_adx_bucket_left, int winq_adx_bucket_right){
    int res = winq_adx_bucket_left;
    x = int(x / 1000);
    for (int i = winq_adx_bucket_left; i < winq_adx_bucket_right; i++){
        const feed::feedas::new_dict::z::BesWinqAdxBrandBucketDict::V* dict_obj_ptr = NULL;
        if ((dict_obj_ptr = BesWinqAdxBrandBucketDict::seek((winq_adx_brand).c_str(), i)) != NULL){
            int adcpm_left = dict_obj_ptr->left();
            int adcpm_right = dict_obj_ptr->right();
            if (x >= adcpm_left && (x <= adcpm_right || adcpm_right == 0)){
                res = i;
                break;
            }
        }
    }
    return res;
}

uint32_t generate_winq_bucket_adx_new(advt_data_t* adv, int x, const std::string & winq_adx_brand, 
        int winq_adx_bucket_left, int winq_adx_bucket_right, int soft_bucket_right_adcpm){
    int res = winq_adx_bucket_left;
    uint32_t final_q = 0;
    float qright = 0;
    float qleft = 0;
    int bucket_left = 0;
    int bucket_right = 0;

    x = int(x / 1000);
    for (int i = winq_adx_bucket_left; i < winq_adx_bucket_right; i++){
        const feed::feedas::new_dict::z::BesWinqAdxBrandBucketDict::V* dict_obj_ptr = NULL;
        if ((dict_obj_ptr = BesWinqAdxBrandBucketDict::seek((winq_adx_brand).c_str(), i)) != NULL){
            int adcpm_left = dict_obj_ptr->left();
            int adcpm_right = dict_obj_ptr->right();
            if (x >= adcpm_left && (x <= adcpm_right || adcpm_right == 0)){
                res = i;
                bucket_left = adcpm_left;
                bucket_right = adcpm_right;
                if (adcpm_right == 0){
                    bucket_right = soft_bucket_right_adcpm;
                }
                CDEBUG_LOG("x is [%d] res is [%d], bucket_left is [%d], bucket_right is [%d]",
                        x, res, bucket_left, bucket_right);
                break;
            }
        }
    }

    if (res < adv->winq_survival_model_res.size()) {
        qright = adv->winq_survival_model_res[res] * 1.0 / Q_FACTOR;
        if (res < 1){
            // 左边界处理
            qleft = 0;
        }else{
            // 其他
            qleft = adv->winq_survival_model_res[res - 1] * 1.0 / Q_FACTOR;
        }

        if (bucket_right > bucket_left){
            float q = qright + (x - bucket_right) * 1.0 / (bucket_right - bucket_left) * (qright - qleft);
            final_q = (uint32_t) (q * Q_FACTOR);
            final_q = min(max(final_q, 0), Q_FACTOR);
        }
        CDEBUG_LOG("final_q is [%u], qleft is [%f], qright is [%f]", final_q, qleft, qright);
    }

    return final_q;
}

int calc_online_profit(advt_data_t* adv_data, int cur_winq, float tac_ratio, float used_price_ratio, float used_adcpm_ratio) {
    uint64_t ori_adcpm = 0;
    uint64_t profit = 0;
    if (adv_data == NULL) {
        return 0;
    }

    // CPC广告
    if (adv_data->bid_type == CPC_BID_TYPE) {
        ori_adcpm = adv_data->price * adv_data->ctrq;
    }
    // OCPC广告
    if (adv_data->bid_type == OCPC_BID_TYPE && adv_data->ocpm_level == NO_OCPM_LEVEL) {
        ori_adcpm = adv_data->price * adv_data->ctrq;
    }
    // CPM广告
    if (adv_data->bid_type == CPM_BID_TYPE) {
        ori_adcpm = adv_data->price * (Q_FACTOR / 1000);
    }
    // OCPM广告
    if (adv_data->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv_data->charge_mode == 4) {
        ori_adcpm = adv_data->price * (Q_FACTOR / 1000);
    }

    uint64_t income = (uint64_t)(ori_adcpm * (cur_winq * 1.0 / Q_FACTOR) * used_price_ratio);
    uint64_t outcome = (uint64_t)(ori_adcpm * adv_data->ad_cpm_ratio * (cur_winq * 1.0 / Q_FACTOR) * tac_ratio * used_price_ratio * used_adcpm_ratio);
    if (income > outcome) {
        profit = income - outcome;
    }

    CDEBUG_LOG("calc_online_profit->adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
            "ad_cpm_ratio[%.4f], cur_winq[%u], used_price_ratio[%.4f], used_adcpm_ratio[%.4f], "
            "so get ori_adcpm[%lu], income[%lu], outcome[%lu], profit[%lu]",
            adv_data->user_id, adv_data->bid_type, adv_data->ocpc_level,
            adv_data->ocpm_level, adv_data->charge_mode,
            adv_data->ad_cpm_ratio(), cur_winq, used_price_ratio, used_adcpm_ratio, ori_adcpm, income, outcome, profit);
    
    // 落点winq_info
    adv_data->winq_info.appendf("_%.2f_%.2f_%lu_%lu_%lu", used_price_ratio, used_adcpm_ratio, income, outcome, profit);
    CDEBUG_LOG("adv[%u] winq_info[%s]", adv_data->user_id, adv_data->winq_info.c_str());

    if(g_switches_on(enable_winq_stra_profit)) {
        adv_data->winq_stra_profit.appendf("_%.2f_%.2f_%lu_%lu_%lu", used_price_ratio, used_adcpm_ratio, income, outcome, profit);
        CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv_data->user_id, adv_data->winq_stra_profit.c_str());
    }

    return profit;
}

int calc_online_profit_adjust(advt_data_t* adv_data, int cur_winq, float tac_ratio, float used_price_ratio, float used_adcpm_ratio, 
        float sprice_ratio, float adjust_ratio) 
{
    uint64_t ori_adcpm = 0;
    uint64_t profit = 0;
    uint64_t income = 0;
    uint64_t outcome = 0;
    if (adv_data == NULL) {
        return 0;
    }

    // CPC广告
    if (adv_data->bid_type == CPC_BID_TYPE) {
        ori_adcpm = adv_data->price * adv_data->ctrq;
    }
    // OCPC广告
    if (adv_data->bid_type == OCPC_BID_TYPE && adv_data->ocpm_level == NO_OCPM_LEVEL) {
        ori_adcpm = adv_data->price * adv_data->ctrq;
    }
    // CPM广告
    if (adv_data->bid_type == CPM_BID_TYPE) {
        ori_adcpm = adv_data->price * (Q_FACTOR / 1000);
    }
    // OCPM广告
    if (adv_data->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv_data->charge_mode == 4) {
        ori_adcpm = adv_data->price * (Q_FACTOR / 1000);
    }

    if (sprice_ratio > 0) {
        income = (uint64_t)(ori_adcpm * (cur_winq * 1.0 / Q_FACTOR) * adv_data->ad_cpm_ratio 
                * tac_ratio / sprice_ratio * used_price_ratio);
        outcome = (uint64_t)(ori_adcpm * (cur_winq * 1.0 / Q_FACTOR) * adv_data->ad_cpm_ratio 
                * tac_ratio * used_adcpm_ratio * used_price_ratio * adjust_ratio);
        if (income > outcome) {
            profit = income - outcome;
        }
    }

    CDEBUG_LOG("calc_online_profit_adjust->adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
            "ad_cpm_ratio[%.4f], cur_winq[%u], used_price_ratio[%.4f], used_adcpm_ratio[%.4f], "
            "tac_ratio[%.4f], sprice_ratio[%.4f], adjust_ratio[%.4f],"
            "so get ori_adcpm[%lu], income[%lu], outcome[%lu], profit[%lu]",
            adv_data->user_id, adv_data->bid_type, adv_data->ocpc_level,
            adv_data->ocpm_level, adv_data->charge_mode,
            adv_data->ad_cpm_ratio(), cur_winq, used_price_ratio, used_adcpm_ratio, 
            tac_ratio, sprice_ratio, adjust_ratio,
            ori_adcpm, income, outcome, profit);
    
    // 落点winq_info和winq_stra_profit
    adv_data->winq_info.appendf("@%.2f_%.2f_%u_%.2f_%.2f_%lu_%lu", used_price_ratio, used_adcpm_ratio, cur_winq, tac_ratio, sprice_ratio, income, outcome);
    adv_data->winq_stra_profit.appendf("@%.2f_%.2f_%u_%.2f_%.2f_%lu_%lu", used_price_ratio, used_adcpm_ratio, cur_winq, tac_ratio, sprice_ratio, income, outcome);

    return profit;
}

int get_posq_ue_adv_rank_pos_list(QueryContext* q_ctx, const PluginParams* params) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx is null or params is null");
    std::unordered_map<int, std::unordered_set<int>>& cur_posq_ue_candidate_rank_postep_list_map 
        = TD(q_ctx).cur_posq_ue_candidate_rank_postep_list_map;
    std::string rank_postep_list_str = params->posq_ue_rank_postep_list();
    int rank = 0;
    int ori_pos = 0;
    int postep = 0;
    int temp_vec_default_size = 8;

    //posq_ue use postep as style
    for (base::StringSplitter rank_postep_list_item(rank_postep_list_str.c_str(), ','); 
        rank_postep_list_item; ++rank_postep_list_item) {
        std::string rank_postep_list_item_str(rank_postep_list_item.field(), rank_postep_list_item.length());
        std::vector<std::string> temp_vec;
        temp_vec.reserve(temp_vec_default_size);
        for (base::StringSplitter rank_postep_item(rank_postep_list_item_str.c_str(), '_'); 
            rank_postep_item; ++rank_postep_item) { // rank_position
            std::string rank_postep_item_str(rank_postep_item.field(), rank_postep_item.length());
            temp_vec.emplace_back(rank_postep_item_str);
        }
        if (temp_vec.size() != 3) { // rank, position_step
            CWARNING_LOG("rank_postep_list_item_str[%s] error", rank_postep_list_item_str.c_str());
            continue;
        }

        try {
            rank = boost::lexical_cast<int>(temp_vec[0].c_str());
            ori_pos = boost::lexical_cast<int>(temp_vec[1].c_str());
            postep = boost::lexical_cast<int>(temp_vec[2].c_str());
        } catch (...) {
            CWARNING_LOG("rank[%d] ori_pos[%d] postep[%d] init error", 
                            rank, ori_pos, postep);
            continue;
        }
        CDEBUG_LOG("rank[%d], ori_pos[%d], postep[%d]", rank, ori_pos, postep);

        if (cur_posq_ue_candidate_rank_postep_list_map.find(rank) == cur_posq_ue_candidate_rank_postep_list_map.end()) {
            std::unordered_set<int> candidate_rank_postep_set;
            candidate_rank_postep_set.clear();
            cur_posq_ue_candidate_rank_postep_list_map[rank] = candidate_rank_postep_set;
        }
        cur_posq_ue_candidate_rank_postep_list_map[rank].insert(postep);
    }

    return 0;
}

int get_posq_eshow_adv_rank_pos_list(QueryContext* q_ctx, const PluginParams* params) {

    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx is null or params is null");
    std::unordered_map<int, std::unordered_set<int>>& cur_posq_eshow_candidate_rank_postep_list_map
        = TD(q_ctx).cur_posq_eshow_candidate_rank_postep_list_map;
    std::string rank_postep_list_str = params->posq_eshow_rank_postep_list();
    int rank = 0;
    int ori_pos = 0;
    int postep = 0;
    int temp_vec_default_size = 8;

    //posq_eshow use postep as style
    for (base::StringSplitter rank_postep_list_item(rank_postep_list_str.c_str(), ',');
        rank_postep_list_item; ++rank_postep_list_item) {
        std::string rank_postep_list_item_str(rank_postep_list_item.field(), rank_postep_list_item.length());
        std::vector<std::string> temp_vec;
        temp_vec.reserve(temp_vec_default_size);
        for (base::StringSplitter rank_postep_item(rank_postep_list_item_str.c_str(), '_');
            rank_postep_item; ++rank_postep_item) { // rank_position
            std::string rank_postep_item_str(rank_postep_item.field(), rank_postep_item.length());
            temp_vec.emplace_back(rank_postep_item_str);
        }
        if (temp_vec.size() != 3) { // rank, position_step
            CWARNING_LOG("rank_postep_list_item_str[%s] error", rank_postep_list_item_str.c_str());
            continue;
        }

        try {
            rank = boost::lexical_cast<int>(temp_vec[0].c_str());
            ori_pos = boost::lexical_cast<int>(temp_vec[1].c_str());
            postep = boost::lexical_cast<int>(temp_vec[2].c_str());
        } catch (...) {
            CWARNING_LOG("rank[%d] ori_pos[%d] postep[%d] init error",
                            rank, ori_pos, postep);
            continue;
        }
        CDEBUG_LOG("rank[%d], ori_pos[%d], postep[%d]", rank, ori_pos, postep);

        if (cur_posq_eshow_candidate_rank_postep_list_map.find(rank) == cur_posq_eshow_candidate_rank_postep_list_map.end()) {
            std::unordered_set<int> candidate_rank_postep_set;
            candidate_rank_postep_set.clear();
            cur_posq_eshow_candidate_rank_postep_list_map[rank] = candidate_rank_postep_set;
        }
        cur_posq_eshow_candidate_rank_postep_list_map[rank].insert(postep);
    }

    return 0;
}

char USER_TYPE_REFRESH_STATE_POSITION_RATIO[] = "user_type_refresh_state_position_ratio";
int get_user_type_refresh_state_position_ratio(
        QueryContext* q_ctx,
        const std::string& monitor_name,
        const std::string& second_monitor_name,
        uint32_t user_type,
        const std::string& user_value,
        int src_id,
        const std::string& refresh_state,
        int position,
        double& adjust_ratio_by_user_type) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    // 根据 用户类型-用户取值-流量场景-刷新场景-楼层, 查询调整大盘或楼层门槛的系数
    const feed::feedas::new_dict::z::UserTypeRefreshStatePositionRatio::V* adjust_ratio_item_ptr = NULL;
    if ((adjust_ratio_item_ptr = UserTypeRefreshStatePositionRatio::seek(user_type,
                user_value.c_str(), src_id, refresh_state.c_str(), position)) != NULL) {
        adjust_ratio_by_user_type = adjust_ratio_item_ptr->pos_ratio();
	    CDEBUG_LOG("hit user_type_refresh_state_position_ratio with user_type[%u], "\
                "user_value[%s], src_id[%d], refresh_state[%s], position[%u], and pos_ratio[%.2f]",
                user_type, user_value.c_str(), src_id, refresh_state.c_str(), position, adjust_ratio_by_user_type);
        ubmonitor::monitor_record_general_value(q_ctx, adjust_ratio_by_user_type,
                second_monitor_name.c_str(), monitor_name.c_str());
        return 0;
    }

    CDEBUG_LOG("not hit user_type_refresh_state_position_ratio with user_type[%u], "\
            "user_value[%s], src_id[%d], refresh_state[%s], position[%u]",
            user_type, user_value.c_str(), src_id, refresh_state.c_str(), position);

    return 1;
}

int get_user_type_pos_ratio_adjust_coe (
        QueryContext* q_ctx,
        int src_id,
        uint32_t position,
        double& user_type_pos_ratio_adjust_coe) {
    CHECK_STAT((q_ctx != NULL), -1 , "q_ctx is null");

    ThreadData& td = TD(q_ctx);

    UmsProcessQueryCtx* ums_ctx =
        dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    if (ums_ctx == NULL) {
        CWARNING_LOG( "UmsProcessQueryCtx is null");
        return -1;
    }
    const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();

    static const std::string monitor_name = "process_7to5";
    static const std::string second_monitor_name = "pos_ratio_taskuser";

    double adjust_pos_ratio_by_task_user = 1.0;
    int fun_ret = 1;

    //基于任务系统用户标识，调节楼层门槛
    fun_ret = get_user_type_refresh_state_position_ratio(q_ctx,
    	    monitor_name, second_monitor_name, LITE_TASKUSER_NEWUSER,
            ums_attr.lite_taskuser_is_active_df, src_id, td.aspreq_data.refresh_state,
            position, adjust_pos_ratio_by_task_user);
    if (fun_ret == 0) {
        user_type_pos_ratio_adjust_coe *= adjust_pos_ratio_by_task_user;
    } else if (fun_ret != 1) {
        CWARNING_LOG( "Search user_type_refresh_state_position_ratio error!");
    }

    CDEBUG_LOG("user_type_pos_ratio_adjust_coe[%.2f], adjust_pos_ratio_by_task_user[%.2f]",
            user_type_pos_ratio_adjust_coe, adjust_pos_ratio_by_task_user);

    //针对付费调起用户，调节楼层门槛
    if (g_switches_on(enable_parse_is_external_invoke)) {
        double adjust_pos_ratio_by_external_invoke = 1.0;
        static const std::string second_monitor_name_invoke = "pos_ratio_invoke";

        fun_ret = get_user_type_refresh_state_position_ratio(q_ctx,
                monitor_name, second_monitor_name_invoke, USER_GROWTH_DRAW,
                td.aspreq_data.is_external_invoke, src_id, td.aspreq_data.refresh_state,
                position, adjust_pos_ratio_by_external_invoke);

        if (fun_ret == 0) {
            user_type_pos_ratio_adjust_coe *= adjust_pos_ratio_by_external_invoke;
        } else if (fun_ret != 1) {
            CWARNING_LOG( "Search user_type_refresh_state_position_ratio error!");
        }
        CDEBUG_LOG("user_type_pos_ratio_adjust_coe[%.2f], adjust_pos_ratio_by_external_invoke[%.2f]",
                user_type_pos_ratio_adjust_coe, adjust_pos_ratio_by_external_invoke);

    }
    // monitor
    ubmonitor::monitor_record_general_value(q_ctx, user_type_pos_ratio_adjust_coe, "pos_ratio_user_type",
            "process_7to5");
    return 0;
}

// 利用active_level调整arpu_level
int adjust_arpu_level_by_active_level(
        QueryContext* q_ctx,
        const PositionParams* params,
        int& feed_charge_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int feed_active_level = td.feed_eshow_level;
    int arpu_after_decrease = 8;
    std::string arpu_after_decrease_by_active_level_str = params->arpu_after_decrease_by_active_level();
    std::vector<std::string> arpu_after_decrease_by_active_level_vec;
    CDEBUG_LOG("cur pos[%u] has set arpu_after_decrease_by_active_level_str[%s] and feed_active_level[%d]", 
            params->position(), arpu_after_decrease_by_active_level_str.c_str(), feed_active_level);
    
    string_split(arpu_after_decrease_by_active_level_vec, arpu_after_decrease_by_active_level_str.c_str(), ',');
    if (feed_active_level < 0 || feed_active_level >= arpu_after_decrease_by_active_level_vec.size()) {
        CWARNING_LOG("feed_active_level[%d] is invalid and arpu_after_decrease_by_active_level_vec size[%u]", 
                feed_active_level, arpu_after_decrease_by_active_level_vec.size());
        return -1;
    }

    // 解析当前active_level对应的调整后的arpu_level
    try {
        arpu_after_decrease = boost::lexical_cast<int>(
                arpu_after_decrease_by_active_level_vec[feed_active_level]);
        CDEBUG_LOG("feed_active_level[%d] is valid and get arpu_after_decrease[%d]", 
                feed_active_level, arpu_after_decrease);
    } catch (const boost::bad_lexical_cast &e) {
        CWARNING_LOG("exception:%s, feed_active_vec_str[%s]", 
                e.what(), arpu_after_decrease_by_active_level_vec[feed_active_level].c_str());
        return -1;
    }

    int feed_charge_level_adjust = std::min(feed_charge_level, arpu_after_decrease);
    CDEBUG_LOG("ori feed_charge_level[%d] arpu_after_decrease[%d] and feed_charge_level_adjust[%d]", 
            feed_charge_level, arpu_after_decrease, feed_charge_level_adjust);
    feed_charge_level = feed_charge_level_adjust;
    return 0;
}

// 加载arpu_level进位门槛系数
char POSITION_SHOW_RATIO_COE_BY_ARPU[] = "position_show_ratio_coe_by_arpu";
int get_position_posq_thr_coe_by_arpu_level(
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    std::string wildcard = "*";
    int src_id = td.aspreq_data.src_id[0];
    int refresh_ceiling_state = (int)td.aspreq_data.refresh_ceiling_state;
    std::string session_refresh = td.aspreq_data.session_refresh;
    uint32_t adv_position = params->position();
    int feed_charge_level = td.feed_charge_level;
    double position_ratio_coe = 1.0;
    
    // 利用active_level调整arpu_level    
    if (g_switches_on(enable_adjust_arpu_level_by_active_level)
            && params->has_arpu_after_decrease_by_active_level()) {
        adjust_arpu_level_by_active_level(q_ctx, params, feed_charge_level);
        td.feed_charge_level_adjust_by_active_level = feed_charge_level;
    }

    // 查询arpu_level对应的coe系数
    if (g_switches_on(adjust_pos_show_ratio_add_shoubai_version)) {
        int shoubai_version = 0;
        if (td.aspreq_data.baidulite == 1) {
            // 手百极速版 
            shoubai_version = 1;
        }
        // 低2位标识手百版本（主版本or极速版），高位标识src_id
        src_id = src_id * 100 + shoubai_version;
    }

    {
        const feed::feedas::new_dict::z::PositionShowRatioCoeByArpu::V* show_ratio_coe_item_ptr = NULL;
        if ((show_ratio_coe_item_ptr = PositionShowRatioCoeByArpu::seek(
                    src_id, refresh_ceiling_state, session_refresh.c_str(), adv_position,
                    feed_charge_level)) != NULL) {
            position_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
        } else if((show_ratio_coe_item_ptr = PositionShowRatioCoeByArpu::seek(
                    src_id, refresh_ceiling_state, wildcard.c_str(), adv_position,
                    feed_charge_level)) != NULL) {
            position_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
        }
    }

    // 根据 用户类型-流量场景-刷新场景, 调节楼层门槛
    double user_type_pos_ratio_adjust_coe = 1.0;
    if (g_switches_on(ums_add_lite_taskuser_newuser)) {
        get_user_type_pos_ratio_adjust_coe(q_ctx, src_id, adv_position, user_type_pos_ratio_adjust_coe);
        position_ratio_coe *= user_type_pos_ratio_adjust_coe;
    }

    // 记录分位置arpu_level_posq_thr_coe
    if (fabs(1 - position_ratio_coe) > 1e-5) {
        td.pos_arpu_level_posq_thr_coe_map[adv_position] = position_ratio_coe;
    }
    CDEBUG_LOG("srcid[%d] ceiling_state[%d] session_refresh[%s]"\
            " pos[%u] feed_charge_level[%d] position_ratio_coe[%0.2lf] refresh_state[%s]",
            src_id, refresh_ceiling_state, session_refresh.c_str(), adv_position,
            feed_charge_level, position_ratio_coe, td.aspreq_data.refresh_state);
    return 0;
}

// 加载city_level进位门槛系数
int get_position_posq_thr_coe_by_city_level(
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
    
    uint32_t adv_position = params->position();
    uint32_t city_level = 0;
    city_level = get_user_city_level(q_ctx);
    CDEBUG_LOG("cur city level[%u] in pos_thr_adjust", city_level);

    double city_level1_crt_ratio = 
            params->city_level1_crt_ratio() > 0 ? params->city_level1_crt_ratio() : 1.0;
    double city_level2_crt_ratio = 
            params->city_level2_crt_ratio() > 0 ? params->city_level2_crt_ratio() : 1.0;
    double city_level3_crt_ratio = 
            params->city_level3_crt_ratio() > 0 ? params->city_level3_crt_ratio() : 1.0;
    CDEBUG_LOG("cur position city_level_crt_ratio: [%0.3f], [%0.3f], [%0.3f]",
                     city_level1_crt_ratio, city_level2_crt_ratio, city_level3_crt_ratio);
    
    double city_level_posq_thr_coe = 1.0;
    switch (city_level) {
    case CITY_LEVEL1:
        city_level_posq_thr_coe = city_level1_crt_ratio;
        break;
    case CITY_LEVEL2:
        city_level_posq_thr_coe = city_level2_crt_ratio;
        break;
    case CITY_LEVEL3:
        city_level_posq_thr_coe = city_level3_crt_ratio;
        break;
    default:
        CDEBUG_LOG("pos posq and cpm not changed for unknow city level");
        break;
    }

    // 记录分位置city_level_posq_thr_coe
    if (fabs(1 - city_level_posq_thr_coe) > 1e-5) {
        td.pos_city_level_posq_thr_coe_map[adv_position] = city_level_posq_thr_coe;
    }

    CDEBUG_LOG("city_level adjust pos[%u] city_level[%u] posq_thr_coe[%0.2lf]",
            adv_position, city_level, city_level_posq_thr_coe);
    return 0;
}

// pv级位置准入控?? & 系数加载
int process_position_entry_control_by_pv_info(QueryContext* q_ctx, const PluginParams* params, uint32_t src_id) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx is null or params is null");
    std::string monitor_name = "process_7to5";

    TD(q_ctx).position_promotion_not_allowed_set.clear();
    // 根据刷新方式(上拉)与跨pv广告分布信息，对本次pv内的进楼位置进行准入控制
    // 包含部分特殊刷新方式的楼层准入控制判断 
    process_position_entry_control(q_ctx, params, TD(q_ctx).position_promotion_not_allowed_set);

    for (int idx = 0; idx < params->position_params_size(); ++idx) {
        const PositionParams& position_params = params->position_params(idx);
        uint32_t pro_position = position_params.position();
        
        // 填充rank_pos_params_map, 为final_rank_position_control使用
        if (g_switches_on(enable_final_rank_position_control)) {
            std::string src_rank_key = "";
            try{
                src_rank_key = boost::lexical_cast<std::string>(src_id) + "-" + boost::lexical_cast<std::string>(position_params.rank());

                if (TD(q_ctx).rank_pos_params_map.find(src_rank_key) == TD(q_ctx).rank_pos_params_map.end()) {
                    std::vector<const PositionParams*> pos_params_vec;
                    pos_params_vec.clear();
                    TD(q_ctx).rank_pos_params_map[src_rank_key] = pos_params_vec;
                }

                std::vector<const PositionParams*>& pos_params_vec = TD(q_ctx).rank_pos_params_map[src_rank_key];
                pos_params_vec.emplace_back(&position_params);
                CDEBUG_LOG("rank[%d] pos_params_vec size[%d] ori_pos_params_vec_size[%d]", position_params.rank(), pos_params_vec.size(), 
                        TD(q_ctx).rank_pos_params_map[src_rank_key].size());
            } catch (...) {
                CWARNING_LOG("src_id or rank error!");
            }
        }

        // 最大判断楼层跳??
        if (pro_position > params->position_pv_entry_control_max_pos()) {
            CDEBUG_LOG("pos[%u] pos_pv_entry_control_max_pos[%d] func break",
                   pro_position, params->position_pv_entry_control_max_pos());
            if (g_switches_on(enable_final_rank_position_control_fix)) {
                CDEBUG_LOG("pos[%u] final_rank_position_control_fix func continue",
                        pro_position);
                continue;
            }
            break;
        }

        // 加载arpu_level和city_level楼层位置调整系数
        if (g_switches_on(position_posq_and_cpm_thr_by_arpu_and_city_update)) {
            // 加载arpu_level进位门槛系数
            get_position_posq_thr_coe_by_arpu_level(q_ctx, &position_params);
            // 加载city_level进位门槛系数
            get_position_posq_thr_coe_by_city_level(q_ctx, &position_params);
        }

    }

    return 0;
}

uint32_t get_dynamic_vcg_zero_minbid_price(advt_data_t* cur_adv)
{
    uint32_t vcg_price = 0;
    if (cur_adv == NULL) {
        CDEBUG_LOG("cur_adv is NULL");
        return vcg_price;
    }

    vcg_price = cur_adv->minbid;
    cur_adv->is_ori_vcg_price_zero = true;

    CDEBUG_LOG("min_bid price: winfoid=%lu minbid=%u vcg_price=%u is_ori_vcg_price_zero=%u",
        cur_adv->winfo_id, cur_adv->minbid, vcg_price, cur_adv->is_ori_vcg_price_zero);

    return vcg_price;
}

uint32_t get_dynamic_vcg_zero_mincpm_price_for_cpm_adv(advt_data_t* cur_adv)
{
    uint32_t vcg_price = 0;
    if (cur_adv == NULL) {
        CDEBUG_LOG("cur_adv is NULL");
        return vcg_price;
    }

    vcg_price = (uint32_t)(cur_adv->mincpm / (Q_FACTOR / 10000) + 0.5);
    cur_adv->is_ori_vcg_price_zero = true;

    CDEBUG_LOG("cpm_adv min_cpm price: winfoid=%lu mincpm=%0.1f "
        "vcg_price=%u is_ori_vcg_price_zero=%u",
        cur_adv->winfo_id, cur_adv->mincpm, vcg_price, cur_adv->is_ori_vcg_price_zero);

    return vcg_price;
}


void bank_accont_adjust_price(advt_data_t *cur_adv) {
    if (cur_adv == NULL) {
        return;
    }
    cur_adv->price_before_bank_accont = cur_adv->price;
    if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_PRICE_MODE) {
        if (!g_switches_on(fix_bank_accont2)) {
            uint32_t accont_price = cur_adv->price * 1.3;  
            cur_adv->price = cur_adv->bid > accont_price ? accont_price : cur_adv->bid;
        }
        if (g_switches_on(fix_bank_accont)) {
            cur_adv->price = cur_adv->price * 1.3;
        }
        CDEBUG_LOG("adv[%lu] bid[%u] price[%u]", cur_adv->unit_id, cur_adv->bid(), cur_adv->price());
        // add new accle way for bank account to replace old way
        if (g_switches_on(enable_delta_price_bank_account) && !g_switches_on(fix_bank_accont)) {
            cur_adv->price += cur_adv->bank_account_delta_price;
            CDEBUG_LOG("accel_price_mode adv[%lu] unitid[%lu] price_adjust_mode[%u] "
                    "price_before_bank_accont[%u] bank_account_delta_price[%u] price[%u]", 
                    cur_adv->idea_id, cur_adv->unit_id, cur_adv->price_adjust_mode, 
                    cur_adv->price_before_bank_accont, cur_adv->bank_account_delta_price, cur_adv->price());
            uint32_t maximun_price_after_bank_account = std::max(static_cast<uint32_t>(cur_adv->ocpc_bid * 0.8), 
                static_cast<uint32_t>(cur_adv->deep_ocpc_bid * 0.8));
            if (cur_adv->price > maximun_price_after_bank_account) {
                cur_adv->price = std::max(cur_adv->price_before_bank_accont, maximun_price_after_bank_account);
                CDEBUG_LOG("accel_price_mode adv[%lu] unitid[%lu] price_adjust_mode[%u] "
                        "price[%u] gt maximun_price_after_bank_account[%u] and ocpc_bid[%u] deep_ocpc_bid[%u]", 
                        cur_adv->idea_id, cur_adv->unit_id, cur_adv->price_adjust_mode, cur_adv->price(), 
                        maximun_price_after_bank_account, cur_adv->ocpc_bid, cur_adv->deep_ocpc_bid);
            }
        }
    }
    if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOW_PRICE_MODE) {
        // add switch for ori slowdown way
        if (!g_switches_on(enable_close_bank_account_ori_slowdown_way)) {
            cur_adv->price = cur_adv->price * 0.1;
            CDEBUG_LOG("adv[%lu] bid[%u] price[%u]", cur_adv->unit_id, cur_adv->bid(), cur_adv->price());
        }
        // add new slowdown way for bank account to replace the old one
        if (g_switches_on(enable_delta_price_bank_account) && g_switches_on(enable_close_bank_account_ori_slowdown_way)) {
            if (cur_adv->price <= cur_adv->bank_account_delta_price) {
                cur_adv->price = cur_adv->price * 0.1;
                CDEBUG_LOG("slow_price_mode adv[%lu] unitid[%lu] price_adjust_mode[%u] "
                        "price_before_bank_accont[%u] le bank_account_delta_price[%u] price[%u]", 
                        cur_adv->idea_id, cur_adv->unit_id, cur_adv->price_adjust_mode, 
                        cur_adv->price_before_bank_accont, cur_adv->bank_account_delta_price, cur_adv->price());
            } else {
                cur_adv->price -= cur_adv->bank_account_delta_price;
                CDEBUG_LOG("slow_price_mode adv[%lu] unitid[%lu] price_adjust_mode[%u] "
                        "price_before_bank_accont[%u] gt bank_account_delta_price[%u] price[%u]", 
                        cur_adv->idea_id, cur_adv->unit_id, cur_adv->price_adjust_mode, 
                        cur_adv->price_before_bank_accont, cur_adv->bank_account_delta_price, cur_adv->price());
            }
        }
    }
    CDEBUG_LOG("adv[%lu] price_before_bank_accont[%u] price[%u]", cur_adv->unit_id, cur_adv->price_before_bank_accont, cur_adv->price());
}

int usq_calc_adv_price(adv_list_t* advlist, uint32_t vcg_adv_num, 
        uint32_t rank_num, const std::vector<float> ctrq_decay_ratio_vec, 
        const std::vector<float> ctrq_decay_ratio_vec_ocpc, uint32_t ctrq_decay_ratio_offset)
{
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    float vcg_ctrq_rank1_to_rank2_ratio = 0;
    float vcg_ctrq_rank2_to_rank3_ratio = 0;
    float vcg_ctrq_rank_default_ratio = 0;

    if (ctrq_decay_ratio_vec.size() >= 3) {
        vcg_ctrq_rank1_to_rank2_ratio = ctrq_decay_ratio_vec[0];
        vcg_ctrq_rank2_to_rank3_ratio = ctrq_decay_ratio_vec[1];
        vcg_ctrq_rank_default_ratio = ctrq_decay_ratio_vec[2];
    }

    uint32_t adv_num = advlist->size();
    iterator iter = advlist->begin();
    iterator next_iter = advlist->begin();
    iterator next_next_iter = advlist->begin();
    next_next_iter++;

    //按照vcg公式进行计费
    uint32_t i = 0;
    for (; iter != advlist->end() && i < adv_num; iter++, i++) {
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv != nullptr, -1, "cur_adv nullptr");
        if (cur_adv->ocpc_level == OCPC_SECOND_LEVEL) {
            vcg_ctrq_rank1_to_rank2_ratio = ctrq_decay_ratio_vec_ocpc[0];
            vcg_ctrq_rank2_to_rank3_ratio = ctrq_decay_ratio_vec_ocpc[1];
            vcg_ctrq_rank_default_ratio = ctrq_decay_ratio_vec_ocpc[2];
        } else {
            vcg_ctrq_rank1_to_rank2_ratio = ctrq_decay_ratio_vec[0];
            vcg_ctrq_rank2_to_rank3_ratio = ctrq_decay_ratio_vec[1];
            vcg_ctrq_rank_default_ratio = ctrq_decay_ratio_vec[2];
        }
        double ctrq_decay_ratio = 0.0;
        uint32_t vcg_price = 0;
        
        //按位次取点击率衰减因??
        if (i + ctrq_decay_ratio_offset == 0) {
            ctrq_decay_ratio = vcg_ctrq_rank1_to_rank2_ratio;
        } else if (i + ctrq_decay_ratio_offset == 1) {
            ctrq_decay_ratio = vcg_ctrq_rank2_to_rank3_ratio;
        } else {
            ctrq_decay_ratio = vcg_ctrq_rank_default_ratio;
        }

        //进行vcg计费的广??
        if (vcg_adv_num >= 1 && i <= vcg_adv_num - 1) {
            advt_data_t* next_adv = *(++next_iter);;
            if (g_switches_on(fix_pointer_problem)) {
                if (next_adv == NULL) {
                    CFATAL_LOG("next adv is null");
                    return 0;
                }
            }
            if (adv_num <= rank_num && i == (adv_num - 2)) { 
                CDEBUG_LOG("vcg_price (adv_num <=rank_num and the last but one adv):"
                        " winfoid=%lu rank=%d ctrq_decay_ratio=%f",
                        cur_adv->winfo_id, i, ctrq_decay_ratio);
            } else if (adv_num > rank_num && i == (rank_num -1)) {
                CDEBUG_LOG("vcg_price (adv_num > rank_num and the last adv):"   
                        " winfoid=%lu rank=%d ctrq_decay_ratio=%f",
                        cur_adv->winfo_id, i, ctrq_decay_ratio);
            } else {
                advt_data_t* next_next_adv = *(++next_next_iter);
                if (g_switches_on(fix_pointer_problem)) {
                    if (next_next_adv == NULL) {
                        CFATAL_LOG("next next adv is null");
                        return 0;
                    }
                }
                CDEBUG_LOG("vcg_price(other): winfoid=%lu rank=%d ctrq_decay_ratio=%f",
                        cur_adv->winfo_id, i, ctrq_decay_ratio);
            }

            if (cur_adv->bid_type == CPM_BID_TYPE) {
                vcg_price = 0;
                cur_adv->is_ori_price_negative = true;
                CDEBUG_LOG("winfoid=%lu is_ori_price_negative=%d",
                        cur_adv->winfo_id, cur_adv->is_ori_price_negative);
            } else {
                CFATAL_LOG("ubmq is disabled");
                return -1;
            }
            cur_adv->gsp_score = 0;
            cur_adv->loss_score = 0;
            cur_adv->ctrq_decay_ratio = ctrq_decay_ratio; 
        } else {
            if (cur_adv->bid_type == CPM_BID_TYPE) {
                vcg_price = get_dynamic_vcg_zero_mincpm_price_for_cpm_adv(cur_adv); 
                CDEBUG_LOG("cpm_adv min_cpm price: winfoid=%lu rank=%u mincpm=%0.1f vcg_price=%u",
                    cur_adv->winfo_id, i, cur_adv->mincpm, vcg_price);
            } else {
                vcg_price = get_dynamic_vcg_zero_minbid_price(cur_adv); 
                CDEBUG_LOG("min_bid price: winfoid=%lu rank=%d minbid=%u vcg_price=%u",
                    cur_adv->winfo_id, i, cur_adv->minbid, vcg_price);
            }
        }

        cur_adv->price = vcg_price;
        CDEBUG_LOG("final vcg_price: winfoid=%lu rank=%d minbid=%u price=%u vcg_price=%u",
            cur_adv->winfo_id, i, cur_adv->minbid, cur_adv->price(), vcg_price);
        
        //price边界检??
        verify_price_boundary(cur_adv);
    }

    return 0;
}

int verify_price_boundary(advt_data_t* cur_adv)
{
    if (cur_adv == NULL) {
        CDEBUG_LOG("cur_adv is NULL");
        return -1;
    }

    float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 : 
                                            PD()->global_params_conf->reshow_bid_ratio();
    if (cur_adv->is_fixed_reshow_bid) {
        cur_adv->bid = cur_adv->reshow_ori_bid;
        cur_adv->pricesort_score = cur_adv->ori_pricesort_score;
        CDEBUG_LOG("ubmq_price reshow adv[%u] restore bid[%u] and pricesort_score[%lu]",
                cur_adv->user_id, cur_adv->bid(), cur_adv->pricesort_score);
    }

    
    if (cur_adv->bid_type == CPM_BID_TYPE) {
        if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL &&  
                   g_switches_on(ocpc_reshow) && cur_adv->is_reshow_bid_adjust &&
                   cur_adv->price > (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000) / reshow_bid_ratio)) {
            cur_adv->price = (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000));
            cur_adv->charge_method = CPM_ADV_CPM_PRICE;
            CDEBUG_LOG("reshow cpm_adv[%lu] and ocpc_second_level calc price[%u] for CPM_ADV_CPM_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        } else if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                cur_adv->price > (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000))) {
            cur_adv->price = (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000));
            cur_adv->charge_method = CPM_ADV_CPM_PRICE;
            CDEBUG_LOG("cpm_adv[%lu] and ocpc_second_level calc price[%u] for CPM_ADV_CPM_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        } else if (cur_adv->ocpm_level != FROM_OCPC_SECOND_LEVEL 
                && cur_adv->price > cur_adv->bid) {
            cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
            cur_adv->charge_method = CPM_ADV_CPM_PRICE;
            CDEBUG_LOG("cpm_adv[%lu] cal price[%u] for CPM_ADV_CPM_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        } else {
            if (cur_adv->is_ori_vcg_price_zero == true) {
                cur_adv->charge_method = CPM_ADV_MINCPM_PRICE;
                CDEBUG_LOG("cpm_adv[%lu] cal price[%u] for CPM_ADV_MINCPM_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            } else {
                cur_adv->charge_method = CPM_ADV_PRICE;
                CDEBUG_LOG("cpm_adv[%lu] cal price[%u] for CPM_ADV_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            }
        } 
    } else {
        if (cur_adv->price < cur_adv->minbid) { //按minbid计费
            cur_adv->price = cur_adv->minbid;
            if (cur_adv->minbid == cur_adv->url_minbid) {
                cur_adv->charge_method = URL_MINBID_PRICE;
            } else if (cur_adv->minbid == 0) { // tbd
                cur_adv->charge_method = CLKQ_MINBID_PRICE;
            } else {
                cur_adv->charge_method = MINBID_PRICE;
            }
            CDEBUG_LOG("price less than minbid");
        } else if (g_switches_on(ocpc_click_mt) 
                && cur_adv->ocpc_click_mode == OCPC_CLICK_MODE_MT
                && cur_adv->price > cur_adv->ocpc_click_mt_cut_price_bid) {  //oCPC点击出价
            cur_adv->price = cur_adv->ocpc_click_mt_cut_price_bid;
            cur_adv->charge_method = OCPC_CLICK_BID_PRICE;
            CDEBUG_LOG("price more than ecpc_auto_bid");
        } else if (g_switches_on(ocpc_reshow) 
                && cur_adv->is_reshow_bid_adjust
                && cur_adv->price > cur_adv->bid / reshow_bid_ratio) {
                cur_adv->ocpc_ori_price = cur_adv->price;
                cur_adv->price = cur_adv->bid / reshow_bid_ratio;
                cur_adv->charge_method = OCPC_SECOND_LEVEL_BID;
                CDEBUG_LOG("OCPC_RESHOW_BID_ADJUST price[%u] more than ori_bid[%u]",
                        cur_adv->ocpc_ori_price,
                        cur_adv->ori_bid);
        } else if (!(cur_adv->ocpc_level == OCPC_SECOND_LEVEL && cur_adv->bid_type == OCPC_BID_TYPE)
                && (!g_switches_on(ocpc_click_mt) || cur_adv->ocpc_click_mode != OCPC_CLICK_MODE_MT)
                && cur_adv->price > cur_adv->ori_bid) {  // OCPC开关开 + 非OCPC_SECOND_LEVEL 按ori_bid计费
            cur_adv->ocpc_ori_price = cur_adv->price;
            cur_adv->price = cur_adv->ori_bid;
            cur_adv->charge_method = ORI_BID_PRICE;
            CDEBUG_LOG("price more than ori_bid");
        } else if (cur_adv->price == cur_adv->minbid
                && cur_adv->is_ori_vcg_price_zero == true){  //vcg_price??0，所以按照minbid计费
            if (cur_adv->minbid == cur_adv->url_minbid) {
                cur_adv->charge_method = VCG_ZERO_URL_MINBID_PRICE;
                CDEBUG_LOG("price is VCG_ZERO_URL_MINBID_PRICE");
            } else if (cur_adv->minbid == 0) { // tbd
                cur_adv->charge_method = VCG_ZERO_CLKQ_MINBID_PRICE;
                CDEBUG_LOG("price is VCG_ZERO_CLKQ_MINBID_PRICE");
            } else { 
                cur_adv->charge_method = VCG_ZERO_MINBID_PRICE;
            }
            CDEBUG_LOG("vcg_price is minbid");
        } else { //vcg 正常计费
            cur_adv->charge_method = VCG_PRICE;
            CDEBUG_LOG("final price is vcg_price");
        }

        CDEBUG_LOG("adv[%lu] price[%u] for charge_method[%u]",
                cur_adv->idea_id, cur_adv->price(), cur_adv->charge_method);
    }

    return 0;
}

int calc_mincpm_price(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    // seek mincpm
    uint32_t rank = 1;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter, rank++) {
        advt_data_t* adv = *iter;
        uint32_t mincpm_price = 0;
        uint32_t position_mincpm_price = 0;
        uint32_t rigq_mincpm_price = 0;
        if (adv->bid_type == CPM_BID_TYPE) {
            mincpm_price = static_cast<uint32_t>(adv->mincpm / (Q_FACTOR / 10000) + 0.5);
            if (g_switches_on(position_7to5_mincpm_price)) {
                position_mincpm_price = 
                    static_cast<uint32_t>(adv->position_change_mincpm / (Q_FACTOR / 10000) + 0.5);
            }
        } else if (adv->pricesort_q != 0) {
            mincpm_price = static_cast<uint32_t>(adv->mincpm / adv->pricesort_q + 0.5);
            if (g_switches_on(position_7to5_mincpm_price)) {
                position_mincpm_price =
                    static_cast<uint32_t>(adv->position_change_mincpm / adv->pricesort_q + 0.5);
            }
            if (g_switches_on(rigq_cpm_thr)) {
                rigq_mincpm_price =
                    static_cast<uint32_t>(adv->rigq_mincpm_thr / adv->pricesort_q + 0.5);
            }
        } else if (adv->ctrq != 0) {
            mincpm_price = static_cast<uint32_t>(adv->mincpm / adv->ctrq + 0.5);
            if (g_switches_on(position_7to5_mincpm_price)) {
                position_mincpm_price =
                    static_cast<uint32_t>(adv->position_change_mincpm / adv->ctrq + 0.5);
            }
            if (g_switches_on(rigq_cpm_thr)) {
                rigq_mincpm_price =
                    static_cast<uint32_t>(adv->rigq_mincpm_thr / adv->pricesort_q + 0.5);
            }
        }

        CDEBUG_LOG("adv[%lu], mincpm[%0.1f], ctrq[%u], pricesort_q[%lu],"
                        "mincpm_price[%u], position_mincpm_price[%u], rigq_mincpm_price[%u]",
                   adv->idea_id, adv->mincpm, adv->ctrq, adv->pricesort_q, 
                   mincpm_price, position_mincpm_price, rigq_mincpm_price);

        if (mincpm_price > adv->price) {
            adv->price = mincpm_price;
            adv->charge_method = MINCPM_PRICE;
            CDEBUG_LOG("adv[%lu] calc price[%u] for MINCPM_PRICE", adv->idea_id, adv->price());
        }

        // only for rank = 1
        if (position_mincpm_price > adv->price &&
                g_switches_on(position_7to5_mincpm_price) &&
                adv->position_change_reason > 0 &&
                (rank == 1)) {
            adv->price = position_mincpm_price;
            adv->charge_method = POSITION_MINCPM_PRICE;
            CDEBUG_LOG("adv[%lu] calc price[%u] for POSITION_MINCPM_PRICE",
                adv->idea_id, adv->price());
        }

        // rigq mincpm price
        if (rigq_mincpm_price > adv->price && g_switches_on(rigq_cpm_thr)) {
            adv->price = rigq_mincpm_price;
            adv->charge_method = RIGQ_MINCPM_PRICE;
            CDEBUG_LOG("adv[%lu] calc price[%u] for RIGQ_MINCPM_PRICE",
                adv->idea_id, adv->price());
        }

        if (g_switches_on(ocpc_click_mt) && 
                        adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) {
            if (adv->price > adv->ocpc_click_mt_cut_price_bid) {
                adv->price = adv->ocpc_click_mt_cut_price_bid;
                adv->charge_method = OCPC_CLICK_BID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for OCPC_CLICK_BID_PRICE",
                    adv->idea_id, adv->price());
            }
            continue;
        }

        float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 :
                                            PD()->global_params_conf->reshow_bid_ratio();
        if (adv->is_fixed_reshow_bid) {
            adv->bid = adv->reshow_ori_bid;
            adv->pricesort_score = adv->ori_pricesort_score;
            CDEBUG_LOG("reshow adv[%u] restore bid[%u] and pricesort_score[%lu]",
                    adv->user_id, adv->bid(), adv->pricesort_score);
        }
        if (g_switches_on(ocpc_reshow) && adv->is_reshow_bid_adjust &&
            adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->bid_type == CPM_BID_TYPE) {
                if (adv->price > (uint32_t)(adv->pricesort_score / (Q_FACTOR / 10000) / reshow_bid_ratio)) {
                    adv->charge_method = CPM_ADV_CPM_PRICE;
                    adv->price = (uint32_t)(adv->pricesort_score / (Q_FACTOR / 10000) / reshow_bid_ratio);
                    CDEBUG_LOG("reshow cpm_adv[%lu] from ocpc_second_level calc price[%u] "
                            "for CPM_ADV_CPM_PRICE", adv->idea_id, adv->price());
                }
        } else if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->bid_type == CPM_BID_TYPE) {
            if (adv->price > (uint32_t)(adv->pricesort_score / (Q_FACTOR / 10000))) {
                adv->charge_method = CPM_ADV_CPM_PRICE;
                adv->price = (uint32_t)(adv->pricesort_score / (Q_FACTOR / 10000));
                CDEBUG_LOG("cpm_adv[%lu] from ocpc_second_level calc price[%u] "
                        "for CPM_ADV_CPM_PRICE", adv->idea_id, adv->price());
            }
        } else {
            if (adv->price > adv->bid) {
                if (adv->bid_type == CPM_BID_TYPE) {
                    adv->charge_method = CPM_ADV_CPM_PRICE;
                    adv->price = static_cast<uint32_t>(adv->bid);
                    CDEBUG_LOG("cpm_adv[%lu] calc price[%u] for CPM_ADV_CPM_PRICE", 
                            adv->idea_id, adv->price());
                } else {
                    adv->charge_method = BID_PRICE;
                    adv->price = static_cast<uint32_t>(adv->bid);
                    CDEBUG_LOG("adv[%lu] calc price[%u] for BID_PRICE", 
                            adv->idea_id, adv->price());
                }
            }
            if (g_switches_on(ocpc_reshow) && adv->is_reshow_bid_adjust && 
                adv->price > adv->bid / reshow_bid_ratio) {
                adv->price = (uint32_t)(adv->bid / reshow_bid_ratio);
                CDEBUG_LOG("reshow adv[%lu] calc price[%u] for BID_PRICE", adv->idea_id, adv->price());
            }
        }

        ubmonitor::monitor_record_general_value(q_ctx, adv->price, "candidate_ad_price", "candidate_indicators");
        td.candidate_price.emplace_back(adv->price);
    }
    return 0;
}

int ocpc_price_adjust(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            double ocpc_price_ratio = 1.0;
            if (NULL != get_params_by_match_type(params, adv->match_type)) {
                if (get_params_by_match_type(params, adv->match_type)->ocpc_price_ratio() > 0) {
                    ocpc_price_ratio = 
                            get_params_by_match_type(params, adv->match_type)->ocpc_price_ratio();
                    CDEBUG_LOG("seek adv[%lu] seek ocpc_price_ratio[%0.1f] by match_type[%u]",
                            adv->idea_id, ocpc_price_ratio, adv->match_type);
                }
            } else {
                if (params->ocpc_price_ratio() > 0) {
                    ocpc_price_ratio = params->ocpc_price_ratio();
                    CDEBUG_LOG("seek adv[%lu] seek ocpc_price_ratio[%0.1f] by default",
                            adv->idea_id, ocpc_price_ratio);
                }
            }
            uint32_t new_price = 0;
            new_price = static_cast<uint32_t>(adv->price * ocpc_price_ratio + 0.5);
            CDEBUG_LOG("adv[%lu] ocpc_new_price[%u] for initial_price[%u]",
                    adv->idea_id, new_price, adv->price());
            if (new_price > adv->bid) {
                new_price = adv->bid;
                adv->charge_method = OCPC_SECOND_LEVEL_BID;
            } else if (new_price < adv->minbid) {
                new_price = adv->minbid;
                if (adv->minbid == adv->url_minbid) {
                    adv->charge_method = URL_MINBID_PRICE;
                } else if (adv->minbid == 0) { // tbd
                    adv->charge_method = CLKQ_MINBID_PRICE;
                } else {
                    adv->charge_method = MINBID_PRICE;
                }
            }
            adv->price = new_price;
            CDEBUG_LOG("adv[%lu] ocpc_price_adjust[%u] for charge_method[%u]",
                    adv->idea_id, adv->price(), adv->charge_method);
        }
    }

    return 0;
}

void reset_q(advt_data_t *adv) {
    CDEBUG_LOG("adv[%lu] proq_ori_ctrq[%u], ctrq[%u], roiq[%u], proq_ori_roiq[%u]",
            adv->idea_id, adv->proq_ori_ctrq, adv->ctrq, adv->roiq, adv->proq_ori_roiq);
    adv->ctrq = adv->proq_ori_ctrq;
    adv->roiq = adv->proq_ori_roiq;
    CDEBUG_LOG("adv[%lu] proq_ori_ctrq[%u], ctrq[%u], roiq[%u], proq_ori_roiq[%u]",
            adv->idea_id, adv->proq_ori_ctrq, adv->ctrq, adv->roiq, adv->proq_ori_roiq);
}

bool rank_control(
        QueryContext* q_ctx,
        const PluginParams* params,
        advt_data_t* adv, 
        uint32_t src_id, 
        aspreq_data_t& aspreq_data, 
        uint32_t rank) {
    CHECK_STAT((q_ctx != NULL), false, "q_ctx is null");
    CHECK_STAT((adv != NULL), false, "adv is null");

    // 基于刷新方式与刷次的rank控制
    if (hit_refresh_state_count_blk(adv, src_id, aspreq_data, rank)) {
        CDEBUG_LOG("adv[%lu] hit refresh_state_count_blk", adv->idea_id);
        if (g_switches_on(enable_whitelist_in_rank_control) &&
                is_hit_whitelist_in_rank_control(adv, src_id, q_ctx, rank)) {
            if (aspreq_data.baidulite == 1) {
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_pro_after_hit_rank_blk", "process_7to5_lite");    
            } else {
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_pro_after_hit_rank_blk", "process_7to5");    
            }
            CDEBUG_LOG("adv[%lu] hit refresh_state_count_blk firse but then hit whitelist in rank_control", adv->idea_id);
        } else {
            if (aspreq_data.baidulite == 1) {
                ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_pro_after_hit_rank_blk", "process_7to5_lite");    
            } else {
                ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_pro_after_hit_rank_blk", "process_7to5");    
            }
            if (g_switches_on(add_rank_control_adv_num_monitor)) {
                if (aspreq_data.baidulite == 1) {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, "rank_control_adv_num", "process_7to5_lite");    
                } else {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, "rank_control_adv_num", "process_7to5");    
                }
            }
            CDEBUG_LOG("adv[%lu] not hit refresh_state_count_blk firse after hit whitelist in rank_control", adv->idea_id);
            return true;
        }
    }

    // 基于广告风险的rank控制
    if (g_switches_on(enable_risk_floor_control) && 
            adv_risk_floor_control(adv, adv->floor_limit, rank)) {
        CDEBUG_LOG("adv[%lu] risk_val[%d] need to control for rank[%u]", 
                adv->idea_id, adv->floor_limit, rank);
        if (g_switches_on(add_rank_control_adv_num_monitor)) {
            if (aspreq_data.baidulite == 1) {
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "rank_control_adv_num", "process_7to5_lite");    
            } else {
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "rank_control_adv_num", "process_7to5");    
            }
        }
        return true;
    }

    if (g_switches_on(add_rank_control_adv_num_monitor)) {
        if (aspreq_data.baidulite == 1) {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "rank_control_adv_num", "process_7to5_lite");    
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "rank_control_adv_num", "process_7to5");    
        }
    }

    return false;
}

bool compare_by_boost_cpm_for_sort(advt_data_t* const & left, advt_data_t* const & right) {
    // boost_cpm_for_sort from high to low
    if (left->boost_cpm_for_sort != right->boost_cpm_for_sort) {
        return left->boost_cpm_for_sort > right->boost_cpm_for_sort;
    }
    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id; 
    }
    return false;
}

int set_adv_list_rank(adv_list_t* advlist, int rank)
{    
    CHECK_STAT(advlist != NULL, -1, "advlist is NULL");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv != NULL, -1, "cur_adv is NULL");
        cur_adv->rank = rank;
    }
    return 0;
}

int gen_probs_for_positions(QueryContext* q_ctx, const PluginParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int position = -1;
    double prob = 0.0;
    for (int idx_pos = 0; idx_pos < params->position_params_size(); ++idx_pos) {
        const PositionParams& position_params = params->position_params(idx_pos);
        position = (int)position_params.position();
        prob = uniform();
        if (FLAGS_bda_test) {
            prob = 0.65;    
        }
        td.position_prob_map[position] = prob;
        CDEBUG_LOG("generate prob[%f] for position[%d]", prob, position);
    }

    return 0;
}

int add_video_notice_log_ubmq(
        QueryContext* q_ctx,
        adv_list_t* advlist) {
    float ubmq_before = 0;
    float ubmq_before_vertical = 0;
    for (auto iter=advlist->begin(); iter != advlist->end(); iter++) {
        advt_data_t* adv = *iter;
        if (is_video_mtid(adv->mt_id)) {
            if (is_vertical_video_mt(adv->mt_id)) {
                ubmq_before_vertical += 1;
            }
            ubmq_before += 1;
        }
    }

    ubmonitor::monitor_record_general_value(q_ctx, ubmq_before,
            "ubmq_before", "video_funnnel_info");
    ubmonitor::monitor_record_general_value(q_ctx, ubmq_before_vertical,
            "ubmq_before_vertical", "video_funnnel_info");
    
    CDEBUG_LOG("video_funnel_info notice ubmq_log %f|%f", ubmq_before, ubmq_before_vertical);

    return 0;
}

//在ubmq_revise阶段设置adv的idea_gr_position_whitelist
int process_idea_gr_position_whitelist_for_ubmq_revise(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist,
        std::string monitor_name) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    // 本次pv内的禁止进楼的楼层位??
    std::set<uint32_t>& position_promotion_not_allowed_set = TD(q_ctx).position_promotion_not_allowed_set;

    // 遍历楼层和广告队列得到adv的可进楼??
    for (int i = 0; i < params->position_params_size(); ++i) {
        const PositionParams& position_params = params->position_params(i);
        uint32_t target_position = position_params.position();
        // 楼层若存在于position_promotion_not_allowed_set中，则不进入进位判断逻辑
        if (position_promotion_not_allowed_set.find(target_position) 
                != position_promotion_not_allowed_set.end()) {
            CDEBUG_LOG("position_entry_control floor[%u] not allowed", target_position);
            continue;
        }

        uint32_t rank = position_params.rank();
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            // 根据pos_show_ratio判断当前pv内adv是否进到当前楼层
            TD(q_ctx).pos_show_ratio_thr = 1.0;
            // 基于（下拉）刷新方式 & 刷次对楼层展现比??&进位门槛进行调整
            dynamic_pos_control_by_special_refresh_state_and_refresh_num(q_ctx, params, &position_params);
            // 基于楼层展现比例限制的进位准入控制，根据参数配置??5楼以后可以不??
            if (is_stop_promotion_with_pos_show_ratio_thr(q_ctx, params, &position_params, (*iter), monitor_name)) {
                CDEBUG_LOG("cur floor[%u] promote failed by pos_show_ratio", target_position);
                continue;
            }
            // 如果不满足进位基本条件，不进位，14楼以后可以配置不??
            if (pro_pos_condition(q_ctx, params, &position_params, iter, rank, monitor_name)) {
                (*iter)->idea_gr_position_whitelist.push_back(static_cast<int32_t>(target_position));
                CDEBUG_LOG("adv[%lu] add pos[%u] in gr position whitelist",
                        (*iter)->idea_id, target_position);
            }
        }
    }
    return 0;
}

// 记录广告的rank黑名单，在nar模块使用
int process_record_idea_rank_blklist_for_nar (
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        adv_list_t* advlist,
        int src_id) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((plugin_params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int max_limit_rank = plugin_params->nar_rank_blklist_max_limit_rank(); // 最大判断rank
    
    for (int rank = 1; rank <= max_limit_rank; ++rank) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                continue;
            }
            if (rank_control(q_ctx, plugin_params, adv, src_id, aspreq_data, rank)) {
                adv->idea_rank_blklist_set.insert(rank);
                CDEBUG_LOG("adv[%lu] rank[%d] into idea_rank_blklist_set", 
                        adv->idea_id, rank);
            }
        }
    }

    return 0;
}

char TITLE_SIGN_ENTITY_SIGN_DICT[] = "title_sign_entity_sign_dict";
char CUID_RANK_IDEA_CONTROL_DICT[] = "cuid_rank_idea_control_dict";
char EXAMQ_RANK_CPM_FILTER_NUM_DICT[] = "examq_rank_cpm_filter_num_dict";
char BANK_ACCONT_DICT[] = "bank_accont_dict";
char EXAMQ_RANK_DICT[] = "examq_rank_dict";

char REVISE_OCPM_PRICE_CTRQ_DICT[] = "revise_ocpm_price_ctrq";
extern char MAX_CTRQ_DICT[];

int calc_game_support_ori_multarget_pricesort_score(adv_list_t* advlist) {
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    CDEBUG_LOG("start to calc game support ori multarget pricesort score");
    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        (*iter)->game_support_ori_multarget_pricesort_score = (*iter)->multarget_pricesort_score;
        CDEBUG_LOG("game_support_ori_multarget_pricesort_score[%lf], multarget_pricesort_score[%lf]",
            (*iter)->game_support_ori_multarget_pricesort_score,
            (*iter)->multarget_pricesort_score);
    }
    return 0;
}
 
int reset_game_support_ori_multarget_pricesort_score(adv_list_t* advlist, int reset_num) {
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    int rank = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++, rank++) { 
        if (rank < reset_num) {
            continue;
        }
        (*iter)->multarget_pricesort_score = (*iter)->game_support_ori_multarget_pricesort_score;
   }
    return 0;
}
 
int game_no_need_to_support(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    advlist->sort(multarget_cpm_compare); 
    CDEBUG_LOG("there is no game adv rank front");
    calc_game_support_ori_multarget_pricesort_score(advlist);
    //advoid user pay more money
    reset_game_support_ori_multarget_pricesort_score(advlist, 0);
    return 0;
}

int vcg_boost_adv_to_first_pos_on_cur_advlist(
            QueryContext* q_ctx,
            uint64_t gid,
            const PluginParams* params,
            adv_list_t* advlist,
            void* extra_params, int run_level,
            uint32_t src_id,
            iterator &start_iter,
            int base_idx) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");

    ThreadData& td = TD(q_ctx);

    // 如果当前广告队列的首位广告已经是冷启广告，那么不需要扶??
    iterator first_adv = start_iter;
    if (g_switches_on(fix_check_first_adv_is_boost) && (*first_adv)->boost_info.is_boost_budget) {
        TD(q_ctx).not_need_to_boost_flag = true;
        CDEBUG_LOG("vcg boost already in pos, not_need_to_boost");
        return 0;
    } else if (!g_switches_on(fix_check_first_adv_is_boost) && (*first_adv)->boost_info.boost_id != 0) {
        TD(q_ctx).not_need_to_boost_flag = true;
        return 0;
    }

    int adv_num = advlist->size();
    double first_adv_multarget_pricesort_score = (*first_adv)->multarget_pricesort_score;
    CDEBUG_LOG("first adv[%lu], first_adv_multarget_pricesort_score[%.2f]", 
                (*first_adv)->idea_id, first_adv_multarget_pricesort_score);
    double second_adv_multarget_pricesort_score = 0;
    double boost_adv_max_cpm = 0;
    double boost_adv_idx = -1;
    double boost_adv_next_multarget_pricesort_score = 0;
    iterator boost_adv_iter;

    if (g_switches_on(boost_adv_with_negative_boost_cpm_v2)) {
        boost_adv_max_cpm = std::numeric_limits<double>::lowest();
        CDEBUG_LOG("boost_adv_with_negative_boost_cpm by boost_adv_max_cpm[%lf]", boost_adv_max_cpm);
    }

    // 扶持逻辑至少需要advlist有两条广??, 不过无需check；如果不??2条，则不会走下述扶持for循环逻辑
    int boost_idx = 0;
    //iterator iter = advlist->begin();
    iterator iter = start_iter;
    iter++;
    for (; iter != advlist->end(); iter++) {
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv, -1, "cur_adv is null");
        boost_idx++;
    
        // 记录第二个广告位cpm??
        if (boost_idx == 1) {
            second_adv_multarget_pricesort_score = cur_adv->multarget_pricesort_score;
            CDEBUG_LOG("adv[%lu] hit boost_idx[%u], set second_adv_cpm[%.2f]", 
                         cur_adv->idea_id, boost_idx, second_adv_multarget_pricesort_score);
        }

        // 遍历当前广告队列，得到boost_cpm最大的新广??
        if (cur_adv->bid_type == OCPC_BID_TYPE && cur_adv->ocpc_level == OCPC_SECOND_LEVEL) {
            uint64_t ctcvrq = (uint64_t)cur_adv->roiq * cur_adv->ctrq;
            double boost_cpm = cur_adv->multarget_pricesort_score + cur_adv->boost_cpm_delta;
            CDEBUG_LOG("adv[%lu] roiq[%u], ctrq[%u], boost_cpm_delta[%.2f], boost_cpm[%.2f]", 
                        cur_adv->idea_id, cur_adv->roiq, cur_adv->ctrq, cur_adv->boost_cpm_delta, boost_cpm);

            if (cur_adv->boost_info.boost_id != 0
                    && cur_adv->boost_info.is_boost_budget
                    && ctcvrq > 0
                    && boost_cpm > first_adv_multarget_pricesort_score
                    && boost_cpm > boost_adv_max_cpm
                    && cur_adv->add_delta_cpm_adv != 0) {

                TD(q_ctx).boost_succeed_flag = true;
                boost_adv_iter = iter;
                boost_adv_max_cpm = boost_cpm;
                boost_adv_idx = boost_idx;

                // 记录发生boost扶持的广告的ecpm??
                TD(q_ctx).boost_multarget_pricesort_score = cur_adv->multarget_pricesort_score;
                // 记录boost下一位的ecpm??
                {
                    if (boost_idx >= adv_num - 1) {
                        boost_adv_next_multarget_pricesort_score = cur_adv->mincpm;
                        CDEBUG_LOG("boost adv[%lu] boost_idx[%u] set boost_adv_next_cpm by min_cpm[%.4f]", 
                                    cur_adv->idea_id, boost_idx, cur_adv->mincpm);
                        boost_adv_next_multarget_pricesort_score = cur_adv->multarget_pricesort_score;
                    } else {
                        iterator ptr = iter;
                        if ((++ptr) != advlist->end()) {
                            advt_data_t* boost_next_adv = *(ptr);
                            boost_adv_next_multarget_pricesort_score = boost_next_adv->multarget_pricesort_score;
                            CDEBUG_LOG("boost adv[%lu] boost_idx[%u] set boost_adv_next_cpm by next_adv[%lu] cpm[%.4f]", 
                                     cur_adv->idea_id, boost_idx, boost_next_adv->idea_id, boost_next_adv->multarget_pricesort_score);
                        }
                    }
                }
            }
        }
    }


    if (TD(q_ctx).boost_succeed_flag) {
        // 将广告扶持到当前广告队列的第一??
        advt_data_t* boost_adv = *boost_adv_iter;
        advlist->remove_adv(boost_adv_iter);
        adv_list_t boost_advlist("boost_advlist");
        boost_advlist.insert_adv(boost_adv);
        //advlist->insert_front_adv(boost_adv);
        advlist->insert_advlist(start_iter, &boost_advlist);

        // 记录boost广告的原始下标和扶持之后的下??
        TD(q_ctx).boost_src_idx = base_idx + boost_adv_idx;
        TD(q_ctx).boost_des_idx = base_idx;
        CDEBUG_LOG("boost adv[%lu] boost_src_idx[%d] boost_des_idx[%d]",
                          boost_adv->idea_id, TD(q_ctx).boost_src_idx, TD(q_ctx).boost_des_idx);

        boost_adv->new_boost_spend_budget = (int)(second_adv_multarget_pricesort_score - boost_adv_next_multarget_pricesort_score);
        CDEBUG_LOG("set boost adv[%lu] new_boost_spend_budget[%d]", boost_adv->idea_id, boost_adv->new_boost_spend_budget);

        boost_adv->boost_cpm_base = boost_adv->multarget_pricesort_score;
        boost_adv->is_boost = true;

        // 计费
        if (boost_adv->pricesort_q > 1e-6) {
            boost_adv->price = (uint32_t)(boost_adv->multarget_pricesort_score / boost_adv->pricesort_q + 0.5);
            CDEBUG_LOG("adv[%lu] at rank[%u] hit boost strategy, calc vcg price[%u]", 
                             boost_adv->idea_id, TD(q_ctx).boost_src_idx, boost_adv->price());
        }
        boost_adv->is_boost_successed = 1;
        boost_adv->new_boost_spend_budget = boost_adv->boost_cpm_delta;

        // 解决start_iter迭代器失效的问题
        int i = 0;
        for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
            if (i == base_idx) {
                CDEBUG_LOG("fix iterator [%d]", i);
                start_iter = iter;
                break;
            }
            i += 1;
        }
        return 1;
    }
    return 0;
}

char ENCOURAGE_VIDEO_PRICE_ADJUST_DICT[] = "encourage_video_price_adjust_dict";
int calc_vcg_price(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    if (TD(q_ctx).need_video_coldboot) {
        video_coldboot_support(q_ctx, advlist);
    }

    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("advlist print after multarget_cpm_compare in calc_vcg_price");

    if (params->is_refresh_cpm_decay()) {
        CDEBUG_LOG("calc_vcg_price enable refresh_cpm_compare");
        advlist->sort(refresh_cpm_compare);
    }

    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    uint32_t adv_num = advlist->size();
    float vcg_ctrq_rank1_to_rank2_ratio = params->vcg_ctrq_rank1_to_rank2_ratio();
    float vcg_ctrq_rank_default_ratio = params->vcg_ctrq_rank_default_ratio();

    uint32_t is_ocpc_vcg_ratio_independent = params->is_ocpc_vcg_ratio_independent();
    float vcg_ctrq_rank1_to_rank2_ratio_ocpc = params->vcg_ctrq_rank1_to_rank2_ratio_ocpc();
    float vcg_ctrq_rank_default_ratio_ocpc = params->vcg_ctrq_rank_default_ratio_ocpc();

    uint32_t rank_num = params->truncate_num();

    CDEBUG_LOG("src_id=[%d] rank_num=[%u] "
        "ctrq_rank1_to_rank2_ratio=[%f] ctrq_rank_default_ratio=[%f]",
        src_id, rank_num,
        vcg_ctrq_rank1_to_rank2_ratio, vcg_ctrq_rank_default_ratio);

    //需要进行vcg计费的广告位
    uint32_t vcg_adv_num = std::min(adv_num - 1, rank_num);
    CDEBUG_LOG("vcg_adv_num=[%u], adv_num=[%u], rank_num=[%u]", vcg_adv_num, adv_num, rank_num);

    advlist->print_advlist("advlist print after boost vcg resort");

    iterator iter = advlist->begin();
    //下一位广??
    iterator next_iter = advlist->begin();
    //下下位广??
    iterator next_next_iter = advlist->begin();
    next_next_iter++;

    uint32_t i = 0;
    for (; iter != advlist->end() && i < adv_num; iter++, i++) {
        // 如果冷启扶持成功(is_boost_succeed==true)，那么iter所指向的广告会被替换，需要重新赋??
        advt_data_t* cur_adv = *iter;

        if (g_switches_on(fix_pointer_problem)) {
            if (cur_adv == NULL) {
                CFATAL_LOG("cur_adv is null");
                return 0;
            }
        }

        if (g_switches_on(boost_fix_iterator)) {
            next_iter = iter;
            next_next_iter = iter;
            next_next_iter++;
            CDEBUG_LOG("boost_fix_iterator");
        }

        // 非扶持到第一??
        {
            if (!TD(q_ctx).boost_succeed_flag && !TD(q_ctx).not_need_to_boost_flag) {
                bool is_boost_succeed = false;
                if (vcg_boost_adv_to_first_pos_on_cur_advlist(q_ctx, gid, params, advlist, extra_params, run_level, src_id, iter, i)) {
                    is_boost_succeed = true;
                }
                CDEBUG_LOG("vcg_boost_adv_to_first_pos_on_cur_advlist base_idx[%d] boost status[%d]",
                                  i, is_boost_succeed);
                if (is_boost_succeed) {
                    // 如果冷启扶持成功，那么iter所指向的广告会被替换，需要重新赋??
                    cur_adv = *iter;
                    continue;
                }
            }
        }

        double ctrq_decay_ratio = 0.0;
        double gsp_score = 0.0;
        double vcg_score = 0.0;
        double loss_score = 0.0;
        uint32_t vcg_price = 0;

        //按位次取点击率衰减因??
        if (i == 0) {
            ctrq_decay_ratio = vcg_ctrq_rank1_to_rank2_ratio;
            if (is_ocpc_vcg_ratio_independent && cur_adv->ocpc_level == OCPC_SECOND_LEVEL) {
                ctrq_decay_ratio = vcg_ctrq_rank1_to_rank2_ratio_ocpc;
            }
        } else {
            ctrq_decay_ratio = vcg_ctrq_rank_default_ratio;
            if (is_ocpc_vcg_ratio_independent && cur_adv->ocpc_level == OCPC_SECOND_LEVEL) {
                ctrq_decay_ratio = vcg_ctrq_rank_default_ratio_ocpc;
            }
        }

        //进行vcg计费的广??
        if (vcg_adv_num >= 1 && i <= vcg_adv_num - 1) {
            advt_data_t* next_adv = *(++next_iter);
            if (g_switches_on(fix_pointer_problem)) {
                if (next_adv == NULL) {
                    CFATAL_LOG("next adv is null");
                    return 0;
                }
            }
            gsp_score = next_adv->multarget_pricesort_score;

            //当广告数小于等于返回广告数，且为倒数第二个广告计??
            if (adv_num <= rank_num && i == (adv_num - 2)) {
                loss_score = ctrq_decay_ratio * next_adv->multarget_pricesort_score;
                CDEBUG_LOG("vcg_price (adv_num <=rank_num and the last but one adv):"
                         " winfoid=%lu rank=%d ctrq_decay_ratio=%f gsp_score=%f loss_score=%f",
                         cur_adv->winfo_id, i, ctrq_decay_ratio, gsp_score, loss_score);

            //最后一位广告计费，并且广告条数大于返回广告??
            } else if (adv_num > rank_num && i == (rank_num -1)) {
                loss_score = 0;
                CDEBUG_LOG("vcg_price (adv_num > rank_num and the last adv):"
                         " winfoid=%lu rank=%d ctrq_decay_ratio=%f gsp_score=%f loss_score=%f",
                         cur_adv->winfo_id, i, ctrq_decay_ratio, gsp_score, loss_score);
            } else {
                advt_data_t* next_next_adv = *(++next_next_iter);
                if (g_switches_on(fix_pointer_problem)) {
                    if (next_next_adv == NULL) {
                        CFATAL_LOG("next next adv is null");
                        return 0;
                    }
                }
                loss_score = ctrq_decay_ratio * (next_adv->multarget_pricesort_score
                        - next_next_adv->multarget_pricesort_score);

                CDEBUG_LOG("vcg_price(other): winfoid=%lu rank=%d "
                        "ctrq_decay_ratio=%f gsp_score=%f loss_score=%f",
                        cur_adv->winfo_id, i, ctrq_decay_ratio, gsp_score, loss_score);
            }

            vcg_score = gsp_score - loss_score;
            if (cur_adv->bid_type == CPM_BID_TYPE) {
                int32_t vcg_price_tmp = (int32_t)((vcg_score + cur_adv->ue_loss) 
                        / (Q_FACTOR / 10000) + 0.5);
                CDEBUG_LOG("cpm_adv[%lu] use ue_loss[%0.1f] in calc_vcg_price", 
                        cur_adv->idea_id, cur_adv->ue_loss);
                if (vcg_price_tmp <= 1e-6) {
                    vcg_price = 0;
                    cur_adv->is_ori_price_negative = true;
                } else {
                    vcg_price = vcg_price_tmp;
                    cur_adv->is_ori_price_negative = false;
                }
                cur_adv->gsp_score = gsp_score;
                cur_adv->loss_score = loss_score;
                cur_adv->ctrq_decay_ratio = ctrq_decay_ratio;
                cur_adv->charge_method = CPM_ADV_PRICE;
            } else { 
                int32_t vcg_price_tmp = 
                    (int32_t)((vcg_score + cur_adv->ue_loss) / cur_adv->pricesort_q + 0.5);
                if (vcg_price_tmp <= 1e-6) {
                    vcg_price = 0;
                    cur_adv->is_ori_price_negative = true;
                } else {
                    vcg_price = vcg_price_tmp;
                    cur_adv->is_ori_price_negative = false;
                }
                CDEBUG_LOG("winfoid=%lu ue_loss=%0.1f "
                        "is_ori_price_negative=%d vcg_price_tmp=%d"
                        "vcg_score=%0.5f ue_loss=%0.5f",
                        cur_adv->winfo_id, cur_adv->ue_loss, 
                        cur_adv->is_ori_price_negative, vcg_price_tmp,
                        vcg_score, cur_adv->ue_loss);

                cur_adv->gsp_score = gsp_score;
                cur_adv->loss_score = loss_score;
                cur_adv->ctrq_decay_ratio = ctrq_decay_ratio;

                cur_adv->charge_method = VCG_PRICE;
            }
            if (cur_adv->is_hit_video_coldboot_support
                    && cur_adv->video_coldboot_support_ratio > 1.0) {
                uint32_t ori_vcg_price = vcg_price;
                vcg_price = (uint32_t)(vcg_price / cur_adv->video_coldboot_support_ratio + 0.5);
                CDEBUG_LOG("adv[%lu] adjust price[%u] to new_price[%u] for video coldboot",
                        cur_adv->idea_id, ori_vcg_price, vcg_price);
            }

            CDEBUG_LOG("vcg_price: winfoid=%lu rank=%d vcg_score=%f vcg_price=%u",
                    cur_adv->winfo_id, i, vcg_score, vcg_price);
        } else {
            if (cur_adv->bid_type == CPM_BID_TYPE) {
                vcg_price = (uint32_t)(cur_adv->mincpm / (Q_FACTOR / 10000) + 0.5);
                cur_adv->charge_method = CPM_ADV_MINCPM_PRICE;
                CDEBUG_LOG("cpm_adv min_cpm price: winfoid=%lu rank=%d mincpm=%u vcg_price=%u",
                    cur_adv->winfo_id, i, cur_adv->mincpm, vcg_price);
            } else {
                vcg_price = cur_adv->minbid;
                if (cur_adv->minbid == cur_adv->url_minbid) {
                    cur_adv->charge_method = URL_MINBID_PRICE;
                } else { 
                    cur_adv->charge_method = VCG_ZERO_MINBID_PRICE;
                }
                CDEBUG_LOG("min_bid price: winfoid=%lu rank=%d minbid=%u vcg_price=%u",
                    cur_adv->winfo_id, i, cur_adv->minbid, vcg_price);
            }
        }

        cur_adv->price = vcg_price;
        CDEBUG_LOG("final vcg_price: winfoid=%lu rank=%d minbid=%u price=%u",
            cur_adv->winfo_id, i, cur_adv->minbid, cur_adv->price());

        float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 :
                                            PD()->global_params_conf->reshow_bid_ratio();
        if (cur_adv->is_fixed_reshow_bid) {
            cur_adv->bid = cur_adv->reshow_ori_bid;
            cur_adv->pricesort_score = cur_adv->ori_pricesort_score;
            CDEBUG_LOG("cal_vcg_price reshow adv[%u] restore bid[%u] and pricesort_score[%lu]",
                    cur_adv->user_id, cur_adv->bid(), cur_adv->pricesort_score);
        }
        
        if (params->is_cut_cpc_price()
                && cur_adv->bid_type == CPC_BID_TYPE
                && cur_adv->price > cur_adv->ori_bid) {
            cur_adv->price = cur_adv->ori_bid;
            cur_adv->charge_method = ORI_BID_PRICE;
            CDEBUG_LOG("adv[%lu] cal price[%u] for ORI_BID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
            CDEBUG_LOG("adv[%lu] cut cpc price to [%u] by ori_bid",
                    cur_adv->idea_id, cur_adv->price());
        }

        if (cur_adv->bid_type == CPM_BID_TYPE) {
            if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    g_switches_on(ocpc_reshow) && cur_adv->is_reshow_bid_adjust &&
                    cur_adv->price > (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000) / reshow_bid_ratio)) {
                cur_adv->price = (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000) / reshow_bid_ratio);
                cur_adv->charge_method = CPM_ADV_CPM_PRICE;
                CDEBUG_LOG("reshow cpm_adv[%lu] from ocpc_second_level cal price[%u] "
                        "for CPM_ADV_CPM_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            } else if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    cur_adv->price > (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000))) {
                cur_adv->price = (uint32_t)(cur_adv->pricesort_score / (Q_FACTOR / 10000));
                cur_adv->charge_method = CPM_ADV_CPM_PRICE;
                CDEBUG_LOG("cpm_adv[%lu] from ocpc_second_level cal price[%u] "
                        "for CPM_ADV_CPM_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            } else if (cur_adv->ocpm_level != FROM_OCPC_SECOND_LEVEL && 
                    cur_adv->price > cur_adv->bid) {
                cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
                cur_adv->charge_method = CPM_ADV_CPM_PRICE;
                CDEBUG_LOG("cpm_adv[%lu] cal price[%u] for CPM_ADV_CPM_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            }
        } else {
            if (cur_adv->price < cur_adv->minbid) { // vcg_minbid_price
                cur_adv->price = cur_adv->minbid;
                if (cur_adv->minbid == cur_adv->url_minbid) {
                    cur_adv->charge_method = URL_MINBID_PRICE;
                    CDEBUG_LOG("adv[%lu] cal price[%u] for URL_MINBID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
                } else if (cur_adv->minbid == 0) { // tbd
                    cur_adv->charge_method = CLKQ_MINBID_PRICE;
                    CDEBUG_LOG("adv[%lu] cal price[%u] for CLKQ_MINBID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
                } else {
                    cur_adv->charge_method = GSP_MINBID_PRICE;
                    CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_MINBID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
                }
            } else if (g_switches_on(ocpc_click_mt) && 
                        cur_adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) {
                if (cur_adv->price > cur_adv->ocpc_click_mt_cut_price_bid) {
                    cur_adv->price = cur_adv->ocpc_click_mt_cut_price_bid;
                    cur_adv->charge_method = OCPC_CLICK_BID_PRICE;
                    CDEBUG_LOG("adv[%lu] cal price[%u] for OCPC_CLICK_BID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
                }
                continue;
            } else if (g_switches_on(ocpc_reshow) && cur_adv->is_reshow_bid_adjust &&
                       cur_adv->price > cur_adv->bid / reshow_bid_ratio) {  // vcg_bid_price
                cur_adv->price = (uint32_t)(cur_adv->bid / reshow_bid_ratio);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("reshow adv[%lu] cal price[%u] for VCG_BID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            } else if (cur_adv->price > cur_adv->bid) {  // vcg_bid_price
                cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_BID_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            } else {  // vcg_price
                CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_PRICE",
                        cur_adv->idea_id, cur_adv->price());
            }

        }
        // 激励视频对最终出价price最调整
        std::string price_adjust_srcids = params->encourage_vido_price_adjust_srcids();
        float adjust_price_ratio = 0;
        uint32_t adjust_is_open = 0;
        if (params->is_active_price_adjust() && is_src_in_config(price_adjust_srcids, src_id)) {
            const feed::feedas::new_dict::z::EncourageVideoPriceAdjustDict::V* price_adjust_res_ptr = NULL;
            char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
            uint32_t src_id = 0;
            //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
            src_id = get_src_by_run_level(q_ctx, gid, run_level);

            std::string encourage_srcids = 
                PD()->global_params_conf->encourage_video_inside_srcids();
            if (is_src_in_config(encourage_srcids, src_id)) {
                app_sid = TD(q_ctx).aspreq_data.app_sid;
                CDEBUG_LOG("encourage_video inside appsid[%s] adjust price", app_sid);
            }
            if ((price_adjust_res_ptr = EncourageVideoPriceAdjustDict::seek(
                        app_sid, cur_adv->user_id)) != NULL) {
                adjust_price_ratio = price_adjust_res_ptr->price_ratio();
                adjust_is_open = price_adjust_res_ptr->is_open();
                CDEBUG_LOG("encourage_video_price_adjust hit dict: app_sid[%s], " 
                        "user_id[%d], ratio[%f], is_open[%d]", app_sid, cur_adv->user_id, 
                        adjust_price_ratio, adjust_is_open);
            } else if ((price_adjust_res_ptr = EncourageVideoPriceAdjustDict::seek(
                        app_sid, 0)) != NULL) {
                adjust_price_ratio = price_adjust_res_ptr->price_ratio();
                adjust_is_open = price_adjust_res_ptr->is_open();
                CDEBUG_LOG("encourage_video_price_adjust hit default user dict: "
                        "app_sid[%s], user_id[%d], ratio[%f], is_open[%d]", app_sid, 
                        cur_adv->user_id, adjust_price_ratio, adjust_is_open);
            } else if ((price_adjust_res_ptr = EncourageVideoPriceAdjustDict::seek(
                        "0", 0)) != NULL) {
                adjust_price_ratio = price_adjust_res_ptr->price_ratio();
                adjust_is_open = price_adjust_res_ptr->is_open();
                CDEBUG_LOG("encourage_video_price_adjust hit default dict: app_sid[%s], " 
                        "user_id[%d], ratio[%f], is_open[%d]", app_sid, cur_adv->user_id, 
                        adjust_price_ratio, adjust_is_open);
            }
            if (adjust_is_open == 1) {
                uint32_t adjust_price = 0;
                if (cur_adv->ocpc_level == OCPC_SECOND_LEVEL && 
                        cur_adv->bid_type == OCPC_BID_TYPE) {
                    adjust_price = cur_adv->bid * adjust_price_ratio;
                } else if ((cur_adv->ocpc_level == OCPC_FIRST_LEVEL && 
                        cur_adv->bid_type == OCPC_BID_TYPE) ||
                        (cur_adv->bid_type == CPC_BID_TYPE)) {
                    adjust_price = cur_adv->ori_bid * adjust_price_ratio;
                }
                if (cur_adv->price < adjust_price) {
                    cur_adv->price = adjust_price;
                    CDEBUG_LOG("encourage_video_price_adjust, adv[%lu] after_adjust[%d]", 
                            cur_adv->idea_id, cur_adv->price());
                }
            }
        }
        //避免极值发生，对出价做上限限制
        if (params->is_active_max_price()) {
            uint32_t max_price = params->max_price();
            if (cur_adv->price > max_price) {
                cur_adv->price = max_price;
                CDEBUG_LOG("adv[%lu] pirce is too larger, after adjust[%d]", cur_adv->idea_id,
                        cur_adv->price());
            }
        }
        //author_ad_integrate ads price = bid
        if (cur_adv->is_author_ad_integrate_ads) {
            cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
            CDEBUG_LOG("adv[%lu] is author_ad_integrate price[%d] bid[%d]",
                    cur_adv->idea_id, cur_adv->price(), cur_adv->bid());
        }
    }

    return 0;
}

int calc_ocpm_price(advt_data_t* adv, uint32_t src_id, const PluginParams* params) {
    if (adv == NULL) {
        return 1;
    }
    bool use_ori_ctrq = false;
    const float epsilon = 0.05;
    if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        if (params->set_ocpc_to_ocpm_af_price()) {
            CDEBUG_LOG("adv[%lu] ocpm_use_ocpc_bidtype, do not change bid_type[%u]",
                    adv->idea_id, adv->bid_type);
            uint32_t cpm_price = adv->price * adv->ctrq / 1000;
            CDEBUG_LOG("PreCheck: adv[%lu] ubmq[%u] orig_ctrq[%u]", adv->idea_id, adv->ubmq, adv->orig_ctrq); 
            if (params->if_use_ubmq() && 
                adv->ubmq != 0) {
                cpm_price = adv->price * adv->ubmq / 1000;
                CDEBUG_LOG("adv[%lu] ubmq[%u] change cpc_price[%u] to cpm_price[%u]", 
                adv->idea_id, adv->ubmq, adv->price(), cpm_price);
            } else {
                cpm_price = adv->price * adv->orig_ctrq / 1000;
                use_ori_ctrq = true;
                CDEBUG_LOG("adv[%lu] orig_ctrq[%u] change cpc_price[%u] to cpm_price[%u]", 
                    adv->idea_id, adv->orig_ctrq, adv->price(), cpm_price);
            }
            adv->price = cpm_price;
            //对视频广告扶??
            if (g_switches_on(enable_video_support) 
                && (adv->is_video)
                && !use_ori_ctrq 
                && params->enable_video_support_coe()
                && g_switches_on(enable_calc_first_price_video)) {
                CHECK_STAT(adv->video_support_coe > epsilon , -1, "video_support_coe value wrong");
                adv->price = (uint32_t)(adv->price / adv->video_support_coe);
                CDEBUG_LOG("adv[%lu] ocpm_price adjusted by video support coe", adv->idea_id);
                CDEBUG_LOG("ocpm_price fix by ori_ctq");
            }
        }
        //记录纠正后的q
        if (params->revise_ocpm_price_by_ctrq_with_dict()) {
            uint32_t is_revise_price_by_ctrq = params->is_revise_price_by_ctrq();
            if (is_revise_price_by_ctrq == 1) {
                adv->cali_price_q = adv->ctrq;
                CDEBUG_LOG("cali_price_q[%u] from ctrq[%u]", 
                        adv->cali_price_q, adv->ctrq);
            } else if (is_revise_price_by_ctrq == 3) {
                adv->cali_price_q = adv->ubmq;
                CDEBUG_LOG("cali_price_q[%u] from ubmq[%u]", 
                        adv->cali_price_q, adv->ubmq);
            } else {
                adv->cali_price_q = adv->orig_ctrq;
                CDEBUG_LOG("cali_price_q[%u] from orig_ctrq[%u]", 
                        adv->cali_price_q, adv->orig_ctrq);
            }       
        }
        //ocpm统一纠正
        if (params->revise_ocpm_price_common()) {
            float ocpm_price_ajust_ratio = params->ocpm_price_ajust_ratio();
            if (ocpm_price_ajust_ratio <= 1e-6) {
                CFATAL_LOG("ocpm_price_ajust_ratio exception: srcid[%d], ratio[%f]",
                    src_id, ocpm_price_ajust_ratio);
                return 0;
            }
            uint32_t ori_price = adv->price;
            uint32_t cpm_price_adjust = ori_price * ocpm_price_ajust_ratio;
            if (cpm_price_adjust <= 0) {
                cpm_price_adjust = ori_price;
            }
            adv->price = cpm_price_adjust;
        }
    }
    return 0;
}

int calc_first_price(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    uint32_t src_id = 0;
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    std::string use_usq_srcids = PD()->global_params_conf->use_usq_srcids();
    CDEBUG_LOG("enable unit calc first price");
    TD(q_ctx).first_price_ratio = params->calc_first_price_ratio();
    if (TD(q_ctx).first_price_ratio < 1e-6) {
        return 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        advt_data_t* cur_adv = *iter;
        CDEBUG_LOG("cur unitid[%lu] bid_type[%d] ocpc_level[%d] charge_method[%d]", 
                cur_adv->unit_id, cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->charge_method);
        if (cur_adv->bid_type == OCPC_BID_TYPE && 
                cur_adv->ocpc_level == OCPC_SECOND_LEVEL &&
                cur_adv->charge_method_tag == FIRST_PRICE) {
            CDEBUG_LOG("unitid[%lu] calc first price", cur_adv->unit_id);
            if (!is_src_in_config(use_usq_srcids, src_id)) {
                if (cur_adv->pricesort_q > 1e-6) {
                    cur_adv->price = (int32_t)((cur_adv->multarget_pricesort_score + cur_adv->ue_loss) / cur_adv->pricesort_q/ TD(q_ctx).first_price_ratio + 0.5);
                    cur_adv->charge_method = FIRST_PRICE;
                    CDEBUG_LOG("unitid[%lu] multarget_pricesort_score[%0.1f] ue_loss[%0.1f] pricesort_q[%lu] "
                            "calc first price[%d] by ctrq", cur_adv->unit_id, cur_adv->multarget_pricesort_score, 
                            cur_adv->ue_loss, cur_adv->pricesort_q, cur_adv->price());
                }
            }
            if (cur_adv->price <= 1e-6) {
                CDEBUG_LOG("unitid[%lu] first price[%d] is negative", cur_adv->unit_id, cur_adv->price());
                cur_adv->is_ori_price_negative = true;
                cur_adv->price = 0;
            }
            verify_price_boundary(cur_adv);
            if (cur_adv->charge_method == VCG_PRICE) {
                cur_adv->charge_method = FIRST_PRICE;
            }
            calc_ocpm_price(cur_adv, src_id, params);
        }
        //price边界检??
    }
    return 0;
}


//0:success, -1: error
int get_plan_consume(advt_data_t *adv, const uint32_t budget_id, uint32_t& consume){
    if(budget_id == BANK_ACCOUNT_BUDGET_ID_DEFAULT) {
        CWARNING_LOG("bank_account get_plan_consume plan_id[%lu] unit_id[%lu] budget_id is zero",
                adv->plan_id, adv->unit_id);
        return -1;
    } else if(budget_id == BANK_ACCOUNT_BUDGET_ID_TOTAL){//specialbudget_id for use total consume
        CDEBUG_LOG("get_plan_consume  plan_id[%lu] unit_id[%lu]  budget_id[%u] plan_total_consume[%u]",
                adv->plan_id, adv->unit_id, budget_id, adv->plan_total_consume);
        consume = adv->plan_total_consume;
        return 0;
    } else {
        if (g_switches_on(update_multi_id_consume_map_to_list)) {
            std::vector<adv_consume_t>::iterator it = adv->multi_id_consume_list.begin();
            for (; it != adv->multi_id_consume_list.end(); ++it) {
                if (it->budget_id == budget_id){
                    consume = it->plan_consume;
                    CDEBUG_LOG("get_plan_consume list plan_id[%lu] unit_id[%lu]  budget_id[%u] plan_total_consume[%u]",
                            adv->plan_id, adv->unit_id, budget_id, adv->plan_total_consume);
                    return 0;
                }
            }
            CWARNING_LOG("bank_account get_plan_consume plan_id[%lu] budget_id[%u] multi_id_consume_list find fail",
                adv->plan_id, budget_id);
        } else {
            std::map<uint32_t, adv_consume_t>::iterator it = adv->multi_id_consume_map.find(budget_id);
            if (it != adv->multi_id_consume_map.end()){
                consume = it->second.plan_consume;
                CDEBUG_LOG("get_plan_consume budget_id[%u] multi_id_consume_map consume[%u]",
                        budget_id, consume);
                return 0;
            } else {
                CWARNING_LOG("bank_account get_plan_consume plan_id[%lu] budget_id[%u] multi_id_consume_map find fail",
                adv->plan_id, budget_id);
            }
        }

    }
    return -1;
}

void bank_account_adjust_price_sec_phase(advt_data_t *cur_adv, const PluginParams* params) {
    if(cur_adv == NULL || params == NULL) {
        return;
    }
    
    float bank_account_slowdown_coe = params->bank_account_slowdown_coe();
    float bank_account_accelerate_coe = params->bank_account_accelerate_coe();

    //price_adjust_mode异常值校验，accel 乘系数>1，slowdown 乘系数<1;异常时设置默认值
    if (g_switches_on(bank_account_for_nar)) {
        if ((cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_MULTIPLY_COE
                && cur_adv->bank_account_delta_price < BANK_ACCOUNT_MULTIPLY_COE_DIVISOR)
                || (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_MULTIPLY_COE
                && cur_adv->bank_account_delta_price > BANK_ACCOUNT_MULTIPLY_COE_DIVISOR)){
            CWARNING_LOG("bank_account_for_nar unit_id[%lu] price_adjust_mode[%d]  bank_account_delta_price[%u] not valid,set DEFAULT_PRICE_MODE!!",
                    cur_adv->unit_id, cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;
            cur_adv->bank_account_delta_price = 0;
            return;
        }
    }
    if (g_switches_on(bank_account_version_3)) {
        bank_account_slowdown_coe = float(cur_adv->bank_account_delta_price) / BANK_ACCOUNT_MULTIPLY_COE_DIVISOR;
        bank_account_accelerate_coe = bank_account_slowdown_coe;
        CDEBUG_LOG("sec_phase unitid[%lu] bank_account_slowdown_coe[%f], bank_account_accelerate_coe[%f]",
                cur_adv->unit_id, bank_account_slowdown_coe, bank_account_accelerate_coe);
    }
    uint32_t bank_account_truncate_minprice = params->bank_account_truncate_minprice();
    cur_adv->price_before_bank_accont = cur_adv->price;    //adv bat
    //maximum value for price after smooth
    uint32_t maximum_price_after_bank_account = std::max(static_cast<uint32_t>(cur_adv->ocpc_bid * 0.8), 
            static_cast<uint32_t>(cur_adv->deep_ocpc_bid * 0.8));
    CDEBUG_LOG("sec_phase unitid[%lu] price_adjust_mode[%u] bank_account_slowdown_coe[%f] "
            "bank_account_accelerate_coe[%f] maximum_price_after_bank_account[%u] bat[%u] price[%u] "
            "delta_price[%lu] ocpc_bid[%u] deep_ocpc_bid[%u]", cur_adv->unit_id, cur_adv->price_adjust_mode, 
            bank_account_slowdown_coe, bank_account_accelerate_coe, maximum_price_after_bank_account, 
            cur_adv->price_before_bank_accont, cur_adv->price(), cur_adv->bank_account_delta_price, 
            cur_adv->ocpc_bid, cur_adv->deep_ocpc_bid);
    //price_adjust_mode: 
    //First_sec:   default:0  accel:1  slowdown:2  
    //Second_sec:  ACCEL_ADD_DELTA_PRICE:11  ACCEL_MULTIPLY_COE:12  ACCEL_MAXIMUM_TRUNCATE:13(not appear in dict)
    //             SLOWDOWN_SUB_DELTA_PRICE:21   SLOWDOWN_MULTIPLY_COE:22  SLOWDOWN_MINIMUM_TRUNCATE:23(not appear in dict)
    if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_ADD_DELTA_PRICE) {
        cur_adv->price += cur_adv->bank_account_delta_price;
        CDEBUG_LOG("sec_phase unitid[%lu] need add delta_price", cur_adv->unit_id);
        if (cur_adv->price > maximum_price_after_bank_account) {
            cur_adv->price = std::max(cur_adv->price_before_bank_accont, maximum_price_after_bank_account);
            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::ACCEL_MAXIMUM_TRUNCATE;
            CDEBUG_LOG("sec_phase unitid[%lu] need maximum truncate after add_delta_price", cur_adv->unit_id);
        }
    } else if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_MULTIPLY_COE) {
        if (g_switches_on(bank_account_version_3) && bank_account_accelerate_coe < 1) {
            CWARNING_LOG("bank_account unit_id[%lu]  bank_account_accelerate_coe[%f] <1",
                    cur_adv->unit_id,  bank_account_accelerate_coe);
            
            return;
        }
        cur_adv->price = cur_adv->price * bank_account_accelerate_coe;
        CDEBUG_LOG("sec_phase unitid[%lu] need multiply accel_coe", cur_adv->unit_id);
        if (cur_adv->price > maximum_price_after_bank_account) {
            cur_adv->price = std::max(cur_adv->price_before_bank_accont, maximum_price_after_bank_account);
            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::ACCEL_MAXIMUM_TRUNCATE;
            CDEBUG_LOG("sec_phase unitid[%lu] need maximum truncate after multiply_accel_coe", cur_adv->unit_id);
        }
    } else if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_SUB_DELTA_PRICE) {
        if (cur_adv->price <= cur_adv->bank_account_delta_price) {
            if (!g_switches_on(bank_account_sec_phase_fix_for_slowdown_delta)) {
                cur_adv->price = cur_adv->price * bank_account_slowdown_coe;
                cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::SLOWDOWN_MULTIPLY_COE;
                CDEBUG_LOG("sec_phase unitid[%lu] ori sub_delta_price but final multiply_slowdown_coe", 
                        cur_adv->unit_id);
            } else {
                cur_adv->price = bank_account_truncate_minprice;    //set 1 cent for bank_account_truncate_minprice
                cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::SLOWDOWN_MINIMUM_TRUNCATE;
                CDEBUG_LOG("sec_phase unitid[%lu] sub_delta_price but set bank_account_truncate_minprice[%u]", 
                        cur_adv->unit_id, cur_adv->price());
            }
        } else {
            cur_adv->price -= cur_adv->bank_account_delta_price;
            CDEBUG_LOG("sec_phase unitid[%lu] need sub_delta_price", cur_adv->unit_id);
        }
    } else if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_MULTIPLY_COE) {
        if (g_switches_on(bank_account_version_3) && bank_account_slowdown_coe > 1) {
            CWARNING_LOG("bank_account unit_id[%lu] bank_account_slowdown_coe[%f] > 1",
                    cur_adv->unit_id,  bank_account_slowdown_coe);
            return;
        }
        cur_adv->price = cur_adv->price * bank_account_slowdown_coe;
        CDEBUG_LOG("sec_phase unitid[%lu] need multiply_slowdown_coe", cur_adv->unit_id);
        if (g_switches_on(bank_account_version_3) && cur_adv->price < bank_account_truncate_minprice) {
            cur_adv->price = bank_account_truncate_minprice;
            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::SLOWDOWN_MINIMUM_TRUNCATE;
            CDEBUG_LOG("sec_phase unitid[%lu] multiply_slowdown_coe but set bank_account_truncate_minprice[%u]", 
                        cur_adv->unit_id, cur_adv->price());
        }
    } else {
        CDEBUG_LOG("sec_phase unitid[%lu] not pam and reset default price_adjust_mode", cur_adv->unit_id);
        cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;
    }
}

void bank_account_adjust_price_third_phase(advt_data_t *cur_adv, const PluginParams* params,
        const BankAccountCmatchGroupParamsDesc* cmatch_group_params_ptr,
        const feed::feedas::new_dict::z::BankAccontDict::V* bank_account_ptr) {
    if(cur_adv == NULL || params == NULL) {
        return;
    }

    //uint32_t bank_account_cmatch_key = params->bank_account_cmatch_key();
    //TODO: temp code for delete
    //auto* bank_account_ptr = BankAccontDict3::seek(cur_adv->unit_id, bank_account_cmatch_key);
    //auto* bank_account_ptr = BankAccontDict::seek(cur_adv->unit_id);

    if (bank_account_ptr!= NULL && cmatch_group_params_ptr != NULL){

        //TODO: check cmatch and transtype

        uint32_t budget_id = cmatch_group_params_ptr->budget_id();
        if (budget_id == BANK_ACCOUNT_BUDGET_ID_DEFAULT) {
            CWARNING_LOG("bank_account cmatch_group_id[%u] budget_id is zero",
                    cmatch_group_params_ptr->cmatch_group_id());
            return;
        }
    
        uint32_t unit_consume = 0;
        //没有unit层级消费，用plan消费作为unit消费
        int consume_status = get_plan_consume(cur_adv, budget_id, unit_consume);
        CDEBUG_LOG("consume_status[%d] budget_id[%u] unit_consume[%u] unitid[%lu],"
                " consume_thr_left[%u], consume_thr_right[%u]",
                consume_status, budget_id, unit_consume,
                cur_adv->unit_id, bank_account_ptr->consume_thr_left (),
                bank_account_ptr->consume_thr_right());
        if (consume_status == 0 && unit_consume > 0){//when unit_consume is valid
            uint32_t consume_thr_left  = bank_account_ptr->consume_thr_left ();
            uint32_t consume_thr_right = bank_account_ptr->consume_thr_right();
            CDEBUG_LOG("bank_account_adjust_price_third_phase unitid[%lu],"
                    " consume_thr_left[%u], consume_thr_right[%u]", 
                    cur_adv->unit_id, consume_thr_left, consume_thr_right);
            if (g_switches_on(bank_account_version_4) 
                    && BankAccontPriceAdjustModeVersion::PRIICE_ADJUST_MODE_VERSION_4
                    == (BankAccontPriceAdjustModeVersion)cmatch_group_params_ptr->version_id()){
                const int32_t PRICE_ADUJUST_MODE_DIVISOR = 100;
                BankAccontPriceAdjustModeType price_adjust_type = 
                        BankAccontPriceAdjustModeType(bank_account_ptr->price_adjust_mode() / PRICE_ADUJUST_MODE_DIVISOR);
                cur_adv->price_adjust_mode = BankAccontPriceAdjustMode(bank_account_ptr->price_adjust_mode() % PRICE_ADUJUST_MODE_DIVISOR);
                CDEBUG_LOG("bank_account_version_4 unitid[%lu],"
                    " consume_thr_left[%u], consume_thr_right[%u], price_adjust_type[%d], price_adjust_mode[%d]", 
                    cur_adv->unit_id, consume_thr_left, consume_thr_right, price_adjust_type, cur_adv->price_adjust_mode);
                if(unit_consume < consume_thr_left){
                    if(price_adjust_type != BankAccontPriceAdjustModeType::TYPE_CLOSE_ACCEL){
                        CDEBUG_LOG("bank_account_version_4 unitid[%lu] not TYPE_CLOSE_ACCEL", cur_adv->unit_id); 
                        if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::AUTO_PRICE_MODE
                                || cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_SUB_DELTA_PRICE
                                || cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_MULTIPLY_COE){
                            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::ACCEL_MULTIPLY_COE;
                            cur_adv->bank_account_delta_price = cmatch_group_params_ptr->accel_delta_price();
                            CDEBUG_LOG("bank_account_version_4 unitid[%lu] not TYPE_CLOSE_ACCEL set accel_delta_price[%u]",
                                    cur_adv->unit_id, cur_adv->bank_account_delta_price);
                        }
                        bank_account_adjust_price_sec_phase(cur_adv, params);
                    } else {
                        CDEBUG_LOG("bank_account_version_4 unitid[%lu] TYPE_CLOSE_ACCEL reset default price_adjust_mode",
                        cur_adv->unit_id);
                        cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;                       
                    }
                } else if(unit_consume <= consume_thr_right){
                    CDEBUG_LOG("bank_account_version_4 unitid[%lu] middle unit_consume[%u]",
                            cur_adv->unit_id, unit_consume);
                    cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE; 
                } else {
                    if(price_adjust_type != BankAccontPriceAdjustModeType::TYPE_CLOSE_SLOWDOWN){
                        CDEBUG_LOG("bank_account_version_4 unitid[%lu] not TYPE_CLOSE_SLOWDOWN", cur_adv->unit_id);             
                        if (cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::AUTO_PRICE_MODE
                                || cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_ADD_DELTA_PRICE
                                || cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_MULTIPLY_COE){
                            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::SLOWDOWN_MULTIPLY_COE;
                            cur_adv->bank_account_delta_price = cmatch_group_params_ptr->slowdown_delta_price();                       
                            CDEBUG_LOG("bank_account_version_4 unitid[%lu] not TYPE_CLOSE_SLOWDOWN set price_adjust_mode[%d] slowdown_delta_price[%u]",
                                    cur_adv->unit_id, cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                        }
                        bank_account_adjust_price_sec_phase(cur_adv, params);
                    }else {
                        CDEBUG_LOG("bank_account_version_4 unitid[%lu] TYPE_CLOSE_SLOWDOWN reset default price_adjust_mode",
                        cur_adv->unit_id);
                        cur_adv->price_adjust_mode = BankAccontPriceAdjustMode::DEFAULT_PRICE_MODE;
                    }
                }
                
            } else {
                if(unit_consume > consume_thr_left && unit_consume < consume_thr_right){
                    CDEBUG_LOG("bank_account_adjust_price_third_phase meet condition unit_id[%lu] unit_consume[%u]"
                            " consume_thr_left[%u], consume_thr_right[%u]", 
                            cur_adv->unit_id, unit_consume, consume_thr_left, consume_thr_right);
                    bank_account_adjust_price_sec_phase(cur_adv, params);
                } else {
                    CDEBUG_LOG("bank_account_adjust_price_third_phase not meet condition unit_id[%lu] unit_consume[%u]"
                            " consume_thr_left[%u], consume_thr_right[%u]", 
                            cur_adv->unit_id, unit_consume, consume_thr_left, consume_thr_right);
                }
            }
        }
    }
}

time_t getTCurdayZeroTimestamp(time_t t){
    return ((int64_t) t + 28800) / 86400 * 86400 - 28800;
}

bool bank_accont_dict_timestamp_is_expire() {
    uint64_t dict_timestamp_key_unitid = PD()->bank_account_conf->dict_timestamp_key_unitid();
    uint32_t dict_timestamp_key_cmatch_key = PD()->bank_account_conf->dict_timestamp_key_cmatch_key();
    uint32_t dict_timestamp_expire_max_seconds = PD()->bank_account_conf->dict_timestamp_expire_max_seconds();
    uint32_t dict_timestamp_today_check = PD()->bank_account_conf->dict_timestamp_today_check();
    CDEBUG_LOG("bank_accont_dict_timestamp_is_expire dict_timestamp_key_unitid[%lu] "
            "dict_timestamp_key_cmatch_key[%u] dict_timestamp_expire_max_seconds[%u], dict_timestamp_today_check[%u]",
            dict_timestamp_key_unitid, dict_timestamp_key_cmatch_key, dict_timestamp_expire_max_seconds, dict_timestamp_today_check);
    //auto* bank_account_timestamp_unitid_ptr = BankAccontDict3::seek(dict_timestamp_key_unitid, dict_timestamp_key_cmatch_key);
    auto* bank_account_timestamp_unitid_ptr = BankAccontDict::seek(dict_timestamp_key_unitid);
    if (bank_account_timestamp_unitid_ptr == NULL) {
        CWARNING_LOG("bank_account dict dict_timestamp_key_unitid[%lu] dict_timestamp_key_cmatch_key[%u] not find",
                dict_timestamp_key_unitid, dict_timestamp_key_cmatch_key);
        return true;
    }

    time_t now = time(0);
    if (FLAGS_bda_test) {
        now = 1651509000;//2022/5/3 0:30:0  beijing
    }
    time_t  curday_zero_timestramp = getTCurdayZeroTimestamp(now);

    //todo:bank_account_delta_price is int32_t max
    int64_t bank_account_dict_timestamp = bank_account_timestamp_unitid_ptr->bank_account_delta_price();
    int64_t timestamp_delta = now - bank_account_dict_timestamp; //定义有符号int
    CDEBUG_LOG("bank_accont_dict_timestamp_is_expire selected  now[%lu] bank_account_dict_timestamp[%ld]"
            "timestamp_delta[%ld] curday_zero_timestramp[%lu]",
            now, bank_account_dict_timestamp, timestamp_delta, curday_zero_timestramp);
    
    if (timestamp_delta < 0 || timestamp_delta > dict_timestamp_expire_max_seconds) {
        //if bank_account dict not update over 40min then continue bank_account strategy
        CWARNING_LOG("bank_account dict not update by bank_account_dict_timestamp[%ld] now[%lu] "
                "timestamp_delta[%ld]", bank_account_dict_timestamp, now, timestamp_delta);
        return true;
    }

    //after check dict_timestamp_expire_max_seconds warning
    if (dict_timestamp_today_check && bank_account_dict_timestamp < curday_zero_timestramp) {
        CDEBUG_LOG("bank_account dict is yesterday bank_account_dict_timestamp[%ld] now[%lu] "
                "curday_zero_timestramp[%lu]", bank_account_dict_timestamp, now, curday_zero_timestramp);
        return true;
    }

    return false;
}

int bank_accont(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    CDEBUG_LOG("bank_account into");
    //run bank_account strategy only when bank_account dict updated recently and current day
    if (g_switches_on(bank_account_version_3)) {
        bool is_dict_timestamp_is_expire = false;
        if(bank_accont_dict_timestamp_is_expire()) {
            is_dict_timestamp_is_expire= true;
            CDEBUG_LOG("bank_account is_dict_timestamp_is_expire true");
        }
        
        ProcessData* pd = ProcessData::instance();
        uint32_t type_set_adv_info_for_nar = pd->bank_account_conf->type_set_adv_info_for_nar();
        for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
            advt_data_t* cur_adv = *iter;
            cur_adv->price_before_bank_accont = cur_adv->price;// before is_dict_timestamp_is_expire for pv log

            if(is_dict_timestamp_is_expire){//after price_before_bank_accont log
                continue;
            }

            uint32_t bank_account_cmatch_key = params->bank_account_cmatch_key();
            //auto* bank_account_ptr = BankAccontDict3::seek(cur_adv->unit_id, bank_account_cmatch_key);
            auto* bank_account_ptr = BankAccontDict::seek(cur_adv->unit_id);
            if (bank_account_ptr == NULL) {
                CDEBUG_LOG("bank_account seek unit_id:%lu, bank_account_cmatch_key:%u  null", 
                    cur_adv->unit_id, bank_account_cmatch_key);
                continue; 
            }
            uint32_t cmatch_group_id = bank_account_ptr->cmatch_group_id();
            
            const BankAccountCmatchGroupParamsDesc* cmatch_group_params_ptr = 
                    PD()->bank_account_conf->get_bank_account_cmatch_group_params_by_key(cmatch_group_id);
            if (cmatch_group_params_ptr == NULL) {
                CWARNING_LOG("bank_account unit_id[%lu] cmatch_group_id[%u] cmatch_group_params_ptr is not find",
                        cur_adv->unit_id, cmatch_group_id);
                continue;
            }
            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode(bank_account_ptr->price_adjust_mode());
            cur_adv->bank_account_delta_price = bank_account_ptr->bank_account_delta_price();

            BankAccontPriceAdjustModeVersion version_id = 
                    (BankAccontPriceAdjustModeVersion)cmatch_group_params_ptr->version_id();
            
            if (version_id == BankAccontPriceAdjustModeVersion::PRIICE_ADJUST_MODE_VERSION_3
                    || version_id == BankAccontPriceAdjustModeVersion::PRIICE_ADJUST_MODE_VERSION_4) {
                CDEBUG_LOG("PRIICE_ADJUST_MODE_VERSION_3 "
                        "before version_id[%d] unitid[%lu] bid[%u] "
                        "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                        "bank_account_delta_price[%u]", version_id, cur_adv->unit_id, cur_adv->bid(), 
                        cur_adv->price_before_bank_accont, cur_adv->price(), 
                        cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                bank_account_adjust_price_third_phase(cur_adv, params, cmatch_group_params_ptr, bank_account_ptr);
                CDEBUG_LOG("PRIICE_ADJUST_MODE_VERSION_3 "
                        "after version_id[%d] unitid[%lu] bid[%u] "
                        "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                        "bank_account_delta_price[%u]", version_id, cur_adv->unit_id, cur_adv->bid(), 
                        cur_adv->price_before_bank_accont, cur_adv->price(), 
                        cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
            } else if (g_switches_on(bank_account_for_nar)
                    || version_id == BankAccontPriceAdjustModeVersion::PRIICE_ADJUST_MODE_VERSION_2){
                //run bank_account strategy only when bank_account dict updated recently
                CDEBUG_LOG("before bank_account_adjust_price_sec_phase version_id[%d] unitid[%lu] bid[%u] "
                        "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                        "bank_account_delta_price[%u]", version_id, cur_adv->unit_id, cur_adv->bid(), 
                        cur_adv->price_before_bank_accont, cur_adv->price(), 
                        cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                bank_account_adjust_price_sec_phase(cur_adv, params);
                CDEBUG_LOG("after bank_account_adjust_price_sec_phase version_id[%d] unitid[%lu] bid[%u] "
                        "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                        "bank_account_delta_price[%u]", version_id, cur_adv->unit_id, cur_adv->bid(), 
                        cur_adv->price_before_bank_accont, cur_adv->price(), 
                        cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                               
            } else {
                CWARNING_LOG("bank_account unit_id[%lu] cmatch_group_id[%u] version_id[%d] not valid",
                        cur_adv->unit_id, cmatch_group_id, version_id);
            }

            if (g_switches_on(bank_account_for_nar)){
                /** price_adjust_mode=13或23时，bank_account_delta_price放修改后的price。
                 *  在nar/toptip模块会直接用bank_account_delta_price赋值price，逻辑如下：
                 *      price_adjust_mode=13：price=max（price、bank_account_delta_price）
                 *      price_adjust_mode=23：price=min（price、bank_account_delta_price）
                 **/
                if(cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::ACCEL_MAXIMUM_TRUNCATE
                        || cur_adv->price_adjust_mode == BankAccontPriceAdjustMode::SLOWDOWN_MINIMUM_TRUNCATE){
                    cur_adv->bank_account_delta_price = cur_adv->price;
                    CDEBUG_LOG("bank_account_for_nar unit_id[%lu] maximum truncate price_adjust_mode[%u] "
                            "bank_account_delta_price[%u] price[%u]",
                            cur_adv->unit_id, cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price, cur_adv->price());
                }
                
                /******下面用于nar推全bankaccount过程实验圈单元版本验证****/
                //0:not set;1:all set; 2 version_id==2 not set
                const uint32_t TYPE_SET_ADV_INFO_FOR_NAR_NOT_SET = 0;
                const uint32_t TYPE_SET_ADV_INFO_FOR_NAR_ALL_SET = 1;
                const uint32_t TYPE_SET_ADV_INFO_FOR_NAR_VERSION2_NOT_SET = 2;
                bool is_set = false;
                if (type_set_adv_info_for_nar == TYPE_SET_ADV_INFO_FOR_NAR_ALL_SET){
                    is_set = true;
                } else if (type_set_adv_info_for_nar == TYPE_SET_ADV_INFO_FOR_NAR_VERSION2_NOT_SET &&
                    version_id != BankAccontPriceAdjustModeVersion::PRIICE_ADJUST_MODE_VERSION_2){
                    //not version2 set. for exp
                    is_set = true;
                    CDEBUG_LOG("bank_account_for_nar is_set type_set_adv_info_for_nar %u ",
                            type_set_adv_info_for_nar);
                }
                /***********************end*****************************/
                if(is_set){
                    cur_adv->price_adjust_mode_for_nar = cur_adv->price_adjust_mode;
                    cur_adv->bank_account_delta_price_for_nar = cur_adv->bank_account_delta_price;
                    //bank account字段,默认as透传（兼容nar 未修改price成功的流量，修改成功流量会重新覆盖）. 用于pb日志记录tiptop计算的bank account修改前的price
                    cur_adv->price_before_bank_account_for_nar = cur_adv->price_before_bank_accont;
                }
            }
        }
        return 0;
    }

    std::set<int> bank_account_mod_set;
    if (g_switches_on(bank_account_sec_phase) && PD()->global_params_conf->has_bank_account_mod_list()) {
        const std::string& para_str = PD()->global_params_conf->bank_account_mod_list();
        parse_string_into_int_set(para_str, bank_account_mod_set);
        CDEBUG_LOG("bank_account_mod_list is %s", para_str.c_str());
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        advt_data_t* cur_adv = *iter;

        int unitid_mod = cur_adv->unit_id % FEEDBACK_UNITID_ALL_BUDGET;    //unitid_mod is set for bank_account sec_phase expriments
        if (g_switches_on(bank_account_sec_phase) 
                && bank_account_mod_set.find(unitid_mod) != bank_account_mod_set.end()) {
            if (PD()->global_params_conf->has_bank_account_timestamp_unitid()){
                const uint64_t bank_account_timestamp_unitid = PD()->global_params_conf->bank_account_timestamp_unitid();
                auto* bank_account_timestamp_unitid_ptr = BankAccontDict::seek(bank_account_timestamp_unitid);
                if (bank_account_timestamp_unitid_ptr != NULL) {
                    uint64_t bank_account_dict_timestamp = bank_account_timestamp_unitid_ptr->bank_account_delta_price();
                    time_t now = time(0);
                    if (FLAGS_bda_test) {
                        now = 1641363600;
                    }
                    uint64_t timestamp_delta = now - bank_account_dict_timestamp;
                    CDEBUG_LOG("bank_account_sec_phase selected unitid[%lu] unitid_mod[%d] now[%lu] "
                            "timestamp_delta[%lu]", cur_adv->unit_id, unitid_mod, now, timestamp_delta);
                    if (timestamp_delta > 2400) {
                        //if bank_account dict not update over 40min then continue bank_account strategy
                        CWARNING_LOG("bank_account dict not update by bank_account_dict_timestamp[%lu] now[%lu] "
                                "timestamp_delta[%lu]", bank_account_dict_timestamp, now, timestamp_delta);
                        continue;
                    } else {
                        //run bank_account strategy only when bank_account dict updated recently
                        auto* bank_account_ptr = BankAccontDict::seek(cur_adv->unit_id);
                        if (bank_account_ptr != NULL) {
                            cur_adv->price_adjust_mode = BankAccontPriceAdjustMode(bank_account_ptr->price_adjust_mode());
                            cur_adv->bank_account_delta_price = bank_account_ptr->bank_account_delta_price();
                            CDEBUG_LOG("before bank_account_adjust_price_sec_phase unitid[%lu] bid[%u] "
                                    "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                                    "bank_account_delta_price[%u]", cur_adv->unit_id, cur_adv->bid(), 
                                    cur_adv->price_before_bank_accont, cur_adv->price(), 
                                    cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                            bank_account_adjust_price_sec_phase(cur_adv, params);
                            CDEBUG_LOG("after bank_account_adjust_price_sec_phase unitid[%lu] bid[%u] "
                                    "price_before_bank_accont[%u] price[%u] price_adjust_mode[%u] "
                                    "bank_account_delta_price[%u]", cur_adv->unit_id, cur_adv->bid(), 
                                    cur_adv->price_before_bank_accont, cur_adv->price(), 
                                    cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                        }
                    }
                }
            }
        } else {
            if (g_switches_on(bank_accont)) {
                auto* bank_accont_ptr = BankAccontDict::seek(cur_adv->unit_id);
                if (bank_accont_ptr != NULL) {
                    cur_adv->price_adjust_mode = BankAccontPriceAdjustMode(bank_accont_ptr->price_adjust_mode());
                    CDEBUG_LOG("adv[%lu] price_adjust_mode[%u]", cur_adv->unit_id, cur_adv->price_adjust_mode);
                    if (g_switches_on(enable_delta_price_bank_account)) {
                        cur_adv->bank_account_delta_price = bank_accont_ptr->bank_account_delta_price();
                        CDEBUG_LOG("adv[%lu] unitid[%lu] find price_adjust_mode[%u] and "
                                "bank_account_delta_price[%u]", cur_adv->idea_id, cur_adv->unit_id, 
                                cur_adv->price_adjust_mode, cur_adv->bank_account_delta_price);
                    }
                }
                bank_accont_adjust_price(cur_adv);
            }
        }
    }
    
    return 0;
}


int calc_tax(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        std::string tax_detail_json = adv->tax_detail_json;
        if (!tax_detail_json.empty()) {
            try {
                ReqProcessQueryCtx* req_process_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
                            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
                CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");
                bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(tax_detail_json.c_str());
                if (json_dict.is_null()) {
                    CDEBUG_LOG("process tax_detail_json[%s] fail for null json", 
                            tax_detail_json.c_str());
                    continue;
                }
                uint32_t price_plus_tax = adv->price;
                uint32_t explored_num = 0;
                std::string cur_tax_kfield_info;
                bsl::var::IVar::dict_iterator json_iter = json_dict.dict_begin();
                for (; json_iter != json_dict.dict_end() && explored_num < MAX_TAX_SRC_NUM;
                        ++json_iter, ++explored_num) {
                    bsl::string json_key = json_iter->key();
                    uint32_t cur_tax = json_iter->value().to_uint32() * adv->price / 100;
                    char tax_info_tmp[MAX_TAX_INFO_LEN] = {0};
                    if (explored_num > 0) {
                        cur_tax_kfield_info += "|";
                    }
                    snprintf(tax_info_tmp, MAX_TAX_INFO_LEN, 
                            "%s:%u", json_key.c_str(), cur_tax);
                    price_plus_tax += cur_tax;
                    cur_tax_kfield_info += tax_info_tmp;
                }
                CDEBUG_LOG("price without tax[%u], price with tax[%u], tax_kfield_info[%s]", 
                        adv->price(), price_plus_tax, cur_tax_kfield_info.c_str());
                if (g_switches_on(record_nar_sort_price_info)) {
                    // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                    adv->price_tax_val = price_plus_tax - adv->price;
                }
                adv->price = price_plus_tax;
                snprintf(adv->tax_kfield_info, MAX_TAX_INFO_LEN, 
                        "%s", cur_tax_kfield_info.c_str());
            } catch (const bsl::Exception &cre) {        
                CWARNING_LOG("bsl except msg:%s", cre.what());        
                CWARNING_LOG("bsl except stack:%s", cre.stack());        
                continue;
            } catch (const std::exception &cre) {        
                CWARNING_LOG("std except msg:%s", cre.what());        
                continue;
            } catch (...) {        
                CWARNING_LOG("other except");        
                continue;
            }
        } else {
            CDEBUG_LOG("user_id[%u] didn't hit tax_dict, price[%u]", adv->user_id, adv->price());
        }
    }
    return 0;
}

int cut_price(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (g_switches_on(ocpc_click_bid_cut_price) && 
                adv->is_ocpc_click_bid == 1) {
            if (adv->price > adv->ori_bid) {
                adv->ocpc_ori_price = adv->price;
                adv->price = adv->ori_bid;
                adv->charge_method = ORI_BID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for ORI_BID_PRICE",
                        adv->idea_id, adv->price());
            }

        }
        CDEBUG_LOG("adv[%lu] cut price", adv->idea_id);
    }
    return 0;
}

int set_ocpc_to_ocpm_af_price(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    const float epsilon = 0.05;
    for (iterator iter = advlist->begin(); iter != advlist->end();) { 
        advt_data_t* adv = *iter;
        if (g_switches_on(enable_click_price_in_asp)) {
            if (adv->price_before_bank_accont > 0) {
                adv->click_price = adv->price_before_bank_accont;
            } else {
                adv->click_price = adv->price;
            }
            CDEBUG_LOG("calc_click_price adv[%lu] is click_price[%u] price_bank[%u] price[%u]", 
                    adv->unit_id, adv->click_price, adv->price_before_bank_accont, adv->price());
        }

        if (g_switches_on(enable_calc_first_price) &&
                adv->bid_type == OCPC_BID_TYPE && 
                adv->ocpc_level == OCPC_SECOND_LEVEL &&
                adv->charge_method_tag == FIRST_PRICE) {
            iter++; 
            continue;
        }
        bool use_ori_ctrq = false;
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("adv[%lu] ocpm_use_ocpc_bidtype, do not change bid_type[%u]",
                    adv->idea_id, adv->bid_type);
            uint32_t cpm_price = adv->price * adv->ctrq / 1000;
            CDEBUG_LOG("PreCheck: adv[%lu] ubmq[%u] orig_ctrq[%u]", adv->idea_id, adv->ubmq, adv->orig_ctrq); 
            if (params->if_use_ubmq() && 
                g_switches_on(set_ocpm_price_with_ubmq) &&
                adv->ubmq != 0) {
                cpm_price = adv->price * adv->ubmq / 1000;
                CDEBUG_LOG("adv[%lu] ubmq[%u] change cpc_price[%u] to cpm_price[%u]", 
                adv->idea_id, adv->ubmq, adv->price(), cpm_price);
            } else {
                if (g_switches_on(set_ocpm_price_with_orig_ctrq)) {
                    cpm_price = adv->price * adv->orig_ctrq / 1000;
                    if (g_switches_on(fix_use_ori_ctrq)) {
                        use_ori_ctrq = true;
                    }
                    CDEBUG_LOG("adv[%lu] orig_ctrq[%u] change cpc_price[%u] to cpm_price[%u]", 
                    adv->idea_id, adv->orig_ctrq, adv->price(), cpm_price);
                } else {
                    CDEBUG_LOG("adv[%lu] ctrq[%u] change cpc_price[%u] to cpm_price[%u]", 
                    adv->idea_id, adv->ctrq, adv->price(), cpm_price);
                }
            }

            adv->price = cpm_price;
            //对视频广告扶??
            if (g_switches_on(enable_video_support) 
                && (adv->is_video)
                && !use_ori_ctrq 
                && params->enable_video_support_coe()) {
                CHECK_STAT(adv->video_support_coe > epsilon , -1, "video_support_coe value wrong");
                adv->price = (uint32_t)(adv->price / adv->video_support_coe);
                CDEBUG_LOG("adv[%lu] ocpm_price adjusted by video support coe", adv->idea_id);
                CDEBUG_LOG("ocpm_price fix by ori_ctq");
            }
        }
        iter++; 
    }
    return 0;
}

int revise_ocpm_price_by_ctrq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    //param map
    std::map<uint32_t, float> price_decay_ratio_map;
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(0, params->price_decay_ratio_ctrq_0()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(1, params->price_decay_ratio_ctrq_1()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(2, params->price_decay_ratio_ctrq_2()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(3, params->price_decay_ratio_ctrq_3()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(4, params->price_decay_ratio_ctrq_4()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(5, params->price_decay_ratio_ctrq_5()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(6, params->price_decay_ratio_ctrq_6()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(7, params->price_decay_ratio_ctrq_7()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(8, params->price_decay_ratio_ctrq_8()));
    price_decay_ratio_map.insert(std::pair<uint32_t, float>(9, params->price_decay_ratio_ctrq_9()));
    std::map<uint32_t, float>::iterator it = price_decay_ratio_map.begin();
    while (it != price_decay_ratio_map.end()) {
        CDEBUG_LOG("price_decay_ratio_map set key[%u] val[%0.2f]", it->first, it->second);
        it++;
    }

    //default param
    float price_decay_ratio_ctrq_default = params->price_decay_ratio_ctrq_default();
    CDEBUG_LOG("up price_decay_ratio_ctrq_default[%0.2f]", price_decay_ratio_ctrq_default);
    for (iterator iter = advlist->begin(); iter != advlist->end();) { 
        advt_data_t* adv = *iter;
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->bid_type == CPM_BID_TYPE) {
            uint32_t param_index = adv->ctrq / (Q_FACTOR / 100);
            if (price_decay_ratio_map.find(param_index) != price_decay_ratio_map.end() && 
                    price_decay_ratio_map[param_index] > 0 && 
                    price_decay_ratio_map[param_index] <= 1) {
                uint32_t temp_price = (uint32_t)(adv->price * price_decay_ratio_map[param_index]);
                CDEBUG_LOG("ocpc_to_ocpm adv[%lu] revise price[%u] to new_price[%u] by "
                        "price_decay_ratio_map key[%u] val[%0.2f]", adv->idea_id, 
                        adv->price(), temp_price, param_index, price_decay_ratio_map[param_index]);
                adv->price = temp_price;
            } else if (price_decay_ratio_ctrq_default > 0 && 
                    price_decay_ratio_ctrq_default <= 1) {
                uint32_t temp_price = (uint32_t)(adv->price * price_decay_ratio_ctrq_default);
                CDEBUG_LOG("ocpc_to_ocpm adv[%lu] revise price[%u] to new_price[%u] by "
                        "price_decay_ratio_ctrq_default[%0.2f]", adv->idea_id, 
                        adv->price(), temp_price, price_decay_ratio_ctrq_default);
                adv->price = temp_price;
            
            }
        }
        iter++;
    } 
    return 0;
}

int revise_ocpm_price_by_ctrq_with_dict(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    uint32_t ctrq_seg_num = params->ctrq_seg_num();
    uint32_t is_revise_price_by_ctrq = params->is_revise_price_by_ctrq();
    //ctrq_seg_num exception
    if (ctrq_seg_num == 0 or ctrq_seg_num > Q_FACTOR) {
        CWARNING_LOG("ctrq_seg_num[%u] is exception val", ctrq_seg_num);
        return -1;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) { 
        advt_data_t* adv = *iter;
        if (g_switches_on(enable_calc_first_price) &&
                adv->bid_type == OCPC_BID_TYPE && 
                adv->ocpc_level == OCPC_SECOND_LEVEL &&
                adv->charge_method_tag == FIRST_PRICE) {
            iter++; 
            continue;
        }
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("label12 adv[%lu] bid_type[%u] ocpm_level[%u]",
                    adv->idea_id, adv->bid_type, adv->ocpm_level);
            uint32_t ctrq_seg = adv->orig_ctrq / ctrq_seg_num;
            CDEBUG_LOG("calc ctrq_seg[%u] by orig_ctrq[%u] / ctrq_seg_num[%u]", 
                    ctrq_seg, adv->orig_ctrq, ctrq_seg_num);
            if (is_revise_price_by_ctrq == 1) {
                ctrq_seg = adv->ctrq / ctrq_seg_num;
                CDEBUG_LOG("update ctrq_seg[%u] by ctrq[%u] / ctrq_seg_num[%u]", 
                        ctrq_seg, adv->ctrq, ctrq_seg_num);
            } else if (is_revise_price_by_ctrq == 3) {
                ctrq_seg = adv->ubmq / ctrq_seg_num;
                CDEBUG_LOG("update ctrq_seg[%u] by ubmq[%u] / ctrq_seg_num[%u]", 
                        ctrq_seg, adv->ubmq, ctrq_seg_num);
            }
            const feed::feedas::new_dict::z::ReviseOcpmPriceCtrq::V* price_revise_res_ptr = NULL;
            float price_revise_ratio = 1.0;
            if ((price_revise_res_ptr = ReviseOcpmPriceCtrqDict::seek(src_id, ctrq_seg)) != NULL) {
                float price_revise_ratio_temp = price_revise_res_ptr->price_revise_ratio();
                if (price_revise_ratio_temp > 0) {
                    price_revise_ratio = price_revise_ratio_temp;
                    CDEBUG_LOG("update src_id[%d] adv[%lu] price_revise_ratio[%0.2f] "
                            "by ctrq_seg[%u]", src_id, adv->idea_id, 
                            price_revise_ratio, ctrq_seg);
                } else {
                    CWARNING_LOG("price_revise_ratio_temp[%0.2f] is negative or zero", 
                            price_revise_ratio_temp);
                }
            }
            uint32_t temp_price = (uint32_t)(adv->price * price_revise_ratio);
            CDEBUG_LOG("ocpc_to_ocpm adv[%lu] revise price[%u] to new_price[%u] by "
                    "price_revise_ratio[%0.2f]", adv->idea_id, 
                    adv->price(), temp_price, price_revise_ratio);
            adv->price = temp_price;
            if (is_revise_price_by_ctrq == 1) {
                adv->cali_price_q = adv->ctrq * price_revise_ratio;
                CDEBUG_LOG("cali_price_q[%u] from ctrq[%u]", 
                        adv->cali_price_q, adv->ctrq);
            } else if (is_revise_price_by_ctrq == 3) {
                adv->cali_price_q = adv->ubmq * price_revise_ratio;
                CDEBUG_LOG("cali_price_q[%u] from ubmq[%u]", 
                        adv->cali_price_q, adv->ubmq);
            } else {
                adv->cali_price_q = adv->orig_ctrq * price_revise_ratio;
                CDEBUG_LOG("cali_price_q[%u] from orig_ctrq[%u]", 
                        adv->cali_price_q, adv->orig_ctrq);
            }
        }
        iter++;
    }
    return 0;
}

char REVISE_OCPM_PRICE_SCVR_DICT[] = "revise_ocpm_price_scvr";
int revise_ocpm_price_by_scvr_with_dict(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    uint64_t scvr_seg_base = params->scvr_seg_base();
    uint32_t is_revise_price_by_scvr = params->is_revise_price_by_scvr();
    //scvr_seg_base exception
    if (scvr_seg_base == 0 or scvr_seg_base > LONG_Q_FACTOR) {
        CWARNING_LOG("scvr_seg_base[%u] is exception val", scvr_seg_base);
        return -1;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) { 
        advt_data_t* adv = *iter;
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            uint64_t scvr_seg = adv->ori_scvr / scvr_seg_base;
            CDEBUG_LOG("calc scvr_seg[%lu] by ori_scvr[%lu] / scvr_seg_base[%lu]", 
                    scvr_seg, adv->ori_scvr, scvr_seg_base);
            if (is_revise_price_by_scvr) {
                scvr_seg = adv->scvr / scvr_seg_base;
                CDEBUG_LOG("update scvr_seg[%lu] by scvr[%lu] / scvr_seg_base[%u]", 
                        scvr_seg, adv->scvr, scvr_seg_base);
            }
            const feed::feedas::new_dict::z::ReviseOcpmPriceScvr::V* price_revise_res_ptr = NULL;
            float price_revise_ratio = 1.0;
            if ((price_revise_res_ptr = ReviseOcpmPriceScvr::seek(src_id, scvr_seg)) != NULL) {
                float price_revise_ratio_dict = price_revise_res_ptr->price_revise_ratio();
                if (price_revise_ratio_dict > 0) {
                    price_revise_ratio = price_revise_ratio_dict;
                    CDEBUG_LOG("update src_id[%d] adv[%lu] price_revise_ratio[%0.2f] "
                            "by scvr_seg[%lu]", src_id, adv->idea_id, 
                            price_revise_ratio, scvr_seg);
                } else {
                    CWARNING_LOG("price_revise_ratio_dict[%0.2f] is negative or zero", 
                            price_revise_ratio_dict);
                }
            }
            uint32_t revise_price = (uint32_t)(adv->price * price_revise_ratio);
            CDEBUG_LOG("ocpc_to_ocpm adv[%lu] revise price[%u] to new_price[%u] by "
                    "price_revise_ratio[%0.2f]", adv->idea_id, 
                    adv->price(), revise_price, price_revise_ratio);
            adv->price = revise_price;
        }
    }
    return 0;
}

int revise_ocpm_price_common(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("into revise_ocpm_price_common");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("now adv[%lu]", adv->unit_id);
        if (g_switches_on(enable_calc_first_price) &&
                adv->bid_type == OCPC_BID_TYPE && 
                adv->ocpc_level == OCPC_SECOND_LEVEL &&
                adv->charge_method_tag == FIRST_PRICE) {
            iter++; 
            continue;
        }
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            if (g_switches_on(use_ocpm_price_adjust_ratio)) {
                float ocpm_price_ajust_ratio = params->ocpm_price_ajust_ratio();
                if (ocpm_price_ajust_ratio <= 0) {
                    CFATAL_LOG("ocpm_price_ajust_ratio exception: srcid[%d], ratio[%f]",
                            src_id, ocpm_price_ajust_ratio);
                    return 0;
                }
                uint32_t ori_price = adv->price;
                uint32_t cpm_price = ori_price * ocpm_price_ajust_ratio;
                if (cpm_price <= 0) {
                    cpm_price = ori_price;
                }
                adv->price = cpm_price;
                CDEBUG_LOG("revise_ocpm_price: adv[%lu], ori_price[%u] ratio[%f] price[%u]",
                        adv->unit_id, ori_price, ocpm_price_ajust_ratio, adv->price());
                CDEBUG_LOG("revise_ocpm_price_common executed");
            }
        }
        iter++;
    }
    return 0;
}

char ANDERSEN_SELFIMG_EDIT_DICT[] = "andersen_selfimg_edit_dict";
int andersen_selfimg_edit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    if (g_switches_on(image_enhancement)) {
        CDEBUG_LOG("move image enhancement to adrest, skip");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t req_num = aspreq_data.req_num[0];
    uint32_t imgedit_adv_truncate_num = std::max(params->imgedit_adv_truncate_num(), req_num + 1);
    CDEBUG_LOG("imgedit_adv_truncate_num is [%d]", imgedit_adv_truncate_num);
    // 获取自提图处理模式，默认值为0
    uint32_t self_image_edit_mode = 0;
    self_image_edit_mode = params->self_image_edit_mode();
    CDEBUG_LOG("conf self_image_edit_mode is [%d]", self_image_edit_mode);
    
    int i = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            continue;
        }
        uint64_t idea_id = adv->idea_id;
        // 排除编辑图对优选策略的干扰
        if (adv->is_program_idea || adv->dynamic_ad > 0) {
            CDEBUG_LOG("adv[%lu] pass edit strategy because of mtq", idea_id);
            continue;
        }
        // 编辑图黑名单过滤
        if (andersen_editimg_blacklist(adv) > 0) {
            CDEBUG_LOG("adv[%lu] edit img replace match blacklist", idea_id);
            continue;
        }
        if (i >= imgedit_adv_truncate_num) {
            CDEBUG_LOG("adv[%lu] exceed imgedit truncate num", idea_id);
            return 0;
        }
        ++i;
        // 查询词表
        const feed::feedas::new_dict::z::AndersenSelfimgEditDict::V* selfimg_edit_res_ptr = NULL;
        if ((selfimg_edit_res_ptr = AndersenSelfimgEditDict::seek(idea_id)) == NULL) {
            CDEBUG_LOG("adv[%lu] find no self change material", idea_id);
            continue;
        }
        try {
            // 校验自提图csid是否一??
            // 广告自提图的csid
            std::vector<std::string>::iterator csid_iter = adv->pic_csid.begin();
            std::string csid_key = "";
            for (; csid_iter != adv->pic_csid.end(); ++csid_iter) {
                if (*csid_iter != "-" && *csid_iter != "") {
                    csid_key += (*csid_iter);
                    if (csid_iter + 1 != adv->pic_csid.end()) {
                        csid_key += "#";
                    }
                }
            }
            if (csid_key == "") {
                CDEBUG_LOG("adv[%lu] csid is empty", idea_id); 
                continue;
            }
            // 校验
            const std::string dict_csid = selfimg_edit_res_ptr->ori_csid().c_str();
            if (strcmp(csid_key.c_str(), dict_csid.c_str()) != 0) {
                CDEBUG_LOG("adv[%lu] csid check fail", idea_id);
                continue;
            }
            const std::string change_imgs_json = selfimg_edit_res_ptr->change_imgs().c_str();
            bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& change_imgs = jd.deserialize(change_imgs_json.c_str());
            size_t change_dict_size = change_imgs.size();
            if (change_dict_size == 0) {
                continue;
            }
            // 默认取排在最前面的物??
            bsl::var::Dict& change_dict  = p_resource_pool->create<bsl::var::Dict>();
            if (self_image_edit_mode == 0) {
                change_dict = change_imgs[0];
                if (andersen_selfimg_change(q_ctx, adv, change_dict) > 0) {
                    CDEBUG_LOG("adv[%lu] change selfimg csid success", idea_id);
                }
            } else {
                // 按image_replace.conf的配置选取对应的自提图处理方式的物??
                for (size_t pic_idx = 0; pic_idx < change_dict_size; pic_idx++) {
                    if (!change_imgs[pic_idx]["mode"].is_null()){
                        uint32_t edit_mode = std::atoi(change_imgs[pic_idx]["mode"].c_str());
                        if (edit_mode == self_image_edit_mode) {
                            change_dict = change_imgs[pic_idx];
                            if (andersen_selfimg_change(q_ctx, adv, change_dict) > 0) {
                                CDEBUG_LOG("adv[%lu] change selfimg csid success", idea_id);
                                break;
                            }
                        }
                    }
                }
            }
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            continue;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            continue;
        } catch (...) {
            CWARNING_LOG("other except");
            continue;
        }
    }

    return 0;
}

int andersen_editimg_blacklist(advt_data_t* adv) {
    if (adv == NULL) {
        return 1;
    }
    return 0;
}

int andersen_selfimg_change(
        QueryContext* q_ctx,
        advt_data_t* adv,
        bsl::var::Dict& change_dict) {
    try {
        size_t adv_img_num = adv->pic_csid.size();
        uint32_t edit_mode = std::atoi(change_dict["mode"].c_str());
        size_t img_size = change_dict["pictures"].size();
        if (img_size != adv_img_num) {
            return 0;
        }
        // 修改imgurl，csid
        std::vector<std::string> csid_array;
        for (size_t pic_idx = 0; pic_idx < adv_img_num; ++pic_idx) {
            // imgurl（换的imgurl写到adv中，到post阶段再替换）
            if (change_dict["pictures"][pic_idx]["image"].is_null()) {
                CDEBUG_LOG("image dict pictures index[%d] image is null", (int)pic_idx);
                return 0;
            }
            std::string change_imgurl = change_dict["pictures"][pic_idx]["image"].c_str();
            adv->selfimg_edit_imgurls.push_back(change_imgurl);
            // csid
            if (change_dict["pictures"][pic_idx]["csid"].is_null()) {
                CDEBUG_LOG("image dict pictures index[%d] csid is null", (int)pic_idx);
                return 0;
            }
            std::string new_csid = change_dict["pictures"][pic_idx]["csid"].c_str();
            csid_array.push_back(new_csid);
        }
        CDEBUG_LOG("adv[%lu] ori self csid[%s]", adv->idea_id, adv->pic_csid[0].c_str());
        adv->pic_csid = csid_array;
        std::vector<uint64_t> new_pic_csid64;
        for (int i = 0; i < csid_array.size(); i++) {
            uint64_t csid = csid_to_uint64(csid_array[i]);
            new_pic_csid64.emplace_back(csid);
            CDEBUG_LOG("adv[%lu] andersen edit pic csid64 [%lu]", adv->idea_id, csid);
        }
        adv->pic_csid64 = new_pic_csid64;
        CDEBUG_LOG("adv[%lu] changed csid[%s]", adv->idea_id, adv->pic_csid[0].c_str());
        adv->andersen_selfimg_edit_mode = edit_mode;
        CDEBUG_LOG("adv[%lu] change mode[%d]", adv->idea_id, adv->andersen_selfimg_edit_mode);
        return 1;
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return 0;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return 0;
    } catch (...) {
        CWARNING_LOG("other except");
        return 0;
    }
}

//adjust the price to help some cmatch
int bes_adjust_price(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        
        CDEBUG_LOG("bes_adjust_price_update, adv_type [%u]", (*it)->bid_type);
        CDEBUG_LOG("adjust price using ratio: [%0.1f]",(*it)->adv_price_ratio);
        uint32_t price_before = (*it)->price;
        (*it)->price = static_cast<uint32_t>((*it)->price * (*it)->adv_price_ratio);
        CDEBUG_LOG("adv price ratio: price[%u], price_before[%u], adv_sort_ratio[%0.1f]",
        (*it)->price(), price_before, (*it)->adv_price_ratio);
    }
    return 0;
}

//adjust min price , currently used in game_midpage
int min_price_adjust(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
                -1, "q_ctx or advlist or params is null");
    
    if (!g_switches_on(game_midpage_min_price_adjust)) {
        return 0;
    }

    uint32_t min_price = params->min_price();

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        uint32_t ori_price = (*it)->price;

        if ((g_switches_on(game_midpage_min_price_adjust)) && ((*it)->price < min_price)) {
            CDEBUG_LOG("adjust price using limit min price: [%u]", min_price);
            (*it)->price = min_price;
        }
            
        if ((*it)->price > (*it)->ori_bid) {
                (*it)->price = (*it)->ori_bid;
        }
        CDEBUG_LOG("adjust adv price with min_price: from [%u] to [%u]", 
                         ori_price, (*it)->price());
    }
    return 0;
}

//set the upper limit and lower limit for bes_price
int bes_price_upper_lower_limits(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        CDEBUG_LOG("bes price before upper limit: price[%u] ori_bid[%u]",
                        (*it)->price(), (*it)->ori_bid);
        if (g_switches_on(bes_price_max_min_thr) && params->limit_price_no_more_than_ori_bid()) {
            if (!((*it)->bid_type == OCPC_BID_TYPE && (*it)->ocpc_level == OCPC_SECOND_LEVEL)) {
                if ((*it)->price > (*it)->ori_bid) {
                    (*it)->price = (*it)->ori_bid;
                }
                CDEBUG_LOG("bes_price_upper_limit_update, adv_type [%u]",
                                 (*it)->bid_type);
            }
        }
        CDEBUG_LOG("bes price after upper limit: price[%u]", (*it)->price());
        CDEBUG_LOG("bes price before lower limit: price[%u] minbid[%u]",
                        (*it)->price(), (*it)->minbid);
        if (g_switches_on(bes_price_max_min_thr) && params->limit_price_no_less_than_min_bid()) {
            if ((*it)->price < (*it)->minbid) {
                (*it)->price = (*it)->minbid;
            }
        }
        CDEBUG_LOG("bes price after lower limit: price[%u]", (*it)->price());
        if (params->is_set_max_price()) {
            uint32_t max_price = params->max_price_value();
            if ((*it)->price > max_price) {
                (*it)->price = max_price;
                CDEBUG_LOG("bes price is too larger, after adjust[%d]", (*it)->price());
            }
        }
    }
    return 0;
}

char PROMOTE_QUANTITY_PRICE_RATIO_DICT[] = "promote_quantity_price_ratio_dict";
int promote_quantity_price_ratio_adjust(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
               -1, "q_ctx or advlist or params is null");
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if ((*it)->bid_type == OCPC_BID_TYPE &&
                (*it)->ocpc_level == OCPC_SECOND_LEVEL) {
            uint32_t ocpc_common_tag = (*it)->ocpc_common_tag;
            if (ocpc_common_tag & OCPC_HOLIDAY_PROMOTE_QUANTITY == OCPC_HOLIDAY_PROMOTE_QUANTITY) {
                uint32_t pre_price = (*it)->price;
                CDEBUG_LOG("unit_id[%lu] before common price adjust, price[%u]", (*it)->unit_id, (*it)->price());
                float promote_quantity_price_ratio = params->promote_quantity_price_ratio();
                (*it)->price = (promote_quantity_price_ratio <= 1e-6) ? \
                        pre_price : static_cast<uint32_t>((*it)->price * promote_quantity_price_ratio);
                CDEBUG_LOG("unit_id[%lu] after common price_ratio[%f] adjust, price[%u]",
                                 (*it)->unit_id, params->promote_quantity_price_ratio(), (*it)->price());
                const feed::feedas::new_dict::z::PromoteQuantityPriceRatioDict::V* result_ptr = NULL;
                if ((result_ptr = PromoteQuantityPriceRatioDict::seek((*it)->unit_id)) != NULL) {
                    float price_ratio = result_ptr->price_ratio();
                    (*it)->price = (price_ratio <= 1e-6) ? \
                        (*it)->price : static_cast<uint32_t>((*it)->price * price_ratio);
                    CDEBUG_LOG("unit_id[%lu] hit dict, set special price_ratio[%f] by dict, final price[%u]",
                                     (*it)->unit_id, price_ratio, (*it)->price());
                } else {
                    CDEBUG_LOG("unit_id[%lu] is not exist in dict", (*it)->unit_id);
                }
            }
        }
    }
    return 0;
}

bool get_next_need_adv(
        const PluginParams* params,
        adv_list_t* advlist,
        iterator& iter
        ) {
    //下一个和当前adv userid不同的adv?? next_need_adv
    //若有next need adv 返回true，iter为next_need_adv
    //若无 返回false
    uint64_t user_id = (*iter)->user_id;
    iter++;
    for (; iter!= advlist->end(); iter++) {
        advt_data_t* adv = *iter;
        if (adv->user_id != user_id) {
            CDEBUG_LOG("get next need adv[%lu] for user_id[%u]",
                        adv->idea_id, adv->user_id);
            return true;
        }
    } 
    return false;  
}

int get_cur_need_adv(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist,
        std::map<uint32_t, uint32_t>& user_dedup_map,
        std::set<uint64_t>& plan_dedup_set,
        iterator& iter
        ) {
    //若有cur need adv 返回 0，iter为cur need adv
    //若无，返??-1
    uint32_t is_userid_freq_dedup = params->is_userid_freq_dedup();
    uint32_t userid_freq_limit_num = params->userid_freq_limit_num();

    // 按mining_type跳过的过??
    std::set<uint32_t> bes_thr_filter_pass_miningtype_set;
    if (g_switches_on(bes_remarket_v9)) {
        if (PD()->global_params_conf->has_bes_thr_filter_pass_miningtype_list()) {
            const std::string& bes_thr_filter_pass_miningtype_list =
                PD()->global_params_conf->bes_thr_filter_pass_miningtype_list();
            bes_thr_filter_pass_miningtype_set.clear();
            parse_string_into_uint_set(bes_thr_filter_pass_miningtype_list, bes_thr_filter_pass_miningtype_set);
            CDEBUG_LOG("get_cur_need_adv: global_params->bes_thr_filter_pass_miningtype_set size[%u]",
                    bes_thr_filter_pass_miningtype_set.size());
        }
    }

    const uint32_t bes_support_pass_dup_filter = PD()->global_params_conf->bes_support_pass_dup_filter();

    for (; iter!= advlist->end();) {
        advt_data_t* adv = *iter;
        
        /****** bes-boost跳过过滤插件 ******/
        if ((!g_switches_on(bes_support_v3)) && g_switches_on(bes_support_v2) && 
                (bes_support_pass_dup_filter & adv->bes_support_type_new > 0)) {
            CDEBUG_LOG("adv[%lu] bes_support_type_new[%u] bes_support_pass_dup_filter[%u], pass filter",
                    adv->idea_id, adv->bes_support_type_new, bes_support_pass_dup_filter);
            return 0;
        }

        if (g_switches_on(bes_support_v3) && 
                ((bes_support_pass_dup_filter & adv->bes_support_type_new) > 0)) {
            CDEBUG_LOG("bes_support_v3->adv[%lu] bes_support_type_new[%u] bes_support_pass_dup_filter[%u], pass filter",
                    adv->idea_id, adv->bes_support_type_new, bes_support_pass_dup_filter);
            return 0;
        }

        // 主要是针对再营销或者高优通道跳过去重过滤
        if (g_switches_on(bes_remarket_v9)) {
            if (bes_thr_filter_pass_miningtype_set.find(adv->mining_type) 
                    != bes_thr_filter_pass_miningtype_set.end()) {
                CDEBUG_LOG("get_cur_need_adv: bes_thr_filter_pass_miningtype, adv[%lu] mining_type[%u], pass filter",
                        adv->unit_id, adv->mining_type);
                return 0;
            }
        }

        //重复plan过滤??
        if (plan_dedup_set.find(adv->plan_id) != plan_dedup_set.end()) {
            CDEBUG_LOG("now filter adv[%lu] for plan_id[%lu] dedup",
                    adv->idea_id, adv->plan_id);
            DEBUG_RECORD_DELETED_ADV(adv, "plan_id dedup");
            RECORD_ADV_MONITOR(q_ctx, adv, PLAN_DEDUP_NUM, -1);
            iter = advlist->delete_adv(iter, PLAN_DEDUP_NUM);
            continue;
        }
        //重复user频次超限过滤??
        if (is_userid_freq_dedup &&
                user_dedup_map.count(adv->user_id) != 0 && 
                user_dedup_map[adv->user_id] >= userid_freq_limit_num) {
            CDEBUG_LOG("now filter adv[%lu] for user_id[%u] freq dedup",
                adv->idea_id, adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "user_id dedup");
            RECORD_ADV_MONITOR(q_ctx, adv, USER_DEDUP_NUM, -1);
            iter = advlist->delete_adv(iter, USER_DEDUP_NUM);
            continue;
        }
        return 0;
    }  
    return -1;  
}

bool get_adv_calc_price_cpm(
        advt_data_t* adv_data,
        std::vector<double> cpm_thr_list,
        double& calc_price_cpm
        ) {
    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }
    if (cpm_thr_list.empty()) {
        CDEBUG_LOG("cpm thr list is empty");
        return false;
    }
    bool under_all_cpm_thr = false;
    double adv_sort_cpm = adv_data->multarget_pricesort_score;
    float ad_cpm_ratio = adv_data->ad_cpm_ratio;
    ad_cpm_ratio = ad_cpm_ratio <= 1e-6 ? 1.0 : ad_cpm_ratio;

    for (int i = 0; i < cpm_thr_list.size(); ++i) {
        double cpm_thr = cpm_thr_list[i] / ad_cpm_ratio;
        if (cpm_thr <= adv_sort_cpm) {
            calc_price_cpm = cpm_thr;
            under_all_cpm_thr = true;
        } else {
            break;
        }
    }
    CDEBUG_LOG("adv[%lu] set price_cpm[%0.2f]", adv_data->idea_id, calc_price_cpm);
    return under_all_cpm_thr;
}

// 激励图集逻辑
char BES_ENCOURAGE_PICS_ADCPM_DICT[] = "bes_encourage_pics_adcpm_dict";
int bes_check_encourage_pics(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CDEBUG_LOG("enter bes_check_encourage_pics");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    
    // 公平竞价：计算图片整体cpm，与第一个视频比较；
    if (g_switches_on(enable_encourage_pics) && td.aspreq_data.template_ad_num > 0) {
        if (advlist->empty()) {
            CDEBUG_LOG("advlist is empty");
            return 0;
        }
        
            // 图集、视频公平竞价，图集整体cpm高，则删除视频；否则，删除图片
        advlist->sort(multarget_cpm_compare);
        advlist->print_advlist("advlist print after multarget_cpm_compare in bes_check_encourage_pics");

        // 广告队列中前6个图片加入vec,然后从词表中取出cpm进行计算
        // 同时取出第一个视频的cpm，进行比较，在第二次遍历中判断删除视频还是图片
        //std::vector<double> pics_score_vec;
        std::vector<advt_data_t*> pics_list;
        double top_video_score = 0.0;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            // test
            CDEBUG_LOG("adv[%lu],is_video[%d], multarget_pricesort_score=[%f]", 
                adv->idea_id, adv->is_video, adv->multarget_pricesort_score);
            if (!adv) {
                continue;
            }
            if (adv->is_video && !td.aspreq_data.is_contain_video) {
                top_video_score = adv->multarget_pricesort_score;
                td.aspreq_data.is_contain_video = true;
            } else if (!adv->is_video && pics_list.size() <= td.aspreq_data.template_ad_num) {
                pics_list.emplace_back(adv);
            }
        }
        CDEBUG_LOG("top_video_score=[%f]", top_video_score);
        // 图片整体cpm和top1视频cpm竞价
        const char* tu = td.aspreq_data.chargelog[0].tu;
        const uint32_t cmatch = td.aspreq_data.cmatch[0];
        //std::vector<float> pics_cpm_ratio;
        uint32_t ratio_vec_size = 0;
        double total_pics_score = 0.0;

        const feed::feedas::new_dict::z::BesEncouragePicsAdcpmDict::V* bes_encourage_pics_adcpm_ptr = NULL;
        if (((bes_encourage_pics_adcpm_ptr = BesEncouragePicsAdcpmDict::seek(cmatch, tu)) != NULL) ||
                ((bes_encourage_pics_adcpm_ptr = BesEncouragePicsAdcpmDict::seek(cmatch, "*")) != NULL)) {
            float total_pics_adcpm_ratio = bes_encourage_pics_adcpm_ptr->total_adcpm_ratio();
            ratio_vec_size = bes_encourage_pics_adcpm_ptr->pics_adcpm_ratio_vec_size();
            CDEBUG_LOG("hit bes_encourage_pics_adcpm_ratio cmatch[%u] tu[%s] ratio_vec_size[%u]", 
                cmatch, tu, ratio_vec_size);
            for (int idx = 0; idx < ratio_vec_size && idx < pics_list.size(); ++idx) {
                float ori_cpm_ratio = pics_list[idx]->ad_cpm_ratio;
                const auto cpm_ratio = bes_encourage_pics_adcpm_ptr->pics_adcpm_ratio_vec(idx);
                total_pics_score += total_pics_adcpm_ratio * cpm_ratio * pics_list[idx]->multarget_pricesort_score;
                pics_list[idx]->ad_cpm_ratio = ori_cpm_ratio * cpm_ratio * total_pics_adcpm_ratio;
                CDEBUG_LOG("adjust ad_cpm_ratio from [%f] to [%f]", 
                    ori_cpm_ratio, pics_list[idx]->ad_cpm_ratio());
            }

            CDEBUG_LOG("total_pics_score=[%f]", total_pics_score);
            if (total_pics_score > top_video_score) {
                td.aspreq_data.encourage_pics_return_pics = true;
                CDEBUG_LOG("total_pics_score=[%f], top_video_score=[f%]",
                    total_pics_score, top_video_score);
            }
        }

        // 图集cpm高，删除视频
        if (td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.is_contain_video) {
            for (iterator iter = advlist->begin(); iter != advlist->end();) {
                advt_data_t* adv = *iter;
                CDEBUG_LOG("adv[%lu],is_video[%d], multarget_pricesort_score=[%lu]", 
                    adv->idea_id, adv->is_video, adv->multarget_pricesort_score);
                if (adv->is_video) {
                    CDEBUG_LOG("encourage pics return pics[%d], filter video adv[%lu]",
                            td.aspreq_data.encourage_pics_return_pics, adv->idea_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "encourage pics delete pic adv");
                    RECORD_ADV_MONITOR(q_ctx, adv, ENCOURAGE_PICS_VIDEO_LOW_CPM_FLT, -1);
                    iter = advlist->delete_adv(iter, ENCOURAGE_PICS_VIDEO_LOW_CPM_FLT);
                    continue;
                } else {
                    ++iter;
                }
            }
        } else if (!td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.is_contain_video) {
            // 队列包含视频 且 视频cpm高，删除图片
            for (iterator iter = advlist->begin(); iter != advlist->end();) {
                advt_data_t* adv = *iter;
                CDEBUG_LOG("adv[%lu],is_video[%d], multarget_pricesort_score=[%lu]", 
                    adv->idea_id, adv->is_video, adv->multarget_pricesort_score);
                if (!adv->is_video) {
                    CDEBUG_LOG("encourage pics return pics[%d], filter pic adv[%lu]",
                            td.aspreq_data.encourage_pics_return_pics, adv->idea_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "encourage pics delete pic adv");
                    RECORD_ADV_MONITOR(q_ctx, adv, ENCOURAGE_PICS_LOW_CPM_FLT, -1);
                    iter = advlist->delete_adv(iter, ENCOURAGE_PICS_LOW_CPM_FLT);
                    continue;
                } else {
                    ++iter;
                }
            }
        } else if (!td.aspreq_data.is_contain_video) { // 广告队列仅包含图片，设置返回图片标志位 用来后面设置截断数
            td.aspreq_data.encourage_pics_return_pics = true; 
            CDEBUG_LOG("encourage pics advlist contains only pics, encourage_pics_return_pics[%d]",
                td.aspreq_data.encourage_pics_return_pics);
        }
    }
    return 0;
}


int one_click_inherit_should_take_effect(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CDEBUG_LOG("one_click_inherit enter one_click_inherit_should_take_effect");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    
    if (!g_switches_on(enable_one_click_inherit)) {
        return 0;
    }

    if (!advlist || advlist->empty()) {
        CDEBUG_LOG("one_click_inherit one_click_inherit_should_take_effect advlist is empty");
        return 0;
    }

    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t as_truncate_num = aspreq_data.as_truncate_num;

    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("one_click_inherit advlist print before one_click_inherit_should_take_effect");

    uint32_t rank = 0;
    unordered_map<uint64_t, advt_data_t*> winning_unitid2adv_item;
    winning_unitid2adv_item.reserve(as_truncate_num);
    // Put the unit_id of the winning ad into winning_unitid2adv_item
    for (iterator iter = advlist->begin(); iter != advlist->end() && ++rank <= as_truncate_num; ++iter) {
        advt_data_t* adv = *iter;
        if(!adv) continue;
        if (winning_unitid2adv_item.find((adv->unit_id)) == winning_unitid2adv_item.end()) {
            if (!is_inheritor(adv)) {
                winning_unitid2adv_item[adv->unit_id] = adv;
                CDEBUG_LOG("one_click_inherit winning_unitid2adv_item added unit_id[%lu]", (adv)->unit_id);
            }
        }
    }

    // Find the parent ad, align the child's key indicators with the parent, and delete the parent
    rank = 0;
    unordered_set<const advt_data_t*> advs_to_be_deleted;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if(!adv || adv->inherit_status != 1) continue;
        ++rank;
        if (is_inheritor(adv)) {
            if (!find_parent(adv, winning_unitid2adv_item, advs_to_be_deleted)) {
                // Because inheritor_state > INHERITOR_STATE_NON_INHERITED, if the child ad does not win by 
                // replacing the parent ad in the end, the child ad needs to be deleted to prevent it from accidentally winning in subsequent steps.
                advs_to_be_deleted.emplace(adv);
                CDEBUG_LOG("one_click_inherit Marked inheritor ad for deletion: unit_id[%lu]", (adv)->unit_id);
            }
        } else {
            if (rank <= as_truncate_num) continue;
            
            if (!find_parent(adv, winning_unitid2adv_item, advs_to_be_deleted)) {
                CDEBUG_LOG("one_click_inherit find_parent failed for non-inheritor ad: unit_id[%lu]", (adv)->unit_id);
            }
        }
    }
    
    // Delete a parent ad that has transferred its winning chance to a child ad
    // And child ads that must rely on the parent ad to win, but actually cannot win because the parent ad is no longer there.
    rank = 0;
    if (advs_to_be_deleted.size() > 0) {
        for (iterator iter = advlist->begin(); iter != advlist->end() && ++rank <= as_truncate_num;) {
            if(!(*iter)) {
                ++iter;
                continue;
            }
            if ((*iter) && advs_to_be_deleted.count(*iter)) {
                RECORD_ADV_MONITOR(q_ctx, *iter, INHERITANCE_DEDUP_NUM, -1);
                CDEBUG_LOG("one_click_inherit advs_to_be_deleted deleting ad: unit_id[%lu]", (*iter)->unit_id);
                iter = advlist->delete_adv(iter, INHERITANCE_DEDUP_NUM);
            } else {
                ++iter;
            }
        }
    }

    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("one_click_inherit advlist print after one_click_lift_should_take_effect");
    
    CDEBUG_LOG("one_click_inherit exit one_click_inherit_should_take_effect");
    return 0;
}

bool find_parent(advt_data_t* adv, unordered_map<uint64_t, advt_data_t*>& winning_unitid2adv_item, unordered_set<const advt_data_t*>& advs_to_be_deleted) {
    if (!adv) return false;
    CDEBUG_LOG("Entering find_parent for unit_id[%lu]", adv->unit_id);
    for (const auto& cur_unit_id : adv->unit_ids_inherited_from) {
        const auto& cur_found_iter = winning_unitid2adv_item.find(cur_unit_id);
        if (cur_found_iter != winning_unitid2adv_item.end() && cur_found_iter->second) {
            const auto& parent_adv = cur_found_iter->second;
            // Prevent repeated inheritance, only one chance of winning can be inherited
            if (!advs_to_be_deleted.count(parent_adv) 
                && ((is_ocpc(adv) && is_ocpc(parent_adv)) || (is_ocpm(adv) && is_ocpm(parent_adv)))) {
                reuse_inherited_value_final(parent_adv, adv);
                advs_to_be_deleted.emplace(parent_adv);
                adv->inheritor_state = INHERITOR_STATE_FILTERED_AT_AS;
                adv->final_unit_id_inherited_from = parent_adv->unit_id;
                CDEBUG_LOG("one_click_inherit Parent(unit_id[%lu]) ad found and processed for unit_id[%lu]",parent_adv->unit_id, adv->unit_id);
                return true;
            }
        }
    }
    return false;
}

int reuse_inherited_value_final(const advt_data_t* bound_adv_being_inherited, advt_data_t* inheritor_adv) {
    CDEBUG_LOG("one_click_inherit Entering reuse_inherited_value");
# define COPY_ADV_VALUE(src_adv, dest_adv, value) \
    do { \
        dest_adv->value = src_adv->value; \
    } while(0)

    CHECK_FATAL_RETURN(bound_adv_being_inherited);
    CHECK_FATAL_RETURN(inheritor_adv);

    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, multarget_pricesort_score);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, ad_cpm);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, bid);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, price);

    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, ctrq);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, roiq);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, deeproiq);

    // duan zhi neng
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, mt_comp_level);

    // There is a small probability that multarget_pricesort_score will be recalculated
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, pricesort_q);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, bes_unify_rank.multarget_score);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, pricesort_score);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, ue_loss);

    return 0;
}

int one_click_lift_should_take_effect(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CDEBUG_LOG("enter one_click_lift_should_take_effect");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    
    if (!g_switches_on(enable_one_click_lift)) {
        return 0;
    }
    if (!td._one_click_lift_cache_rev_status) {
        CDEBUG_LOG("one click lift recv_redis_status is failed, skip function one_click_lift_should_take_effect");
        return 0;
    }
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t as_truncate_num = aspreq_data.as_truncate_num;

    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("one click lift advlist print before one_click_lift_should_take_effect");

    uint32_t rank = 0;
    advt_data_t* first_adv_after_truncation = NULL;
    double top_video_score = 0.0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (++rank > as_truncate_num) {
            first_adv_after_truncation = adv;
            break;
        }
    }

    rank = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end() && ++rank <= as_truncate_num; ++iter) {
        advt_data_t* adv = *iter;
        if (!adv->is_enter_one_click_lift || adv->one_click_lift_ratio - 1.0f <= EPS) {
            continue;
        }
        CDEBUG_LOG("Before modification: plan:%lu is_one_click_lift_consume:%u mt_pt:%u bid:%u pricesort_score:%lu "
            "multarget_pricesort_score:%.2f ad_cpm:%lu price:%u ocpc_bid:%u deep_ocpc_bid:%u",
            adv->plan_id, adv->is_one_click_lift_consume, adv->mt_pt, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score, 
            adv->ad_cpm, adv->price(), adv->ocpc_bid, adv->deep_ocpc_bid);

        uint64_t pricesort_score_before = static_cast<uint64_t>(adv->pricesort_score
                / adv->one_click_lift_ratio);
        double multarget_pricesort_score_before = pricesort_score_before - adv->ue_loss;
        if (pricesort_score_before == 0 || multarget_pricesort_score_before <= 0.0) {
            CWARNING_LOG("one click lift, the variables pricesort_score[%lu] and multarget_pricesort_score[%.4f] "
                "are restored to 0 by dividing by one_click_lift_ratio[%.4f]", adv->pricesort_score, 
                adv->multarget_pricesort_score, adv->one_click_lift_ratio);
            continue;
        }
        if (first_adv_after_truncation != NULL && 
            multarget_pricesort_score_before > first_adv_after_truncation->multarget_pricesort_score) {
            uint32_t temp_bid = static_cast<uint32_t>(adv->bid / adv->one_click_lift_ratio);
            uint64_t temp_ad_cpm = static_cast<uint64_t>(adv->ad_cpm / adv->one_click_lift_ratio);
            uint32_t temp_price = static_cast<uint32_t>(adv->price / adv->one_click_lift_ratio);
            uint32_t temp_ocpc_bid = static_cast<uint32_t>(adv->ocpc_bid / adv->one_click_lift_ratio);
            uint32_t temp_deep_ocpc_bid = static_cast<uint32_t>(adv->deep_ocpc_bid / adv->one_click_lift_ratio);
            adv->bid = (temp_bid == 0) ? adv->bid : temp_bid;
            adv->ad_cpm = (temp_ad_cpm == 0) ? adv->ad_cpm : temp_ad_cpm;
            adv->price = (temp_price == 0) ? adv->price : temp_price;
            adv->ocpc_bid = (temp_ocpc_bid == 0) ? adv->ocpc_bid : temp_ocpc_bid;
            adv->deep_ocpc_bid = (temp_deep_ocpc_bid == 0) ? adv->deep_ocpc_bid : temp_deep_ocpc_bid;
            adv->pricesort_score = pricesort_score_before;
            adv->multarget_pricesort_score = multarget_pricesort_score_before;
            adv->is_one_click_lift_consume = false;
        } else {
            adv->is_one_click_lift_consume = true;
            adv->mt_pt = MT_PT_ONE_LICK_LIFT;
            //一键起量策略打点
            if (g_switches_on(enable_boost_type_bit)) {
                CDEBUG_LOG("one_click_lift was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_ONE_CLICK_LIFT_BIT);
                adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_ONE_CLICK_LIFT_BIT);
                CDEBUG_LOG("one_click_lift was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
            }
        }

        CDEBUG_LOG("After modification: plan:%lu is_one_click_lift_consume:%u mt_pt:%u bid:%u pricesort_score:%lu "
            "multarget_pricesort_score:%.2f ad_cpm:%lu price:%u ocpc_bid:%u deep_ocpc_bid:%u",
            adv->plan_id, adv->is_one_click_lift_consume, adv->mt_pt, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score, 
            adv->ad_cpm, adv->price(), adv->ocpc_bid, adv->deep_ocpc_bid);
    }

    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("one click lift advlist print after one_click_lift_should_take_effect");

    return 0;
}

int calc_gsp_bes(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    if (td._bes_flow_price_methon == FIRST_PRICE) {
        CDEBUG_LOG("bes_flow_price_methon[%d] == FIRST_PRICE, break !!!", td._bes_flow_price_methon);
        return 0;
    }
 
    uint32_t truncate_num = params->truncate_num();
    uint32_t req_num = TD(q_ctx).aspreq_data.req_num[0];
    // 如果返回广告包含视频，则不进行truncatenum的调整；否则，则调整truncatenum
    if (g_switches_on(enable_encourage_pics) && TD(q_ctx)._is_support_encourage_pics
            && td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.template_ad_num > 0) {
        truncate_num = td.aspreq_data.template_ad_num;
        CDEBUG_LOG("encourage pics templateAdNum[%u] truncate_num[%u] in calc_gsp_bes", 
            td.aspreq_data.template_ad_num, truncate_num);
    }
    
    std::vector<double> bes_cpm_thr_list = td.bes_cpm_thr_list;
    if (g_switches_on(bes_multarget_score_sort)) {
        advlist->sort(multarget_cpm_compare);
    } else {
        advlist->sort(cpm_compare);
    }
    advlist->print_advlist("advlist print after multarget_cpm_compare in calc_gsp_bes");
    std::set<uint64_t> plan_dedup_set;
    std::map<uint32_t, uint32_t> user_dedup_map;
    //std::vector<double> bes_cpm_thr_list = td.bes_cpm_thr_list;
    iterator iter = advlist->begin();
    uint32_t i = 0;
    for (; iter != advlist->end() && i < truncate_num; iter++, i++) {
        if (get_cur_need_adv(q_ctx, params, advlist, user_dedup_map, plan_dedup_set, iter) != 0) {
            CDEBUG_LOG("not get cur need adv, skip!");
            return 0;
        }
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv, -1, "cur_adv is null");
        plan_dedup_set.insert(cur_adv->plan_id);
        CDEBUG_LOG("insert adv[%lu] for user_id[%u], unit_id[%lu], plan_id[%lu] dedup",
            cur_adv->idea_id, cur_adv->user_id, cur_adv->unit_id, cur_adv->plan_id);
        if (user_dedup_map.count(cur_adv->user_id) != 0) {
            ++user_dedup_map[cur_adv->user_id];
        } else {
            user_dedup_map[cur_adv->user_id] = 1;
        }
       
        if(g_switches_on(bes_assistq_count)) {
            float tmp_assistq_bid_ratio = cur_adv->bes_assistq_bid_ratio;
            if (g_switches_on(bes_assistq_bidratio_leftslope)) {
                if (cur_adv->bes_assistq_bid_ratio <= 1e-6 ) {
                    tmp_assistq_bid_ratio = 1.0;
                }
            } else {
                if (tmp_assistq_bid_ratio < 1.0) {
                    tmp_assistq_bid_ratio = 1.0;
                }
            }
            uint32_t tmp_bid = (uint32_t)(cur_adv->bid / tmp_assistq_bid_ratio);
            double tmp_multarget_pricesort_score = 0;
            
            if (cur_adv->bid_type == CPM_BID_TYPE 
                    && g_switches_on(bes_price_calc_adv_score)) {
                tmp_multarget_pricesort_score = 
                        static_cast<uint64_t>(tmp_bid * (Q_FACTOR / 10000) + cur_adv->multarget_score 
                        - cur_adv->ue_loss);
            } else if (cur_adv->bid_type == CPM_BID_TYPE) {
                tmp_multarget_pricesort_score = static_cast<uint64_t>(tmp_bid * (Q_FACTOR / 10000) - cur_adv->ue_loss);
            } else if (g_switches_on(bes_price_calc_adv_score)) {
                tmp_multarget_pricesort_score = cur_adv->pricesort_q * tmp_bid 
                        + cur_adv->multarget_score - cur_adv->ue_loss;  
            } else {
                tmp_multarget_pricesort_score = cur_adv->pricesort_q * tmp_bid - cur_adv->ue_loss;
            }
            cur_adv->gsp_score_without_assist = tmp_multarget_pricesort_score;
        }

        iterator next_need_iter = iter;
        bool is_has_next_adv = false;
        is_has_next_adv = get_next_need_adv(params, advlist, next_need_iter);
 
        double gsp_score = 0.0;
        uint32_t vcg_price = 0;
        uint32_t gsp_price = 0;
        double calc_price_cpm = 0.0;

        if (is_has_next_adv) {
            advt_data_t* next_adv = *next_need_iter;
            if (g_switches_on(fix_pointer_problem)) {
                if (next_adv == NULL) {
                    CFATAL_LOG("next adv is null");
                    return 0;
                }
            }
            CDEBUG_LOG("next adv[%lu] for user_id[%u], unit_id[%lu], plan_id[%lu]",
            next_adv->idea_id, next_adv->user_id, next_adv->unit_id, next_adv->plan_id);
            gsp_score = next_adv->multarget_pricesort_score;

            if (g_switches_on(bes_gsp_update) && params->is_use_cpm_thr_price()) {
                CDEBUG_LOG("adv[%lu] before gsp_score[%.2f]", cur_adv->idea_id, gsp_score);
                if (get_adv_calc_price_cpm(cur_adv, bes_cpm_thr_list, calc_price_cpm)) {
                    gsp_score = std::max(gsp_score, calc_price_cpm);
                    CDEBUG_LOG("adv[%lu] set gsp_score[%.2f]", cur_adv->idea_id, gsp_score);
                }
            }
            if (cur_adv->bid_type == CPM_BID_TYPE) {
                // use bes_multarget_score
                if (g_switches_on(bes_multarget_score)) {
                    gsp_price = calc_multarget_gsp_price(gsp_score, cur_adv);
                } else {
                    int32_t gsp_price_tmp = 
                            (int32_t)((gsp_score) / (Q_FACTOR / 10000) + 0.5);
                    gsp_price = gsp_price_tmp <= 1e-6 ? 0 : gsp_price_tmp;
                }
                cur_adv->gsp_score = gsp_score;
                cur_adv->charge_method = CPM_ADV_PRICE;
            } else { 
                if (cur_adv->pricesort_q == 0) {
                    CFATAL_LOG("cur_adv->pricesort_q is zero");
                    return -1;
                }
                
                // use bes_multarget_score
                if (g_switches_on(bes_multarget_score)) {
                    gsp_price = calc_multarget_gsp_price(gsp_score, cur_adv);
                } else { 
                    int32_t gsp_price_tmp = 
                            (int32_t)(gsp_score / cur_adv->pricesort_q + 0.5);
                    gsp_price = gsp_price_tmp <= 1e-6 ? 0 : gsp_price_tmp;
                    CDEBUG_LOG("winfoid=%lu is_ori_price_negative=%d gsp_price_tmp=%d gsp_score=%0.5f",
                            cur_adv->winfo_id, 
                            cur_adv->is_ori_price_negative, gsp_price_tmp,
                            gsp_score);
                    cur_adv->gsp_score = gsp_score;
                    cur_adv->charge_method = VCG_PRICE;
                }
            }
            CDEBUG_LOG("gsp_price: winfoid=%lu rank=%d  gsp_price=%u",
                    cur_adv->winfo_id, i, gsp_price);
        } else {
            if (g_switches_on(bes_gsp_update)
                    && params->is_use_cpm_thr_price()
                    && get_adv_calc_price_cpm(cur_adv, bes_cpm_thr_list, calc_price_cpm)) {
                if (cur_adv->bid_type == CPM_BID_TYPE) {
                    calc_price_cpm = calc_price_cpm <= 1e-6 ? cur_adv->mincpm : calc_price_cpm;
                    if(g_switches_on(bes_assistq_count)) {
                        cur_adv->gsp_score = calc_price_cpm;
                    }
                    
                    if (g_switches_on(bes_multarget_score)) {
                        gsp_price = calc_multarget_gsp_price(calc_price_cpm, cur_adv);
                    } else {
                        gsp_price = (uint32_t)(calc_price_cpm / (Q_FACTOR / 10000) + 0.5);
                    }
                    cur_adv->charge_method = CPM_ADV_MINCPM_PRICE;
                    CDEBUG_LOG("cpm_adv[%lu] price: rank=%d gsp_price=%u",
                        cur_adv->idea_id, i, gsp_price);
                } else {
                    if (cur_adv->pricesort_q == 0) {
                        CFATAL_LOG("cur_adv->pricesort_q is zero");
                        return -1;
                    }
                    
                    int32_t gsp_price_tmp = (int32_t)(calc_price_cpm / cur_adv->pricesort_q + 0.5);
                    
                    if (g_switches_on(bes_multarget_score)) {
                        gsp_price_tmp = calc_multarget_gsp_price(calc_price_cpm, cur_adv);
                    }
                    
                    if(g_switches_on(bes_assistq_count)) {
                        cur_adv->gsp_score = calc_price_cpm <= 1e-6 ? (double)(cur_adv->minbid * cur_adv->pricesort_q) : calc_price_cpm;
                    }
                    gsp_price = gsp_price_tmp <= 1e-6 ? cur_adv->minbid : gsp_price_tmp;
                    cur_adv->charge_method = GSP_MINBID_PRICE;
                    CDEBUG_LOG("adv[%lu] price: rank=%d gsp_price=%u",
                        cur_adv->idea_id, i, gsp_price);
                }
            } else {
                if (cur_adv->bid_type == CPM_BID_TYPE) {
                    gsp_price = (uint32_t)(cur_adv->mincpm / (Q_FACTOR / 10000) + 0.5);
                    if(g_switches_on(bes_assistq_count)) {
                        cur_adv->gsp_score = cur_adv->mincpm;
                    }
                    cur_adv->charge_method = CPM_ADV_MINCPM_PRICE;
                    CDEBUG_LOG("cpm_adv min_cpm price: winfoid=%lu rank=%d mincpm=%u gsp_price=%u",
                        cur_adv->winfo_id, i, cur_adv->mincpm, gsp_price);
                } else {
                    gsp_price = cur_adv->minbid;
                    if(g_switches_on(bes_assistq_count)) {
                        cur_adv->gsp_score = (double)(cur_adv->minbid * cur_adv->pricesort_q);
                    }
                    cur_adv->charge_method = GSP_MINBID_PRICE;
                    CDEBUG_LOG("min_bid price: winfoid=%lu rank=%d minbid=%u gsp_price=%u",
                        cur_adv->winfo_id, i, cur_adv->minbid, gsp_price);
                }
            }
        }
 
        cur_adv->price = gsp_price;
        if (g_switches_on(bes_third_adx_update) &&
            (is_src_in_config(PD()->global_params_conf->bes_third_adx_srcids(), TD(q_ctx).aspreq_data.src_id[0])) &&
            (is_string_in_config(PD()->global_params_conf->bes_third_adx_appsids(),
                                 TD(q_ctx).aspreq_data.chargelog[0].app_sid))) {

            CDEBUG_LOG("bes_third_adx_update: ad ideaid=%lu bid=%u price=%u "
                       "adv_price_bid_ratio_adjust=%.2f adv_price_bid_ratio=%.2f",
                cur_adv->idea_id, cur_adv->bid(), cur_adv->price(),
                cur_adv->adv_price_bid_ratio_adjust, cur_adv->adv_price_bid_ratio);

            // price = adv_price_bid_ratio_adjust * MAX(cur_adv->price, cur_adv->bid * adv_price_bid_ratio)
            uint32_t tmp_price = 0;
            tmp_price = max(cur_adv->price, static_cast<uint32_t>(cur_adv->bid * cur_adv->adv_price_bid_ratio));
            tmp_price = tmp_price * cur_adv->adv_price_bid_ratio_adjust;
            cur_adv->price = tmp_price;
            
            CDEBUG_LOG("bes_third_adx_update: cur_adv->price=%u ", cur_adv->price());
        } else if (g_switches_on(bes_third_adx_calc_cpm_by_bid) && 
            (is_src_in_config(PD()->global_params_conf->bes_third_adx_srcids(), TD(q_ctx).aspreq_data.src_id[0])) &&
            (is_string_in_config(PD()->global_params_conf->bes_third_adx_appsids(), 
                                 TD(q_ctx).aspreq_data.chargelog[0].app_sid))) {
            CDEBUG_LOG("ad ideaid=%lu bid=%u price=%u adv_price_bid_ratio=%.2f",
                    cur_adv->idea_id, cur_adv->bid(), cur_adv->price(), cur_adv->adv_price_bid_ratio);
            if (cur_adv->price < static_cast<uint32_t>(cur_adv->bid * cur_adv->adv_price_bid_ratio)){
                cur_adv->price = static_cast<uint32_t>(cur_adv->bid * cur_adv->adv_price_bid_ratio);
            }
        }
        if (g_switches_on(bes_gsp_update) && params->is_use_cpm_thr_price()) { //eliminating the loss of decimal places from floating point numbers to integers
            cur_adv->price += 1;
        }
        CDEBUG_LOG("final gsp_price: winfoid=%lu rank=%d minbid=%u price=%u",
            cur_adv->winfo_id, i, cur_adv->minbid, cur_adv->price());
 
        float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 :
                                            PD()->global_params_conf->reshow_bid_ratio();
        if (g_switches_on(ocpc_reshow) && cur_adv->is_reshow_bid_adjust && 
            cur_adv->price > cur_adv->bid / reshow_bid_ratio) {
            if (!(cur_adv->bid_type == CPM_BID_TYPE && cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
                cur_adv->price = (uint32_t)(cur_adv->bid / reshow_bid_ratio);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("reshow adv[%lu] cal price[%u] for GSP_BID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
            }
        }
        if (cur_adv->price > cur_adv->bid) {
            if (!(cur_adv->bid_type == CPM_BID_TYPE && cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
                cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for GSP_BID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
            }
        }
        if (cur_adv->price < cur_adv->minbid) { // vcg_minbid_price
            cur_adv->price = cur_adv->minbid;
            cur_adv->charge_method = GSP_MINBID_PRICE;
            CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_MINBID_PRICE",
                cur_adv->idea_id, cur_adv->price());
        } else {
            CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        }
        

        if (g_switches_on(assistq_add_cpm_asp_log)) {
            const std::string& ad_winfo_tmp = std::to_string(cur_adv->winfo_id);
            const std::string& ad_idea_tmp = std::to_string(cur_adv->idea_id);
            const std::string& ad_tag_tmp = ad_winfo_tmp + '_' + ad_idea_tmp;
            if (g_switches_on(bes_assistq_count)) {
                if (cur_adv->is_bid_ratio_with_assistq){
                    td.max_price_cpm_without_assistq = std::max(td.max_price_cpm_without_assistq,cur_adv->gsp_score_without_assist);
                    CDEBUG_LOG("adv[%lu] gsp_score[%.6lf] gsp_score_without_assist[%.6lf] max_price_cpm_without_asssitq[%.6lf]",
                            cur_adv->idea_id, cur_adv->gsp_score, cur_adv->gsp_score_without_assist, td.max_price_cpm_without_assistq);
                } else if (!cur_adv->is_bid_ratio_with_assistq) {
                    if (!cur_adv->is_bid_ratio_with_assistq) {
                        td.max_price_cpm_without_assistq = std::max(td.max_price_cpm_without_assistq, cur_adv->gsp_score);
                        CDEBUG_LOG("adv[%lu] gsp_score[%.6lf] gsp_score_without_assist[%.6lf] max_price_cpm_without_asssitq[%.6lf]",
                                cur_adv->idea_id, cur_adv->gsp_score,cur_adv->gsp_score_without_assist, td.max_price_cpm_without_assistq);
                    }
                }
                cur_adv->price_cpm = calc_price_cpm;
            }else{
                if (!cur_adv->is_bid_ratio_with_assistq) {
                    td.max_price_cpm_without_assistq = std::max(td.max_price_cpm_without_assistq, calc_price_cpm);
                    CDEBUG_LOG("adv[%lu] price_cpm[%.6lf] max_price_cpm_without_asssitq[%.6lf]",
                            cur_adv->idea_id, calc_price_cpm, td.max_price_cpm_without_assistq);
                }
                cur_adv->price_cpm = calc_price_cpm;
            }
        }
    }
 
    return 0;
}

uint32_t calc_multarget_gsp_price(double gsp_score, advt_data_t *cur_adv) {
    int32_t gsp_price = 0;

    if (cur_adv->bid_type == CPM_BID_TYPE) {
        double gsp_price_score = gsp_score - cur_adv->multarget_score;
        gsp_price_score = gsp_price_score <= cur_adv->mincpm ? cur_adv->mincpm : gsp_price_score;
        int32_t gsp_price_tmp = (int32_t)(gsp_price_score /
                (Q_FACTOR / 10000) + 0.5);
        gsp_price = gsp_price_tmp <= 1e-6 ? 0 : gsp_price_tmp;
    } else if (cur_adv->pricesort_q != 0) {
        double gsp_price_score = gsp_score - cur_adv->multarget_score;
        gsp_price_score = gsp_price_score <= cur_adv->mincpm ? cur_adv->mincpm : gsp_price_score;
        int32_t gsp_price_tmp = 
                (int32_t)(gsp_price_score / cur_adv->pricesort_q + 0.5);
            gsp_price = gsp_price_tmp <= cur_adv->minbid ? cur_adv->minbid : gsp_price_tmp;
    } else {
        return cur_adv->minbid;
    }
    return gsp_price; 
}

// 联盟一价计费插件(当前生效的计费插件)
int calc_gfp_bes(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    ThreadData& td = TD(q_ctx);

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    const uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;

    if (td._bes_flow_price_methon != FIRST_PRICE) {
        CDEBUG_LOG("cmatch[%u], app_sid[%s], tu[%s], bes_flow_price_methon[%d] != FIRST_PRICE, break !!!",
                cmatch, app_sid, tu, td._bes_flow_price_methon);
        return 0;
    }

    uint32_t truncate_num = params->truncate_num();
    uint32_t req_num = TD(q_ctx).aspreq_data.req_num[0];

    if (g_switches_on(enable_asn_expand)) {
        if (td.expand_asn_params_ptr != nullptr) {
            truncate_num = advlist->size();
            CDEBUG_LOG("modifty calc price quota[%u]", truncate_num);
        }
    }
    
    // 如果返回广告包含视频，则不进行truncatenum的调整；否则，则调整truncatenum
    
    if (g_switches_on(enable_encourage_pics) && TD(q_ctx)._is_support_encourage_pics
            && td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.template_ad_num > 0) {
        if (g_switches_on(close_price_limit)) { 
            truncate_num = std::max(truncate_num, td.aspreq_data.template_ad_num);
        } else {
            truncate_num = td.aspreq_data.template_ad_num;
        }
        CDEBUG_LOG("encourage pics templateAdNum[%u] truncate_num[%u] in calc_gfp_bes", 
                td.aspreq_data.template_ad_num, truncate_num);
    }
    // 广告进行排序
    advlist->sort(multarget_cpm_compare);
    advlist->print_advlist("advlist print after multarget_cpm_compare in calc_gfp_bes");
    
    iterator iter = advlist->begin();
    uint32_t i = 0;
    for (; iter != advlist->end() && i < truncate_num; iter++, i++) {
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv, -1, "cur_adv is null");
        CDEBUG_LOG("cur adv[%llu] bid_type[%u] ocpc_level[%u]", 
                cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level);

        double gfp_score = cur_adv->multarget_pricesort_score;
        int32_t gfp_price = 0;

        // CPC/CPM广告
        if (cur_adv->bid_type == CPC_BID_TYPE || cur_adv->bid_type == CPM_BID_TYPE) {

            cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
            cur_adv->gsp_score = cur_adv->multarget_pricesort_score;
            cur_adv->charge_method = FIRST_PRICE;
        }

        // OCPC广告
        if (cur_adv->bid_type == OCPC_BID_TYPE) {
            // 避免分母为0
            if (cur_adv->pricesort_q == 0) {
                CFATAL_LOG("cur_adv->pricesort_q is zero");
                return -1;
            }

            // 针对OCPM广告单独的计费逻辑
            if (g_switches_on(bes_ocpc_to_ocpm_v1) 
                    && cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL 
                    && cur_adv->charge_mode == 4) {
                int32_t gfp_price_tmp = (int32_t)((gfp_score) / (Q_FACTOR / 10000) + 0.5);
                gfp_price = gfp_price_tmp <= 1e-6 ? 0 : gfp_price_tmp;
                CDEBUG_LOG("adv[%llu], bid_type[%u] ocpm_level[%u] charge_mode[%u], "
                       "gsp_score[%0.1f] pricesort_q[%llu] gfp_price_tmp[%d] gfp_price[%d]",
                       cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpm_level, cur_adv->charge_mode,
                       gfp_score, cur_adv->pricesort_q, gfp_price_tmp, gfp_price);
            } else {
                int32_t gfp_price_tmp = 
                    (int32_t)(gfp_score / cur_adv->pricesort_q + 0.5);
                gfp_price = gfp_price_tmp <= 0 ? 0 : gfp_price_tmp;
                CDEBUG_LOG("adv[%llu], bid_type[%u], "
                        "gsp_score[%0.1f] pricesort_q[%llu] gfp_price_tmp[%d] gfp_price[%d]",
                        cur_adv->idea_id, cur_adv->bid_type, 
                        gfp_score, cur_adv->pricesort_q, gfp_price_tmp, gfp_price);
            }

            cur_adv->price = (uint32_t)gfp_price;
            cur_adv->gsp_score = cur_adv->multarget_pricesort_score;
            cur_adv->charge_method = FIRST_PRICE;
        }

        CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u], "
                "bid[%u] price[%u] gsp_score[%.1f] charge_method[%u]",
                cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->bid(), cur_adv->price(),
                cur_adv->gsp_score, cur_adv->charge_method);

        /*********************************** 底价限制校验, 只保留底价限制功能 ***********************************/
        // CPC/CPM广告, 上界校验后续迁移到新的边检校验插件
        if ((cur_adv->bid_type == CPC_BID_TYPE || cur_adv->bid_type == CPM_BID_TYPE) && 
                (!g_switches_on(bes_ocpc_to_ocpm_v1))) {
            if (cur_adv->price > cur_adv->ori_bid) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->ori_bid;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u], "
                        "before_price[%u] > ori_bid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level,
                        before_price, cur_adv->ori_bid, cur_adv->price());
            }
        }

        // OCPC广告有minbid底价
        if (cur_adv->bid_type == OCPC_BID_TYPE && (!g_switches_on(bes_ocpc_to_ocpm_v1))) {
            if (cur_adv->price < cur_adv->minbid) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->minbid;

                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u], "
                        "before_price[%u] < minbid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, 
                        before_price, cur_adv->minbid, cur_adv->price());
            }
        }

        if (g_switches_on(bes_ocpc_to_ocpm_v1) && 
                cur_adv->bid_type == OCPC_BID_TYPE && 
                cur_adv->ocpm_level == NO_OCPM_LEVEL) {
            if (cur_adv->price < cur_adv->minbid) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->minbid;
                cur_adv->charge_method = BES_OCPC_MINBID;

                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u], "
                        "before_price[%u] < minbid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level,
                        before_price, cur_adv->minbid, cur_adv->price());
            }
        }

        // OCPM广告有mincpm底价, 当前从插件params获取, 后续看迁移到哪里
        cur_adv->ocpm_mincpm = params->ocpm_mincpm();
        if (g_switches_on(bes_ocpc_to_ocpm_v1) && 
                cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                cur_adv->charge_mode == 4) {
            if (cur_adv->price < cur_adv->ocpm_mincpm) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->ocpm_mincpm;
                cur_adv->charge_method = BES_OCPM_MINBID;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "before_price[%u] < ocpm_mincpm[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                        before_price, cur_adv->ocpm_mincpm, cur_adv->price());
            }
        }

        bes_multarget_pricesort_score(cur_adv);
    }

    return 0;
}


// iaa的已安装过滤逻辑
int async_redis_installed_filter(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {

    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");

    if (!g_switches_on(buy_sell_interact_with_redis)) {
        return 0;
    } 

    ThreadData& td = TD(q_ctx);
    if (!td.iaa_install_redis.redis_send_stat || td.iaa_install_redis.redis_recv_stat) {
        return 0;
    }
    td.iaa_install_redis.join();

    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        if (*iter == nullptr) {
            continue;
        }
        auto adv = *iter;
        CDEBUG_LOG("adv[%u] response value[%u] compare value[%u]",
                adv->user_id, adv->install_flag, td.iaa_install_redis.redis_compare_value);
        if (adv->install_flag > td.iaa_install_redis.redis_compare_value) {
            CDEBUG_LOG("delete adv[%u] for async_redis_installed_filter", adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "async_redis_installed_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, REDIS_INSTALL_FIL_NUM, -1);
            advlist->delete_adv_new(iter, REDIS_INSTALL_FIL_NUM);
        }
    }

    advlist->compact_list();
    return 0;
}


int bes_price_limits(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");

    const float bes_price_upper_ratio = params->bes_price_upper_ratio() >= 1.0 ? params->bes_price_upper_ratio() : 1.0;
    const uint32_t is_set_max_ocpc_price = params->is_set_max_ocpc_price();
    const uint32_t is_set_max_ocpm_price = params->is_set_max_ocpm_price();


    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* cur_adv = *it;
        CHECK_STAT(cur_adv, -1, "cur_adv is null");

        /*********************************** 计费边界校验 ***********************************/
        // CPC/CPM广告, 计费不可超ori_bid
        if (cur_adv->bid_type == CPC_BID_TYPE || cur_adv->bid_type == CPM_BID_TYPE) {
            if (cur_adv->price > cur_adv->ori_bid) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->ori_bid;
                cur_adv->charge_method = BES_CPC_BID;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u], "
                        "before_price[%u] > ori_bid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type,
                        before_price, cur_adv->ori_bid, cur_adv->price());
            }
        }

        /****************************** OCPC广告 ******************************/
        // OCPC广告有minbid底价
        if (cur_adv->bid_type == OCPC_BID_TYPE && cur_adv->ocpm_level == NO_OCPM_LEVEL) {
            if (cur_adv->price < cur_adv->minbid) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->minbid;
                cur_adv->charge_method = BES_OCPC_MINBID;
                
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u], "
                        "before_price[%u] < minbid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level,
                        before_price, cur_adv->minbid, cur_adv->price());
            }
        }

        // OCPC计费上界限制-单次点击收费低于客户原始ocpc_bid
        if (cur_adv->bid_type == OCPC_BID_TYPE && cur_adv->ocpm_level == NO_OCPM_LEVEL) {
            
            uint32_t before_price = cur_adv->price;
            if (cur_adv->price > cur_adv->ocpc_bid) {
                cur_adv->price = cur_adv->ocpc_bid;
                cur_adv->charge_method = BES_OCPC_UPPER_OBID;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "before_price[%u] > ocpc_bid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                        before_price, cur_adv->ocpc_bid, cur_adv->price());
            }
        }

        // OCPC计费上界限制- bid * bes_price_upper_ratio
        if (cur_adv->bid_type == OCPC_BID_TYPE && 
                cur_adv->ocpm_level == NO_OCPM_LEVEL) {
            uint32_t before_price = cur_adv->price;
            uint32_t bid = cur_adv->bid > 0 ? cur_adv->bid : cur_adv->minbid;
            uint32_t upper_price_limit = (uint32_t)(bes_price_upper_ratio * bid);
            if ((cur_adv->price > upper_price_limit) && (upper_price_limit > cur_adv->minbid)) {
                cur_adv->price = upper_price_limit;
                cur_adv->charge_method = BES_OCPC_UPPER_BID;
                
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "bid[%u] bes_price_upper_ratio[%.2f] upper_price_limit[%u], "
                        "before_price[%u] > upper_price_limit[%u] && upper_price_limit[%u] > minbid[%u], "
                        "price[%u] charge_method[%u]",
                        cur_adv->idea_id, 
                        cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                        bid, bes_price_upper_ratio, upper_price_limit, 
                        before_price, upper_price_limit, upper_price_limit, cur_adv->minbid, 
                        cur_adv->price(), cur_adv->charge_method);
            }
        }

        // OCPC计费上界限制-直接设置计费上界，主要是针对roiq极高的case(激励比较多)
        if (g_switches_on(bes_ocpc_to_ocpm_v4) && 
                cur_adv->bid_type == OCPC_BID_TYPE && 
                cur_adv->ocpm_level == NO_OCPM_LEVEL && 
                (is_set_max_ocpc_price > 0)) {
           const uint32_t max_ocpc_price_value = params->max_ocpc_price_value();
           uint32_t before_price = cur_adv->price;

           if (cur_adv->price > max_ocpc_price_value) {
               cur_adv->price = max_ocpc_price_value;
               cur_adv->charge_method = BES_OCPC_MAX_PRICE;
               CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                       "before_price[%u] > max_ocpc_price_value[%u], price[%u] charge_method[%u]",
                       cur_adv->idea_id,
                       cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                       before_price, max_ocpc_price_value, cur_adv->price(), cur_adv->charge_method);
           }
        }

        /****************************** OCPM广告 ******************************/
        // OCPM广告有mincpm底价
        if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                cur_adv->charge_mode == 4) {
            if (cur_adv->price < cur_adv->ocpm_mincpm) {
                uint32_t before_price = cur_adv->price;
                cur_adv->price = cur_adv->ocpm_mincpm;
                
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "before_price[%u] < ocpm_mincpm[%u], price[%u]", 
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, 
                        cur_adv->ocpm_level, cur_adv->charge_mode,
                        before_price, cur_adv->ocpm_mincpm, cur_adv->price());
            }
        }
        
        // OCPM计费上界限制-单次曝光收费低于客户原始ocpc_bid
        if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && cur_adv->charge_mode == 4) {
            
            uint32_t before_price = cur_adv->price;
            uint32_t charge = cur_adv->price / 1000;
            if (charge > cur_adv->ocpc_bid) {
                cur_adv->price = (cur_adv->ocpc_bid) * 1000;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "before_price / 1000[%u] > ocpc_bid[%u], price[%u]",
                        cur_adv->idea_id, cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode, 
                        before_price, cur_adv->ocpc_bid, cur_adv->price());
            }
        }

        // OCPM计费上界限制- 原始cpm * bes_price_upper_ratio
        if (cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                cur_adv->charge_mode == 4) {

            uint32_t before_price = cur_adv->price;
            uint32_t bid = cur_adv->bid > 0 ? cur_adv->bid : cur_adv->minbid;
            double gfp_score = cur_adv->multarget_pricesort_score;
            double gfp_score_limit = (double)(bid * cur_adv->pricesort_q * bes_price_upper_ratio);

            int32_t gfp_price_tmp = (int32_t)((gfp_score_limit) / (Q_FACTOR / 10000) + 0.5);
            uint32_t gfp_price = gfp_price_tmp <= 1e-6 ? 0 : (uint32_t)gfp_price_tmp;
            if ((cur_adv->price > gfp_price) && (gfp_price > cur_adv->ocpm_mincpm)) {
                cur_adv->price = (uint32_t)gfp_price;
                cur_adv->charge_method = BES_OCPM_UPPER_BID;

                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "gfp_score[%.2f] gfp_score_limit[%.2f] gfp_price[%u], "
                        "before_price[%u] > gfp_price[%u] && gfp_price[%u] > ocpm_mincpm[%u], "
                        "price[%u] charge_method[%u]",
                        cur_adv->idea_id,
                        cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                        gfp_score, gfp_score_limit, gfp_price, 
                        before_price, gfp_price, gfp_price, cur_adv->ocpm_mincpm,
                        cur_adv->price(), cur_adv->charge_method);
            }
        }

        // OCPM计费上界限制-直接设置计费上界，主要是针对roiq极高的case(激励比较多)
        if (g_switches_on(bes_ocpc_to_ocpm_v4) &&
                cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                cur_adv->charge_mode == 4 && 
                (is_set_max_ocpm_price > 0)) {
            const uint32_t max_ocpm_price_value = params->max_ocpm_price_value();
            uint32_t before_price = cur_adv->price;
            
            if (cur_adv->price > max_ocpm_price_value) {
                cur_adv->price = max_ocpm_price_value;
                cur_adv->charge_method = BES_OCPM_MAX_PRICE;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "before_price[%u] > max_ocpm_price_value[%u], price[%u] charge_method[%u]",
                        cur_adv->idea_id,
                        cur_adv->bid_type, cur_adv->ocpc_level, cur_adv->ocpm_level, cur_adv->charge_mode,
                        before_price, max_ocpm_price_value, cur_adv->price(), cur_adv->charge_method);
            }
        }
    }
    return 0;
}

char BES_PROFIT_PROMOTION_DICT[] = "bes_profit_promotion_dict";
int bes_profit_promotion(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    uint32_t adv_num = advlist->size();
    if (adv_num < 2) {
        CDEBUG_LOG("advlist is less than 2, skip!!!");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    const uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;

    iterator iter = advlist->begin();

    advt_data_t* adv_top1 = *(iter);
    advt_data_t* adv_top2 = *(++iter);
    if (adv_top1 == NULL || adv_top2 == NULL) {
        CDEBUG_LOG("top1_adv or top2_adv is NULL!");
        return 0;
    }
    // 计算报价
    if (!calc_bes_adcpm(adv_top1) || !calc_bes_adcpm(adv_top2)) {
        return 0;
    }
    CDEBUG_LOG("advlist adv_top1[%lu] ad_cpm1[%llu] adv_top2[%lu] ad_cpm2[%llu]", 
                adv_top1->idea_id, adv_top1->ad_cpm, adv_top2->idea_id, adv_top2->ad_cpm);
    
    const feed::feedas::new_dict::z::BesProfitPromotionDict::V* result_ptr = NULL;
    bool hit_top1 = false;
    bool hit_top2 = false;
    float r1_ratio = 0.0f;
    float r2_ratio = 0.0f;
    float gap_cpm_limit = 0.0f;
    if ((result_ptr = BesProfitPromotionDict::seek(cmatch, app_sid, tu, adv_top1->user_id)) != NULL) {
        gap_cpm_limit = result_ptr->gap_cpm_limit();
        r1_ratio = result_ptr->r_ratio();
        hit_top1 = true;
        CDEBUG_LOG("adv_top1[%lu] hit bes_profit_promotion_dict, corresponse gap_cpm_limit[%.2f] " 
                "r1_ratio[%.2f]", adv_top1->idea_id, gap_cpm_limit, r1_ratio);
    }
    if ((result_ptr = BesProfitPromotionDict::seek(cmatch, app_sid, tu, adv_top2->user_id)) != NULL) {
        r2_ratio = result_ptr->r_ratio();
        hit_top2 = true;
        CDEBUG_LOG("adv_top2[%lu] hit bes_profit_promotion_dict, corresponse gap_cpm_limit[%.2f] " 
                "r2_ratio[%.2f]", adv_top2->idea_id, gap_cpm_limit, r2_ratio);
    }

    if (!hit_top1 || !hit_top2) {
        CDEBUG_LOG("adv top1 or top2 cannot seek profit promotion dict");
        return 0;
    }

    if ((fabs(r1_ratio) < EPS) || (fabs(r2_ratio) < EPS)) {
        CDEBUG_LOG("adv top r_ratio is equal zero, skip!!!");
        return 0;
    }

    float r_ratio_thr = PD()->global_params_conf->r_ratio_thr();
    float top_gap_cpm = static_cast<float>(adv_top1->ad_cpm) - static_cast<float>(adv_top2->ad_cpm);
    float top_gap_ratio = r1_ratio / r2_ratio;
    CDEBUG_LOG("after calc r_ratio_thr[%.2f] top_gap_cpm[%.2f] top_gap_ratio[%.2f]", r_ratio_thr,
            top_gap_cpm, top_gap_ratio);
    if ((top_gap_cpm < gap_cpm_limit) && (top_gap_ratio < r_ratio_thr)) {
        adv_top1->is_profit_rank_first = true;
        CDEBUG_LOG("before substitute adv_top2[%lu] multarget_score[%.2f], top1[%llu] multarget_score[%.2f] "
            "is_profit_rank_first[%d]", adv_top2->idea_id, adv_top2->multarget_pricesort_score, adv_top1->idea_id,
            adv_top1->multarget_pricesort_score, adv_top1->is_profit_rank_first);
        adv_top2->multarget_pricesort_score = adv_top1->multarget_pricesort_score + 0.5;
        adv_top2->is_profit_select_first = true;
        CDEBUG_LOG("after substitute adv_top2[%lu] multarget_score[%.2f] is_profit_select_first[%d]", 
            adv_top2->idea_id, adv_top2->multarget_pricesort_score, adv_top2->is_profit_select_first);
        
        advlist->sort(multarget_cpm_compare);
    }

    return 0;
}


// bidding专项扶持
// 1.不影响检索内部rank(不修改报价), 所以只作用检索吐出的广告，额外提升媒体外部分成系数，以提高媒体竞得率
// 2.当前还是测试函数，只验证通路
// 3.插件需要放在price最后一个位置
char BES_FC_RATIO_DICT[] = "bes_fc_ratio_dict";
char TU_USERID_DIVISION_DICT[] = "tu_userid_division_dict";
char PV_EE_RATIO_DICT[] = "pv_ee_ratio_dict";
char BES_CTR_EE_RATIO_DICT[] = "bes_ctr_ee_ratio_dict";
char BES_MTCOMP_RETREAT_EEFC_DICT[] = "bes_mtcomp_retreat_eefc_dict";
char APPSID_CROWD_FC_DICT[] = "appsid_crowd_fc_dict";
char FC_SUPPORT_LABEL_EXIT[] = "fc_support_label_exit";
char NEW_TRADE_FC_DICT[] = "new_trade_fc_dict";
char IAA_APPSID_DICT[] = "iaa_appsid_dict";
char IAA_USERID_DICT[] = "iaa_userid_dict";
int bes_fc_support(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    CDEBUG_LOG("[init] adcpm_flow_type[%u] fc_stra_label[%u] pv_ee_ratio[%.2f]", 
            td.bes_adcpm_flow_type, td.fc_stra_label, td.pv_ee_ratio);
    
    const uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const char* adclass = td.aspreq_data.chargelog[0].adclass;
    int32_t shuaci_level = td.bes_shuaci_level;

    const uint32_t fc_support_truncate_num = params->fc_support_truncate_num();
    const uint64_t fc_max_adcpm = params->fc_max_adcpm();
    const uint64_t fc_min_adcpm = params->fc_min_adcpm();
    const float ee_fc_ratio_max = params->ee_fc_ratio_max() > 1e-6 ? params->ee_fc_ratio_max() : 1.0;

    CDEBUG_LOG("param: %u %llu %llu %.2f %.2f",
            fc_support_truncate_num, fc_max_adcpm, fc_min_adcpm, ee_fc_ratio_max, params->ee_fc_ratio_min());

    constexpr static uint32_t MAX_BUK_SIZE = 20; 

    if ((aspreq_data.ori_fc_ratio < 1e-6) && (td.bes_adcpm_flow_type != BES_ADX_FLOW)) {
        CDEBUG_LOG("ori_fc_ratio[%.6f] < 1e-6, is not adx, return ...", aspreq_data.ori_fc_ratio);
        return 0;
    }

    if (td.fc_stra_label == 0 && td.pv_ee_ratio > EPS && td.pv_ee_ratio < 1.0) {
		td.fc_stra_label = 2;
	}

	if (td.pv_ee_ratio <= EPS) {
        td.pv_ee_ratio = 1.0f;
    }

    // ctr分桶下压
	const feed::feedas::new_dict::z::BesCtrEeRatioDict::V* ctr_ee_ratio_ptr = nullptr;
    if (td.bes_adcpm_flow_type != BES_ADX_FLOW) {
        ctr_ee_ratio_ptr = BesCtrEeRatioDict::seek(adclass);
        if (ctr_ee_ratio_ptr == nullptr) {
            std::string cmatch_str = std::to_string(cmatch);
            ctr_ee_ratio_ptr = BesCtrEeRatioDict::seek(cmatch_str.c_str());
        }
        CDEBUG_LOG("cmatch[%u] adclass[%s] ctr_ee_ratio_ptr[%u]", 
                    cmatch, adclass, ctr_ee_ratio_ptr != nullptr);
    }

    // label的优先级
    std::vector<uint32_t> label_prioritys;
    label_prioritys.reserve(FC_EE_LABEL_CNT);
    
    for (base::StringSplitter s(PD()->global_params_conf->bes_fc_support_label_priority().c_str(), 
                ',', base::SKIP_EMPTY_FIELD); bool(s); ++s) {
        uint32_t label = 0;
        if (s.to_int(&label) != -1)  {
            if (label > 0 && label < FC_EE_LABEL_CNT) {
                label_prioritys.emplace_back(label);
                CDEBUG_LOG("label_prioritys[%u] label[%u]", label_prioritys.size(), label);
            }
        } else {
            CWARNING_LOG("invalid config [global_params.bes_fc_support_label_priority]");
        }
    }
    
    uint32_t batch_adv_cnt = 0;
    for (auto *cur_adv: *advlist) {
        if (!calc_bes_adcpm(cur_adv)) {
            continue;
        }

        if (batch_adv_cnt++ >= fc_support_truncate_num) {
            break;
        }

        // init
        if (g_switches_on(enable_ee_fc_als_normal)) {
            cur_adv->ori_fc_ratio = aspreq_data.ori_fc_ratio;
            cur_adv->ee_fc_ratio = aspreq_data.ori_fc_ratio;
            cur_adv->ee_fc_adcpm = static_cast<uint64_t>(cur_adv->ad_cpm * cur_adv->ee_fc_ratio);

            for (uint32_t i = 0; i < FC_EE_LABEL_CNT; i++) {
                cur_adv->fc_ee_labels[i].valid = false;
                cur_adv->fc_ee_labels[i].ee_ratio = 1.0;
            }
        }

        CDEBUG_LOG("handle index[%u] adv[%u] adcpm[%llu] label[%u]", 
                batch_adv_cnt, cur_adv->user_id,
                cur_adv->ad_cpm, td.fc_stra_label);
        if (g_switches_on(enable_adcpm_max_min_limit) 
            && (cur_adv->ad_cpm < fc_min_adcpm || cur_adv->ad_cpm > fc_max_adcpm)) {
            continue;
        }

        float ee_fc_ratio_min = 1.0;
        if (params->ee_fc_ratio_min() > EPS) {
            if (cur_adv->ee_fc_ratio_min > EPS) {
                ee_fc_ratio_min = min(params->ee_fc_ratio_min(), cur_adv->ee_fc_ratio_min);
            } else {
                ee_fc_ratio_min = params->ee_fc_ratio_min();
            }
        } else {
            if (cur_adv->ee_fc_ratio_min > EPS) {
                ee_fc_ratio_min = cur_adv->ee_fc_ratio_min;
            }
        }

        // label = 1, 上抬策略卡控上界
        if (td.fc_stra_label != FC_EE_REDUCE) {
            CDEBUG_LOG("cmatch[%u] tu[%s] userid[%u] shuaci_level[%u] roiq_buk[%u]",
                    cmatch, tu, cur_adv->user_id, shuaci_level, cur_adv->roiq_bucket);
            std::tuple<uint32_t, const char*, uint64_t, int32_t, int32_t> keys[] = {   
                {cmatch, tu, cur_adv->user_id, shuaci_level, cur_adv->roiq_bucket}, 
                {cmatch, tu, cur_adv->user_id, -10, cur_adv->roiq_bucket},
                {cmatch, tu, cur_adv->user_id, shuaci_level, -10},
                {cmatch, tu, cur_adv->user_id, -10, -10},
            };
            if (TuUseridDivisionDict::seek_any(keys, [&](const auto* item){
                cur_adv->explore_ratio = item->explore_ratio();
                cur_adv->fc_ee_labels[FC_EE_RAISE].valid = true;
                return true;
            })) {
                if (cur_adv->mt_comp_ad_cpm_ratio > EPS && cur_adv->explore_ratio > cur_adv->mt_comp_ad_cpm_ratio) {
                    cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio = cur_adv->explore_ratio / cur_adv->mt_comp_ad_cpm_ratio;
                }
                CDEBUG_LOG("hit tu_userid_division_dict adv[%llu] tu[%s] shuaci_level[%d], roiq_bucket[%u] "
                            "explore_ratio[%.2f], mt_comp_ad_cpm_ratio[%.2f] ee_ratio[%.2f]", 
                            cur_adv->user_id, tu, shuaci_level, cur_adv->roiq_bucket, 
                            cur_adv->explore_ratio, cur_adv->mt_comp_ad_cpm_ratio,
                            cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio);
            } else {
                if (!(g_switches_on(enable_winq_fc_support) && cur_adv->ee_fc_label == FC_EE_RAISE
                        && cur_adv->fc_ee_labels[FC_EE_RAISE].valid)) {
                    std::tuple<uint32_t, const char*, uint64_t, int32_t, int32_t, uint32_t> keys[] = {   
                        {cmatch, tu, cur_adv->user_id, shuaci_level, cur_adv->roiq_bucket, cur_adv->compet_effect}, 
                        {cmatch, tu, cur_adv->user_id, -10, cur_adv->roiq_bucket, cur_adv->compet_effect},
                        {cmatch, tu, cur_adv->user_id, shuaci_level, -10, cur_adv->compet_effect},
                        {cmatch, tu, cur_adv->user_id, -10, -10, cur_adv->compet_effect},
                    };
                    BesFcRatioDict::seek_any(keys, [&](const auto* item){
                        if (!g_switches_on(only_for_explore)) {
                            cur_adv->fc_ee_labels[FC_EE_RAISE].valid = true;
                            cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio = item->ee_ratio();
                        }
                        CDEBUG_LOG("hit bes_fc_ratio_dict: adv[%llu] tu[%s] shuaci_level[%d], roiq_bucket[%u] "
                                    "compet_effect[%d], ee_ratio[%.2f]", 
                                    cur_adv->user_id, tu, shuaci_level, 
                                    cur_adv->roiq_bucket, cur_adv->compet_effect, 
                                    cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio);
                        return true;
                    });
                }
            }
        }
        if (g_switches_on(bes_mtcomp_retreat_eefc_limit) && cur_adv->fc_ee_labels[FC_EE_RAISE].valid) {
            std::tuple<uint32_t, const char*> keys[] = {
                {cur_adv->mt_comp_level, tu},
                {cur_adv->mt_comp_level, "*"},
            };
            
            BesMtCompRetreatEEFcDict::seek_any(keys, [&](const auto* item) {
                CDEBUG_LOG("cur adv[%llu] limit ee_ratio[%f] with limit[%f].",
                        cur_adv->user_id, cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio, 
                        item->ee_ratio_limit());
                if (item->ee_ratio_limit() > 1) {
                    cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio = min(cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio, \
                                item->ee_ratio_limit());
                }
				return true;
			});
        } 

        // label = 2, 
        // 高频uv人群出价控制 label = 2
        if (td.fc_stra_label == FC_EE_REDUCE) {
            cur_adv->fc_ee_labels[FC_EE_REDUCE].valid = true;
            cur_adv->fc_ee_labels[FC_EE_REDUCE].ee_ratio *= td.pv_ee_ratio;

            if (g_switches_on(eshow_freq_control_label)) {
                cur_adv->is_eshow_freq_control = 
                    cur_adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(OTHER_EXIT_BIT);
            }
                
            if (g_switches_on(enable_ctr_ratio_explore) && ctr_ee_ratio_ptr != nullptr) {
                CDEBUG_LOG("begin ctr check[%u]", cur_adv->ctrq);
                uint32_t left = 0; 
                BINARY_SEARCH_PROTOBUF(left, MAX_BUK_SIZE, 
                    ctr_ee_ratio_ptr->ctr_ee_ratio_bucket, 
                    ctr_ee_ratio_ptr->ctr_ee_ratio_bucket_size(),
                    ctr_thr, cur_adv->ctrq);

                CDEBUG_LOG("adv[%lu] find ctr bucket[%u], ctrq[%u] ctr_thr[%u] ctr_ee_ratio[%.2f]", 
                        cur_adv->user_id, left, cur_adv->ctrq, 
                        ctr_ee_ratio_ptr->ctr_ee_ratio_bucket(left).ctr_thr(),
                        ctr_ee_ratio_ptr->ctr_ee_ratio_bucket(left).ee_ratio());
					
			    if (left > 0) {
					left = left - 1;
					float ee_ratio = ctr_ee_ratio_ptr->ctr_ee_ratio_bucket(left).ee_ratio();
					if (ee_ratio > EPS && ee_ratio < 1.0) {
						cur_adv->fc_ee_labels[FC_EE_REDUCE].ee_ratio *= ee_ratio;
					}
				}
            }    
        }
        // 锚定tecpm下压
        if (g_switches_on(enable_target_ecpm)) {
            if (cur_adv->target_ecpm > 0 && cur_adv->ad_cpm > cur_adv->target_ecpm) {
                cur_adv->fc_ee_labels[FC_EE_REDUCE].valid = true;
                double new_ee_ratio = double(cur_adv->target_ecpm) / cur_adv->ad_cpm;
                if (new_ee_ratio < cur_adv->fc_ee_labels[FC_EE_REDUCE].ee_ratio) {
                    cur_adv->fc_ee_labels[FC_EE_REDUCE].ee_ratio = new_ee_ratio;
                }
                CDEBUG_LOG("adv[%u] target_ecpm[%lu] ad_cpm[%lu] ee_ratio[%.4f]", 
                        cur_adv->user_id, cur_adv->target_ecpm, cur_adv->ad_cpm, 
                        cur_adv->fc_ee_labels[FC_EE_REDUCE].ee_ratio);
            }
        }

        // label = 3, 新行业扶持策略
        if (g_switches_on(new_trade_fc_support)) {
            std::tuple<uint32_t, int32_t, uint32_t, const char*> keys[] = {
                {cur_adv->user_id, cur_adv->mining_type, cmatch, tu},
                {cur_adv->user_id, -1, cmatch, tu},
                {cur_adv->user_id, cur_adv->mining_type, cmatch, app_sid},
                {cur_adv->user_id, -1, cmatch, app_sid},
            };

            NewTradeFcDict::seek_any(keys, [&](const auto* item) {
                uint32_t left = 0;
                BINARY_SEARCH_PROTOBUF(left, MAX_BUK_SIZE,
                    item->buks, 
                    item->buks_size(),
                    roiq_buk_thr, cur_adv->roiq_bucket);

                if (left > 0) {
                    left = left - 1;
                    cur_adv->fc_ee_labels[FC_EE_NEW_TRADE].valid = true;
                    cur_adv->fc_ee_labels[FC_EE_NEW_TRADE].ee_ratio = item->buks(left).ee_ratio();
                    CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%u] mining_type[%u] roiq[%u] hit buk[%u], ee_ratio[%.2f]",
                        cmatch, app_sid, tu, cur_adv->user_id, cur_adv->mining_type, cur_adv->roiq_bucket,
                        left, item->buks(left).ee_ratio());
                }
                return true;
            });
        }

        // label = 4, iaa锚定tadcpm高报
        if (g_switches_on(buy_sell_fc_support) && td.cvt_crowd > CROWD_TAG_THR) {
            if (g_switches_on(buy_sell_fix_temp_v6)) {
                cur_adv->fc_ee_labels[FC_EE_NEW_IAA].valid = true;
            }
            auto ptr = AppsidCrowdFcDict::seek(cmatch, app_sid, tu, td.cvt_crowd);
            uint64_t tadcpm = 0;
            if (ptr != nullptr && cur_adv->ad_cpm > ptr->adcpm_thr()) {
                tadcpm = std::max(ptr->tadcpm(), (aspreq_data.min_cpm + 1) * 1000);
                if (cur_adv->ad_cpm <= tadcpm) {
                    double ee_ratio = (float)tadcpm / cur_adv->ad_cpm;
                    if (!g_switches_on(buy_sell_fix_temp_v6)) {
                        cur_adv->fc_ee_labels[FC_EE_NEW_IAA].valid = true;
                    }
                    cur_adv->fc_ee_labels[FC_EE_NEW_IAA].ee_ratio = min(ee_ratio, ptr->max_ratio());
                    //买变策略打点
                    if (g_switches_on(enable_boost_type_bit)) {
                        CDEBUG_LOG("buy_sell was bes_support_type_new[%u] bes_boost_type[%u] before update", cur_adv->bes_support_type_new, cur_adv->bes_boost_info.bes_boost_type);
                        cur_adv->bes_support_type_new = cur_adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_BUY_SELL_BIT);
                        cur_adv->bes_boost_info.bes_boost_type = cur_adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_BUY_SELL_BIT);
                        CDEBUG_LOG("buy_sell was bes_support_type_new[%u] bes_boost_type[%u] after update", cur_adv->bes_support_type_new, cur_adv->bes_boost_info.bes_boost_type);
                    }
                }
            } 
            CDEBUG_LOG("adv[%u] adcpm[%llu] tadcpm[%llu] ee_ratio[%.2f]",
                    cur_adv->user_id, cur_adv->ad_cpm, tadcpm, cur_adv->fc_ee_labels[FC_EE_NEW_IAA].ee_ratio);
        }

        std::tuple<uint32_t, const char*> keys[] = {
            {cur_adv->article_id, tu},
            {0, tu},
            {cur_adv->article_id, app_sid},
            {0, app_sid},
        };

        bool fc_ee_label_exit[FC_EE_LABEL_CNT] = {false};
        FcSupportLabelExit::seek_any(keys, [&fc_ee_label_exit](const auto* item) {
            for (uint32_t i = 0; i < item->labels_size() && i < FC_EE_LABEL_CNT; i++) {
                if (item->labels(i) < FC_EE_LABEL_CNT) {
                    fc_ee_label_exit[item->labels(i)] = true;
                }
            }
            return true;
        });

        // label = 1 退场
        if (g_switches_on(enable_iaa_tac_exit)) {
            CDEBUG_LOG("adv[%u] app_sid[%s] have crowd_tag[%u], fc_ee_label_exit[FC_EE_RAISE][%u]",
                        cur_adv->user_id, app_sid, td.cvt_crowd(), fc_ee_label_exit[FC_EE_RAISE]);
            // 变现：iaa媒体 * 非首日买量人群退场
            if (IaaAppsidDict::seek(app_sid) != NULL) {
                if (!is_intvalue_in_config(PD()->global_params_conf->first_day_crowd_tag(), td.cvt_crowd)) {
                    cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio = 1.0;
                    CDEBUG_LOG("adv[%u] app_sid[%s], label[%u] have fc_ee_label_exit[FC_EE_RAISE][%u], ee_ratio[%.2f]",
                        cur_adv->user_id, app_sid, FC_EE_RAISE, fc_ee_label_exit[FC_EE_RAISE], 
                        cur_adv->fc_ee_labels[FC_EE_RAISE].ee_ratio);
                }
            } else if (IaaUseridDict::seek(cur_adv->user_id) != NULL) {
                // 买量：iaa客户 * 非iaa媒体退场
                fc_ee_label_exit[FC_EE_RAISE] = true;
                CDEBUG_LOG("adv[%u] app_sid[%s], label[%u] have fc_ee_label_exit[FC_EE_RAISE][%u]",
                    cur_adv->user_id, app_sid, FC_EE_RAISE, fc_ee_label_exit[FC_EE_RAISE]);
            }
        }
        
        for (uint32_t label : label_prioritys) {
            CDEBUG_LOG("adv[%u] label[%u] valid[%u] exit[%u]",
                    cur_adv->user_id, label, 
                    cur_adv->fc_ee_labels[label].valid,
                    fc_ee_label_exit[label]);
            if (cur_adv->fc_ee_labels[label].valid && !fc_ee_label_exit[label]) {
                cur_adv->ee_fc_label = label;
                cur_adv->ee_ratio *= cur_adv->fc_ee_labels[label].ee_ratio;
                cur_adv->ee_fc_ratio = max(ee_fc_ratio_min, min(ee_fc_ratio_max, 
                            cur_adv->ori_fc_ratio * cur_adv->ee_ratio));
                cur_adv->ee_fc_adcpm = cur_adv->ad_cpm * cur_adv->ee_fc_ratio;

                if (td.bes_adcpm_flow_type == BES_ADX_FLOW) {
                    cur_adv->ad_cpm_ratio *= cur_adv->fc_ee_labels[label].ee_ratio;
                }

                CDEBUG_LOG("adv[%u] label[%u] ee_ratio[%.2f] ee_fc_ratio[%.2f] ee_fc_adcpm[%llu]",
                        cur_adv->user_id, label, cur_adv->ee_ratio, cur_adv->ee_fc_ratio, cur_adv->ee_fc_adcpm);
                break;
            }
        }
    }

    return 0;
}

char OCPC_FEEDBACK_PRICE_RATIO_DICT[] = "ocpc_feedback_price_ratio_dict";
extern char GAME_SUPPORT_BY_USER_RATIO_DICT[];
extern char GAME_SUPPORT_RATIO_CMATCH_LEVEL_DICT[];
extern char GAME_SUPPORT_RATIO_BY_CMATCH_DICT[];
int ocpc_feedback_price_ratio_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
               -1, "q_ctx or advlist or params is null");
    uint32_t src_id = 0;
    if (g_switches_on(game_support_by_user_ratio_by_cmatch)) { 
        src_id = get_src_by_run_level(q_ctx, gid, run_level); 
    }
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        CDEBUG_LOG("bid_type[%d], ocpc_level[%d], ocpm_level[%d]",
            (*it)->bid_type, (*it)->ocpc_level, (*it)->ocpm_level);
        if ((*it)->bid_type == OCPC_BID_TYPE &&
            (*it)->ocpc_level == OCPC_SECOND_LEVEL &&
            (*it)->ocpm_level == NO_OCPM_LEVEL) {

            const feed::feedas::new_dict::z::OcpcFeedbackPriceRatioDict::V* result_ptr = NULL;
            if ((result_ptr = OcpcFeedbackPriceRatioDict::seek((*it)->unit_id)) != NULL) {
                CDEBUG_LOG("unit_id[%lu] hit ocpc feedback price ratio dict, pre_price[%u]",
                           (*it)->unit_id, (*it)->price());
                float dict_price_ratio = result_ptr->price_ratio();
                (*it)->price = (dict_price_ratio <= 1e-6) ?
                        (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                CDEBUG_LOG("unit_id[%lu] hit ocpc feedback price ratio dict, "
                           "after dict_price_ratio[%f] adjust price[%u]",
                           (*it)->unit_id, dict_price_ratio, (*it)->price());
                (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
            } else {
                CDEBUG_LOG("unit_id[%lu] is not exist in ocpc_feedback_price_ratio dict", (*it)->unit_id);
            }
            //user price ratio ,only for game support
            const feed::feedas::new_dict::z::GameSupportByUserRatioDict::V* game_support_by_user_ratio_dict_ptr = NULL;
            uint32_t unit_level = 1;
            uint32_t user_level = 2;
            if (g_switches_on(game_support_by_user_ratio)) {
                CDEBUG_LOG("game support by user price ratio");
                if ((game_support_by_user_ratio_dict_ptr = GameSupportByUserRatioDict::seek((*it)->unit_id, unit_level)) != NULL) { 
                    float dict_price_ratio = game_support_by_user_ratio_dict_ptr->price_ratio();
                    (*it)->price = (dict_price_ratio <= 1e-6) ?
                        (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                    (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                    if (g_switches_on(record_nar_sort_price_info)) {
                        // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                        (*it)->price_support_ratio *= dict_price_ratio;
                    }
                    CDEBUG_LOG("unit_id[%lu] hit ocpc feedback price ratio dict, "
                        "after dict_price_ratio[%f] adjust price[%u]", 
                        (*it)->unit_id, dict_price_ratio, (*it)->price());
                } else if ((game_support_by_user_ratio_dict_ptr = GameSupportByUserRatioDict::seek((*it)->user_id, user_level))
                        != NULL) {
                    float dict_price_ratio = game_support_by_user_ratio_dict_ptr->price_ratio();
                    (*it)->price = (dict_price_ratio <= 1e-6) ?
                        (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                    (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                    if (g_switches_on(record_nar_sort_price_info)) {
                        // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin
                        (*it)->price_support_ratio *= dict_price_ratio;
                    }
                    CDEBUG_LOG("user_id[%lu] hit ocpc feedback price ratio dict, "
                        "after dict_price_ratio[%f] adjust price[%u]",
                    (*it)->user_id, dict_price_ratio, (*it)->price());
                }
            }
            //user price ratio ,only for game support by cmatch
            if (g_switches_on(game_support_by_user_ratio_by_cmatch)) { 
                //default
                const int default_level = 0; 
                const feed::feedas::new_dict::z::GameSupportRatioByCmatchDict::V* default_ratio_ptr = NULL;
                float dict_price_ratio = 1.0;
                if ((default_ratio_ptr = GameSupportRatioByCmatchDict::seek((*it)->unit_id, unit_level, default_level)) != NULL) {
                    dict_price_ratio = default_ratio_ptr->price_ratio();
                    (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                    (*it)->price = (dict_price_ratio <= 1e-6) ?
                        (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                    if (g_switches_on(record_nar_sort_price_info)) {
                        // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                        (*it)->price_support_ratio *= dict_price_ratio;
                    }
                    CDEBUG_LOG("unitid[%lu] game support default ocpc_feedback_price_ratio[%f]", 
                        (*it)->unit_id, (*it)->ocpc_feedback_price_ratio);
                } else if ((default_ratio_ptr = GameSupportRatioByCmatchDict::seek((*it)->user_id, user_level, default_level)) != NULL) {
                    dict_price_ratio = default_ratio_ptr->price_ratio();
                    (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                    (*it)->price = (dict_price_ratio <= 1e-6) ?
                        (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                    if (g_switches_on(record_nar_sort_price_info)) {
                        // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                        (*it)->price_support_ratio *= dict_price_ratio;
                    }
                    CDEBUG_LOG("userid[%lu] game support default ocpc_feedback_price_ratio[%f]",
                        (*it)->user_id, (*it)->ocpc_feedback_price_ratio);
                }
                //cmatch
                const feed::feedas::new_dict::z::GameSupportRatioByCmatchDict::V* game_support_ratio_ptr = NULL;
                const feed::feedas::new_dict::z::GameSupportRatioCmatchLevelDict::V* game_support_cmatch_level_ptr = NULL;
                if ((game_support_cmatch_level_ptr = GameSupportRatioCmatchLevelDict::seek(src_id)) != NULL){
                    int cmatch_level = game_support_cmatch_level_ptr->level();     
                    if ((game_support_ratio_ptr = GameSupportRatioByCmatchDict::seek((*it)->unit_id, 
                        unit_level, cmatch_level)) != NULL) {
                        dict_price_ratio = game_support_ratio_ptr->price_ratio();
                        (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                        (*it)->price = (dict_price_ratio <= 1e-6) ?
                            (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                        if (g_switches_on(record_nar_sort_price_info)) {
                            // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                            (*it)->price_support_ratio *= dict_price_ratio;
                        }
                        CDEBUG_LOG("unitid[%lu] game support non default"
                            " src_id[%u] ocpc_feedback_price_ratio[%f]", 
                            (*it)->unit_id, src_id, (*it)->ocpc_feedback_price_ratio);
                    } else if ((game_support_ratio_ptr = GameSupportRatioByCmatchDict::seek((*it)->user_id, 
                        user_level, cmatch_level)) != NULL) {
                        dict_price_ratio = game_support_ratio_ptr->price_ratio();
                        (*it)->ocpc_feedback_price_ratio = dict_price_ratio;
                        (*it)->price = (dict_price_ratio <= 1e-6) ?
                            (*it)->price : static_cast<uint32_t>((*it)->price * dict_price_ratio + 0.5);
                        if (g_switches_on(record_nar_sort_price_info)) {
                            // warining(!!!): nar排序计费同步相关策略声明：涉及以下策略更改请同步@wangxuebin  
                            (*it)->price_support_ratio *= dict_price_ratio;
                        }
                        CDEBUG_LOG("userid[%lu] game support non default"
                            " src_id[%u] ocpc_feedback_price_ratio[%f]", 
                            (*it)->user_id, src_id, (*it)->ocpc_feedback_price_ratio);
                    }
                }
            } 
        }
    }
    return 0;
}

//对指定的单元进行扶持
char BES_UNIT_SUPPORT_DICT[] = "bes_unit_support_dict";
int bes_unit_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    CDEBUG_LOG("bes_unit_support on");
    return 0; 
}

char BES_COLDBOOT_TAG_DICT[] = "bes_coldboot_tag_dict";
int bes_coldboot_support_new(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    return 0;
}

char COLDBOOT_CPM_SUPPORT_DICT[] = "coldboot_cpm_support_dict";
extern char BES_COLDBOOT_QUIT_THR_DICT[];
//bes冷启动广告cpm_delta扶持插件
int bes_coldboot_cpmdelta_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }


    CDEBUG_LOG("bes_coldboot_cpmdelta_support on!");
    if (g_switches_on(bes_coldboot_cpmdelta_support)) {
        //判断广告队列内有再营销广告、冷启动广告 
        bool is_advlist_have_coldboot_adv = false;
        const feed::feedas::new_dict::z::BesColdbootQuitThrDict::V* result2_ptr = NULL;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            //有再营销广告直接返回
            if (adv->is_remarket_adv) {
                CDEBUG_LOG("find remarket adv[%lu]", adv->unit_id);
                return 0;
            }

            {
                //单元在扶持词典里
                if (ColdbootCpmSupportDict::seek(adv->unit_id) != NULL) {
                    adv->is_bes_cpmdelta_support = true;
                    is_advlist_have_coldboot_adv = true;
                    CDEBUG_LOG("find coldboot adv[%lu]", adv->unit_id);
                    //修正minbid、mincpm??0
                    if (adv->bid_type != CPM_BID_TYPE && adv->minbid == 0) {
                        adv->minbid = PD()->global_params_conf->bes_coldboot_minbid();
                        CDEBUG_LOG("set adv[%lu] minbid[%u]", adv->unit_id, adv->minbid);
                    }
                    if (adv->bid_type == CPM_BID_TYPE && adv->mincpm < 1e-6) {
                        adv->mincpm = PD()->global_params_conf->bes_coldboot_mincpm();
                        CDEBUG_LOG("set adv[%lu] mincpm[%0.2f]", adv->unit_id, adv->mincpm);
                    }
                }
            }
        }

        //包含冷启动广??
        if (is_advlist_have_coldboot_adv) {
            //按cpm排序
            advlist->sort(multarget_cpm_compare);
            advt_data_t* adv_top1 = *(advlist->begin());
            advt_data_t* coldboot_adv_top1 = NULL;
            bool is_find_coldboot_adv = false;
            bool is_coldboot_adv_need_support = false;
            uint32_t adv_idx = 0;
            for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
                advt_data_t* adv = *iter;
                //遍历广告队列，找到需要冷启动广告
                if (adv->is_bes_cpmdelta_support) {
                    if (adv_idx != 0) {
                        coldboot_adv_top1 = adv;
                        is_find_coldboot_adv = true;
                        CDEBUG_LOG("found coldboot adv[%lu] and not top1", adv->unit_id);

                        //计算cpmdelta扶持系数
                        float bes_cpmdelta_support_ratio = PD()->global_params_conf->bes_cpmdelta_support_ratio();
                        uint32_t convs_thr = PD()->global_params_conf->bes_coldboot_quit_conv_thr();
                        if ((result2_ptr = BesColdbootQuitThrDict::seek(adv->user_id)) != NULL) {
                            convs_thr = result2_ptr->conv_thr();
                        }

                        if (g_switches_on(bes_cpmdelta_support_ratio_adjust)) {
                            CDEBUG_LOG("bes_cpmdelta_support_ratio_adjust is on");
                            //计算当前转化数，根据上下限阈值调?? 扶持系数
                            float cur_conv_ratio = (float)adv->unit_total_convs / (convs_thr + 0.1);
                            adv->cur_conv_ratio = cur_conv_ratio;
                            CDEBUG_LOG("unit_id[%lu] cur conv ratio[%0.2f]", adv->unit_id, cur_conv_ratio);
                            //超过上限阈?? 调低扶持系数
                            if (cur_conv_ratio >= PD()->global_params_conf->bes_conv_ratio_up_bound()) {
                                bes_cpmdelta_support_ratio *= PD()->global_params_conf->bes_cpmdelta_ratio_a();
                                CDEBUG_LOG("unit_id[%lu] adjust bes_cpmdelta_support_ratio[%0.2f] downer", 
                                        adv->unit_id, bes_cpmdelta_support_ratio);
                            } 
                            //超过上限阈?? 调高扶持系数
                            if (cur_conv_ratio <= PD()->global_params_conf->bes_conv_ratio_down_bound()) {
                                bes_cpmdelta_support_ratio *= PD()->global_params_conf->bes_cpmdelta_ratio_b();
                                CDEBUG_LOG("unit_id[%lu] adjust bes_cpmdelta_support_ratio[%0.2f] upper", 
                                        adv->unit_id, bes_cpmdelta_support_ratio);
                            } 
                        }
                        
                        //读词典，判断单元阶段、扶持类型、cpm_delta
                        const feed::feedas::new_dict::z::ColdbootCpmSupportDict::V* result_ptr = NULL;
                        if ((result_ptr = ColdbootCpmSupportDict::seek(adv->unit_id)) != NULL) {
                            uint32_t support_label = result_ptr->label();
                            uint64_t cpm_delta = result_ptr->cpm_delta();
                            CDEBUG_LOG("unit_id[%lu] hit coldboot_cpm_support_dict find label[%d] cpm_delta[%llu]",
                                    adv->unit_id, support_label, cpm_delta);
                            adv->bes_cpm_delta = cpm_delta;
                            adv->bes_cpmdelta_support_ratio = bes_cpmdelta_support_ratio;
                            //判断扶持类型  强扶持：1 弱扶持：0
                            if (support_label == 1) {
                                adv->is_bes_strong_support = true;
                                is_coldboot_adv_need_support = true;
                                CDEBUG_LOG("coldboot adv [%lu] need strong support", adv->unit_id);
                                break;
                            } else {
                                uint64_t top1_adv_adcpm = adv_top1->bid_type == CPM_BID_TYPE ? 
                                        (uint64_t)(adv_top1->price * (Q_FACTOR / 1000)) : adv_top1->price * adv_top1->ctrq;
                                uint64_t cur_coldboot_adv_adcpm = adv->bid_type == CPM_BID_TYPE ? 
                                        (uint64_t)(adv->price * (Q_FACTOR / 1000)) : adv->price * adv->ctrq;
                                //冷启广告adcpm + cpmdelta >= 第一位广告adcpm 
                                if (cur_coldboot_adv_adcpm + cpm_delta * bes_cpmdelta_support_ratio >= top1_adv_adcpm) {
                                    adv->is_bes_weak_support = true;
                                    is_coldboot_adv_need_support = true;
                                    CDEBUG_LOG("unit_id[%lu] need support: ori_ad_cpm[%llu] top_1_adcpm[%llu] cpm_delta[%llu]",
                                            adv->unit_id, cur_coldboot_adv_adcpm, top1_adv_adcpm, cpm_delta);
                                    break;
                                } else {
                                    CDEBUG_LOG("unit_id[%lu] not need support: ori_ad_cpm[%llu] top_1_adcpm[%llu] cpm_delta[%llu]",
                                            adv->unit_id, cur_coldboot_adv_adcpm, top1_adv_adcpm, cpm_delta);
                                }
                            }
                        } else {
                            //当前单元不在扶持字典??
                            CDEBUG_LOG("unit_id[%lu] is not exist in coldboot_cpm_support_dict", adv->unit_id);
                        }

                    } else {
                        //冷启动广告是第一位，不需要扶??
                        CDEBUG_LOG("found coldboot adv[%lu] and top1", adv->unit_id);
                        return 0;
                    }
                }
                adv_idx++;
            }
            
            //找到第一个冷启动广告 并且满足 扶持条件
            if (is_find_coldboot_adv && is_coldboot_adv_need_support && adv_top1 != NULL && coldboot_adv_top1 != NULL) {
                //标记原始第一位广??,计算ad_cpm
                adv_top1->is_bes_rank_first = true;
                if (adv_top1->bid_type == CPM_BID_TYPE) {
                    adv_top1->ad_cpm = (uint64_t)(adv_top1->price * (Q_FACTOR / 1000));
                } else {
                    adv_top1->ad_cpm = adv_top1->price * adv_top1->ctrq;
                }
                //记录adv_top1,coldboot_adv_top1原始bid和price
                adv_top1->coldboot_ori_bid = adv_top1->bid;
                adv_top1->coldboot_ori_price = adv_top1->price;
                adv_top1->coldboot_ori_ctrq = adv_top1->ctrq;
                adv_top1->coldboot_ori_multarget_pricesort_score = adv_top1->multarget_pricesort_score;
                adv_top1->coldboot_ori_pricesort_q = adv_top1->pricesort_q;
                adv_top1->coldboot_ori_gsp_score = adv_top1->gsp_score;
                adv_top1->coldboot_ori_ad_cpm = adv_top1->ad_cpm;
                CDEBUG_LOG("adv_top1[%lu] origin: bid[%u], price[%u], ctrq[%u], " 
                        "multarget_pricesort_score[%0.2f], pricesort_q[%lu], gsp_score[%0.2f], ad_cpm[%lu]", 
                        adv_top1->unit_id, adv_top1->bid(), adv_top1->price(), adv_top1->ctrq, 
                        adv_top1->multarget_pricesort_score, adv_top1->pricesort_q,
                        adv_top1->gsp_score, adv_top1->ad_cpm);

                //计算冷启动广告ad_cpm
                if (coldboot_adv_top1->bid_type == CPM_BID_TYPE) {
                    coldboot_adv_top1->ad_cpm = (uint64_t)(coldboot_adv_top1->price * (Q_FACTOR / 1000));
                } else {
                    coldboot_adv_top1->ad_cpm = coldboot_adv_top1->price * coldboot_adv_top1->ctrq;
                }
                coldboot_adv_top1->coldboot_ori_bid = coldboot_adv_top1->bid;
                coldboot_adv_top1->coldboot_ori_price = coldboot_adv_top1->price;
                coldboot_adv_top1->coldboot_ori_ctrq = coldboot_adv_top1->ctrq;
                coldboot_adv_top1->coldboot_ori_multarget_pricesort_score = coldboot_adv_top1->multarget_pricesort_score;
                coldboot_adv_top1->coldboot_ori_pricesort_q = coldboot_adv_top1->pricesort_q;
                coldboot_adv_top1->coldboot_ori_gsp_score = coldboot_adv_top1->gsp_score;
                coldboot_adv_top1->coldboot_ori_ad_cpm = coldboot_adv_top1->ad_cpm;
                CDEBUG_LOG("coldboot_adv_top1[%lu] origin: bid[%u], price[%u], ctrq[%u], "
                        "multarget_pricesort_score[%0.2f], pricesort_q[%lu], gsp_score[%0.2f], ad_cpm[%lu]",
                        coldboot_adv_top1->unit_id, coldboot_adv_top1->bid(), coldboot_adv_top1->price(),
                        coldboot_adv_top1->ctrq, coldboot_adv_top1->multarget_pricesort_score,
                        coldboot_adv_top1->pricesort_q, coldboot_adv_top1->gsp_score, coldboot_adv_top1->ad_cpm);

                //修正coldboot_adv_top1 bid??0的情??
                if (coldboot_adv_top1->bid == 0) {
                    if (coldboot_adv_top1->bid_type == CPM_BID_TYPE) {
                        coldboot_adv_top1->bid = (uint32_t)coldboot_adv_top1->mincpm;
                    } else {
                        coldboot_adv_top1->bid = coldboot_adv_top1->minbid;
                    }
                    CDEBUG_LOG("set adv[%lu] bid[%u]", coldboot_adv_top1->unit_id, coldboot_adv_top1->bid());
                }
                
                //调整冷启动广告至第一位，修改排序cpm
                if (coldboot_adv_top1->bid_type == CPM_BID_TYPE) {
                    coldboot_adv_top1->multarget_pricesort_score = adv_top1->multarget_pricesort_score + 0.5;
                    coldboot_adv_top1->gsp_score = adv_top1->gsp_score;
                    coldboot_adv_top1->price = (uint32_t)(coldboot_adv_top1->gsp_score / (Q_FACTOR / 10000) + 0.5);
                    CDEBUG_LOG("set coldboot_adv_top1[%lu] new: multarget_pricesort_score[%0.2f] "
                            "gsp_score[%0.2f], price[%u]", coldboot_adv_top1->unit_id,
                            coldboot_adv_top1->multarget_pricesort_score, 
                            coldboot_adv_top1->gsp_score, coldboot_adv_top1->price());
                } else {
                    coldboot_adv_top1->multarget_pricesort_score = 
                            adv_top1->multarget_pricesort_score + coldboot_adv_top1->bid;
                    coldboot_adv_top1->gsp_score = adv_top1->gsp_score;
                    coldboot_adv_top1->pricesort_q = 
                            (uint64_t)(double)(coldboot_adv_top1->multarget_pricesort_score / coldboot_adv_top1->bid);
                    if (coldboot_adv_top1->pricesort_q != 0) {
                        coldboot_adv_top1->price = 
                                (uint32_t)(coldboot_adv_top1->gsp_score / coldboot_adv_top1->pricesort_q + 0.5);
                    } else {
                        coldboot_adv_top1->price = coldboot_adv_top1->minbid;
                    }
                    //如果调整后price??0,使price=minbid,默认??2
                    if (coldboot_adv_top1->price == 0) {
                        coldboot_adv_top1->price = coldboot_adv_top1->minbid;
                    }

                    CDEBUG_LOG("set coldboot_adv_top1[%lu] new: multarget_pricesort_score[%0.2f] "
                            "gsp_score[%0.2f], pricesort_q[%lu], price[%u]", coldboot_adv_top1->unit_id,
                            coldboot_adv_top1->multarget_pricesort_score, coldboot_adv_top1->gsp_score, 
                            coldboot_adv_top1->pricesort_q, coldboot_adv_top1->price());

                    //cpm广告已经修改了price，无需更新ad_cpm_ratio
                    //cpc广告更新报价扶持系数, 使post阶段最终ad_cpm等于扶持前广告队列二价cpm
                    //分母??0,ratio设置??1.0
                    float bes_support_top1_ratio = 1.0;
                    if (coldboot_adv_top1->price != 0 && coldboot_adv_top1->ctrq != 0) {
                        bes_support_top1_ratio =
                                adv_top1->coldboot_ori_ad_cpm / (coldboot_adv_top1->price * coldboot_adv_top1->ctrq);
                    }
                    coldboot_adv_top1->ad_cpm_ratio *= bes_support_top1_ratio;
                    CDEBUG_LOG("set coldboot_adv_top1[%lu] new ad_cpm_ratio[%0.2f]",
                            coldboot_adv_top1->unit_id, coldboot_adv_top1->ad_cpm_ratio());
                }

                //计算冷启扶持损失的cpm??, 原始1位广告ad_cpm减去冷启广告ad_cpm
                coldboot_adv_top1->is_bes_cold_boot_rank_first = true;
                coldboot_adv_top1->bes_cold_boot_cpm_decay = 
                        (uint64_t)(adv_top1->coldboot_ori_ad_cpm > coldboot_adv_top1->coldboot_ori_ad_cpm ? 
                                adv_top1->coldboot_ori_ad_cpm - coldboot_adv_top1->coldboot_ori_ad_cpm : 0);
                CDEBUG_LOG("set coldboot_adv_top1[%lu] is_bes_cold_boot_rank_first[%d] "
                        "bes_cold_boot_cpm_decay[%lu]", coldboot_adv_top1->unit_id,
                        coldboot_adv_top1->is_bes_cold_boot_rank_first,
                        coldboot_adv_top1->bes_cold_boot_cpm_decay);
                
                //广告队列重新排序
                advlist->sort(multarget_cpm_compare);
            }
        }
    }
    return 0;    
}

int calc_boost_thr(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    // to be deleted.
    return 0;
}

bool multarget_weight_compare(advt_data_t* const & left, advt_data_t* const & right) {
    
    // 一个命中，一个没有命中，出命中的
    if (left->is_multarget_weight_score != right->is_multarget_weight_score) {
        return left->is_multarget_weight_score > right->is_multarget_weight_score;
    }

    // 都命中，出multarget_weight_score更大??
    if (left->multarget_weight_score != right->multarget_weight_score) {
        return left->multarget_weight_score > right->multarget_weight_score;
    }

    // 都命中，分数相同，按照idea_id??
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}

// 联盟人群再营销扶持置顶插件迁移
int remarket_audience_support_new(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
        
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    bool is_advlist_have_target_adv = false;
    // 1. 寻找广告队列里有再营销广告
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("adv[%lu], pricesort_q[%lu] bid[%u] pricesort_score[%lu] mul_pricesort_score[%0.1f]",
                adv->idea_id, adv->pricesort_q, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
        if (adv->is_remarket_adv) {
            is_advlist_have_target_adv = true;
            break;
        }
    }

    if (is_advlist_have_target_adv) {
        CDEBUG_LOG("advlist have remarket_adv");
        advlist->sort(multarget_cpm_compare);
        advlist->print_advlist("remarket_audience_support_new sort after");
        advt_data_t* adv_top1 = *(advlist->begin());
        advt_data_t* adv_top1_target = NULL;
        bool is_find_target_adv = false;
        uint32_t adv_idx = 0;
        float bes_remarket_ad_adcpm_ratio = 1.0;
        uint32_t bes_remarket_minbid = 0;
        if (params->has_bes_remarket_ad_adcpm_ratio()) {
            bes_remarket_ad_adcpm_ratio = params->bes_remarket_ad_adcpm_ratio();
        }

        bes_remarket_minbid = PD()->global_params_conf->bes_remarket_minbid();
        CDEBUG_LOG("remarket_audience_support_new->bes_remarket_minbid[%u]", bes_remarket_minbid);

        /****** 2. 筛选的广告为ctrq最大的广告 ******/
        uint32_t max_ctrq = 0;
        uint32_t target_adv_idx = 0;
        adv_idx = 0;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;

            if ((adv->is_remarket_adv) && (adv->ctrq > max_ctrq)) {
                max_ctrq = adv->ctrq;
                target_adv_idx = adv_idx;
                adv_top1_target = adv;
                is_find_target_adv = true;
            }
            adv_idx++;
        }

        // 2.1 再营销广告的rank=1
        if (is_find_target_adv && target_adv_idx == 0) {
            CDEBUG_LOG("target_adv[%llu] but it's top1", adv_top1_target->idea_id);
            if (adv_top1_target->bid == 0) {
                adv_top1_target->bid = bes_remarket_minbid;
                adv_top1_target->pricesort_score = adv_top1_target->pricesort_q * adv_top1_target->bid;
                adv_top1_target->multarget_pricesort_score = 
                    adv_top1_target->pricesort_q * adv_top1_target->bid - adv_top1_target->ue_loss;
            }
            // bes_remarket_adv = 1，表示选取扶持的再营销广告 rank=1
            adv_top1_target->bes_remarket_adv = 1;
            adv_top1_target->ad_cpm_ratio = adv_top1_target->ad_cpm_ratio * bes_remarket_ad_adcpm_ratio;
            CDEBUG_LOG("target_adv[%llu] but it's top1", adv_top1_target->idea_id);
            CDEBUG_LOG("adv[%llu] bid[%u] pricesort_q[%llu] "
                    "pricesort_score[%lu] multarget_pricesort_score[%0.1f] "
                    "ad_cpm_ratio[%0.1f] is_remarket_adv[%u] bes_remarket_adv[%u]",
                    adv_top1_target->idea_id, adv_top1_target->bid(), adv_top1_target->pricesort_q,
                    adv_top1_target->pricesort_score, adv_top1_target->multarget_pricesort_score,
                    adv_top1_target->ad_cpm_ratio(),
                    adv_top1_target->is_remarket_adv, adv_top1_target->bes_remarket_adv);
            return 0;
        // 2.2 再营销广告的rank != 1, 后续需要扶??
        } else if (is_find_target_adv && target_adv_idx != 0) {
            CDEBUG_LOG("target_adv[%llu] and not top1", adv_top1_target->idea_id);
            CDEBUG_LOG("target_adv[%llu] target_adv_idx[%u] "
                    "adv_top1->ctrq[%u] adv_top1_target->ctrq[%u]",
                    adv_top1_target->idea_id, target_adv_idx, adv_top1->ctrq, adv_top1_target->ctrq);
        // 2.3 异常->所有再营销广告的ctrq=0，一般不会有这种异常情况
        } else {
            CDEBUG_LOG("advlist have remarket_adv but all remarket_adv->ctrq=0");
            return 0;
        }
        /****** 2. 筛选的广告为ctrq最大的广告 ******/

        // 3.1 只保留扶?? pricesort_q 的逻辑，不再通过调价bid进行实现
        // 3.2 当扶持再营销广告bid = 0时，bid = bes_remarket_minbid，更新cpm??
        // 3.3 ?? 再营销cpm > top1 cpm时，?? 扶持的再营销广告 rank=1的情况进行处??
        // 3.4 ?? 再营销cpm <= top1 cpm时，?? 原有逻辑新扶持：
        // 3.4.1 通过调整pricesort_q来置顶时，需要记录当前广告pricesort_q扶持的倍数 = bes_support_top1_ratio
        // 3.4.2 最终调整的 ad_cpm_ratio = ad_cpm_ratio * bes_support_top1_ratio * bes_remarket_ad_adcpm_ratio
        // 3.4.3 bes_support_top1_ratio 保证排序扶持多少倍，最终报价也扶持多少??
        // 3.4.4 bes_remarket_ad_adcpm_ratio：如果报价还不够，可以通过 bes_remarket_ad_adcpm_ratio 进行叠加扶持
        if (is_find_target_adv && adv_top1 != NULL && adv_top1_target != NULL) {
            CDEBUG_LOG("remarket_audience_support_new: find_target_adv and top1 top_target is not null");

            // 当扶持广告的bid = 0 ??
            if (adv_top1_target->bid == 0) {
                adv_top1_target->bid = bes_remarket_minbid;
                adv_top1_target->pricesort_score = adv_top1_target->pricesort_q * adv_top1_target->bid;
                adv_top1_target->multarget_pricesort_score =
                    adv_top1_target->pricesort_q * adv_top1_target->bid - adv_top1_target->ue_loss;
            }

            // 由于上面可能有调整bid，当再营销adv_top1_target的cpm已经大于adv_top1时，按top1的情况进行处??
            if (adv_top1_target->multarget_pricesort_score > adv_top1->multarget_pricesort_score) {
                // bes_remarket_adv = 1，表示选取扶持的再营销广告 rank=1
                adv_top1_target->bes_remarket_adv = 1;
                adv_top1_target->ad_cpm_ratio = adv_top1_target->ad_cpm_ratio * bes_remarket_ad_adcpm_ratio;
            } else {
                // bes_remarket_adv = 2，表示选取扶持的再营销广告 rank!=1，需要进行pricesort_q扶持
                adv_top1_target->bes_remarket_adv = 2;

                uint64_t pricesort_q_before = adv_top1_target->pricesort_q;
                adv_top1_target->pricesort_q =
                    (uint64_t)((double)(adv_top1->multarget_pricesort_score + adv_top1_target->bid)
                            / adv_top1_target->bid);
                if (pricesort_q_before != 0) {
                    adv_top1_target->bes_support_top1_ratio =
                        (float) ((double) (adv_top1_target->pricesort_q)) / (pricesort_q_before);
                }
                CDEBUG_LOG("adv[%lu] pricesort_q_before[%lu] "
                        "bes_support_top1_ratio[%0.1f] pricesort_q[%lu]",
                        adv_top1_target->idea_id, pricesort_q_before,
                        adv_top1_target->bes_support_top1_ratio, adv_top1_target->pricesort_q);

                // 更新ad_cpm
                float ad_cpm_ratio_before = adv_top1_target->ad_cpm_ratio;
                float support_adcpm_ratio = params->bes_remarket_ad_adcpm_ratio();
                adv_top1_target->ad_cpm_ratio =
                    adv_top1_target->ad_cpm_ratio * adv_top1_target->bes_support_top1_ratio * support_adcpm_ratio;

                // 更新cpm
                adv_top1_target->pricesort_score = adv_top1_target->pricesort_q * adv_top1_target->bid;
                adv_top1_target->multarget_pricesort_score = adv_top1_target->pricesort_q *
                    adv_top1_target->bid - adv_top1_target->ue_loss;
            }

            CDEBUG_LOG("adv[%llu] bid[%u] pricesort_q[%llu] "
                    "pricesort_score[%lu] multarget_pricesort_score[%0.1f] "
                    "ad_cpm_ratio[%0.1f] is_remarket_adv[%u] bes_remarket_adv[%u]",
                    adv_top1_target->idea_id, adv_top1_target->bid(), adv_top1_target->pricesort_q,
                    adv_top1_target->pricesort_score, adv_top1_target->multarget_pricesort_score,
                    adv_top1_target->ad_cpm_ratio(),
                    adv_top1_target->is_remarket_adv, adv_top1_target->bes_remarket_adv);
        }
    } else {
        CDEBUG_LOG("advlist have not remarket_adv");
    }
    
    return 0;
}

// BES计算ad_cpm归纳函数, 后续在price阶段计费ad_cpm统一使用该函数
bool calc_bes_adcpm(advt_data_t* adv_data) {

    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }

    /********** 每种计费类型都会拆分开，相互可能计算逻辑一样，但为了保证逻辑清晰，都拆分来写 **********/

    // CPC广告
    if (adv_data->bid_type == CPC_BID_TYPE) {
        if (g_switches_on(bes_calc_adcpm_only_minbid_fix)) {
            if (adv_data->price < adv_data->minbid) {
                adv_data->price = adv_data->minbid;
            }
        } else {
            adv_data->price = adv_data->price < adv_data->minbid ? adv_data->minbid : adv_data->price;
        }
        adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * adv_data->ctrq);
    }

    // OCPC广告
    if (adv_data->bid_type == OCPC_BID_TYPE && adv_data->ocpm_level == NO_OCPM_LEVEL) {
        if (g_switches_on(bes_calc_adcpm_only_minbid_fix)) {
            if (adv_data->price < adv_data->minbid) {
                adv_data->price = adv_data->minbid;
            }
        } else {
            adv_data->price = adv_data->price < adv_data->minbid ? adv_data->minbid : adv_data->price;
        }
        adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * adv_data->ctrq); 
    }

    // CPM广告(一价计费CPM广告不可能低于0, 这里设置1为兜底，单位是千次曝光1分, 后续有mincpm可以替换这段逻辑)
    if (adv_data->bid_type == CPM_BID_TYPE) {
        if (g_switches_on(bes_calc_adcpm_only_minbid_fix)) {
            if (adv_data->price < 1e-6) {
                adv_data->price = 1;
            }
        } else {
            adv_data->price = adv_data->price < 1e-6 ? 1 : adv_data->price;
        }
        adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * (Q_FACTOR / 1000));
    }

    // OCPM广告
    if (adv_data->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv_data->charge_mode == 4) {
        if (g_switches_on(bes_calc_adcpm_only_minbid_fix)) {
            if (adv_data->price < adv_data->ocpm_mincpm) {
                adv_data->price = adv_data->ocpm_mincpm;
            }
        } else {
            adv_data->price = adv_data->price < adv_data->ocpm_mincpm ? adv_data->ocpm_mincpm : adv_data->price;
        }
        adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * (Q_FACTOR / 1000));
    }

    CDEBUG_LOG("calc_bes_adcpm->adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
            "ad_cpm_ratio[%.2f] price[%u] ctrq[%u] ad_cpm[%u]",
            adv_data->idea_id, adv_data->bid_type, adv_data->ocpc_level,
            adv_data->ocpm_level, adv_data->charge_mode,
            adv_data->ad_cpm_ratio(), adv_data->price(), adv_data->ctrq, adv_data->ad_cpm);

    return true;

}

#define UNIFY_PRICE_BID(adv_data) \
    do { \
        if (adv_data->bid_type == CPC_BID_TYPE || \
            (adv_data->bid_type == OCPC_BID_TYPE && adv_data->ocpm_level == NO_OCPM_LEVEL) ||\
            adv_data->bid_type == CPM_BID_TYPE) { \
            adv_data->bid = static_cast<uint32_t>(adv_data->price); \
        } \
        if (adv_data->pricesort_q > 0 && \
            (adv_data->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv_data->charge_mode == 4)) { \
            adv_data->bid = adv_data->price * 100 / (uint32_t)adv_data->ctrq; \
        } \
    } while(0)

// boost cpm扶持(mvp媒体扶持复用)，当top1<媒体底价时，根据扶持修正后的排序cpm值, 判断扶持广告是否可以扶持到底价位置
bool get_bes_support_under_cpm(
        advt_data_t* adv_data,
        const std::vector<double>& cpm_thr_list) {

    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }
    
    if (cpm_thr_list.empty()) {
        CDEBUG_LOG("cpm thr list is empty");
        return false;
    }
    
    bool under_all_cpm_thr = false;
    double adv_sort_cpm = adv_data->bes_support_sort_cpm;
    float ad_cpm_ratio = adv_data->ad_cpm_ratio;
    ad_cpm_ratio = ad_cpm_ratio <= 1e-6 ? 1.0 : ad_cpm_ratio;
    // 如果是强扶持广告，直接找最高的底价
    if (adv_data->is_need_strong_support) {
        CDEBUG_LOG("adv[%lu] is is_need_strong_support[%u]", 
                adv_data->idea_id, adv_data->is_need_strong_support);
        int max_index = cpm_thr_list.size() <= 0 ? 0 : cpm_thr_list.size() - 1;
        adv_data->bes_support_under_cpm = cpm_thr_list[max_index];
        under_all_cpm_thr = true;
    // 如果是弱扶持广告，找最接近扶持后cpm的底??
    } else if (adv_data->is_need_cpm_support) {
        CDEBUG_LOG("adv[%lu] is is_need_cpm_support[%u]",
                adv_data->idea_id, adv_data->is_need_cpm_support);
        for (int i = 0; i < cpm_thr_list.size(); ++i) {
            double cpm_thr = cpm_thr_list[i];
            if (cpm_thr <= adv_sort_cpm) {
                adv_data->bes_support_under_cpm = cpm_thr;
                under_all_cpm_thr = true;
            } else {
                break;
            }
        }
    }

    CDEBUG_LOG("adv[%lu] bes_support_sort_cpm[%0.2f] bes_support_under_cpm[%0.2f]", 
            adv_data->idea_id, adv_data->bes_support_sort_cpm, adv_data->bes_support_under_cpm);
    return under_all_cpm_thr;
}

int bes_support_random(uint32_t i) {
    int prob = 0;
    if ((!FLAGS_bda_test) && i != 0) {
        prob = (std::rand()) % i;
    } 
    return prob;
}

bool compare_by_ctrq_for_sort(advt_data_t* const & left, advt_data_t* const & right) {
    // boost_ctrq_for_sort from high to low
    if (left->ctrq!= right->ctrq) {
        return left->ctrq > right->ctrq;
    }
    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id; 
    }
    return false;
}

bool compare_by_support_cpm_for_sort(advt_data_t* const & left, advt_data_t* const & right) {
    // bes_support_cpm_for_sort from high to low
    if (left->bes_support_sort_cpm != right->bes_support_sort_cpm) {
        return left->bes_support_sort_cpm > right->bes_support_sort_cpm;
    }
    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id; 
    }
    return false;
}


// bes 整体扶持插件(替换top1的逻辑)
int bes_all_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    ThreadData& td = TD(q_ctx);

    /*** 1.判断当前流量是否?? 强扶?? ?? 弱扶?? ***/
    if (!(td._bes_pv_need_strong_support || td._bes_pv_need_cpm_support || td._bes_pv_need_coldboost_support)) {
        CDEBUG_LOG("bes pv no need support !!!");
        return 0;
    }

    // reconstruct bes support framwork to simplify adv support process
    if (g_switches_on(enable_bes_support_modify)) {
        // step1.traverse advlist and then modify price with ad_cpm
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;

            if (g_switches_on(skip_trade_adcpm_support) && 
                ((adv->retreat_trade_adcpm_support & BOOST_CPM_SUPPORT_STRA) > 0)) {
                CDEBUG_LOG("adv[%llu] cpm_support_stra retreat_trade_adcpm_support[%d], skip adcpm support", 
                    adv->user_id, adv->retreat_trade_adcpm_support);
                continue;
            } 

            // 统一修改ad_cpm计算逻辑
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                // 如果广告为空，直接return, 否则会计算ad_cpm
                if (!calc_bes_adcpm(adv))  return 0;
            } else {
                // 针对各计费类型，设置ad_cpm
                if (adv->bid_type != CPM_BID_TYPE) {
                    adv->price = adv->price <= adv->minbid ? adv->minbid : adv->price;
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
                } else {
                    adv->price = adv->price <= 1e-6 ? (adv->mincpm / (Q_FACTOR / 10000) + 0.5) : adv->price;
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
                }
            }

            adv->bes_cpm_delta =
                (uint64_t) ((adv->bes_support_cpm_a - 1) * adv->multarget_pricesort_score + adv->bes_support_cpm_b);
            adv->bes_support_sort_cpm = adv->multarget_pricesort_score + adv->bes_cpm_delta;

            CDEBUG_LOG("after modification adv[%llu], "
                        "bes_pv_need_strong_support[%d] is_need_strong_support[%d] "
                        "bes_pv_need_coldboost_support[%d] is_need_cpm_support[%d] "
                        "bes_pv_need_cpm_support[%d] is_need_cpm_support[%d], "
                        "bid_type[%lu] bid[%lu] pricesort_q[%lu] multarget_pricesort_score[%0.1f], "
                        "bes_cpm_delta[%lu] a[%.2f] b[%lu] price[%lu] ctrq[%u] ad_cpm_ratio[%.9f] ad_cpm[%llu]", 
                        adv->idea_id,
                        td._bes_pv_need_strong_support, adv->is_need_strong_support,
                        td._bes_pv_need_coldboost_support, adv->is_need_cpm_support,
                        td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                        adv->bid_type, adv->bid(), adv->pricesort_q, adv->multarget_pricesort_score, 
                        adv->bes_cpm_delta, adv->bes_support_cpm_a, adv->bes_support_cpm_b,
                        adv->price(), adv->ctrq, adv->ad_cpm_ratio(), adv->ad_cpm);
        }
        
        // step2.select cpm top1 adv from advlist
        advt_data_t* adv_top1 = NULL;
        if (g_switches_on(fix_find_top_adv)) {
            adv_top1 = find_top_adv(advlist);
        } else {
            advlist->sort(multarget_cpm_compare);        //cpm_sort
            adv_top1 = *(advlist->begin());
        }
        if (adv_top1 == NULL) {
            CDEBUG_LOG("top1 adv is NULL!");
            return 0;
        }
        
        adv_top1->is_bes_rank_first = true;

        // step3. record adv_top1 ori info in order to calc adcpm loss
        adv_top1->coldboot_ori_bid = adv_top1->bid;
        adv_top1->coldboot_ori_price = adv_top1->price;
        adv_top1->coldboot_ori_ctrq = adv_top1->ctrq;
        adv_top1->coldboot_ori_multarget_pricesort_score = adv_top1->multarget_pricesort_score;
        adv_top1->coldboot_ori_pricesort_q = adv_top1->pricesort_q;
        adv_top1->coldboot_ori_gsp_score = adv_top1->gsp_score;
        adv_top1->coldboot_ori_ad_cpm = adv_top1->ad_cpm;
        adv_top1->coldboot_ori_adcpm_ratio = adv_top1->ad_cpm_ratio;
        adv_top1->coldboot_ori_price_ratio = adv_top1->adv_price_ratio;
        CDEBUG_LOG("adv_top1[%lu] ori: bid[%u], price[%u], ctrq[%u], "
            "multarget_pricesort_score[%0.2f], pricesort_q[%lu], gsp_score[%0.2f], ad_cpm[%lu], " 
            "ad_cpm_ratio[%0.2f] adv_price_ratio[%0.2f]",
            adv_top1->idea_id, adv_top1->bid(), adv_top1->price(), adv_top1->ctrq, 
            adv_top1->multarget_pricesort_score, adv_top1->pricesort_q, 
            adv_top1->gsp_score, adv_top1->ad_cpm, 
            adv_top1->ad_cpm_ratio(), adv_top1->adv_price_ratio);

        const std::vector<double>& bes_cpm_thr_list = td.bes_cpm_thr_list;

        // step4. select strong and weak support adv to construct bes support advlist
        double adv_top1_sort_cpm = adv_top1->multarget_pricesort_score;
        std::vector<advt_data_t*> bes_support_advlist;
        bes_support_advlist.reserve(advlist->size());
        bes_support_advlist.clear();
        
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;

            // OCPM广告当前不作用boost扶持, 当V5打开后不在屏蔽ocpm广告
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) && 
                    g_switches_on(bes_ocpc_to_ocpm_v1) && 
                    adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    adv->charge_mode == 4) {
                CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], ocpm adv pass bes_all_support ...",
                        adv->idea_id, adv->ocpm_level, adv->charge_mode);
                continue;
            }

            if (td._bes_pv_need_strong_support && adv->is_need_strong_support) {
                bes_support_advlist.emplace_back(adv);
                CDEBUG_LOG("add adv[%lu] into bes_support_advlist", adv->idea_id);
            } else if ((td._bes_pv_need_cpm_support && adv->is_need_cpm_support) 
                        || (td._bes_pv_need_coldboost_support && adv->is_need_cpm_support)) {
                double cur_sort_cpm = adv->bes_support_sort_cpm;
                // 开关打开后，会包含=的情况
                if ((cur_sort_cpm > adv_top1_sort_cpm) || 
                        (g_switches_on(bes_mvp_update_v5_v2) && (fabs(cur_sort_cpm-adv_top1_sort_cpm) < EPS))) {
                    bes_support_advlist.emplace_back(adv);    
                    CDEBUG_LOG("add adv[%lu] into bes_support_advlist, "
                            "cur_sort_cpm[%0.1f] = ori_cpm[%0.1f] + cpm_delta[%lu](a[%0.2f], b[%lu]), "
                            "adv_top1_sort_cpm[%0.1f]", adv->idea_id,
                            cur_sort_cpm, adv->multarget_pricesort_score, 
                            adv->bes_cpm_delta, adv->bes_support_cpm_a, adv->bes_support_cpm_b, 
                            adv_top1_sort_cpm);
                }
            }
        }

        advt_data_t* adv_top1_target = NULL;
        if (bes_support_advlist.size() > 0) {
            if (td._bes_pv_support_sort_target == BesSupportCtrMax) {
                std::sort(bes_support_advlist.begin(), bes_support_advlist.end(), compare_by_ctrq_for_sort);
                adv_top1_target = bes_support_advlist[0];
                CDEBUG_LOG("bes_support_advlist size[%u], select adv[%llu] with ctr_max[%lu]", 
                        bes_support_advlist.size(), adv_top1_target->idea_id, adv_top1_target->ctrq);
            } else if (td._bes_pv_support_sort_target == BesSupportRandom) {
                std::random_shuffle(bes_support_advlist.begin(), bes_support_advlist.end(), bes_support_random);
                adv_top1_target = bes_support_advlist[0];
                CDEBUG_LOG("bes_support_advlist size[%u], select adv[%llu] with random select", 
                        bes_support_advlist.size(), adv_top1_target->idea_id);
            } else {
                std::sort(bes_support_advlist.begin(), bes_support_advlist.end(), compare_by_support_cpm_for_sort);
                adv_top1_target = bes_support_advlist[0];
                CDEBUG_LOG("bes_support_advlist size[%u], select adv[%llu], max_sort_cpm[%0.1f]",
                        bes_support_advlist.size(), adv_top1_target->idea_id, adv_top1_target->bes_support_sort_cpm);
            }
        } else {
            CDEBUG_LOG("bes_support_advlist is null, no adv_top1_target !!!");
            return 0;
        }

        // step5. record adv_top1_target info and then calc support loss divide by equal top1 or not
        if (adv_top1_target != NULL) {
            adv_top1_target->is_bes_support_rank_first = true; 

            //step5.1 record adv_top1_target info
            adv_top1_target->coldboot_ori_bid = adv_top1_target->bid;
            adv_top1_target->coldboot_ori_price = adv_top1_target->price;
            adv_top1_target->coldboot_ori_ctrq = adv_top1_target->ctrq;
            adv_top1_target->coldboot_ori_multarget_pricesort_score = adv_top1_target->multarget_pricesort_score;
            adv_top1_target->coldboot_ori_pricesort_q = adv_top1_target->pricesort_q;
            adv_top1_target->coldboot_ori_gsp_score = adv_top1_target->gsp_score;
            adv_top1_target->coldboot_ori_ad_cpm = adv_top1_target->ad_cpm;
            adv_top1_target->coldboot_ori_adcpm_ratio = adv_top1_target->ad_cpm_ratio;
            adv_top1_target->coldboot_ori_price_ratio = adv_top1_target->adv_price_ratio;
            CDEBUG_LOG("adv_top1_target[%lu] origin: bid[%u], price[%u], ctrq[%u], "
                    "multarget_pricesort_score[%0.2f], pricesort_q[%lu], gsp_score[%0.2f], ad_cpm[%lu], " 
                    "ad_cpm_ratio[%0.2f] adv_price_ratio[%0.2f]",
                    adv_top1_target->idea_id, adv_top1_target->bid(), adv_top1_target->price(), adv_top1_target->ctrq, 
                    adv_top1_target->multarget_pricesort_score, adv_top1_target->pricesort_q, 
                    adv_top1_target->gsp_score, adv_top1_target->ad_cpm, 
                    adv_top1_target->ad_cpm_ratio(), adv_top1_target->adv_price_ratio);

            // step5.2 when adv_top1 is not equal adv_top1_target, calc bes_support_top1_ratio1
            if (adv_top1 != adv_top1_target) {
                adv_top1_target->multarget_pricesort_score = adv_top1->multarget_pricesort_score + 0.5;
                adv_top1_target->gsp_score = adv_top1->gsp_score;
                CDEBUG_LOG("set adv_top1_target[%lu] new: multarget_pricesort_score[%0.2f] "
                        "gsp_score[%0.2f], pricesort_q[%lu], price[%u]", adv_top1_target->idea_id,
                        adv_top1_target->multarget_pricesort_score, adv_top1_target->gsp_score,
                        adv_top1_target->pricesort_q, adv_top1_target->price());

                if (adv_top1_target->ad_cpm > 1e-6
                        && (adv_top1_target->coldboot_ori_ad_cpm < adv_top1->coldboot_ori_ad_cpm)) {
                    adv_top1_target->bes_support_top1_ratio1 = 
                        (float)(adv_top1->coldboot_ori_ad_cpm) / adv_top1_target->coldboot_ori_ad_cpm;
                }
                CDEBUG_LOG("adv_top1_target[%llu], "
                        "bes_support_top1_ratio1[%0.4f] = adv_top1->ori_ad_cpm[%llu] / "
                        "adv_top1_target->coldboot_ori_ad_cpm[%llu]",
                        adv_top1_target->idea_id,
                        adv_top1_target->bes_support_top1_ratio1, adv_top1->coldboot_ori_ad_cpm,
                        adv_top1_target->coldboot_ori_ad_cpm);
            }

             // step5.3 find under cpm price and modify adcpm_ratio
            if (PD()->global_params_conf->has_bes_support_pass_under_cpm()) {
                const uint32_t bes_support_pass_under_cpm = PD()->global_params_conf->bes_support_pass_under_cpm();
                if (g_switches_on(bes_support_under_cpm) && 
                        ((bes_support_pass_under_cpm & adv_top1_target->bes_support_type_new) > 0) &&
                        get_bes_support_under_cpm(adv_top1_target, bes_cpm_thr_list)) {
                    CDEBUG_LOG("begin bes_support_under_cpm calc process!");
                    if ((adv_top1_target->bes_support_under_cpm*10 > adv_top1->coldboot_ori_ad_cpm) 
                            && adv_top1->coldboot_ori_ad_cpm > 1e-6) {
                        td._bes_pv_need_under_cpm = true;
                        adv_top1_target->is_bes_under_cpm_adv = true;
                        adv_top1_target->bes_support_top1_ratio2 *= 
                            (float)((adv_top1_target->bes_support_under_cpm + 1000)*10.0 / adv_top1->coldboot_ori_ad_cpm);
                        CDEBUG_LOG("adv_top1_target[%llu] is_bes_under_cpm_adv[%d], "
                                "bes_support_under_cpm[%0.2f] > ad_cpm[%llu], "
                                "bes_support_top1_ratio2[%0.2f]",
                                adv_top1_target->idea_id, adv_top1_target->is_bes_under_cpm_adv,
                                adv_top1_target->bes_support_under_cpm, 
                                adv_top1->coldboot_ori_ad_cpm,
                                adv_top1_target->bes_support_top1_ratio2);
                    }
                }
            }

            // step5.4 multiplicative ratio
            uint32_t adv_top1_target_before_price = adv_top1_target->price;
            adv_top1_target->adv_price_ratio *= adv_top1_target->bes_support_price_ratio;
            // 有bid_type判断统一适配OCPM广告
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                // CPC或者OCPC广告
                if ((adv_top1_target->bid_type == CPC_BID_TYPE) ||
                        (adv_top1_target->bid_type == OCPC_BID_TYPE && adv_top1_target->ocpm_level == NO_OCPM_LEVEL)) {
                    adv_top1_target->price = 
                        (adv_top1_target->price * adv_top1_target->adv_price_ratio) < adv_top1_target->minbid ? 
                        adv_top1_target->minbid : 
                        (uint32_t) (adv_top1_target->price * adv_top1_target->adv_price_ratio);
                }
                // CPM广告(一价计费CPM广告不可能低于0, 这里设置1为兜底，单位是千次曝光1分, 后续有mincpm可以替换这段逻辑)
                if (adv_top1_target->bid_type == CPM_BID_TYPE) {
                    adv_top1_target->price = (adv_top1_target->price * adv_top1_target->adv_price_ratio) < 1e-6 ?
                        1 : (uint32_t) (adv_top1_target->price * adv_top1_target->adv_price_ratio);
                }
                // OCPM广告
                if (adv_top1_target->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv_top1_target->charge_mode == 4) {
                    adv_top1_target->price = 
                        (adv_top1_target->price * adv_top1_target->adv_price_ratio) < adv_top1_target->ocpm_mincpm ?
                         adv_top1_target->ocpm_mincpm : (uint32_t) (adv_top1_target->price * adv_top1_target->adv_price_ratio);
                }
            } else {    
                if (adv_top1_target->bid_type == CPM_BID_TYPE) {
                    adv_top1_target->price = (adv_top1_target->price * adv_top1_target->adv_price_ratio) <= 1e-6 ?
                        (adv_top1_target->mincpm / (Q_FACTOR / 10000) + 0.5) : 
                    (uint32_t) (adv_top1_target->price * adv_top1_target->adv_price_ratio);
                } else {
                    adv_top1_target->price = 
                        (adv_top1_target->price * adv_top1_target->adv_price_ratio) < adv_top1_target->minbid ? 
                        adv_top1_target->minbid : 
                        (uint32_t) (adv_top1_target->price * adv_top1_target->adv_price_ratio);

                    // cpc广告计费不超过ori_bid, 目前已经在后续插件限制了，这块废弃
                    if (g_switches_on(bes_mvp_update_cpc_fix) &&
                            adv_top1_target->bid_type == CPC_BID_TYPE && 
                            adv_top1_target->price > adv_top1_target->ori_bid) {
                        uint32_t before_price = adv_top1_target->price;
                        adv_top1_target->price = adv_top1_target->ori_bid;
                        CDEBUG_LOG("adv_top1_target[%llu] cpc[%u] adv cut price, "
                            "before_price[%u] ori_bid[%u] price[%u]", 
                            adv_top1_target->idea_id, adv_top1_target->bid_type, 
                            before_price, adv_top1_target->ori_bid, adv_top1_target->price());
                    }
                }
            }

            adv_top1_target->bes_support_top1_ratio3 = adv_top1_target_before_price < adv_top1_target->price ? 
                1.0 : (float)(adv_top1_target_before_price) / adv_top1_target->price;
            CDEBUG_LOG("adv_top1_target [%llu], "
                    "before_price[%llu] before_price_ratio[%0.2f], "
                    "price[%llu] price_ratio[%0.2f] bes_support_top1_ratio3[%0.2f]",
                    adv_top1_target->idea_id,
                    adv_top1_target_before_price, adv_top1_target->coldboot_ori_price_ratio,
                    adv_top1_target->price(), adv_top1_target->adv_price_ratio, adv_top1_target->bes_support_top1_ratio3);
        
            // update ad_cpm_ratio after bes support
            adv_top1_target->ad_cpm_ratio *= adv_top1_target->bes_support_top1_ratio1 
                * adv_top1_target->bes_support_top1_ratio2 * adv_top1_target->bes_support_top1_ratio3 
                * adv_top1_target->bes_support_adcpm_ratio;

            // update ad_cpm
            // 统一修改ad_cpm计算逻辑
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                // 如果广告为空，直接return, 否则会计算ad_cpm
                if (!calc_bes_adcpm(adv_top1_target))  return 0;
            } else {
                if (adv_top1_target->bid_type == CPM_BID_TYPE) {
                    adv_top1_target->ad_cpm = 
                        (uint64_t)(adv_top1_target->ad_cpm_ratio * adv_top1_target->price * (Q_FACTOR / 1000));
                } else {
                    adv_top1_target->ad_cpm = 
                        (uint64_t)(adv_top1_target->ad_cpm_ratio * adv_top1_target->price * adv_top1_target->ctrq);
                }
            }

            CDEBUG_LOG("adv_top1_target [%llu], "
                    "before_adcpm_ratio[%0.2f] before_ad_cpm[%llu], "
                    "bes_support_top1_ratio1[%0.2f] bes_support_top1_ratio2[%0.2f] bes_support_top1_ratio3[%0.2f] "
                    "bes_support_adcpm_ratio[%0.2f] ad_cpm_ratio[%0.2f] ad_cpm[%llu]", adv_top1_target->idea_id, 
                    adv_top1_target->coldboot_ori_adcpm_ratio, adv_top1_target->coldboot_ori_ad_cpm, 
                    adv_top1_target->bes_support_top1_ratio1, 
                    adv_top1_target->bes_support_top1_ratio2,
                    adv_top1_target->bes_support_top1_ratio3,
                    adv_top1_target->bes_support_adcpm_ratio,
                    adv_top1_target->ad_cpm_ratio(), adv_top1_target->ad_cpm);

            CDEBUG_LOG("adv_top1 [%llu], "
                    "ad_cpm_ratio[%0.2f] price[%u] ctrq[%llu] adcpm[%llu]",
                    adv_top1->idea_id, 
                    adv_top1->ad_cpm_ratio(), adv_top1->price(), adv_top1->ctrq, adv_top1->ad_cpm);

            // calc cpm loss
            if(g_switches_on(bes_boost_explore_switch_2)) {
                adv_top1_target->bes_support_cpm_decay += 
                    adv_top1_target->ad_cpm < adv_top1_target->coldboot_ori_ad_cpm ? 
                    0 : (uint64_t)(adv_top1_target->ad_cpm - adv_top1_target->coldboot_ori_ad_cpm);
            } else {
                adv_top1_target->bes_support_cpm_decay = 
                    adv_top1_target->ad_cpm < adv_top1_target->coldboot_ori_ad_cpm ? 
                    0 : (uint64_t)(adv_top1_target->ad_cpm - adv_top1_target->coldboot_ori_ad_cpm);
            }
            CDEBUG_LOG("adv_top1_target[%lu] loss bes_support_cpm_decay[%lu]",
                    adv_top1_target->idea_id, adv_top1_target->bes_support_cpm_decay);
            
            if (adv_top1_target->bes_support_cpm_decay == 0){
                adv_top1_target->bes_boost_info.is_bes_boost_adv = false;
                CDEBUG_LOG("adv[%llu] support cpm decay is zero, is_bes_boost_adv[%d]", 
                        adv_top1_target->idea_id, adv_top1_target->bes_boost_info.is_bes_boost_adv);
            }
	        // 冷却广告则将值赋值到-> bes_cold_boot_cpm_decay
            if (adv_top1_target->is_bes_cold_boot) {
                adv_top1_target->bes_cold_boot_cpm_decay = adv_top1_target->bes_support_cpm_decay;
                CDEBUG_LOG("set adv_top1_target[%lu] is_bes_cold_boot[%u] "
                        "bes_support_cpm_decay[%lu] bes_cold_boot_cpm_decay[%lu]",
                        adv_top1_target->idea_id, adv_top1_target->is_bes_cold_boot,
                        adv_top1_target->bes_support_cpm_decay, adv_top1_target->bes_cold_boot_cpm_decay);
            }
            // boost广告将损失同步赋值到-> bes_boost_info.bes_boost_cpm_spend
            if (adv_top1_target->bes_boost_info.is_bes_boost_adv) {
                adv_top1_target->bes_boost_info.bes_boost_cpm_spend = 
                    (int) (adv_top1_target->bes_support_cpm_decay > INT_MAX ? 
                            INT_MAX : adv_top1_target->bes_support_cpm_decay);
                CDEBUG_LOG("set adv_top1_target[%lu] is_bes_boost_adv[%u] "
                        "bes_support_cpm_decay[%lu] bes_boost_cpm_spend[%d]", 
                        adv_top1_target->idea_id, adv_top1_target->bes_boost_info.is_bes_boost_adv, 
                        adv_top1_target->bes_support_cpm_decay, adv_top1_target->bes_boost_info.bes_boost_cpm_spend);
            }
            // 针对mvp广告，将扶持损失计入tu_bank内
            if (g_switches_on(bes_mvp_update_v7) && (
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT) & 
                          adv_top1_target->bes_boost_info.bes_boost_type) > 0) || 
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_FILLED_BIT) & 
                          adv_top1_target->bes_boost_info.bes_boost_type) > 0)
                        )) {
                adv_top1_target->tu_bank -= (adv_top1_target->bes_support_cpm_decay > LLONG_MAX ? 
                        LLONG_MAX : static_cast<int64_t>(adv_top1_target->bes_support_cpm_decay));
                CDEBUG_LOG("adv_top1_target[%llu] is_bes_mvp[%d] tu_bank[%lld]",
                        adv_top1_target->idea_id, adv_top1_target->is_bes_mvp, adv_top1_target->tu_bank);
            }
        } else {
            CDEBUG_LOG("adv_top1_target is NULL!!!");
            return 0;
        }

        // resort_cpm advlist
        advlist->sort(multarget_cpm_compare);

        return 0;
    }
    
    return 0;
}

// 花钱逻辑相关, 判断是否补余流量
const int get_src_id_req_index(QueryContext* q_ctx, const int& src_id) {

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int index = 0; index < aspreq_data.src_num && index < MAX_SRC_NUM; ++index) {
        CDEBUG_LOG("get_src_id_req_index src_id[%u] index[%u] aspreq_data.src_id[%u]",src_id, index, aspreq_data.src_id[index]);
        if (src_id == aspreq_data.src_id[index]) {
            CDEBUG_LOG("src_id[%d] req_index[%d]", src_id, index);
            return index;
        }
    }
    return -1;
}

char BES_JINRONG_BOOST_DICT[] = "bes_jinrong_boost_dict";
int bes_jinrong_boost_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    // 1. 按照sort_cpm排序,选择top1 adv
    advt_data_t* adv_top1 = NULL;
    advlist->sort(multarget_cpm_compare);        
    adv_top1 = *(advlist->begin());
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return 0;
    }
    if (!calc_bes_adcpm(adv_top1))  return 0;

    // 2. 记录top1 ad_cpm和multarget_pricesort_score
    double top1_sort_cpm = adv_top1->multarget_pricesort_score;
    uint64_t top1_ad_cpm = adv_top1->ad_cpm;

    // 3. 遍历advlist,查新行业扶持词表,和目标扶持广告adv_top1_target
    advt_data_t* adv_top1_target = NULL;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT(adv != NULL, -1, "adv is null");
        if (g_switches_on(skip_trade_adcpm_support) && 
            ((adv->retreat_trade_adcpm_support & NEW_TRADE_SUPPORT_STRA) > 0)) {
            CDEBUG_LOG("adv[%llu] jinrong_boost stra retreat_trade_adcpm_support[%d], "
                "skip adcpm support", adv->user_id, adv->retreat_trade_adcpm_support);
            continue;
        }
        uint64_t user_id = (uint64_t)adv->user_id;
        std::tuple<uint32_t, uint32_t, const char*, const char*, uint64_t> keys[] =
        {
            {1, cmatch, app_sid, tu, user_id}, 
            {1, cmatch, app_sid, "*", user_id},
            {1, cmatch, "*", "*", user_id},
        };
        uint64_t target_cpm = 0;
        uint64_t max_cpm_delta = 0;
        float max_cpm_ratio_limit = 1.0;
        if (BesJinrongBoostDict::seek_any(keys, [&](const auto* item){
            target_cpm = item->target_cpm();
            max_cpm_delta = item->max_cpm_delta();
            max_cpm_ratio_limit = item->max_cpm_ratio_limit();
            adv_top1_target = adv;
            return true;
        })) {
            // 命中dict,判断扶持条件
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] user_id[%u] find dict" \
                " target_cpm[%u] max_cpm_delta[%lu], max_cpm_ratio_limit[%.2f]",
                cmatch, app_sid, tu, user_id, target_cpm, max_cpm_delta, max_cpm_ratio_limit);
            //扶持target_cpm小于top1_ad_cpm,扶持也没用
            if (target_cpm<=top1_ad_cpm) {
                continue;
            }
            if (adv_top1_target == NULL || adv_top1==adv_top1_target) {
                return 0;
            }
            if (!calc_bes_adcpm(adv_top1_target))  return 0;      
            double ori_target_top1_sort_cpm = adv_top1_target->multarget_pricesort_score;
            uint64_t ori_target_top1_ad_cpm = adv_top1_target->ad_cpm;
            if (ori_target_top1_ad_cpm <= 0) {
                return 0;
            }
            CDEBUG_LOG("cpm_diff cmatch[%u] appsid[%s] tu[%s] user_id[%u] find dict" \
                " target_cpm[%u] max_cpm_delta[%lu], max_cpm_ratio_limit[%.2f], ori_target_top1_ad_cpm[%lu], multarget_pricesort_score[%0.2f]",
                cmatch, app_sid, tu, user_id, target_cpm, max_cpm_delta, max_cpm_ratio_limit, ori_target_top1_ad_cpm, ori_target_top1_sort_cpm);
            // 扶持target_cpm小于target_top1_ad_cpm,不扶持
            if (target_cpm<=ori_target_top1_ad_cpm) {
                continue;
            } else {
                CDEBUG_LOG("adv_target_top1[%lu] ori: multarget_pricesort_score[%0.2f], ad_cpm[%lu], " 
                    "ad_cpm_ratio[%0.2f]",
                    adv_top1_target->user_id, adv_top1_target->multarget_pricesort_score, 
                    adv_top1_target->ad_cpm, adv_top1_target->ad_cpm_ratio());
                uint64_t target_delta_cpm_support = target_cpm - ori_target_top1_ad_cpm;
                float target_cpm_ratio = static_cast<float>(target_cpm) / static_cast<float>(ori_target_top1_ad_cpm);
                // 扶持ratio限制,超过不扶持
                if (target_cpm_ratio > max_cpm_ratio_limit) {
                    continue;
                }
                if ((target_delta_cpm_support <= max_cpm_delta)) {
                    adv_top1_target->ad_cpm_ratio *= target_cpm_ratio;
                    adv_top1_target->multarget_pricesort_score = static_cast<double>(target_cpm);
                    if (!calc_bes_adcpm(adv_top1_target))  return 0;
                    adv_top1_target->bes_cpm_delta = target_cpm - top1_ad_cpm;
                    adv_top1_target->bes_boost_info.bes_boost_type =
                        adv_top1_target->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_JINRONG_BIT);
                    adv_top1_target->bes_boost_info.is_bes_boost_adv = true;
                    adv_top1_target->bes_support_type_new = 
                        adv_top1_target->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_JINRONG_BIT);
                    adv_top1_target->bes_support_cpm_decay += 
                        adv_top1_target->ad_cpm < ori_target_top1_ad_cpm ? 
                        0 : (uint64_t)(adv_top1_target->ad_cpm - ori_target_top1_ad_cpm);
                    adv_top1_target->bes_boost_info.bes_boost_cpm_spend = 
                        (int) (adv_top1_target->bes_support_cpm_decay > INT_MAX ? 
                                INT_MAX : adv_top1_target->bes_support_cpm_decay);
                    
                    CDEBUG_LOG("set adv_target_top1[%lu]: is_bes_boost_adv[%u], bes_support_cpm_decay[%lu] bes_boost_cpm_spend[%d], "
                        "ori_multarget_pricesort_score[%0.2f], ori_ad_cpm[%lu], "
                        "new_multarget_pricesort_score[%0.2f], new_ad_cpm[%lu], new_ad_cpm_ratio[%0.2f]" ,
                        adv_top1_target->user_id, adv_top1_target->bes_boost_info.is_bes_boost_adv, 
                        adv_top1_target->bes_support_cpm_decay, adv_top1_target->bes_boost_info.bes_boost_cpm_spend,
                        ori_target_top1_sort_cpm, ori_target_top1_ad_cpm, adv_top1_target->multarget_pricesort_score, 
                        adv_top1_target->ad_cpm, adv_top1_target->ad_cpm_ratio());
                    break;
                }
            }
        }
    }
    // 4. sort_cpm重排序
    advlist->sort(multarget_cpm_compare);
    return 0;
}

// 花钱逻辑相关, 判断是否补余流量
char BES_MVP_TU_ADCPM_THR_DICT[] = "bes_mvp_tu_adcpm_thr_dict";
bool bes_boost_check_under_cpm_filter(
        QueryContext* q_ctx,
        const int& src_id,
        adv_list_t* advlist,
        const std::vector<double>& cpm_thr_list) {

    CHECK_STAT((q_ctx != NULL), false, "q_ctx is null");
    CHECK_STAT((advlist != NULL), false, "advlist is null");
    
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;

    // advlist cpm_sort
    if (advlist->size() <= 0) {
        CDEBUG_LOG("advlist->size() = 0 !!!");
        return false;
    }
    advlist->sort(multarget_cpm_compare);
    advt_data_t* adv_top1 = *(advlist->begin()); 
    if (adv_top1 == NULL) {
        CDEBUG_LOG("adv_top1 is null!");
        return false;
    }

    // truncate_num
    int place_index = get_src_id_req_index(q_ctx, src_id);
    if (place_index < 0 || place_index >= aspreq_data.src_num) {
        return false;
    }
    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
       td._bes_pv_backfill_truncate_num = std::min(show_src_exp_conf->truncate_num(), aspreq_data.req_num[place_index]);
       CDEBUG_LOG("src_id[%u] truncate_num[%d] = min(conf[%d], req[%d])",
               src_id, td._bes_pv_backfill_truncate_num,
               show_src_exp_conf->truncate_num(), aspreq_data.req_num[place_index]);
    } else {
       td._bes_pv_backfill_truncate_num = aspreq_data.req_num[place_index];
       CDEBUG_LOG("src_id[%u] truncate_num[%d] = req[%d]",
               src_id, td._bes_pv_backfill_truncate_num, aspreq_data.req_num[place_index]);
    }

    if (g_switches_on(enable_mvp_adcpm_strategy)) {
        // 统一修改ad_cpm计算逻辑
        if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
            // 如果广告为空，直接return, 否则会计算ad_cpm
            if (!calc_bes_adcpm(adv_top1))  return 0;
        } else {
            if (adv_top1->bid_type != CPM_BID_TYPE) {
                adv_top1->ad_cpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * adv_top1->ctrq);
            } else {
                adv_top1->ad_cpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * (Q_FACTOR / 1000));
            }
            CDEBUG_LOG("no need calc adcpm_sum");
        }
    } else {
        // 累加ad_cpm_sum
        td._bes_pv_backfill_adcpm_sum = 0;
        uint32_t idx = 0;
        for (iterator iter = advlist->begin(); 
                (iter != advlist->end()) && (idx < td._bes_pv_backfill_truncate_num); ++iter) {

            advt_data_t* adv = *iter;

            if (adv->bid_type != CPM_BID_TYPE) {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
            } else {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
            }
            adv->bes_support_fillback_rank = (++idx);
            td._bes_pv_backfill_adcpm_sum += adv->ad_cpm;

            CDEBUG_LOG("adv[%llu] ad_cpm[%llu] bes_support_fillback_rank[%u] bes_pv_backfill_adcpm_sum[%llu]",
                    adv->idea_id, adv->ad_cpm, adv->bes_support_fillback_rank, td._bes_pv_backfill_adcpm_sum);
        }
    }


    bool bes_pv_need_backfill_support = false;
    uint64_t under_cpm = 0;
    if (g_switches_on(enable_mvp_adcpm_strategy)) {
        const feed::feedas::new_dict::z::BesMvpTuAdcpmThrDict::V* dict_ptr = NULL;
        std::string tu_userid_str;
        base::string_printf(&tu_userid_str, "%s_%u", tu, adv_top1->user_id);
        bool hit_dict_flag = false;

        if ((dict_ptr = BesMvpTuAdcpmThrDict::seek(tu_userid_str.c_str())) != NULL) {
            hit_dict_flag = true;
        } else if ((dict_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
            hit_dict_flag = true;
        }

        if (hit_dict_flag) {
            under_cpm = dict_ptr->low_ad_cpm_thr();
            td._bes_flow_adcpm_type = BES_FLOW_MINCPM_DICT;
        } else if (!cpm_thr_list.empty()) {
            under_cpm = static_cast<uint64_t>(cpm_thr_list[0] * 10);
        } else {
            CDEBUG_LOG("cannot find tu corresponding under_cpm!!!");
        }    
        
        if (adv_top1->ad_cpm < under_cpm) {
            bes_pv_need_backfill_support = true;
            CDEBUG_LOG("sigle: find tu[%s], seek under_cpm[%llu] top1_adv ad_cpm[%llu] "
                    "bes_pv_need_backfill_support[%d]", tu, under_cpm, adv_top1->ad_cpm,
                    bes_pv_need_backfill_support);
        }
        return bes_pv_need_backfill_support;
    } else {

        /***** 无底价的流量, 通过词表获取底价(虚拟底价)，判断是否需要补余 ******/
        if (g_switches_on(bes_mvp_update_v8)) {
            const feed::feedas::new_dict::z::BesMvpTuAdcpmThrDict::V* dict_tu_ptr = NULL;

            if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
                under_cpm = dict_tu_ptr->low_ad_cpm_thr();
                td._bes_flow_adcpm_type = BES_FLOW_MINCPM_DICT;
                // 虚拟底价就是扶持上界，如果top1 cpm小于扶持上界, 则可以虚拟补余扶持
                if (td._bes_pv_backfill_adcpm_sum < under_cpm) {
                    bes_pv_need_backfill_support = true;
                }
                CDEBUG_LOG("tu[%s], seek under_cpm[%llu], "
                        "bes_flow_adcpm_type[%d], bes_pv_need_backfill_support[%d]", 
                        tu, under_cpm, td._bes_flow_adcpm_type, bes_pv_need_backfill_support);
                return bes_pv_need_backfill_support;
            }
        }

        /***** 有底价的流量，通过门槛列表cpm_thr_list, 判断是否需要补余 ******/
        // 底价判断后移
        if (g_switches_on(bes_mvp_update_v6)) {
            if (cpm_thr_list.empty()) {
                CDEBUG_LOG("cpm thr list is empty");
                return false;
            }
        }
    
        under_cpm = static_cast<uint64_t>(cpm_thr_list[0] * 10);
        // 如果是流量分层流量, 需要满足top1大于底价最小值
        if (cpm_thr_list.size() > 1) {
            if (adv_top1->ad_cpm < under_cpm) {
                bes_pv_need_backfill_support = true;
            }
            CDEBUG_LOG("cpm_thr_list>1, adv_top1[%llu]->ad_cpm[%llu] < under_cpm[%llu], bes_pv_need_backfill_support[%d]",
                    adv_top1->idea_id, adv_top1->ad_cpm, under_cpm, bes_pv_need_backfill_support);
        // 如果是单底价流量, 需要满足可填充广告的ad_cpm小于底价 
        } else {
            if (td._bes_pv_backfill_adcpm_sum < under_cpm) {
                bes_pv_need_backfill_support = true;
            }
            CDEBUG_LOG("cpm_thr_list=1, adcpm_sum[%llu] < under_cpm[%llu], bes_pv_need_backfill_support[%d]",
                    td._bes_pv_backfill_adcpm_sum, under_cpm, bes_pv_need_backfill_support);
        }
        return bes_pv_need_backfill_support;
    }
}

/*** mvp扶持/下压的说明 ***/
// 针对有底价的流量(bid_layer和pd流量):
//// 1.报价扶持上界: 当top1/topn广告未达到最低门槛时，根据当前广告修正后的adcpm，从低到高向上寻找最接近的的底价门槛；
//// 2.报价下压下界: 当top1/topn广告可填充当前流量时，根据top1/topn的adcpm/adcpm_sum, 从低到高向上寻找最接近的的底价门槛；
// 针对无底价的流量(bidding和adx的流量):
//// 1.报价扶持上界：通过词表查询得到，一般是在不损伤整体转化效果的前提下，被扶持广告可替换top1/topn；
//// 2.报价下压下界：通过词表查询得到，一般是在不损伤吐出广告曝光率的前提下，top1/topn可打压到下界位置;
/*** mvp扶持/下压的说明 ***/

// mvp扶持时, 寻找扶持上界函数(新函数)
bool get_bes_near_under_cpm_new(
        advt_data_t* adv_data, 
        ThreadData& td) {

    const char* tu = td.aspreq_data.chargelog[0].tu;
    const std::vector<double>& cpm_thr_list = td.bes_cpm_thr_list;

    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }

    // 统一修改ad_cpm计算逻辑
    if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
        // 如果广告为空，直接return, 否则会计算ad_cpm
        if (!calc_bes_adcpm(adv_data))  return false;
    } else {
        // calc ad_cpm
        if (adv_data->bid_type != CPM_BID_TYPE) {
            adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * adv_data->ctrq);
        } else {
            adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * (Q_FACTOR / 1000));
        }
    }
    
    // 找最接近的底价
    bool find_under_cpm = false;
    uint64_t under_cpm = 0;

     /*** 无底价流量，词表查询流量(bidding或adx), 通过词表获取报价扶持上界 ***/
    if (g_switches_on(bes_mvp_update_v8)) {
        const feed::feedas::new_dict::z::BesMvpTuAdcpmThrDict::V* dict_tu_ptr = NULL;

        if (g_switches_on(enable_mvp_adcpm_strategy)) {
            std::string tu_userid_str;
            base::string_printf(&tu_userid_str, "%s_%u", tu, adv_data->user_id);
            bool hit_dict_flag = false;

            if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu_userid_str.c_str())) != NULL) {
                hit_dict_flag = true;
            } else if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
                hit_dict_flag = true;
            }

            if (hit_dict_flag) {
                under_cpm = dict_tu_ptr->low_ad_cpm_thr();
                
                if (adv_data->ad_cpm > under_cpm) {
                    find_under_cpm = true;
                    adv_data->bes_near_under_cpm = under_cpm;
                    CDEBUG_LOG("single: adv[%llu], tu[%s] seek under_cpm[%llu], "
                            "ad_cpm[%llu] > under_cpm[%llu], find_under_cpm[%d] bes_near_under_cpm[%llu]",
                            adv_data->idea_id, tu, under_cpm, 
                            adv_data->ad_cpm, under_cpm, find_under_cpm, adv_data->bes_near_under_cpm);
                }
                return find_under_cpm;
            }
        } else {
        
            if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
                under_cpm = dict_tu_ptr->low_ad_cpm_thr();
                // 虚拟底价就是扶持上界，如果top1 cpm小于扶持上界, 则可以补余扶持
                if (adv_data->ad_cpm > under_cpm) {
                    find_under_cpm = true;
                    adv_data->bes_near_under_cpm = under_cpm;
                }
                CDEBUG_LOG("adv[%llu], tu[%s] seek under_cpm[%llu], "
                        "ad_cpm[%llu] > under_cpm[%llu], find_under_cpm[%d] bes_near_under_cpm[%llu]",
                        adv_data->idea_id, tu, under_cpm, 
                        adv_data->ad_cpm, under_cpm, find_under_cpm, adv_data->bes_near_under_cpm);
                return find_under_cpm;
            }
        }
    }

    /*** 有底价的流量，通过门槛列表cpm_thr_list, 获取扶持的上界 ***/
    if (cpm_thr_list.empty()) {
        CDEBUG_LOG("cpm thr list is empty");
        return false;
    }

    for (int i = 0; i < cpm_thr_list.size(); ++i) {
        under_cpm = static_cast<uint64_t>(cpm_thr_list[i] * 10);
        if (adv_data->ad_cpm >= under_cpm) {
            adv_data->bes_near_under_cpm = under_cpm;
            find_under_cpm = true;
            CDEBUG_LOG("adv[%lu] ad_cpm[%llu] >= under_cpm[%llu]", adv_data->idea_id, adv_data->ad_cpm, under_cpm);
        } else {
            break;
        }
    }

    CDEBUG_LOG("adv[%lu] ad_cpm[%llu] find_under_cpm[%u] bes_near_under_cpm[%llu]", 
            adv_data->idea_id, adv_data->ad_cpm, find_under_cpm, adv_data->bes_near_under_cpm);
    return find_under_cpm;
}

// BES MVP 花钱逻辑(计费侧), 由于需要确定补余流量，插件放置到存钱逻辑前
// BES MVP 媒体侧花钱还是统一在bes_all_support
int bes_mvp_cost_money(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);

    /*** 1.寻找top1 adv***/
    advt_data_t* adv_top1 = NULL;
    adv_top1 = find_top_adv(advlist);
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return 0;
    }

    /*** 2.判断是否为补余流量 ***/
    double under_cpm = 0.0;
    const std::vector<double>& bes_cpm_thr_list = td.bes_cpm_thr_list;
    const uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    if (bes_cpm_thr_list.size() > 0) {
        under_cpm = bes_cpm_thr_list[0] * 10;
    }
    td._bes_pv_need_backfill_support = 
        bes_boost_check_under_cpm_filter(q_ctx, src_id, advlist, bes_cpm_thr_list);

    /*** 3.遍历广告-针对补余广告做修正 ***/
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // 补余广告
        if ((BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {

            // 退场标记-补余退场, 唯一在非prepare确定的退场状态
            if (!td._bes_pv_need_backfill_support) {
                
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_FILLED;
                const uint32_t boost_type_bit = BES_BOOST_BACKFILL_BIT;
                bes_boost_data_init(*adv, boost_type_bit, boost_exit_status);
            }

            // 针对OCPM广告不作用补余扶持, 后续mvp插件重构后会考量(废弃)
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) &&
                    g_switches_on(bes_ocpc_to_ocpm_v1) && 
                    adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    adv->charge_mode == 4) {

                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_FILLED;
                const uint32_t boost_type_bit = BES_BOOST_BACKFILL_BIT;
                bes_boost_data_init(*adv, boost_type_bit, boost_exit_status);

                CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], ocpm adv pass bes_mvp_cost_money ...",
                        adv->idea_id, adv->ocpm_level, adv->charge_mode);
            }
        }

        // 最终的广告退场标记
        if (adv->bes_boost_info.bes_boost_type == BES_BOOST_NO && 
                adv->bes_boost_info.bes_boost_exit_status > 0) {

            adv->bes_boost_info.is_bes_boost_adv = false;
            adv->is_need_strong_support = false;
            adv->is_need_cpm_support = false;

            CDEBUG_LOG("adv idea_id[%llu] final exit: "
                    "is_bes_boost_adv[%u] bes_support_type[%u] bes_boost_type[%u] bes_boost_exit_status[%u]",
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv, 
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                    adv->bes_boost_info.bes_boost_exit_status);
        }

        // 补余广告的修正bid和cpm
        if ((BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {

            // 1.mvp标记
            adv->is_bes_mvp = true;
            adv->bes_mvp_cost_flag = true;
            CDEBUG_LOG("adv idea_id[%llu], is_bes_boost_adv[%u] "
                    "bes_support_type[%u] bes_boost_type[%u] is_bes_mvp[%u] bes_mvp_cost_flag[%u]",
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv,
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type, adv->is_bes_mvp, adv->bes_mvp_cost_flag);

            // 2.修正cpm(cpm扶持和其他通道不叠加，相应系数归于初始值)
            adv->bes_support_cpm_a = 1.0;
            adv->bes_support_price_ratio = 1.0;
            adv->bes_support_adcpm_ratio = 1.0;
            adv->bes_support_cpm_b = adv->bes_boost_info.bes_boost_fillback_cpm_delta;
            CDEBUG_LOG("adv idea_id[%llu] adjust cpm, is_bes_boost_adv[%u] "
                    "bes_support_type[%u] bes_boost_type[%u] bes_boost_fillback_cpm_delta[%llu] bes_support_cpm_b[%llu]",
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv,
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                    adv->bes_boost_info.bes_boost_fillback_cpm_delta, adv->bes_support_cpm_b);
            
            // 3.修正bid
            if (adv->bes_boost_info.bes_boost_before_bid == 0) {
                adv->bes_boost_info.bes_boost_before_bid = adv->bid;
            }

            //// cpc广告不做bid溢价，不能超过广告主业务端出价(后续有插件bes_price_limit限制，这块废弃)
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) && 
                    adv->bid_type != CPC_BID_TYPE) {
                adv->bid += adv->bes_boost_info.bes_boost_fillback_bid_delta;
                adv->bes_boost_info.bes_boost_after_bid = adv->bid;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                CDEBUG_LOG("adv idea_id[%llu] bid_type[%u] adjust bid, is_bes_boost_adv[%u] "
                        "bes_support_type[%u] bes_boost_type[%u] before_bid[%u]->bid[%u] sort_cpm[%.1f]",
                        adv->idea_id, adv->bid_type, adv->bes_boost_info.is_bes_boost_adv,
                        adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                        adv->bes_boost_info.bes_boost_before_bid, adv->bes_boost_info.bes_boost_after_bid,
                        adv->multarget_pricesort_score);
            }

            // 4.修正price
            adv->bes_boost_info.bes_boost_before_price = adv->price;
            //// 需要区分ocpm和ocpc/cpc, ocpm广告需要根据bid_delta, 转化成ocpm_bid_delta(cpc和cpm计费单位不一致)
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                //// ocpm
                if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4) {
                    adv->bes_boost_info.bes_boost_fillback_bid_delta_ocpm = 
                        (adv->bes_boost_info.bes_boost_fillback_bid_delta * adv->ctrq) / (Q_FACTOR / 1000);
                    adv->price = adv->price + adv->bes_boost_info.bes_boost_fillback_bid_delta_ocpm;

                    CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], "
                            "bes_boost_fillback_bid_delta[%u] ctrq[%u] bes_boost_fillback_bid_delta_ocpm[%u]",
                            adv->idea_id, adv->ocpm_level, adv->charge_mode,
                            adv->bes_boost_info.bes_boost_fillback_bid_delta, 
                            adv->ctrq,
                            adv->bes_boost_info.bes_boost_fillback_bid_delta_ocpm);
                //// cpc 或 ocpc
                } else if ((adv->bid_type == CPC_BID_TYPE) ||
                        (adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL)) {
                    adv->price = adv->price + adv->bes_boost_info.bes_boost_fillback_bid_delta;
                }
            } else {
                adv->price = adv->price + adv->bes_boost_info.bes_boost_fillback_bid_delta;
            }
            adv->bes_boost_info.bes_boost_after_price = adv->price;
            CDEBUG_LOG("adv idea_id[%llu] adjust price, is_bes_boost_adv[%u] "
                    "bes_support_type[%u] bes_boost_type[%u] befor_price[%u]->price[%u]",
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv,
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                    adv->bes_boost_info.bes_boost_before_price, adv->bes_boost_info.bes_boost_after_price);

            //// 对于保价流量压低price
            if(g_switches_on(bes_mvp_update_v8) && get_bes_near_under_cpm_new(adv, td)) {

                uint32_t before_price = adv->price;
                bool need_cut_price = false;

                // 分层保价流量(bid_layer), 报价需要压低到最接近的底价
                if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_LAYER) {
                   need_cut_price = true;
                }

                // 单保价流量(pd)，报价需要压低到的底价
                if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_OFFLINE) {
                    need_cut_price = true;
                }

                // 词表查询到的虚拟底价(针对adx或者bidding), 报价需要要到底价附近
                if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_DICT) {
                    need_cut_price = true;
                }

                // cut price, 小数强制进1(精度在1-e6)
                if (need_cut_price && (adv->ad_cpm_ratio > 1e-6)) {

                    if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                        // CPC/OCPC广告
                        if ((adv->bid_type == CPC_BID_TYPE) || 
                                (adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL)) {
                            adv->price = adv->ctrq > 0 ? static_cast<uint64_t>
                                (std::ceil(static_cast<double>(adv->bes_near_under_cpm + 1000) 
                                    / adv->ad_cpm_ratio / adv->ctrq)) : adv->price;
                    
                        // OCPM广告
                        } else if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4) {
                            adv->price = static_cast<uint64_t>
                                (std::ceil(static_cast<double>(adv->bes_near_under_cpm + 1000) 
                                        / adv->ad_cpm_ratio / (Q_FACTOR / 1000)));
                        }
                    } else {
                        if (adv->bid_type != CPM_BID_TYPE) {
                            adv->price = adv->ctrq > 0 ?
                                static_cast<uint64_t>(std::ceil(static_cast<double>(adv->bes_near_under_cpm + 1000)
                                        / adv->ad_cpm_ratio / adv->ctrq)) : adv->price;
                        } else {
                            adv->price = static_cast<uint64_t>
                                (std::ceil(static_cast<double>(adv->bes_near_under_cpm + 1000)
                                / adv->ad_cpm_ratio / (Q_FACTOR / 1000)));
                        }
                    }
                }

                adv->bes_boost_info.bes_boost_after_price = adv->price;

                CDEBUG_LOG("adv idea_id[%llu] cut price, "
                        "bes_flow_adcpm_type[%u] bes_near_under_cpm[%llu] "
                        "need_cut_price[%u] befor_price[%u]->price[%u]",
                        adv->idea_id, td._bes_flow_adcpm_type, adv->bes_near_under_cpm,
                        need_cut_price, before_price, adv->price());
            }

            //// cpc广告计费不超过ori_bid(后续有插件bes_price_limit限制，这块废弃)
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) &&
                    adv->bid_type == CPC_BID_TYPE && 
                    adv->price > adv->ori_bid) {
                uint32_t before_price = adv->price;
                adv->price = adv->ori_bid;
                adv->bes_boost_info.bes_boost_after_price = adv->price;
                CDEBUG_LOG("adv idea_id[%llu] cpc[%u] adv cut price, "
                        "before_price[%u] ori_bid[%u] price[%u]", 
                        adv->idea_id, adv->bid_type, before_price, adv->ori_bid, adv->price());
            }

            //// 记录user_bank的花费
            if ((adv->bes_boost_info.bes_boost_before_price < INT_MAX) &&
                (adv->bes_boost_info.bes_boost_after_price < INT_MAX) &&
                    (adv->bes_boost_info.bes_boost_after_price > adv->bes_boost_info.bes_boost_before_price)) {

                //// 需要区分ocpm和ocpc/cpc, ocpm广告需要将loss对齐到bid的单位, 后续离线策略统计user_bank统一是CPC的量纲
                if (g_switches_on(bes_ocpc_to_ocpm_v5)) {

                    // CPC/OCPC广告
                    if ((adv->bid_type == CPC_BID_TYPE) || 
                            (adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL)) {
                        adv->user_bank -= (static_cast<int32_t>(adv->bes_boost_info.bes_boost_after_price) - 
                                static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price));
                    // OCPM广告
                    } else if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4) {
                        int32_t ocpm_bid_loss = (static_cast<int32_t>(adv->bes_boost_info.bes_boost_after_price) - 
                                static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price));
                        int32_t bid_loss = (adv->ctrq > 0 && adv->ad_cpm_ratio > 0) ? static_cast<int32_t>
                            (std::ceil(static_cast<double>(ocpm_bid_loss * (Q_FACTOR / 1000)) 
                                       / adv->ad_cpm_ratio / adv->ctrq)) : 0;

                        adv->user_bank -= bid_loss;

                        CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], "
                                "after_price[%u] before_price[%u] ocpm_bid_loss[%d] bid_loss[%d]",
                                adv->idea_id, adv->ocpm_level, adv->charge_mode,
                                adv->bes_boost_info.bes_boost_after_price,
                                adv->bes_boost_info.bes_boost_before_price, ocpm_bid_loss, bid_loss);
                    }
                } else {
                    adv->user_bank -= (static_cast<int32_t>(adv->bes_boost_info.bes_boost_after_price) - 
                            static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price));
                }
                CDEBUG_LOG("adv idea_id[%llu] user_bank[%d]", adv->idea_id, adv->user_bank);
            }
        }
    }

    return 0;
}


/*** mvp扶持/下压的说明 ***/
// 针对有底价的流量(bid_layer和pd流量): 
//// 1.报价扶持上界: 当top1/topn广告未达到最低门槛时，根据当前广告修正后的adcpm，从低到高向上寻找最接近的的底价门槛；
//// 2.报价下压下界: 当top1/topn广告可填充当前流量时，根据top1/topn的adcpm/adcpm_sum, 从低到高向上寻找最接近的的底价门槛；
// 针对无底价的流量(bidding和adx的流量):
//// 1.报价扶持上界：通过词表查询得到，一般是在不损伤整体转化效果的前提下，被扶持广告可替换top1/topn；
//// 2.报价下压下界：通过词表查询得到，一般是在不损伤吐出广告曝光率的前提下，top1/topn可打压到下界位置;
/*** mvp扶持/下压的说明 ***/

// mvp下压时, 寻找下压下界函数
bool get_bes_near_push_cpm(
        advt_data_t* adv_data,
        ThreadData& td) {

    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }

    const char* tu = td.aspreq_data.chargelog[0].tu;
    const std::vector<double>& cpm_thr_list = td.bes_cpm_thr_list;
   
    // 统一修改ad_cpm计算逻辑
    if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
        // 如果广告为空，直接return, 否则会计算ad_cpm
        if (!calc_bes_adcpm(adv_data))  return 0;
    } else {
        // calc ad_cpm
        if (adv_data->bid_type != CPM_BID_TYPE) {
            adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * adv_data->ctrq);
        } else {
            adv_data->ad_cpm = (uint64_t)(adv_data->ad_cpm_ratio * adv_data->price * (Q_FACTOR / 1000));
        }
    }
    
    // 找最接近的底价
    bool find_push_cpm = false;
    uint64_t push_cpm = 0;

    /*** 词表查询流量(bidding或adx), 通过词表获取报价打压下界 ***/
    if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_DICT && (!find_push_cpm)) {
        const feed::feedas::new_dict::z::BesMvpTuAdcpmThrDict::V* dict_tu_ptr = NULL;
        if (g_switches_on(enable_mvp_adcpm_strategy)) {
            std::string tu_userid_str;
            base::string_printf(&tu_userid_str, "%s_%u", tu, adv_data->user_id);
            bool hit_dict_flag = false;

            if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu_userid_str.c_str())) != NULL) {
                hit_dict_flag = true;
            } else if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
                hit_dict_flag = true;
            }

            if (hit_dict_flag) {
                push_cpm = dict_tu_ptr->ad_cpm_thr();
                if (adv_data->ad_cpm > push_cpm) {
                    adv_data->bes_near_push_cpm = push_cpm;
                    find_push_cpm = true;
                    CDEBUG_LOG("adv[%llu], tu[%s] seek push_cpm[%llu], "
                            "single_ad_cpm[%llu] > push_cpm[%llu], find_push_cpm[%d] bes_near_push_cpm[%llu]",
                            adv_data->idea_id, tu, push_cpm, 
                            adv_data->ad_cpm, push_cpm, find_push_cpm, adv_data->bes_near_push_cpm);
                }
                return find_push_cpm;
            }
        } else {
            if ((dict_tu_ptr = BesMvpTuAdcpmThrDict::seek(tu)) != NULL) {
                push_cpm = dict_tu_ptr->ad_cpm_thr();
                if (td._bes_pv_backfill_adcpm_sum > push_cpm) {
                    adv_data->bes_near_push_cpm = push_cpm;
                    find_push_cpm = true;
                }
                CDEBUG_LOG("adv[%llu], tu[%s] seek push_cpm[%llu], "
                        "bes_pv_backfill_adcpm_sum[%llu] > push_cpm[%llu], find_push_cpm[%d] bes_near_push_cpm[%llu]",
                        adv_data->idea_id, tu, push_cpm, 
                        td._bes_pv_backfill_adcpm_sum, push_cpm, find_push_cpm, adv_data->bes_near_push_cpm);
                return find_push_cpm;
            }
        }
    }

    if (cpm_thr_list.empty()) {
        CDEBUG_LOG("cpm thr list is empty");
        return false;
    }
    /*** 分层报价流量(bid_layer), 通过门槛列表cpm_thr_list, 获取报价打压下界 ***/
    if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_LAYER && (!find_push_cpm)) {
        for (int i = 0; i < cpm_thr_list.size(); ++i) {
           push_cpm = static_cast<uint64_t>(cpm_thr_list[i] * 10);
           if (adv_data->ad_cpm > push_cpm) {
               adv_data->bes_near_push_cpm = push_cpm;
               find_push_cpm = true;
               CDEBUG_LOG("adv[%lu] ad_cpm[%llu] > push_cpm[%llu]", adv_data->idea_id, adv_data->ad_cpm, push_cpm);
           } else {
               break;
           }
        }
    }

    /*** 单报价流量(pd), 通过门槛列表cpm_thr_list, 获取报价打压下界 ***/
    if (td._bes_flow_adcpm_type == BES_FLOW_MINCPM_OFFLINE && (!find_push_cpm)) {
        push_cpm = static_cast<uint64_t>(cpm_thr_list[0] * 10);
        if (g_switches_on(enable_mvp_adcpm_strategy)) {
            if (adv_data->ad_cpm > push_cpm) {
                adv_data->bes_near_push_cpm = push_cpm;
                find_push_cpm = true;
                CDEBUG_LOG("adv[%lu] single_adcpm_sum[%llu] > push_cpm[%llu]", 
                        adv_data->idea_id, adv_data->ad_cpm, push_cpm);
            }
        } else {

            if (td._bes_pv_backfill_adcpm_sum > push_cpm) {
                adv_data->bes_near_push_cpm = push_cpm;
                find_push_cpm = true;
                CDEBUG_LOG("adv[%lu] bes_pv_backfill_adcpm_sum[%llu] > push_cpm[%llu]", 
                        adv_data->idea_id, td._bes_pv_backfill_adcpm_sum, push_cpm);
            }
        }
    }

    CDEBUG_LOG("adv[%lu] ad_cpm[%llu] bes_pv_backfill_adcpm_sum[%llu], "
            "find_push_cpm[%u] bes_near_push_cpm[%llu]", 
            adv_data->idea_id, adv_data->ad_cpm, td._bes_pv_backfill_adcpm_sum, 
            find_push_cpm, adv_data->bes_near_push_cpm);

    return find_push_cpm;
}


// bes mvp save money
char BES_MVP_BANK_DICT[] = "bes_mvp_bank_dict";
int bes_mvp_save_money(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    const char* tu = td.aspreq_data.chargelog[0].tu;

    // 如是补余流量，直接退场
    if (td._bes_pv_need_backfill_support) {
        CDEBUG_LOG("bes_pv_need_backfill_support[%u] is true", td._bes_pv_need_backfill_support);
        return 0;
    }

    // 需要先排序
    advlist->sort(multarget_cpm_compare);
    const std::vector<double>& bes_cpm_thr_list = td.bes_cpm_thr_list;

    if (g_switches_on(bes_mvp_update_v8)) {
        /****** mvp8期: 客户和媒体预算联动, 主要还是字段的迁移 ******/

        const feed::feedas::new_dict::z::BesMvpTuAdcpmThrDict::V* dict_tu_ptr = NULL;
        const feed::feedas::new_dict::z::BesMvpBankDict::V* dict_bank_ptr = NULL;

        uint32_t idx = 0;
        for (iterator iter = advlist->begin();
                (iter != advlist->end()) && (idx < td._bes_pv_backfill_truncate_num); ++iter) {
            advt_data_t* adv = *iter;
            ++idx;

            // 统一修改ad_cpm计算逻辑
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                // 如果广告为空，直接return, 否则会计算ad_cpm
                if (!calc_bes_adcpm(adv))  return 0;
            } else {
                // 计算报价
                if (adv->bid_type != CPM_BID_TYPE) {
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
                } else {
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
                }
            }

            // 针对OCPM广告不作用mvp策略, 后续mvp插件重构后会考量(废弃)
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) &&
                    g_switches_on(bes_ocpc_to_ocpm_v1) && 
                    adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    adv->charge_mode == 4) {
                CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], ocpm adv pass bes_mvp_save_money ...",
                        adv->idea_id, adv->ocpm_level, adv->charge_mode);
                continue;
            }

            // step1: 寻找报价下压的上界
            if (g_switches_on(enable_mvp_adcpm_strategy)) {
                if (get_bes_near_push_cpm(adv, td)) {
                    adv->bes_mvp_save_flag = true;
                    adv->bes_mvp_save_ratio1 = adv->ad_cpm > 0 ?
                        static_cast<double>(adv->bes_near_push_cpm) / adv->ad_cpm : 0.0;
                    CDEBUG_LOG("tu[%s] adv[%llu] ad_cpm[%llu], "
                            "bes_near_push_cpm[%llu] bes_mvp_save_ratio1[%.2f] bes_mvp_save_flag[%d]",
                            tu, adv->idea_id, adv->ad_cpm, adv->bes_near_push_cpm,
                            adv->bes_mvp_save_ratio1, adv->bes_mvp_save_flag);
                }
            } else {
                /*** 词表查询流量(bidding或adx) ***/
                if ((td._bes_flow_adcpm_type == BES_FLOW_MINCPM_DICT) && get_bes_near_push_cpm(adv, td)) {
                    adv->bes_mvp_save_flag = true;
                    adv->bes_mvp_save_ratio1 = td._bes_pv_backfill_adcpm_sum > 0 ? 
                        static_cast<double>(adv->bes_near_push_cpm) / td._bes_pv_backfill_adcpm_sum : 0.0;
                    CDEBUG_LOG("tu[%s] is dict_seek[%u], adv[%llu] ad_cpm[%llu] ad_cpm_sum[%llu], "
                            "bes_near_push_cpm[%llu] bes_mvp_save_ratio1[%.2f] bes_mvp_save_flag[%d]",
                            tu, BES_FLOW_MINCPM_DICT, adv->idea_id, adv->ad_cpm, td._bes_pv_backfill_adcpm_sum, 
                            adv->bes_near_push_cpm, adv->bes_mvp_save_ratio1, adv->bes_mvp_save_flag);
                }
                /*** 分层保价流量(bid_layer) ***/
                if ((td._bes_flow_adcpm_type == BES_FLOW_MINCPM_LAYER) && get_bes_near_push_cpm(adv, td)) {
                
                    adv->bes_mvp_save_flag = true;
                    adv->bes_mvp_save_ratio1 = adv->ad_cpm > 0 ?
                        static_cast<double>(adv->bes_near_push_cpm) / adv->ad_cpm : 0.0;
                    CDEBUG_LOG("tu[%s] is bid_layer[%u], adv[%llu] ad_cpm[%llu] ad_cpm_sum[%llu], "
                            "bes_near_push_cpm[%llu] bes_mvp_save_ratio1[%.2f] bes_mvp_save_flag[%d]",
                            tu, BES_FLOW_MINCPM_LAYER, adv->idea_id, adv->ad_cpm, td._bes_pv_backfill_adcpm_sum,
                            adv->bes_near_push_cpm, adv->bes_mvp_save_ratio1, adv->bes_mvp_save_flag);
            
                }
                /*** 单保价流量(pd) ***/
                if ((td._bes_flow_adcpm_type == BES_FLOW_MINCPM_OFFLINE) && get_bes_near_push_cpm(adv, td)) {
                    adv->bes_mvp_save_flag = true;
                    adv->bes_mvp_save_ratio1 = td._bes_pv_backfill_adcpm_sum > 0 ?
                        static_cast<double>(adv->bes_near_push_cpm) / td._bes_pv_backfill_adcpm_sum : 0.0;
                    CDEBUG_LOG("tu[%s] is cpm_thr[%u], adv[%llu] ad_cpm[%llu] ad_cpm_sum[%llu], "
                            "bes_near_push_cpm[%llu] bes_mvp_save_ratio1[%.2f] bes_mvp_save_flag[%d]",
                            tu, BES_FLOW_MINCPM_OFFLINE, adv->idea_id, adv->ad_cpm, td._bes_pv_backfill_adcpm_sum,
                            adv->bes_near_push_cpm, adv->bes_mvp_save_ratio1, adv->bes_mvp_save_flag);
                }
            }

            // step2: 存钱下压系数 和 客户&媒体分配系数
            bool seek_dict_succ = false;
            // 如果userid * tu 查询到，获取所有参数
            if (adv->bes_mvp_save_flag && ((dict_bank_ptr = BesMvpBankDict::seek(adv->user_id, tu)) != NULL)) {
                seek_dict_succ = true;
                adv->bes_mvp_save_ratio2 = dict_bank_ptr->push_ratio();
                adv->bes_mvp_price_ratio = dict_bank_ptr->user_bank_ratio();
                adv->bes_mvp_tu_ratio = dict_bank_ptr->tu_bank_ratio();
            // 如果0 * tu 查询到，客户计费打压系数=0, 只获取整体打压系数和媒体报价打压系数
            } else if (adv->bes_mvp_save_flag && ((dict_bank_ptr = BesMvpBankDict::seek(0, tu)) != NULL)) {
                seek_dict_succ = true;
                adv->bes_mvp_save_ratio2 = dict_bank_ptr->push_ratio();
                adv->bes_mvp_price_ratio = 0.0;
                adv->bes_mvp_tu_ratio = dict_bank_ptr->tu_bank_ratio();
            }

            if (adv->bes_mvp_save_flag && seek_dict_succ) {
                // 系数的有效性校验, 
                // mvp词表下压的幅度bes_mvp_save_ratio2在区间(0, 1.0)
                if ((adv->bes_mvp_save_ratio2 < 1e-6) && (adv->bes_mvp_save_ratio2 >= 1.0)) {
                    adv->bes_mvp_save_flag = false;
                }
                
                // 客户分配预算系数bes_mvp_price_ratio在区间[0, 1.0]
                if ((adv->bes_mvp_price_ratio < -(1e-6)) && (adv->bes_mvp_price_ratio > 1.0)) {
                    adv->bes_mvp_save_flag = false;
                }
                
                // 媒体分配预算系数bes_mvp_tu_ratio在区间[0, 1.0]
                if ((adv->bes_mvp_tu_ratio < -(1e-6)) && (adv->bes_mvp_tu_ratio > 1.0)) {
                    adv->bes_mvp_save_flag = false;
                }
                
                // 客户分配预算系数 + 媒体分配预算系数在区间[0, 1.0]
                if (((adv->bes_mvp_price_ratio + adv->bes_mvp_tu_ratio) < -(1e-6)) && 
                        ((adv->bes_mvp_price_ratio + adv->bes_mvp_tu_ratio) > 1.0)) {
                    adv->bes_mvp_save_flag = false;
                }
                
                CDEBUG_LOG("adv[%llu]+tu[%s], bes_mvp_save_flag[%d], "
                        "bes_mvp_save_ratio2[%.2f] bes_mvp_price_ratio[%.2f] bes_mvp_tu_ratio[%.2f]",
                        adv->idea_id, tu, adv->bes_mvp_save_flag,
                        adv->bes_mvp_save_ratio2, adv->bes_mvp_price_ratio, adv->bes_mvp_tu_ratio);
            }

            // step3: mvp计算最终的下压系数
            if (adv->bes_mvp_save_flag) {
                adv->bes_mvp_save_ratio = std::max(adv->bes_mvp_save_ratio1, adv->bes_mvp_save_ratio2);
                 CDEBUG_LOG("adv[%llu]+tu[%s], "
                         "bes_mvp_save_ratio1[%.2f] bes_mvp_save_ratio2[%.2f] bes_mvp_save_ratio[%.2f]",
                         adv->idea_id, tu, 
                         adv->bes_mvp_save_ratio1, adv->bes_mvp_save_ratio2, adv->bes_mvp_save_ratio);
            }

            // step4: 下压计费 & mvp存钱user_bank, 后续逻辑对比v7没有升级
            if (adv->bes_mvp_save_flag) {
                adv->bes_boost_info.bes_boost_before_price = adv->price;
                uint32_t adjust_price = static_cast<uint32_t>(std::ceil(static_cast<double>(adv->price) * 
                            (1.0 - adv->bes_mvp_price_ratio + adv->bes_mvp_save_ratio * adv->bes_mvp_price_ratio)));
                //// 需要区分ocpm和ocpc/cpc, cpc和cpm计费单位不一致
                if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                    // CPC/OCPC广告
                    if ((adv->bid_type == CPC_BID_TYPE) || 
                            (adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL)) {
                        adv->price = std::max(adv->minbid, adjust_price);
                    // OCPM广告
                    } else if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4) {
                        adv->price = std::max(adv->ocpm_mincpm, adjust_price);
                    }
                } else {
                    if (adv->bid_type != CPM_BID_TYPE) {
                        adv->price = std::max(adv->minbid, adjust_price);
                    } else {
                        adv->price = std::max((uint32_t)(adv->mincpm / (Q_FACTOR / 10000) + 0.5), adjust_price);
                    }
                }
                adv->bes_boost_info.bes_boost_after_price = adv->price;
                if (adv->bes_boost_info.bes_boost_before_price < INT_MAX && adv->price < INT_MAX) {
                    //// 需要区分ocpm和ocpc/cpc, ocpm广告需要将loss对齐到bid的单位, 后续离线策略统计user_bank统一是CPC的量纲
                    if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                        // CPC/OCPC广告
                        if ((adv->bid_type == CPC_BID_TYPE) || 
                                (adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL)) {
                            adv->user_bank += (static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price) 
                                    - static_cast<int32_t>(adv->price));
                        // OCPM广告
                        } else if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4) {
                            int32_t ocpm_bid_loss = (static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price) - 
                                    static_cast<int32_t>(adv->bes_boost_info.bes_boost_after_price));
                            int32_t bid_loss = (adv->ctrq > 0 && adv->ad_cpm_ratio > 0) ? static_cast<int32_t>
                                (std::ceil(static_cast<double>(ocpm_bid_loss * (Q_FACTOR / 1000)) 
                                           / adv->ad_cpm_ratio / adv->ctrq)) : 0;
                            adv->user_bank += bid_loss;
                            
                            CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], "
                                    "after_price[%u] before_price[%u] ocpm_bid_loss[%d] bid_loss[%d]",
                                    adv->idea_id, adv->ocpm_level, adv->charge_mode,
                                    adv->bes_boost_info.bes_boost_after_price,
                                    adv->bes_boost_info.bes_boost_before_price, ocpm_bid_loss, bid_loss);
                        }
                    } else {
                        adv->user_bank += (static_cast<int32_t>(adv->bes_boost_info.bes_boost_before_price) 
                                - static_cast<int32_t>(adv->price));
                    }
                }
                CDEBUG_LOG("adv idea_id[%llu] cut price, before_price[%u]->price[%u] user_bank[%d]",
                        adv->idea_id, adv->bes_boost_info.bes_boost_before_price, 
                        adv->bes_boost_info.bes_boost_after_price, adv->user_bank);
            }

            // step5: 下压报价 & mvp存钱tu_bank
            if (adv->bes_mvp_save_flag) {
                
                uint64_t before_adcpm = adv->ad_cpm;
                adv->ad_cpm = (uint64_t)(
                        (1.0 - adv->bes_mvp_tu_ratio + adv->bes_mvp_save_ratio * adv->bes_mvp_tu_ratio) * adv->ad_cpm);
                adv->ad_cpm_ratio *= (float)(1.0 - adv->bes_mvp_tu_ratio + adv->bes_mvp_save_ratio * adv->bes_mvp_tu_ratio);
                
                if (adv->ad_cpm < LLONG_MAX && before_adcpm < LLONG_MAX) {
                    adv->tu_bank += (static_cast<int64_t>(before_adcpm) - static_cast<int64_t>(adv->ad_cpm));
                }
                
                CDEBUG_LOG("adv idea_id[%llu] cut cpm, before_ad_cpm[%llu]->ad_cpm[%llu] tu_bank[%ld]",
                        adv->idea_id, before_adcpm, adv->ad_cpm, adv->tu_bank);
            }

            // step6: 重新计算报价
            // 统一修改ad_cpm计算逻辑
            if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
                // 如果广告为空，直接return, 否则会计算ad_cpm
                if (!calc_bes_adcpm(adv))  return 0;
            } else {
                if (adv->bid_type != CPM_BID_TYPE) {
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
                } else {
                    adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
                }
            }
            CDEBUG_LOG("adv idea_id[%llu] bid_type[%u] ad_cpm_ratio[%.2f] price[%u] ctrq[%u] ad_cpm[%llu]",
                    adv->idea_id, adv->bid_type, adv->ad_cpm_ratio(), adv->price(), adv->ctrq, adv->ad_cpm);
        }
    }

    return 0;
}

char BES_CACHE_DIVERSITY_CMATCH_TU_DICT[] = "bes_cache_diversity_cmatch_tu_dict";
int bes_cache_diversity(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    ls_cache_info& cache_info = td._ls_cache_info;
    
    if (g_switches_on(enable_bes_cache_diversity) && cache_info.cache_type == BES_CACHE_TYPE) {
        char* tu = td.aspreq_data.chargelog[0].tu;
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        
        // get flow min under_ad_cpm 
        double under_ad_cpm = 0.0;
        const std::vector<double>& bes_cpm_thr_list = td.bes_cpm_thr_list;
        if (bes_cpm_thr_list.size() > 0) {
            under_ad_cpm = bes_cpm_thr_list[0] * 10;
            CDEBUG_LOG("tu[%s] under_ad_cpm[%.2f]", tu, under_ad_cpm);
        }

        // 1.calc adcpm and find top1 adv from cache advlist
        advt_data_t* adv_top1 = NULL;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;

            if (adv->bid_type != CPM_BID_TYPE) {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
            } else {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
            }
            CDEBUG_LOG("cache advlist adv[%llu] bid_type[%lu] "
                    "bid[%lu] pricesort_q[%lu] multarget_pricesort_score[%0.1f] "
                    "price[%lu] ctrq[%u] ad_cpm_ratio[%0.2f] adcpm[%lu]", 
                    adv->idea_id, adv->bid_type, 
                    adv->bid(), adv->pricesort_q, adv->multarget_pricesort_score, 
                    adv->price(), adv->ctrq, adv->ad_cpm_ratio(), adv->ad_cpm);
            
            if (adv_top1 == NULL || adv->multarget_pricesort_score > adv_top1->multarget_pricesort_score) {
                adv_top1 = adv;
                CDEBUG_LOG("find cache adv_top1[%lu], multarget_pricesort_score[%.1f]",
                        adv->idea_id, adv->multarget_pricesort_score);
            }
        }
        if (adv_top1 == NULL) {
            CDEBUG_LOG("top1 adv is NULL!");
            return 0;
        }
        CDEBUG_LOG("cache advlist top1_adv[%llu] bid_type[%lu] "
            "bid[%lu] pricesort_q[%lu] multarget_pricesort_score[%0.1f] "
            "price[%lu] ctrq[%u] ad_cpm_ratio[%0.2f] adcpm[%lu]", 
            adv_top1->idea_id, adv_top1->bid_type, 
            adv_top1->bid(), adv_top1->pricesort_q, adv_top1->multarget_pricesort_score, 
            adv_top1->price(), adv_top1->ctrq, adv_top1->ad_cpm_ratio(), adv_top1->ad_cpm);
        adv_top1->is_cache_rank_first = true;

        if (adv_top1->ad_cpm < under_ad_cpm) {
            CDEBUG_LOG("top1_cache_adv ad_cpm[%lu] is lower than under_ad_cpm[%.2f], skip cache diveristy!!!",
            adv_top1->ad_cpm, under_ad_cpm);
            return 0;
        }

        uint64_t top1_ad_cpm = adv_top1->ad_cpm;
        if (g_switches_on(find_closest_bid_layer_cpm) && bes_cpm_thr_list.size() > 0) {
            for (int i = 0; i < bes_cpm_thr_list.size(); ++i) {
                double cpm_thr = bes_cpm_thr_list[i] * 10;
                if ((cpm_thr < top1_ad_cpm) || (fabs(top1_ad_cpm-cpm_thr) < EPS)) {
                    under_ad_cpm = cpm_thr;
                    CDEBUG_LOG("find most close bid layer ad_cpm[%.2f] with top1_ad_cpm[%lu]", 
                        under_ad_cpm, adv_top1->ad_cpm);
                } else {
                    break;
                }
            }
        }

        uint64_t delta_cpm = 0;
        const feed::feedas::new_dict::z::BesCacheDiversityCmatchTuDict::V* bes_cache_diversity_cmatch_tu_ptr = NULL;
        if ((bes_cache_diversity_cmatch_tu_ptr = BesCacheDiversityCmatchTuDict::seek(src_id, tu)) != NULL) {
            delta_cpm = bes_cache_diversity_cmatch_tu_ptr->delta_cpm();
            CDEBUG_LOG("cache_adv delta_cpm[%llu]", delta_cpm);
        } else if ((bes_cache_diversity_cmatch_tu_ptr = BesCacheDiversityCmatchTuDict::seek(src_id, "0")) != NULL) {
            delta_cpm = bes_cache_diversity_cmatch_tu_ptr->delta_cpm();
            CDEBUG_LOG("cache_adv delta_cpm[%llu]", delta_cpm);
        } else {
            CDEBUG_LOG("could not find cache_diversity correspond cmatch_tu!!!");
            return 0;
        }

        // calc random_ad_cpm_thr
        double random_ad_cpm_thr = 0.0;
        uint64_t delta_ad_cpm_thr = 0;
        delta_ad_cpm_thr = adv_top1->ad_cpm > delta_cpm ? (adv_top1->ad_cpm - delta_cpm) : delta_ad_cpm_thr;
        random_ad_cpm_thr = delta_ad_cpm_thr > under_ad_cpm ? delta_ad_cpm_thr : under_ad_cpm;
        CDEBUG_LOG("random_ad_cpm_thr[%.2f] delta_ad_cpm_thr[%llu]", random_ad_cpm_thr, delta_ad_cpm_thr);

        std::vector<advt_data_t*> bes_cache_random_advlist;
        bes_cache_random_advlist.reserve(advlist->size());
        bes_cache_random_advlist.clear();

        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv->ad_cpm >= random_ad_cpm_thr) {
                bes_cache_random_advlist.emplace_back(adv);
                CDEBUG_LOG("select adv[%llu] into bes_cache_random_advlist with bid_type[%lu] "
                    "bid[%lu] pricesort_q[%lu] multarget_pricesort_score[%0.1f] "
                    "price[%lu] ctrq[%u] ad_cpm_ratio[%0.2f] adcpm[%lu]", adv->idea_id, adv->bid_type, 
                    adv->bid(), adv->pricesort_q, adv->multarget_pricesort_score, 
                    adv->price(), adv->ctrq, adv->ad_cpm_ratio(), adv->ad_cpm);
            }
        }

        advt_data_t* rand_select_top1_adv = NULL;
        if (bes_cache_random_advlist.size() > 0) {
            std::random_shuffle(bes_cache_random_advlist.begin(), bes_cache_random_advlist.end(), bes_support_random);
            rand_select_top1_adv = bes_cache_random_advlist[0];
            CDEBUG_LOG("bes_cache_random_advlist size[%u], select adv[%llu] with random select", 
                    bes_cache_random_advlist.size(), rand_select_top1_adv->idea_id);
        } else {
            CDEBUG_LOG("bes_cache_random_advlist is empty, skip cache random select !!!");
            return 0;
        }

        if (rand_select_top1_adv == NULL) {
            CDEBUG_LOG("could not find rand_select_top1_adv");
            return 0;
        } else {
            if (adv_top1 != rand_select_top1_adv) {
                rand_select_top1_adv->multarget_pricesort_score = adv_top1->multarget_pricesort_score + 1;
            }
            rand_select_top1_adv->is_cache_select_first = true;
            CDEBUG_LOG("random_select_adv[%llu] is_cache_select_first[%u] bid_type[%lu] "
                    "bid[%lu] pricesort_q[%lu] multarget_pricesort_score[%0.1f] "
                    "price[%lu] ctrq[%u] ad_cpm_ratio[%0.2f] adcpm[%lu]", 
                    rand_select_top1_adv->idea_id, rand_select_top1_adv->is_cache_select_first, 
                    rand_select_top1_adv->bid_type, rand_select_top1_adv->bid(), 
                    rand_select_top1_adv->pricesort_q, rand_select_top1_adv->multarget_pricesort_score, 
                    rand_select_top1_adv->price(), rand_select_top1_adv->ctrq, 
                    rand_select_top1_adv->ad_cpm_ratio(), rand_select_top1_adv->ad_cpm);
        }
        advlist->sort(multarget_cpm_compare);
    }
    
    return 0;

}

char BES_ADX_STRATEGY_DICT[] = "bes_adx_strategy_dict";
int bes_adcpm_strategy(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
       
    /*** 1.get TU target ratio***/
    const char* tu = td.aspreq_data.chargelog[0].tu;
    double target_ratio = 0.6;
    const feed::feedas::new_dict::z::BesAdxStrategyDict::V* bes_adx_strategy_ptr = NULL;
    if ((bes_adx_strategy_ptr = BesAdxStrategyDict::seek(tu)) != NULL) {
        target_ratio = bes_adx_strategy_ptr->target_ratio();
        CDEBUG_LOG("tu[%s] find target_ratio[%0.2f]!", tu, target_ratio);
    } else {
        CDEBUG_LOG("tu[%s] could not find target_ratio!", tu);
        return 0;
    }

    /*** 2.find top1 adv***/
    advt_data_t* adv_top1 = NULL;

    adv_top1 = find_top_adv(advlist);
    
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return 0;
    }

    uint64_t cpm = 0;
    uint64_t adcpm = 0;
    // calc cpm&ad_cpm
    if (adv_top1->bid_type != CPM_BID_TYPE) {
        cpm = (uint64_t)(adv_top1->price * adv_top1->ctrq);
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * adv_top1->ctrq);
    } else {
        cpm = (uint64_t)(adv_top1->price * (Q_FACTOR / 1000));
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * (Q_FACTOR / 1000));
    }
    CDEBUG_LOG("bes_adcpm_strategy top1 adv cpm[%lu] and adcpm[%lu] ad_cpm_ratio[%.2f]", cpm, adcpm, adv_top1->ad_cpm_ratio());

    if (adcpm == 0) {
        CDEBUG_LOG("adcpm is zero!");
        return 0;
    }

    /*** 3.search max adcpm with limit***/
    int bes_adcpm_sprice_size = bes_adx_strategy_ptr->bes_adcpm_sprice_size();
    if (bes_adcpm_sprice_size == 0) {
        CDEBUG_LOG("bes_adcpm_sprice_size is zero!");
        return 0;
    }
    // judge if adcpm > max_adcpm
    //bool tag = adcpm > bes_adx_strategy_ptr->bes_adcpm_sprice(bes_adcpm_sprice_size-1).max_adcpm() * 1000 ? true : false;
    //bool tag = false;

    uint64_t ext_ad_cpm = adcpm;
    if (g_switches_on(is_bes_adx_strategy_fix)) {
        ext_ad_cpm = 1000 * (bes_adx_strategy_ptr->bes_adcpm_sprice(0).min_adcpm() + bes_adx_strategy_ptr->bes_adcpm_sprice(0).max_adcpm()) / 2;
        if (g_switches_on(is_bes_adcpm_max)) {
            ext_ad_cpm = 1000 * bes_adx_strategy_ptr->bes_adcpm_sprice(0).max_adcpm();
        }
    }
    int i = 0;
    for (i = 0; i < bes_adx_strategy_ptr->bes_adcpm_sprice_size(); ++i) {
        const auto& bucket = bes_adx_strategy_ptr->bes_adcpm_sprice(i);
        uint64 min_adcpm = bucket.min_adcpm();
        uint64 max_adcpm = bucket.max_adcpm();
        uint64 sprice = bucket.sprice();

        double ratio = (double)sprice * 1000.0 / (double)cpm;

        if (ratio <= target_ratio) {
            CDEBUG_LOG("bes_adcpm_strategy find mincpm[%lu] maxcpm[%lu] sprice[%lu], ratio[%.2f] < target_ratio[%.2f]", min_adcpm, max_adcpm, sprice, ratio, target_ratio);
            ext_ad_cpm = 1000 * (min_adcpm + max_adcpm) / 2;
            if (g_switches_on(is_bes_adcpm_max)) {
                ext_ad_cpm = 1000 * max_adcpm;
                CDEBUG_LOG("bes_adcpm_strategy ext_ad_cpm[%lu]", ext_ad_cpm);
            }
        } else {
            //tag = true;
            //CDEBUG_LOG("bes_adcpm_strategy find ok bucket");
            break;
        }
    }

    uint64_t adx_min_cpm = 1000 * td.aspreq_data.expected_min_cpm;

    /*** 4.judge adcpm up or down***/
    //if (tag) {
    //    CDEBUG_LOG("bes_adcpm_strategy adcpm no change because adcpm[%lu] > last_max_adcpm[%lu]", adcpm, 
    //            bes_adx_strategy_ptr->bes_adcpm_sprice(bes_adcpm_sprice_size-1).max_adcpm() * 1000);
    //} 
    if (ext_ad_cpm > adcpm) {
        if (g_switches_on(is_bes_adx_strategy_fix)) {
            if (i == 0) { 
                // adcpm no change
                CDEBUG_LOG("bes_adcpm_strategy i==0 adcpm no change");
                return 0;
            }
        }
        adv_top1->bes_adx_strategy_ratio = (double)ext_ad_cpm / (double)adcpm;
        adv_top1->ad_cpm_ratio = adv_top1->ad_cpm_ratio * adv_top1->bes_adx_strategy_ratio;
        CDEBUG_LOG("bes_adcpm_strategy bes_adx_strategy_ratio[%.2f]", adv_top1->bes_adx_strategy_ratio);
        CDEBUG_LOG("bes_adcpm_strategy adjust adv adcpm[%lu] up to ext_ad_cpm[%lu], ad_cpm_ratio[%.2f]", adcpm, ext_ad_cpm, adv_top1->ad_cpm_ratio());
    } else {
        if (g_switches_on(is_bes_adcpm_down_strategy)) {
            if (g_switches_on(is_bes_adx_strategy_fix)) {
                CDEBUG_LOG("bes_adcpm_strategy i==0 ext_ad_cpm[%lu] compare with adx_min_cpm[%lu]", ext_ad_cpm, adx_min_cpm);
                ext_ad_cpm = adx_min_cpm > ext_ad_cpm ? adx_min_cpm + 2000 : ext_ad_cpm;
            }
            adv_top1->bes_adx_strategy_ratio = (double)ext_ad_cpm / (double)adcpm;
            adv_top1->ad_cpm_ratio = adv_top1->ad_cpm_ratio * adv_top1->bes_adx_strategy_ratio;
            CDEBUG_LOG("bes_adcpm_strategy bes_adx_strategy_ratio[%.2f]", adv_top1->bes_adx_strategy_ratio);
            CDEBUG_LOG("bes_adcpm_strategy adjust adv adcpm[%lu] down to ext_ad_cpm[%lu], ad_cpm_ratio[%.2f]", adcpm, ext_ad_cpm, adv_top1->ad_cpm_ratio());
        }
    }

    return 0;
}

char BES_COMPET_VIVO_DICT[] = "bes_compet_vivo_dict";
int bes_compet_vivo_boost(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    if (aspreq_data.increase_ratios.size() <= 0) {
        return 0;
    }

    // get firm_accurate_search_mining global params
    std::set<uint32_t> accurate_mining_set;
    if (PD()->global_params_conf->has_firm_accurate_search_mining()) {
        const std::string& firm_accurate_search_mining = PD()->global_params_conf->firm_accurate_search_mining();
        parse_string_into_uint_set(firm_accurate_search_mining, accurate_mining_set);
    }

    std::map<std::string, float> increase_ratios_map;
    for (std::vector<std::pair<std::string, float> >::const_iterator it = td.aspreq_data.increase_ratios.begin();
            it != td.aspreq_data.increase_ratios.end(); it++) {
        increase_ratios_map[it->first.c_str()] = it->second;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT(adv != NULL, -1, "adv is null");

        std::map<std::string, float>::const_iterator iter_map = increase_ratios_map.find(adv->apk_name.c_str());
        CDEBUG_LOG("adv_userid[%lu], adv_apk_name[%s]", adv->user_id, adv->apk_name.c_str());
        if (iter_map == increase_ratios_map.end()) {
            continue;
        }
        float increase_ratio = iter_map->second;
        uint64_t user_id = (uint64_t)adv->user_id;
        int64_t mining_type = (int64_t)adv->mining_type;
        uint64_t cur_adcpm = 0;
        int64_t deviceid_pv = td.bes_deviceid_pv;
        std::set<uint32_t> mining_type_trigger_set(adv->mining_type_trigger_list.begin(), 
                adv->mining_type_trigger_list.end());
        int32_t high_level = -1;
        std::set<uint32_t> high_mining_set;
        high_mining_set.clear();
        std::set_intersection(mining_type_trigger_set.begin(), mining_type_trigger_set.end(),
            accurate_mining_set.begin(), accurate_mining_set.end(), 
            std::inserter(high_mining_set, high_mining_set.begin()));
        high_level = high_mining_set.size();

        // calc adcpm
        if(!calc_bes_adcpm(adv)) return 0;
        cur_adcpm = adv->ad_cpm;

        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t, int32_t> keys[] =
        {
            {cmatch, app_sid, tu, user_id, mining_type, high_level}, 
            {cmatch, app_sid, tu, user_id, -2, high_level}, 
            {cmatch, app_sid, tu, user_id, mining_type, -2},
            {cmatch, app_sid, tu, user_id, -2, -2},
            {cmatch, app_sid, "*", user_id, mining_type, high_level}, 
            {cmatch, app_sid, "*", user_id, -2, high_level}, 
            {cmatch, app_sid, "*", user_id, mining_type, -2},
            {cmatch, app_sid, "*", user_id, -2, -2},
        };

        float max_ratio = 1.0;
        float bagging_price = 1.0;
        float bagging_adcpm = 1.0;
        uint64_t adcpm_left = 0;
        uint64_t adcpm_right = 0;
        if (BesCompetVivoDict::seek_any(keys, [&](const auto* item) {
                for (int i = 0; i < item->bes_compet_vivo_bucket_size(); ++i) {
                    adcpm_left = item->bes_compet_vivo_bucket(i).left_adcpm();
                    adcpm_right = item->bes_compet_vivo_bucket(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->bes_compet_vivo_bucket(i).bes_deviceid_pv();
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) { 
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            max_ratio = item->bes_compet_vivo_bucket(i).max_ratio();
                            bagging_price = item->bes_compet_vivo_bucket(i).bagging_price();
                            bagging_adcpm = item->bes_compet_vivo_bucket(i).bagging_adcpm();
                            break;
                        }
                    }
                }
                return true;
                })
        ){
            if (increase_ratio < 1e-6 || bagging_price < 1e-6 || bagging_adcpm < 1e-6) {
                return 0;
            }
            float increase_ratio_r = std::min(max_ratio, increase_ratio);
            if (increase_ratio_r <= 1.0) {
                continue;
            }
            float bagging_ratio = bagging_price * bagging_adcpm;
            float increase_price_ratio = bagging_price;
            float increase_adcpm_ratio = bagging_adcpm;
            if (bagging_ratio > increase_ratio_r) {
                if (bagging_price >= increase_ratio_r) {
                    increase_price_ratio = increase_ratio_r;
                    increase_adcpm_ratio = 1.0;
                } else {
                    increase_price_ratio = bagging_price;
                    increase_adcpm_ratio = increase_ratio_r / increase_price_ratio;
                }
            }
            adv->price = std::ceil(adv->price * increase_price_ratio);
            adv->ad_cpm_ratio *= increase_adcpm_ratio;

            adv->adcpm_vivo_info.appendf("%s_%.2f_%lu_%lu_%lu_%u_%.2f_%.2f_%.2f_%.2f_%.2f_%.2f", 
                    iter_map->first.c_str(), iter_map->second, cur_adcpm, adcpm_left, adcpm_right, 
                    adv->price(), adv->ad_cpm_ratio(), increase_ratio_r, bagging_price, bagging_adcpm, 
                    increase_price_ratio, increase_adcpm_ratio);
            CDEBUG_LOG("hit bes_compet_vivo_dict: cmatch[%u], app_sid[%s], user_id[%lu], "
                    "price[%u], adcpm_ratio[%.2f], adcpm_vivo_info[%s].",
                    cmatch, app_sid, user_id, adv->price(), adv->ad_cpm_ratio(), adv->adcpm_vivo_info.c_str());
            if(!calc_bes_adcpm(adv)) return 0;
        }
    }
    advlist->sort(adcpm_compare);
    return 0;
}


char BES_HUAWEI_SUG_DICT[] = "bes_huawei_sug_dict";
int bes_huawei_sug_boost(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    if (aspreq_data.sug_bid_price.size() <= 0) {
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT(adv != NULL, -1, "adv is null");
    
        std::string sug_bid_price_string = td.aspreq_data.sug_bid_price;
        float sug_bid_price = std::stof(sug_bid_price_string);
        uint64_t user_id = (uint64_t)adv->user_id;
        int64_t mining_type = (int64_t)adv->mining_type;
        uint64_t cur_adcpm = 0;
        int64_t deviceid_pv = td.bes_deviceid_pv;

        // calc adcpm
        if(!calc_bes_adcpm(adv)) return 0;
        cur_adcpm = adv->ad_cpm;

        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t> keys[] =
        {
            {cmatch, app_sid, tu, user_id, mining_type}, 
            {cmatch, app_sid, "*", user_id, mining_type},
            {cmatch, app_sid, tu, user_id, -2},
            {cmatch, app_sid, "*", user_id, -2},
        };
        
        float max_ratio = 1.0;
        float bagging_price = 1.0;
        float bagging_adcpm = 1.0;
        uint64_t adcpm_left = 0;
        uint64_t adcpm_right = 0;
        if (BesHuaweiSugDict::seek_any(keys, [&](const auto* item) {
                for (int i = 0; i < item->bes_huawei_sug_bucket_size(); ++i) {
                    adcpm_left = item->bes_huawei_sug_bucket(i).left_adcpm();
                    adcpm_right = item->bes_huawei_sug_bucket(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->bes_huawei_sug_bucket(i).bes_deviceid_pv();
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) { 
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            max_ratio = item->bes_huawei_sug_bucket(i).max_ratio();
                            bagging_price = item->bes_huawei_sug_bucket(i).bagging_price();
                            bagging_adcpm = item->bes_huawei_sug_bucket(i).bagging_adcpm();
                            break;
                        }
                    }
                }
                return true;
                })
        ){
            float sug_adcpm_ratio = sug_bid_price * 1e3 / cur_adcpm;
            if (sug_adcpm_ratio < 1e-6 || bagging_price < 1e-6 || bagging_adcpm < 1e-6) {
                return 0;
            }
            float increase_ratio_r = std::min(max_ratio, sug_adcpm_ratio);
            if (increase_ratio_r <= 1.0) {
                continue;
            }
            float bagging_ratio = bagging_price * bagging_adcpm;
            float increase_price_ratio = bagging_price;
            float increase_adcpm_ratio = bagging_adcpm;
            if (bagging_ratio > increase_ratio_r) {
                if (bagging_price >= increase_ratio_r) {
                    increase_price_ratio = increase_ratio_r;
                    increase_adcpm_ratio = 1.0;
                } else {
                    increase_price_ratio = bagging_price;
                    increase_adcpm_ratio = increase_ratio_r / increase_price_ratio;
                }
            }
            adv->price = std::ceil(adv->price * increase_price_ratio);
            adv->ad_cpm_ratio *= increase_adcpm_ratio;

            CDEBUG_LOG("hit bes_huawei_sug_dict: cmatch[%u], app_sid[%s], user_id[%lu]",
                    cmatch, app_sid, user_id);
            if(!calc_bes_adcpm(adv)) return 0;
        }
    }
    advlist->sort(adcpm_compare);
    return 0;
}



char BesTuUser_AdcpmDividBarrel_Dict[] = "bes_tu_user_adcpmdividbarrel_dict";
int bes_tu_user_adcpmdividbarrel(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    // get firm_accurate_search_mining global params
    std::set<uint32_t> accurate_mining_set;
    if (PD()->global_params_conf->has_firm_accurate_search_mining()) {
        const std::string& firm_accurate_search_mining = PD()->global_params_conf->firm_accurate_search_mining();
        parse_string_into_uint_set(firm_accurate_search_mining, accurate_mining_set);
    }

    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    int deviceid_pv = td.bes_deviceid_pv;
    uint64_t pd_min_cpm = 1000 * aspreq_data.min_cpm;

    // advlist no null   
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            return -1;
        }

        //get adv info
        uint64_t user_id = (uint64_t)(adv->user_id);
        uint64_t unit_id = adv->unit_id;
        uint64_t cur_adcpm = 0;
        int64_t mining_type = adv->mining_type;
        std::set<uint32_t> mining_type_trigger_set(adv->mining_type_trigger_list.begin(), adv->mining_type_trigger_list.end());
        int high_level = -1;
        std::set<uint32_t> high_mining_set;
        high_mining_set.clear();
        std::set_intersection(mining_type_trigger_set.begin(), mining_type_trigger_set.end(), 
            accurate_mining_set.begin(), accurate_mining_set.end(), std::inserter(high_mining_set,high_mining_set.begin()));
        high_level = high_mining_set.size();

        //calc adcpm
        if(!calc_bes_adcpm(adv)) return 0;
        cur_adcpm = adv->ad_cpm;
        if (g_switches_on(enable_bes_adcpm_divid_v3)){
            adv->before_ee_adcpm = cur_adcpm;
            CDEBUG_LOG("before_ee_adcpm[%u] user_id[%u]", adv->before_ee_adcpm, user_id);
            adv->adcpm_divid_info.appendf("%lu_", cur_adcpm);
        }

        //prepare dict
        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t, int32_t> keys[] =
            {
                {cmatch, app_sid, tu, unit_id, mining_type, high_level},
                {cmatch, app_sid, tu, user_id, mining_type, high_level},
                {cmatch, app_sid, tu, unit_id, mining_type, -2},
                {cmatch, app_sid, tu, user_id, mining_type, -2},

                {cmatch, app_sid, tu, unit_id, -2, high_level},
                {cmatch, app_sid, tu, user_id, -2, high_level},
                {cmatch, app_sid, tu, unit_id, -2, -2},
                {cmatch, app_sid, tu, user_id, -2, -2},

                {cmatch, app_sid, "*", unit_id, mining_type, high_level},
                {cmatch, app_sid, "*", user_id, mining_type, high_level},
                {cmatch, app_sid, "*", unit_id, mining_type, -2},
                {cmatch, app_sid, "*", user_id, mining_type, -2},

                {cmatch, app_sid, "*", unit_id, -2, high_level},
                {cmatch, app_sid, "*", user_id, -2, high_level},
                {cmatch, app_sid, "*", unit_id, -2, -2},
                {cmatch, app_sid, "*", user_id, -2, -2},

                {cmatch, app_sid, tu, 0, mining_type, high_level},
                {cmatch, app_sid, tu, 0, mining_type, -2},
                {cmatch, app_sid, tu, 0, -2, high_level},
                {cmatch, app_sid, tu, 0, -2, -2},
                {cmatch, app_sid, "*", 0, mining_type, high_level},
                {cmatch, app_sid, "*", 0, mining_type, -2},
                {cmatch, app_sid, "*", 0, -2, high_level},
                {cmatch, app_sid, "*", 0, -2, -2},
            };

        //get dict info
        float divid_adcpm_ratio = 1;
        float divid_price_ratio = 1;
        if (BesTuUserAdcpmDividBarrelDict::seek_any(keys, [&](const auto* item) {
                for (size_t i = 0; i < item->adcpm_divid_info_size(); i++) {
                    uint64_t adcpm_left = item->adcpm_divid_info(i).left_adcpm();
                    uint64_t adcpm_right = item->adcpm_divid_info(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->adcpm_divid_info(i).deviceid_pv();
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) {                       
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            divid_adcpm_ratio = item->adcpm_divid_info(i).adcpm_ratio();
                            divid_price_ratio = item->adcpm_divid_info(i).price_ratio();
                            adv->adcpm_divid_info.appendf("%lu_%lu_%d", adcpm_left, adcpm_right, deviceid_pv);
                            break;
                        }
                    }
                }
                return true;
            })
        )   {
                    if (divid_adcpm_ratio < 1e-6 || divid_price_ratio < 1e-6) return 0;

                    if (g_switches_on(enable_bes_adcpm_divid_v3)){
                        uint64_t pd_cur_cpm = adv->before_ee_adcpm * divid_adcpm_ratio * divid_price_ratio;
                        float degrade_ratio = 1.0;
                        if (td.bes_adcpm_flow_type == BES_PD_FLOW) {
                            if(adv->before_ee_adcpm < pd_min_cpm && pd_cur_cpm > pd_min_cpm) {
                                degrade_ratio = sqrt(float(pd_min_cpm + 1000) / float(pd_cur_cpm));
                                divid_adcpm_ratio *= degrade_ratio;
                                divid_price_ratio *= degrade_ratio;
                                CDEBUG_LOG("degrade_ratio[%.2f] pd_cur_cpm[%lu], pd_min_cpm[%lu]", degrade_ratio, pd_cur_cpm, pd_min_cpm);
                            } else {
                                divid_adcpm_ratio = 1.0;
                                divid_price_ratio = 1.0;
                            }
                        }
                        adv->adcpm_divid_info.appendf("_%2f_%lu", degrade_ratio, pd_cur_cpm);
                    }

                    adv->adcpm_divid_info.appendf("_%.2f_%lu_%.2f_%.2f", adv->ad_cpm_ratio(), adv->price(), divid_adcpm_ratio, divid_price_ratio);
                    adv->ad_cpm_ratio *= divid_adcpm_ratio;
                    if(g_switches_on(enable_bes_adcpm_divid_v3)) {
                        adv->price = std::ceil(adv->price * divid_price_ratio);
                    } else {
                        adv->price *= divid_price_ratio;
                    }
                    CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] mining_type[%u] deviceid_pv[%d] high_level[%d] divid_adcpm_ratio[%.2f] adcpm_ratio[%.2f] price_ratio[%.2f] price[%lu]", cmatch, app_sid, tu, mining_type, deviceid_pv, high_level, divid_adcpm_ratio, adv->ad_cpm_ratio(), divid_price_ratio, adv->price());
                    if(!calc_bes_adcpm(adv)) return 0;
                    adv->adcpm_divid_info.appendf("_%.2f_%lu_%lu", adv->ad_cpm_ratio(), adv->price(), adv->ad_cpm);
            }
    }
    advlist->sort(adcpm_compare);
    return 0;
}

char BES_MEDIA_ACCELERATE_COLDBOOST_DICT[] = "bes_media_accelerate_coldboost_dict";
char BES_MEDIA_ACCELERATE_FLOW_CONTROL_DICT[] = "bes_media_accelerate_flow_control_dict";
char BES_MEDIA_ACCELERATE_COLDBOOST_BUCKET_DICT[] = "bes_media_accelerate_coldboost_bucket_dict";
int bes_media_accelerate_coldboost_plugin(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    if (advlist->empty()) {
        CDEBUG_LOG("besas: advlist is empty");
        return 0;
    }

    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    std::tuple<uint32_t, const char*, const char*> keys[] = {
        {cmatch, app_sid, tu},
        {cmatch, app_sid, "*"},
    };

    float flow_control_ratio = 1.0;
    float flow_control_bucket_ratio = 1.0;
    float random = 0.5;

    if (g_switches_on(bes_media_accelerate_coldboost_bucket) && td.bes_adcpm_flow_type != BES_BIDDING_FLOW &&
        BesMediaAccelerateFlowControlDict::seek_any(keys, [&](const auto* item) {
            flow_control_ratio = item->flow_control_ratio();
            flow_control_bucket_ratio = item->flow_control_bucket_ratio();
            return true;
        })) {
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] find flow_control_ratio[%.2f] adcpm_bucket_ratio[%.2f]",
                cmatch, app_sid, tu, flow_control_ratio, flow_control_bucket_ratio);
            std::srand(unsigned(std::time(0)));
            random = std::rand() % 1000 / 1000.0f;
            if (FLAGS_bda_test) random = 0.5;
            // flow_control_ratio logic move to last
    } else if (g_switches_on(bes_media_accelerate_coldboost) && td.bes_adcpm_flow_type != BES_BIDDING_FLOW && 
        BesMediaAccelerateFlowControlDict::seek_any(keys, [&](const auto* item){
            flow_control_ratio = item->flow_control_ratio();
            return true;
        })) {
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] find flow_control_ratio[%.2f]",
                cmatch, app_sid, tu, flow_control_ratio);
            std::srand(unsigned(std::time(0)));
            float random = std::rand() % 1000 / 1000.0f;
            if (FLAGS_bda_test) random = 0.5;
            if (random > flow_control_ratio) return 0;
            CDEBUG_LOG("besas: flow control part");
    } else {
        return 0;
    }

    uint32_t accelerate_asn = 1; // aim at adv set target cpm
    if (aspreq_data.src_num > 0 && aspreq_data.as_truncate_num > 0) {
        accelerate_asn = min(aspreq_data.as_truncate_num, (uint32_t)aspreq_data.req_num[0]);
        CDEBUG_LOG("besas: accelerate_asn[%u], req_num[%u] as_truncate_num[%u]",
            accelerate_asn, aspreq_data.req_num[0], aspreq_data.as_truncate_num);
    }

    uint32_t accelerate_i = 0;
    uint32_t idx = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end() && accelerate_i < accelerate_asn; ++iter, ++idx) {
        advt_data_t* adv = *iter;
        uint64_t min_cpm = 1000 * aspreq_data.min_cpm;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            return -1;
        }

        uint64_t entity_id_new = adv->entity_id_new;
        uint32_t user_id = adv->user_id;
        uint32_t trans_type = adv->trans_type;
        int64_t mining_type = adv->mining_type;

        uint64_t cur_adcpm = 0;
        if(!calc_bes_adcpm(adv)) return 0;
        cur_adcpm = adv->ad_cpm;
        uint32_t roiq = adv->roiq;

        std::tuple<uint32_t, const char*, const char*, uint32_t, int32_t, uint64_t, uint32_t> keys[] = {
            {cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, 0},
            {cmatch, app_sid, tu, trans_type, mining_type, 0, user_id},
            {cmatch, app_sid, tu, trans_type, mining_type, 0, 0},

            {cmatch, app_sid, tu, trans_type, -1, entity_id_new, 0},
            {cmatch, app_sid, tu, trans_type, -1, 0, user_id},
            {cmatch, app_sid, tu, trans_type, -1, 0, 0},

            {cmatch, app_sid, tu, 0, mining_type, entity_id_new, 0},
            {cmatch, app_sid, tu, 0, mining_type, 0, user_id},
            {cmatch, app_sid, tu, 0, mining_type, 0, 0},

            {cmatch, app_sid, tu, 0, -1, entity_id_new, 0},
            {cmatch, app_sid, tu, 0, -1, 0, user_id},
            {cmatch, app_sid, tu, 0, -1, 0, 0},

            {cmatch, app_sid, "*", trans_type, mining_type, entity_id_new, 0},
            {cmatch, app_sid, "*", trans_type, mining_type, 0, user_id},
            {cmatch, app_sid, "*", trans_type, mining_type, 0, 0},

            {cmatch, app_sid, "*", trans_type, -1, entity_id_new, 0},
            {cmatch, app_sid, "*", trans_type, -1, 0, user_id},
            {cmatch, app_sid, "*", trans_type, -1, 0, 0},

            {cmatch, app_sid, "*", 0, mining_type, entity_id_new, 0},
            {cmatch, app_sid, "*", 0, mining_type, 0, user_id},
            {cmatch, app_sid, "*", 0, mining_type, 0, 0},

            {cmatch, app_sid, "*", 0, -1, entity_id_new, 0},
            {cmatch, app_sid, "*", 0, -1, 0, user_id},
            {cmatch, app_sid, "*", 0, -1, 0, 0},
            
        };

        uint64_t target_cpm = 0;
        float upper_limit = 3.0;

        if (g_switches_on(bes_media_accelerate_coldboost_bucket)) {
            uint64_t bucket_left = 0;
            uint64_t bucket_right = 0;
            uint32_t bucket_type = 0;
            bool hit_bucket = false;

            if (random <= flow_control_bucket_ratio && 
                BesMediaAccelerateColdboostBucketDict::seek_any(keys, [&](const auto* item){
                CDEBUG_LOG("besas: hit bucket dict and flow_control_bucket_ratio part");
                upper_limit = item->upper_limit();
                bucket_type = item->bucket_type();
                for (size_t i = 0; i < item->bucket_target_cpm_size(); i++) {
                    bucket_left = item->bucket_target_cpm(i).bucket_left();
                    bucket_right = item->bucket_target_cpm(i).bucket_right();
                    if (bucket_type == ADCPM_BUCKET_TYPE &&
                        cur_adcpm >= bucket_left * 1000 && cur_adcpm < bucket_right * 1000) {
                        target_cpm = item->bucket_target_cpm(i).target_cpm();
                        hit_bucket = true;
                        break;
                    } else if (bucket_type == ROIQ_BUCKET_TYPE &&
                        roiq >= bucket_left && roiq < bucket_right) {
                        target_cpm = item->bucket_target_cpm(i).target_cpm();
                        hit_bucket = true;
                        break;
                    } 
                }
                return true;})) {
                adv->accelerate_type = hit_bucket ? ACCELERATE_COLDBOOST_BUCKET : ACCELERATE_COLDBOOST_NONE;
                if (!hit_bucket) continue;
                CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] trans_type[%u] mining_type[%d] " \
                    "entity_id_new[%u] user_id[%u] find adcpm_bucket_dict " \
                    "bucket_left[%lu] bucket_right[%lu] target_cpm[%lu] upper_limit[%.2f] bucket_type[%u] " \
                    "adv->accelerate_type[%u]",
                    cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, user_id,
                    bucket_left, bucket_right, target_cpm, upper_limit, bucket_type, adv->accelerate_type);    
            } else if (random > flow_control_bucket_ratio &&
                BesMediaAccelerateColdboostBucketDict::seek_any(keys, [&](const auto* item){return true;})) {
                adv->accelerate_type = ACCELERATE_COLDBOOST_NONE;
                CDEBUG_LOG("besas: hit bucket dict, but not flow_control_bucket_ratio part, adv->accelerate_type[%u]",
                    adv->accelerate_type);
                continue;
            } else if (random <= flow_control_ratio && 
                BesMediaAccelerateColdboostDict::seek_any(keys, [&](const auto* item){
                CDEBUG_LOG("besas: hit no bucket dict and flow_control_ratio part");
                target_cpm = item->target_cpm();
                upper_limit = item->upper_limit();
                adv->accelerate_type = ACCELERATE_COLDBOOST_NO_BUCKET;
                return true;})) {
                CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] trans_type[%u] mining_type[%d] entity_id_new[%u] user_id[%u] find dict" \
                        " target_cpm[%u] upper_limit[%.2f] adv->accelerate_type[%u]",
                        cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, user_id, target_cpm, upper_limit, adv->accelerate_type);
            } else {
                adv->accelerate_type = ACCELERATE_COLDBOOST_NONE;
                CDEBUG_LOG("besas: no bucket dict not find or random > flow_control_ratio, adv->accelerate_type[%u]",
                    adv->accelerate_type);
                continue;
            }
        } else {
            if (BesMediaAccelerateColdboostDict::seek_any(keys, [&](const auto* item){
                target_cpm = item->target_cpm();
                upper_limit = item->upper_limit();
                return true;
            })) {
                CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] trans_type[%u] mining_type[%d] entity_id_new[%u] user_id[%u] find dict" \
                    " target_cpm[%u] upper_limit[%.2f]",
                    cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, user_id, target_cpm, upper_limit);
            } else {
                continue;
            }
        }

        // case 1: target_cpm = 0 && cur_adcpm < min_cpm, boost_2_mincpm, accrelate_i not add
        // case 2: target_cpm != 0 && cur_adcpm < max(min_cpm, target_cpm), boost_2_max, accrelate_i + 1

        bool accelerate_flag = false;
        if (target_cpm > 0 && target_cpm * 1000 > min_cpm) {
            CDEBUG_LOG("besas: set target_cpm[%u] > min_cpm[%u], need accelerate",
                target_cpm * 1000, min_cpm);
            min_cpm = target_cpm * 1000;
            accelerate_flag = true;
        }

        float degrade_ratio = 1.0;
        if (0 < cur_adcpm && cur_adcpm < min_cpm) {
            degrade_ratio = float(min_cpm + 1000 - accelerate_i * 100 - idx * 10) / float(cur_adcpm); // support adv adcpm diff
            degrade_ratio = std::min(degrade_ratio, upper_limit);
            adv->price = std::ceil(adv->price * degrade_ratio);
            if(!calc_bes_adcpm(adv)) return 0;

            if (g_switches_on(fix_price_bid_trace_log)) {
                CDEBUG_LOG("skip unify_price_bid logic");
            } else {
                UNIFY_PRICE_BID(adv);
            }
            
            CDEBUG_LOG("besas: adv bid_type[%u] ocpm_level[%u] charge_mode[%u] bid[%u] price[%u]",
                adv->bid_type, adv->ocpm_level, adv->charge_mode, adv->bid(), adv->price());

            CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] user_id[%u]" \
                " degrade_ratio[%.2f] adcpm_ratio[%.2f] adcpm[%u] price[%lu]",
                cmatch, app_sid, tu, user_id, degrade_ratio, adv->ad_cpm_ratio(), adv->ad_cpm, adv->price());
            if (accelerate_flag) {
                accelerate_i += 1;
                CDEBUG_LOG("besas: accelerate_flag[%u] accelerate_i[%u]", accelerate_flag, accelerate_i);
            }
        }
    }
    advlist->sort(adcpm_compare);
    return 0;
}

int bes_adx_strategy_control_v3(QueryContext* q_ctx, adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    // common data
    double bes_adcpm_min_ratio = td.bes_adcpm_min_ratio;
    double bes_adcpm_max_ratio = td.bes_adcpm_max_ratio;

     /*** 1.find top1 adv***/
    advt_data_t* adv_top1 = NULL;
    adv_top1 = find_top_adv(advlist);
    
    // 如果广告为空，直接return，否则计算price和ad_cpm
    if(!calc_bes_adcpm(adv_top1))  return 0;

    double target_ratio = adv_top1->bes_adx_target_ratio;
    uint64_t cur_price = adv_top1->price;
    uint64_t cur_adcpm = adv_top1->ad_cpm;
    uint64_t cur_cpm = 0;
    if (adv_top1->ad_cpm_ratio > 0) {
        cur_cpm = (uint64_t)(cur_adcpm / adv_top1->ad_cpm_ratio);
    }
    uint32_t cur_ocpc_bid = adv_top1->ocpc_bid;
    CDEBUG_LOG("bes_adx_strategy_control_v3 top1 adv userid[%lu], price[%lu], cpm[%lu], ad_cpm[%lu], ocpc_bid[%u]",
            adv_top1->user_id, cur_price, cur_cpm, cur_adcpm, cur_ocpc_bid);

    if (cur_adcpm == 0 || cur_cpm == 0) {
        CDEBUG_LOG("cur_adcpm or cur_cpm is zero!");
        return 0;
    }

    /*** 2. search optimal adcpm ***/
    uint32_t bes_adx_adcpm_bucket_size = adv_top1->adx_adcpm_bucket_list.size();
    if (bes_adx_adcpm_bucket_size == 0) {
        CDEBUG_LOG("bes_adx_adcpm_bucket_size is zero!");
        return 0;
    }

    uint32_t find_bucket = 0;
    uint64_t cur_left_adcpm = 0;
    uint64_t cur_right_adcpm = 0;
    uint64_t cur_sprice = 0;
    uint32_t cur_ctr_buc = 0;
    uint32_t cur_cvr_buc = 0;
    double cur_win_ratio = 0.0;
    for (uint32_t i = 0; i < bes_adx_adcpm_bucket_size; ++i) {
        cur_left_adcpm = 1000 * adv_top1->adx_adcpm_bucket_list[i].left_adcpm;
        cur_right_adcpm = 1000 * adv_top1->adx_adcpm_bucket_list[i].right_adcpm;
        if (cur_left_adcpm <= cur_adcpm && cur_adcpm <= cur_right_adcpm) {
            find_bucket = 1;
            cur_sprice = 1000 * adv_top1->adx_adcpm_bucket_list[i].sprice_buc;
            cur_ctr_buc = adv_top1->adx_adcpm_bucket_list[i].ctr_buc;
            cur_cvr_buc = adv_top1->adx_adcpm_bucket_list[i].cvr_buc;
            cur_win_ratio = adv_top1->adx_adcpm_bucket_list[i].win_ratio_buc;
            cur_win_ratio = cur_win_ratio <= 1.0 ? cur_win_ratio : 1.0;
            
            CDEBUG_LOG("bes_adx_adcpm_strategy_dict find bucket, userid[%lu], adcpm[%lu], left_adcpm[%lu], "
                    "right_adcpm[%lu], cur_sprice[%lu], cur_ctr_buc[%u], cur_cvr_buc[%u], cur_win_ratio[%.2f]", 
                    adv_top1->user_id, cur_adcpm, cur_left_adcpm, cur_right_adcpm, cur_sprice, \
                    cur_ctr_buc, cur_cvr_buc, cur_win_ratio);
            break;
        }
    }
    adv_top1->adx_adcpm_info.appendf("_%u", find_bucket);
    // 只对落入设置的分桶的报价进行优化
    if (!find_bucket) {
        CDEBUG_LOG("bes_adx_adcpm_strategy_dict cannot find bucket");
        return 0;
    }

    double cur_income = (double) cur_cpm * cur_win_ratio;
    double cur_outcome = (double) cur_sprice * cur_win_ratio;
    double cur_tac = std::numeric_limits<double>::max();
    if (cur_income > 0) {
        cur_tac = cur_outcome / cur_income;
    }
    double cur_ocpc_income = (double) cur_ocpc_bid * cur_ctr_buc / Q_FACTOR * cur_cvr_buc * cur_win_ratio;

    double max_ocpc_index = cur_ocpc_income - cur_outcome;
    // 若选择v2版，则只调整ocpc_income - outcome >= 0的广告
    if (g_switches_on(adx_ocpc_idx_v2)) {
        max_ocpc_index = (max_ocpc_index >= 0 && cur_tac > 0) ? (max_ocpc_index/cur_tac) : 0;
    } 

    adv_top1->adx_adcpm_info.appendf("_%lu_%u_%lu_%lu_%u_%u_%.2f_%.2f_%.2f_%.2f_%.2f", cur_price, cur_ocpc_bid, \
            cur_adcpm, cur_sprice, cur_ctr_buc, cur_cvr_buc, cur_win_ratio, cur_income, \
            cur_outcome, cur_ocpc_income, max_ocpc_index);

    uint32_t hit_flag = 0;
    uint64_t optimal_adcpm = 0;
    uint32_t optimal_ctr_buc = 0;
    uint32_t optimal_cvr_buc = 0;
    double optimal_win_ratio = 0.0;
    double optimal_income = 0.0;
    double optimal_outcome = 0.0;
    double optimal_ocpc_income = 0.0;

    uint64_t new_left_adcpm = 0;
    uint64_t new_right_adcpm = 0;
    uint64_t new_adcpm = 0;
    uint64_t new_sprice = 0;
    uint32_t new_ctr_buc = 0;
    uint32_t new_cvr_buc = 0;
    double new_win_ratio = 0.0;
    double new_income = 0.0;
    double new_outcome = 0.0;

    double new_ocpc_income = 0.0;
    double new_ocpc_index = 0.0;
    for (uint32_t i = 0; i < bes_adx_adcpm_bucket_size; ++i) {
        new_left_adcpm = 1000 * adv_top1->adx_adcpm_bucket_list[i].left_adcpm;
        new_right_adcpm = 1000 * adv_top1->adx_adcpm_bucket_list[i].right_adcpm;
        new_adcpm = (uint64_t)((new_left_adcpm + new_right_adcpm) / 2);
        if ((new_adcpm < (cur_adcpm * bes_adcpm_min_ratio)) || (new_adcpm > (cur_adcpm * bes_adcpm_max_ratio))) {
            CDEBUG_LOG("new_adcpm[%lu] exceed the limit of cur_adcpm[%lu]", new_adcpm, cur_adcpm);
            continue;
        }
        new_sprice = 1000 * adv_top1->adx_adcpm_bucket_list[i].sprice_buc;
        new_ctr_buc = adv_top1->adx_adcpm_bucket_list[i].ctr_buc;
        new_cvr_buc = adv_top1->adx_adcpm_bucket_list[i].cvr_buc;
        new_win_ratio = adv_top1->adx_adcpm_bucket_list[i].win_ratio_buc;
        new_win_ratio = new_win_ratio <= 1.0 ? new_win_ratio : 1.0;

        new_income = (double) cur_price * new_ctr_buc * new_win_ratio;
        new_outcome = (double) new_sprice * new_win_ratio;
        double new_tac = std::numeric_limits<double>::max();
        if (new_income > 0) {
            new_tac = new_outcome / new_income;
        }
        new_ocpc_income = (double) cur_ocpc_bid * new_ctr_buc / Q_FACTOR * new_cvr_buc * new_win_ratio;
        if (g_switches_on(adx_ocpc_idx_v2)) {
            new_ocpc_index = (new_tac > 0) ? ((new_ocpc_income - new_outcome) / new_tac) : 0.0;
        } else {
            new_ocpc_index = new_ocpc_income - new_outcome;
        }

        // 分桶优化的调整条件，转化收益最大
        if (new_tac < target_ratio && new_ocpc_index > max_ocpc_index) {
            max_ocpc_index = new_ocpc_index;
            optimal_adcpm = new_adcpm;
            optimal_ctr_buc = new_ctr_buc;
            optimal_cvr_buc = new_cvr_buc;
            optimal_win_ratio = new_win_ratio;
            optimal_income = new_income;
            optimal_outcome = new_outcome;
            optimal_ocpc_income = new_ocpc_income;

            hit_flag = 1;
            CDEBUG_LOG("bes_adx_strategy_control_v3 adjust adcpm[%lu] to optimal_adcpm[%lu], max_ocpc_index[%.2f]", 
                    cur_adcpm, optimal_adcpm, max_ocpc_index);
        }
    }
    
    adv_top1->adx_adcpm_info.appendf("_%u", hit_flag);
    double adjust_ratio = 1.0;
    if (hit_flag) {
        adjust_ratio = (double) optimal_adcpm / cur_adcpm;
        adv_top1->ad_cpm_ratio = adv_top1->ad_cpm_ratio * adjust_ratio;
        CDEBUG_LOG("bes_adx_strategy_control_v3 adjust adcpm[%lu] final to optimal_adcpm[%lu], ad_cpm_ratio[%.2f]",
                cur_adcpm, optimal_adcpm, adv_top1->ad_cpm_ratio());
        adv_top1->adx_adcpm_info.appendf("_%lu_%u_%u_%.2f_%.2f_%.2f_%.2f_%.2f", optimal_adcpm, optimal_ctr_buc, optimal_cvr_buc, optimal_win_ratio, optimal_income, optimal_outcome, optimal_ocpc_income, max_ocpc_index);
    }
    adv_top1->adx_adcpm_info.appendf("_%.2f", adjust_ratio);
    return 0;
}


int bes_adx_strategy_control_v2(QueryContext* q_ctx, adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    ThreadData& td = TD(q_ctx);

    // common data
    uint64_t adx_min_cpm = 1000 * td.aspreq_data.expected_min_cpm;
    double target_ratio = td.bes_adcpm_target_ratio;
    double bes_adcpm_min_ratio = td.bes_adcpm_min_ratio;
    double bes_adcpm_max_ratio = td.bes_adcpm_max_ratio;
    
    /*** 1.find top1 adv***/
    advt_data_t* adv_top1 = NULL;
    adv_top1 = find_top_adv(advlist);
    
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return 0;
    }

    uint64_t cpm = 0;
    uint64_t adcpm = 0;
    if (adv_top1->bid_type != CPM_BID_TYPE) {
        cpm = (uint64_t)(adv_top1->price * adv_top1->ctrq);
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * adv_top1->ctrq);
    } else {
        cpm = (uint64_t)(adv_top1->price * (Q_FACTOR / 1000));
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * (Q_FACTOR / 1000));
    }
    CDEBUG_LOG("bes_adx_strategy_control top1 adv cpm[%lu] and adcpm[%lu] ad_cpm_ratio[%.2f]",
            cpm, adcpm, adv_top1->ad_cpm_ratio());

    if (adcpm == 0 || cpm == 0) {
        CDEBUG_LOG("adcpm or cpm is zero!");
        return 0;
    }

    /*** 2.search max adcpm with limit***/
    int bes_adcpm_bucket_size = td._adcpm_bucket_list.size();
    if (bes_adcpm_bucket_size == 0) {
        CDEBUG_LOG("bes_adcpm_bucket_size is zero!");
        return 0;
    }

    uint64_t ext_ad_cpm = adcpm;

    bool find_adcpm_bucket = false;
    uint64_t current_sprice = 0;
    double current_win_ratio = 0.0;
    uint64_t current_min_adcpm = 0;
    uint64_t current_max_adcpm = 0;
    for (uint32_t i = 0; i < bes_adcpm_bucket_size; ++i) {
        current_min_adcpm = 1000 * td._adcpm_bucket_list[i].adcpm_min;
        current_max_adcpm = 1000 * td._adcpm_bucket_list[i].adcpm_max;
        if (current_min_adcpm <= adcpm && adcpm <= current_max_adcpm) {
            find_adcpm_bucket = true;
            current_sprice = td._adcpm_bucket_list[i].sprice * 1000;
            current_win_ratio = td._adcpm_bucket_list[i].win_ratio;
            current_win_ratio = current_win_ratio <= 1.0 ? current_win_ratio : 1.0;
            break;
        }
    }
    
    // do not adjust adcpm
    if (!find_adcpm_bucket) {
        CDEBUG_LOG("bes_adcpm_strategy cannot find adcpm bucket");
        return 0;
    } else {
        CDEBUG_LOG("find current_bucket, adcpm[%lu], current_min_adcpm[%lu], current_max_adcpm[%lu], "
                "current_sprice[%lu], current_win_ratio[%lf]",  adcpm, current_min_adcpm, 
                current_max_adcpm, current_sprice, current_win_ratio);
    }
    
    double current_income = (double) cpm * current_win_ratio;
    double current_outcome = (double) current_sprice * current_win_ratio;
     
    bool hit_flag = false;
    double max_income = 0.0;
    uint64_t max_income_adcpm = 0;
    double min_ratio = target_ratio;
    for (uint32_t i = 0; i < bes_adcpm_bucket_size; ++i) {
        uint64_t min_adcpm = 1000 * td._adcpm_bucket_list[i].adcpm_min;
        uint64_t max_adcpm = 1000 * td._adcpm_bucket_list[i].adcpm_max;
        
        uint64_t ext_ad_cpm = (min_adcpm + max_adcpm) / 2;
        if (g_switches_on(is_bes_adcpm_max)) {
            ext_ad_cpm =  max_adcpm;
        }
        CDEBUG_LOG("check bucket adcpm[%lu], min_adcpm[%lu], max_adcpm[%lu]",
                adcpm, min_adcpm, max_adcpm);
       
        if ((ext_ad_cpm > adcpm * bes_adcpm_max_ratio) || (ext_ad_cpm < adcpm * bes_adcpm_min_ratio)) {
            CDEBUG_LOG("bucket out of range adcpm[%lu], min_ratio[%lf], max_ratio[%lf], min_adcpm[%lu], max_adcpm[%lu],",
                    adcpm, bes_adcpm_min_ratio, bes_adcpm_max_ratio, min_adcpm, max_adcpm);
            continue;    
        }
        
        uint64_t sprice = 1000 * td._adcpm_bucket_list[i].sprice;
        double win_ratio = td._adcpm_bucket_list[i].win_ratio;
        win_ratio = win_ratio <= 1.0 ? win_ratio : 1.0;
       
        double new_income = (double) cpm * win_ratio;
        double new_outcome = (double) sprice * win_ratio;
        
        double income_diff = new_income - current_income;
        double outcome_diff = new_outcome - current_outcome;
        
        if (abs(income_diff) < EPS) {
            CDEBUG_LOG("bucket zero income_diff adcpm[%lu],  min_adcpm[%lu], max_adcpm[%lu],",
                    adcpm, min_adcpm, max_adcpm);
            continue;    
        }
        
        double ratio = outcome_diff / income_diff;

        CDEBUG_LOG("bes_adcpm_strategy adcpm[%lu], current_sprice[%lu], current_income[%lf],"
                " current_outcome[%lf], current_winratio[%lf], new_adcpm[%lu], "
                "new_sprice[%lu], new_income[%lf], new_outcome[%lf], new_winratio[%lf], "
                "ratio[%lf], target_ratio[%lf]", adcpm, current_sprice, current_income, 
                current_outcome, current_win_ratio, ext_ad_cpm, sprice, 
                new_income, new_outcome, win_ratio, ratio, target_ratio);
        if (ext_ad_cpm > adcpm && new_income > current_income 
                && ratio < target_ratio && new_income > max_income) { 
            // upper adcpm, get better charge, controled by target_ratio
            max_income = new_income;
            max_income_adcpm = ext_ad_cpm;
            hit_flag = true;
            CDEBUG_LOG("bes_adcpm_strategy adjust adcpm[%lu] up to ext_ad_cpm[%lu], ratio[%.2f], "
                    "target_ratio[%.2f]", adcpm, ext_ad_cpm, ratio, target_ratio);
        } else if (ext_ad_cpm < adcpm && new_income < current_income
                && ratio > target_ratio && new_income > max_income) {
            // lower adcpm, get better sprice ratio
            max_income = new_income;
            max_income_adcpm = ext_ad_cpm;
            hit_flag = true;
            CDEBUG_LOG("bes_adcpm_strategy adjust adcpm[%lu] down to ext_ad_cpm[%lu], ratio[%.2f], "
                    "target_ratio[%.2f]", adcpm, ext_ad_cpm, ratio, target_ratio);
        }
    }

    if (hit_flag) {
        adv_top1->bes_adx_strategy_ratio = (double) max_income_adcpm / (double) adcpm;
        adv_top1->ad_cpm_ratio = adv_top1->ad_cpm_ratio * adv_top1->bes_adx_strategy_ratio;
        CDEBUG_LOG("bes_adcpm_strategy adjust adv adcpm[%lu] final to max_income_adcpm[%lu], "
                "ad_cpm_ratio[%.2f]", adcpm, max_income_adcpm, adv_top1->ad_cpm_ratio());
    }
    return 0;
}

int bes_adx_strategy_control(QueryContext* q_ctx, adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    ThreadData& td = TD(q_ctx);

    // common data
    uint64_t adx_min_cpm = 1000 * td.aspreq_data.expected_min_cpm;
    double target_ratio = td.bes_adcpm_target_ratio;
    double bes_adcpm_min_ratio = td.bes_adcpm_min_ratio;
    double bes_adcpm_max_ratio = td.bes_adcpm_max_ratio;
    
    /*** 1.find top1 adv***/
    advt_data_t* adv_top1 = NULL;
    adv_top1 = find_top_adv(advlist);
    
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return 0;
    }

    uint64_t cpm = 0;
    uint64_t adcpm = 0;
    if (adv_top1->bid_type != CPM_BID_TYPE) {
        cpm = (uint64_t)(adv_top1->price * adv_top1->ctrq);
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * adv_top1->ctrq);
    } else {
        cpm = (uint64_t)(adv_top1->price * (Q_FACTOR / 1000));
        adcpm = (uint64_t)(adv_top1->ad_cpm_ratio * adv_top1->price * (Q_FACTOR / 1000));
    }
    CDEBUG_LOG("bes_adx_strategy_control top1 adv cpm[%lu] and adcpm[%lu] ad_cpm_ratio[%.2f]",
            cpm, adcpm, adv_top1->ad_cpm_ratio());

    if (adcpm == 0 || cpm == 0) {
        CDEBUG_LOG("adcpm or cpm is zero!");
        return 0;
    }

    /*** 2.search max adcpm with limit***/
    int bes_adcpm_bucket_size = td._adcpm_bucket_list.size();
    if (bes_adcpm_bucket_size == 0) {
        CDEBUG_LOG("bes_adcpm_bucket_size is zero!");
        return 0;
    }

    uint64_t ext_ad_cpm = adcpm;

    bool hit_flag = false;    
    for (uint32_t i = 0; i < bes_adcpm_bucket_size; ++i) {
        uint64_t min_adcpm = td._adcpm_bucket_list[i].adcpm_min;
        uint64_t max_adcpm = td._adcpm_bucket_list[i].adcpm_max;
        uint64_t sprice = td._adcpm_bucket_list[i].sprice;
        double win_ratio = td._adcpm_bucket_list[i].win_ratio;

        double ratio = (double)sprice * 1000.0 / (double)cpm;
        if (ratio <= target_ratio) {
            hit_flag = true;
            CDEBUG_LOG("bes_adx_strategy_control find mincpm[%lu] maxcpm[%lu] sprice[%lu], "
                    "ratio[%.2f] <= target_ratio[%.2f]", min_adcpm, max_adcpm, sprice, ratio, target_ratio);
            ext_ad_cpm = 1000 * (min_adcpm + max_adcpm) / 2;
            CDEBUG_LOG("bes_adcpm_strategy use medium ext_ad_cpm[%lu]", ext_ad_cpm);
            if (g_switches_on(is_bes_adcpm_max)) {
                ext_ad_cpm = 1000 * max_adcpm;
                CDEBUG_LOG("bes_adcpm_strategy use max ext_ad_cpm[%lu]", ext_ad_cpm);
            }
        } else {
            //bes_adx_strategy_control find ok bucket;
            break;
        }
    }

    if (hit_flag) {
        adv_top1->bes_adx_strategy_ratio = (double)ext_ad_cpm / (double)adcpm;
        CDEBUG_LOG("before bes_adcpm_strategy bes_adx_strategy_ratio[%.2f]", adv_top1->bes_adx_strategy_ratio);
        adv_top1->bes_adx_strategy_ratio = std::min(static_cast<double>(adv_top1->bes_adx_strategy_ratio), bes_adcpm_max_ratio);
        adv_top1->bes_adx_strategy_ratio = std::max(static_cast<double>(adv_top1->bes_adx_strategy_ratio), bes_adcpm_min_ratio);
        CDEBUG_LOG("after bes_adcpm_strategy bes_adx_strategy_ratio[%.2f]", adv_top1->bes_adx_strategy_ratio);
        
        adv_top1->ad_cpm_ratio = adv_top1->ad_cpm_ratio * adv_top1->bes_adx_strategy_ratio;
        CDEBUG_LOG("bes_adcpm_strategy adjust adv adcpm[%lu] up to ext_ad_cpm[%lu], ad_cpm_ratio[%.2f]", adcpm, 
                    ext_ad_cpm, adv_top1->ad_cpm_ratio());
    }
    return 0;
}

int bes_adcpm_strategy_all(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    
    // adx flow strategy
    if (g_switches_on(enable_bes_adx_strategy_control)) {
        if (td._is_adcpm_strategy_tu && td.bes_adcpm_flow_type == BES_FLOW_MINCPM_ADX) {
            if (g_switches_on(bes_adx_strategy_control_v3)) {
                bes_adx_strategy_control_v3(q_ctx, advlist);
            } else if (g_switches_on(bes_adx_strategy_control_v2)) {
                bes_adx_strategy_control_v2(q_ctx, advlist);
            } else {
                bes_adx_strategy_control(q_ctx, advlist);
            }
        }
    }

    return 0;
}

char APPSID_CROWD_ADCPM_MODE[] = "appsid_crowd_adcpm_mode";
char BUY_SELL_CUST_TAG[] = "buy_sell_cust_tag";
char APPSID_CROWD_ADCPM_NEW[] = "appsid_crowd_adcpm_new";
int appsid_crowd_adcpm_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("appsid_crowd_adcpm_support");

    static const uint32_t FTYPE_FOR_ALL = 65535;

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint64_t max_adcpm = PD()->global_params_conf->max_adcpm();

    if (td.cvt_crowd <= CROWD_TAG_THR) {
        CDEBUG_LOG("skip appsid_crowd_adcpm_support");
        return 0;
    }

    bool return_flag = false;
    uint32_t mode = 0; // 高报模式的bitmap
    uint64_t t_adcpm = 0; // 对应媒体的目标adcpm
    uint64_t t_max_adcpm = 0; // 最大adcpm
    auto *adv_top1 = find_top_adv(advlist);
    adv_list_t adv_top1_list("adv_top1_list");

    if (g_switches_on(buy_sell_update_v7)) {
        if (adv_top1 == nullptr) {
            CDEBUG_LOG("empty advlist");
            return 0;
        } else {
            adv_top1_list.insert_adv(adv_top1);
            advlist = &adv_top1_list;
            CDEBUG_LOG("replace advlist with adv_top1_list");
        }
    }

    // 获取最大报价
    std::tuple<uint32_t, const char*, const char*> keys0[] = {
        {cmatch, app_sid, tu},
        {cmatch, app_sid, "*"},
        {cmatch, "*", "*"},
        {0, "*", "*"},
    };

    if (AppsidCrowdAdcpmMode::seek_any(keys0, [&t_adcpm, &mode, &t_max_adcpm](const auto* item){
            t_adcpm = item->t_adcpm();
            mode = item->mode();
            if (g_switches_on(buy_sell_adcpm_protect)) {
                t_max_adcpm = item->t_max_adcpm();
            }
            return true;
        })) {
        CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] t_adcpm[%ld] mode[%d] t_max_adcpm[%lu]",
                    cmatch, app_sid, tu, t_adcpm, mode, t_max_adcpm);
    } else {
        return 0;
    }
    
    t_adcpm = std::max(t_adcpm, (aspreq_data.min_cpm + 1) * 1000);

    advlist->print_advlist("before appsid_crowd_adcpm_support");

    // 重计算adcpm & 最高价超底价跳过逻辑
    for (auto adv: *advlist) {
        if (adv == nullptr) {
            continue;
        }
        adv->ad_cpm_ratio = adv->ad_cpm_ratio < 1e-6 ? 1.0 : adv->ad_cpm_ratio;

        if (adv->bid_type != CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
        } else {
            adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
        }

        adv->buy_sell_ori_adcpm = adv->ad_cpm;

        if ((mode & ADCPM_MODE_CHECK_MAX) > 0 && adv->ad_cpm > t_adcpm) {
            // mode=1, 如果广告队列中已经有满足底价的广告，则本次请求不高报
            CDEBUG_LOG("adv[%ld] adcpm[%ld] > [%ld], whole advlist skip appsid_crowd_adcpm_support",
                    adv->idea_id, adv->ad_cpm, t_adcpm);
            return_flag = true;
        }
    }

    // 高报
    if (!return_flag && (mode & ADCPM_MODE_ENABLE_BOOST) > 0) {
        // 确定要高报的情况
        for (auto adv: *advlist) {
            if (adv == nullptr) {
                continue;
            }
            uint32_t cust_tag = 0; // 标记预算类型 以及是否被买变策略溢价过bid

            float buy_sell_adcpm_ratio = 1.0f; // adcpm_ratio
            uint64_t buy_sell_adcpm_delta = 0; // adcpm_delta
            uint64_t buy_sell_adcpm = 0; // 最终报价
            
            uint64_t adcpm_thr = 0; // 策略adcpm门槛
            uint64_t adcpm_max = max_adcpm; // 报价上限
            float max_ratio = 1.0f; // 高报系数最大值

            // userid f_type trans_type bid_flag
            std::tuple<uint32_t, uint32_t, uint32_t, uint32_t> keys1[] = {
                {adv->user_id, adv->ad_lib_src, 0, adv->bid_flag},
                {adv->user_id, FTYPE_FOR_ALL, 0, adv->bid_flag},
                {0, adv->ad_lib_src, adv->trans_type, adv->bid_flag},
                {0, FTYPE_FOR_ALL, adv->trans_type, adv->bid_flag},
                {0, adv->ad_lib_src, 0, adv->bid_flag},
                {0, FTYPE_FOR_ALL, 0, adv->bid_flag},
            };

            if (BuySellCustTag::seek_any(keys1, [&cust_tag](const auto* item){
                    cust_tag = item->tag();
                    return true;
                })) {
                CDEBUG_LOG("userid[%d] f_type[%d] trans_type[%d] bid_flag[%d] cust_tag[%d]",
                            adv->user_id, adv->ad_lib_src, adv->trans_type, adv->bid_flag, cust_tag);
            } else {
                continue;
            }

            // 还是需要拆tu高报
            // cmatch appsid tu crowd_tag cust_tag
            std::tuple<uint32_t, const char*, const char*, uint32_t, uint32_t> keys2[] = {
                {cmatch, app_sid, tu, td.cvt_crowd, cust_tag},
                {cmatch, app_sid, "*", td.cvt_crowd, cust_tag},
                {cmatch, "*", "*", td.cvt_crowd, cust_tag},
                {cmatch, app_sid, tu, 0, cust_tag},
                {cmatch, app_sid, "*", 0, cust_tag},
                {cmatch, "*", "*", 0, cust_tag},
            };

            if (AppsidCrowdAdcpmNew::seek_any(keys2, [&adcpm_thr, &buy_sell_adcpm_ratio, 
                        &buy_sell_adcpm_delta, &max_ratio](const auto* item){
                    adcpm_thr = item->adcpm_thr();
                    buy_sell_adcpm_ratio = item->adcpm_ratio();
                    buy_sell_adcpm_delta = item->adcpm_delta();
                    max_ratio = item->max_ratio();
                    return true;
                })) {
                CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] crowd_tag[%d] cust_tag[%d] "
                            "adcpm_ratio[%.2f] adcpm_delta[%ld] max_ratio[%.2f] adcpm_thr[%ld]",
                            cmatch, app_sid, tu, td.cvt_crowd(), cust_tag,
                            buy_sell_adcpm_ratio, buy_sell_adcpm_delta, max_ratio, adcpm_thr);
                // 不合理的配置 予以丢弃
                if (buy_sell_adcpm_ratio <= 0 || buy_sell_adcpm_delta > t_adcpm || max_ratio <= 1e-6) {
                    CDEBUG_LOG("unreasonable config, ratio[%.2f] delta[%ld] max_ratio[%.2f]", 
                            buy_sell_adcpm_ratio, buy_sell_adcpm_delta, max_ratio);
                    continue;
                }
                // 高报门槛
                if (adv->ad_cpm <= adcpm_thr) {
                    CDEBUG_LOG("adv[%ld] adcpm[%ld]<[%ld], skip appsid_crowd_adcpm_support",
                            adv->idea_id, adv->ad_cpm, adcpm_thr);
                    continue;
                }
                // 预估报价
                if ((mode & ADCPM_MODE_MODIFY_MAX_ADCPM) > 0) {
                    adcpm_max = min(adcpm_max, t_adcpm);
                    CDEBUG_LOG("change max adcpm from [%llu] to [%llu]", max_adcpm, adcpm_max);
                }
                
                buy_sell_adcpm = std::min(adcpm_max, 
                        static_cast<uint64_t>(adv->ad_cpm * buy_sell_adcpm_ratio + buy_sell_adcpm_delta));
                // 报价系数上限
                float final_ratio = static_cast<float>(buy_sell_adcpm) / static_cast<float>(adv->ad_cpm);
                if ((mode & ADCPM_MODE_LIMIT_MAX) > 0 && final_ratio > max_ratio) {
                    final_ratio = max_ratio;
                }
                // 最终报价
                uint64_t final_adcpm = static_cast<uint64_t>(adv->ad_cpm * final_ratio);
                CDEBUG_LOG("after appsid_crowd_adcpm_support adv[%ld] adcpm[%ld]->[%ld]",
                        adv->idea_id, adv->ad_cpm, final_adcpm);

                adv->ad_cpm_ratio *= final_ratio;
                adv->ad_cpm = final_adcpm;
            }
        }
    }

    // 改price的操作不影响adcpm的序
    if (!g_switches_on(buy_sell_update_v7) && !return_flag) {
        advlist->sort(adcpm_compare);
    }
    advlist->print_advlist("after appsid_crowd_adcpm_support");

    bool modify_price_flag = (mode & ADCPM_MODE_MODIFY_PRICE) > 0 && t_adcpm > 0;

    // 将t_adcpm 和 t_max_adcpm拆分，下压计费的时候基于t_max_adcpm下压
    if (g_switches_on(buy_sell_adcpm_protect)) {
        if ((mode & ADCPM_MODE_MODIFY_PRICE_NEW) > 0) {
            t_adcpm = max(t_max_adcpm, t_adcpm);
            modify_price_flag = t_adcpm > 0;
            CDEBUG_LOG("set new t_adcpm[%lu]", t_adcpm);
        }
    }

    // 计费下压
    if (modify_price_flag) {
        for (auto adv: *advlist) {
            uint32_t ori_bid = adv->bid;
            uint32_t ori_price = adv->price;
            uint64_t ori_adcpm = adv->ad_cpm;

            // 只对有买变溢价的账户进行计费下压
            if (adv->ad_cpm > t_adcpm && adv->bid_flag) {
                if (g_switches_on(buy_sell_adcpm_protect)) {
                    // 去掉扶持的bid
                    uint32_t bid_after_support = adv->bid > adv->buy_sell_bid_delta ? 
                                adv->bid - adv->buy_sell_bid_delta : adv->minbid;
                    // 下压后的bid
                    uint32_t bid_after_depress = adv->ctrq == 0 ? adv->minbid :
                                static_cast<uint32_t>(std::ceil((1.0 * t_adcpm / adv->ad_cpm_ratio / adv->ctrq)));

                    uint32_t new_bid = std::max({
                            adv->minbid, // minbid
                            bid_after_support, 
                            bid_after_depress, 
                            adv->bid_trace, // 无扶持的bid
                        }, std::less<uint32_t>{});

                    CDEBUG_LOG("bid list: %u %u %u %u", adv->minbid, 
                            bid_after_support, bid_after_depress, adv->bid_trace);

                    if (new_bid < adv->bid) {
                        // 这里不用考虑符号问题
                        // new_bid >= int(bid - buy_sell_bid_delta) -> buy_sell_bid_delta >= bid - new_bid
                        adv->buy_sell_bid_delta -= adv->bid - new_bid;
                    }
                    CDEBUG_LOG("bid[%u] new_bid[%u] bid_delta[%u]",
                            adv->bid(), new_bid, adv->buy_sell_bid_delta);
                   
                    adv->bid = min(new_bid, adv->bid);
                    // 不再重新计算multarget_pricesort_score，保证广告的序

                } else {
                    // 下压bid使得 bid = adcpm / ctrq + 1
                    uint32_t new_bid = std::max(adv->minbid, adv->ctrq > 0 ? static_cast<uint32_t>(1.0 * t_adcpm
                            / adv->ad_cpm_ratio / adv->ctrq) : adv->bid);

                    adv->bid = min(new_bid + 1, adv->bid);
                    adv->ad_cpm = t_adcpm;
                }
                

                if (adv->bid_type != CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    adv->price = min(adv->bid, adv->price);
                } else {
                    adv->price = min(adv->price, adv->ctrq > 0 ? 
                        static_cast<uint32_t>(adv->bid * adv->ctrq / (Q_FACTOR / 1000)) : adv->price);
                }

                if (g_switches_on(buy_sell_adcpm_protect)) {
                    calc_bes_adcpm(adv);
                }

                adv->buy_sell_save_price = adv->price < ori_price ? ori_price - adv->price : 0;
                CDEBUG_LOG("adv[%u] buy_sell_save_price[%u]", adv->user_id, adv->buy_sell_save_price);

            }
            if (!g_switches_on(buy_sell_adcpm_protect)) {
                adv->buy_sell_bid_delta = adv->bid > adv->buy_sell_ori_bid ?
                            adv->bid - adv->buy_sell_ori_bid : 0;
            }
            adv->buy_sell_adcpm_delta = adv->ad_cpm > adv->buy_sell_ori_adcpm ?
                        adv->ad_cpm - adv->buy_sell_ori_adcpm : 0;

            CDEBUG_LOG("after modify price adv[%ld] "
                    "bid[%u]->[%u]->[%u] price[%u]->[%u] adcpm[%ld]->[%ld]->[%ld] "
                    "bid_delta[%u] adcpm_delta[%ld]",
                    adv->idea_id, 
                    adv->buy_sell_ori_bid, ori_bid, adv->bid(), 
                    ori_price, adv->price(), 
                    adv->buy_sell_ori_adcpm, ori_adcpm, adv->ad_cpm,
                    adv->buy_sell_bid_delta, adv->buy_sell_adcpm_delta);
        }
    } else {
        if (g_switches_on(buy_sell_update_v7)) {
            adv_top1->buy_sell_bid_delta = adv_top1->bid > adv_top1->buy_sell_ori_bid ?
                        adv_top1->bid - adv_top1->buy_sell_ori_bid : 0;
            adv_top1->buy_sell_adcpm_delta = adv_top1->ad_cpm > adv_top1->buy_sell_ori_adcpm ?
                        adv_top1->ad_cpm - adv_top1->buy_sell_ori_adcpm : 0;
            CDEBUG_LOG("buy_sell_bid_delta[%d] buy_sell_adcpm_delta[%llu]",
                    adv_top1->buy_sell_bid_delta, adv_top1->buy_sell_adcpm_delta);
        }
    }
    return 0;
}

char BES_JINRONG_ADCPM_LIMIT_DICT[] = "bes_jinrong_adcpm_limit_dict";
int bes_jinrong_adcpm_limit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    
    CDEBUG_LOG("bes_jinrong_adcpm_limit_start");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        uint64_t t_max_adcpm = 200000000;
        uint64_t t_min_adcpm = 0;
        bool check_flag = false;
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        uint32_t userid = adv->user_id;

        // 复用price打压的功能
        if (g_switches_on(bes_mvp_trade_new)) {
            if (adv->bes_boost_info.bes_boost_trade_target_cpm > 0) {
                check_flag = true;
                t_max_adcpm = adv->bes_boost_info.bes_boost_trade_target_cpm;
            }
        }

        std::tuple<uint32_t, const uint32_t, const char*, const char*> keys[] = 
        {
            {userid, cmatch, app_sid, tu},
            {userid, cmatch, app_sid, "*"},
            {userid, cmatch, "*", "*"},
        };
        if (BesJinrongAdcpmLimitDict::seek_any(keys, [&](const auto* item) {
            if (g_switches_on(bes_mvp_trade_new) && check_flag) {
                t_max_adcpm = std::min(t_max_adcpm, item->max_adcpm());
            } else {
                t_max_adcpm = item->max_adcpm();
            }
            
            t_min_adcpm = item->min_adcpm();
            return true;
        })) {
            CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] t_max_adcpm[%ld] t_min_adcpm[%ld]",
                userid, cmatch, app_sid, tu, t_max_adcpm, t_min_adcpm);
        } else {
            CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] not hit jinrong_adcpm_limit_dict",
                userid, cmatch, app_sid, tu);

            if (g_switches_on(bes_mvp_trade_new) && check_flag) {
                CDEBUG_LOG("trade boost set max_adcpm[%llu]", t_max_adcpm);
            } else {
                continue;
            }
        }
        // 计算报价
        if (!calc_bes_adcpm(adv)) {
            return 0;
        }
        // 小于最低adcpm,此次广告不参竞
        if (adv->ad_cpm < t_min_adcpm) {
            DEBUG_RECORD_DELETED_ADV(adv,"bes_jinrong_adcpm_limit");
            RECORD_ADV_MONITOR(q_ctx, adv, JINRONG_ADCPM_MIN_FLT_NUM, -1);
            advlist->delete_adv_new(iter, JINRONG_ADCPM_MIN_FLT_NUM);
            CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] adcpm[%ld] filter by jinrong_adcpm_min",
                userid, cmatch, app_sid, tu, adv->ad_cpm);
            continue;
        }
        uint64_t ori_adcpm = adv->ad_cpm;
        // 大于最大adcpm,price打折
        if (adv->ad_cpm > t_max_adcpm && adv->ad_cpm > 0) {
            float t_price_ratio = (static_cast<float>(t_max_adcpm)) / (static_cast<float>(adv->ad_cpm));

            if (g_switches_on(bes_mvp_trade_fix)) {
                // 均匀下压price & adcpm
                CDEBUG_LOG("before adjust price[%u] adcpm_ratio[%.2f]", 
                        adv->price(), adv->ad_cpm_ratio());
                double sqrt_ratio = std::sqrt(static_cast<double>(t_price_ratio));
                adv->price = std::ceil(adv->price * sqrt_ratio);
                adv->ad_cpm_ratio *= sqrt_ratio;
                CDEBUG_LOG("after adjust price[%u] adcpm_ratio[%.2f]", 
                        adv->price(), adv->ad_cpm_ratio());
            } else {
                adv->price = static_cast<uint32_t>(adv->price * t_price_ratio);
            }

            // price 打折后重新计算报价
            if (!calc_bes_adcpm(adv))  return 0;
            CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] adcpm_before[%ld] adcpm_after[%ld]",
                userid, cmatch, app_sid, tu, ori_adcpm, adv->ad_cpm); 
        }
    }
    advlist->compact_list();
    return 0;
}

char BES_MVP_TADCPM[] = "bes_mvp_tadcpm";
int bes_extra_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);

    if (!td._bes_pv_need_top_support) {
        CDEBUG_LOG("bes pv no need top support !!!");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            return -1;
        }

        if (g_switches_on(skip_trade_adcpm_support) && 
            ((adv->retreat_trade_adcpm_support & MVP_TOP1_SUPPORT_STRA) > 0)) {
            CDEBUG_LOG("adv[%llu] mvp_top1 stra retreat_trade_adcpm_support[%d], "
                "skip adcpm support", adv->user_id, adv->retreat_trade_adcpm_support);
            continue;
        }

        // 针对OCPM广告不作用ad_cpm_ratio的调整(废弃)
        if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) &&
                g_switches_on(bes_ocpc_to_ocpm_v1) && 
                adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                adv->charge_mode == 4) {
            CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], ocpm adv pass bes_extra_support ...",
                    adv->idea_id, adv->ocpm_level, adv->charge_mode);
            continue;
        }

        // 统一修改ad_cpm计算逻辑
        if (g_switches_on(bes_ocpc_to_ocpm_v5)) {
            // 如果广告为空，直接return, 否则会计算ad_cpm
            if (!calc_bes_adcpm(adv))  return -1;
        } else {
            // 1. calc ori_adcpm
            if (adv->bid_type != CPM_BID_TYPE) {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * adv->ctrq);
            } else {
                adv->ad_cpm = (uint64_t)(adv->ad_cpm_ratio * adv->price * (Q_FACTOR / 1000));
            }
            CDEBUG_LOG("after calc adv[%llu] ad_cpm[%llu]", adv->idea_id, adv->ad_cpm);
        }
        
        // 针对七猫进行探量扶持，后续统一框架会重新整理
        if (g_switches_on(bes_qimao_boost)) {
            if ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT)) > 0) {
                
                const uint32_t& comp_adcpm = td.aspreq_data.comp_price;
                if (((adv->ad_cpm * adv->bes_boost_info.ad_cpm_top_thr_ratio) > (comp_adcpm * 1000)) && 
                        (adv->ad_cpm < (comp_adcpm * 1000))) {
                    adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_QIMAO_BIT] =
                        (comp_adcpm*1000 - adv->ad_cpm);
                    adv->bes_boost_info.bes_boost_extra_cpm_delta += (comp_adcpm*1000 - adv->ad_cpm);
                    CDEBUG_LOG("adv[%llu]+cust_id[%lu]+mining_type[%u]:" 
                            "bes_boost_extra_cpm_delta[%llu], bes_qimao_boost is supported.",
                            adv->idea_id, adv->user_id, adv->mining_type,
                            adv->bes_boost_info.bes_boost_extra_cpm_delta);
                } else {
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_QIMAO;
                    const uint32_t boost_type_bit = BES_BOOST_QIMAO_BIT;
                    bes_boost_data_init(*adv, boost_type_bit, boost_exit_status);
                    CDEBUG_LOG("adv[%llu]+cust_id[%lu]+mining_type[%u]: bes_qimao_boost isn't supported.",
                            adv->idea_id, adv->user_id, adv->mining_type);
                }
            }
        }

        // 2. calc boost_adcpm
        if (adv->bes_boost_info.ad_cpm_top_thr_ratio > 1.0 && adv->ad_cpm > 0) {
            // ratio扶持
            if (g_switches_on(bes_mvp_trade_new) && adv->bes_boost_info.bes_boost_extra_cpm_ratio > 1e-6) {
                adv->boost_top_ad_cpm = std::min(static_cast<uint64_t>(adv->ad_cpm * adv->bes_boost_info.ad_cpm_top_thr_ratio), 
                        static_cast<uint64_t>(adv->ad_cpm * adv->bes_boost_info.bes_boost_extra_cpm_ratio + 
                                adv->bes_boost_info.bes_boost_extra_cpm_delta));
            } else {
                adv->boost_top_ad_cpm = std::min(static_cast<uint64_t>(adv->ad_cpm * adv->bes_boost_info.ad_cpm_top_thr_ratio), 
                        adv->ad_cpm + adv->bes_boost_info.bes_boost_extra_cpm_delta);
            }
            adv->boost_top_ad_cpm_ratio = (static_cast<float>(adv->boost_top_ad_cpm)) / (static_cast<float>(adv->ad_cpm));
            CDEBUG_LOG("before adv[%llu] boost_top_ad_cpm[%llu] ad_cpm_ratio[%.2f] boost_top_ad_cpm_ratio[%.2f]",
                    adv->idea_id, adv->boost_top_ad_cpm, adv->ad_cpm_ratio(), adv->boost_top_ad_cpm_ratio);

            adv->ad_cpm_ratio *= adv->boost_top_ad_cpm_ratio;
            adv->ad_cpm = adv->boost_top_ad_cpm;
        } else {
            adv->boost_top_ad_cpm = adv->ad_cpm;
        }
        CDEBUG_LOG("after adv[%llu] boost_top_ad_cpm[%llu] ad_cpm_ratio[%.2f] boost_top_ad_cpm_ratio[%.2f]",
                adv->idea_id, adv->boost_top_ad_cpm, adv->ad_cpm_ratio(), adv->boost_top_ad_cpm_ratio);

        if (g_switches_on(buy_sell_mvp_tadcpm)) {
            if (adv->bes_mvp_tadcpm_ptr != nullptr) {
                CDEBUG_LOG("adv[%u] price[%u] adcpm[%llu] cpm_thr[%llu] tadcpm[%llu]",
                        adv->user_id, adv->price(), adv->ad_cpm, 
                        adv->bes_mvp_tadcpm_ptr->cpm_thr(),
                        adv->bes_mvp_tadcpm_ptr->tadcpm());

                if (adv->price > 0 && adv->ad_cpm > adv->bes_mvp_tadcpm_ptr->cpm_thr()
                        && adv->ad_cpm < adv->bes_mvp_tadcpm_ptr->tadcpm()) {

                    uint32_t ori_price = adv->price;
                    double adjust_adcpm_ratio = 1.0;

                    CDEBUG_LOG("before buy_sell_mvp_tadcpm: adv[%u] price[%u] adcpm[%llu] adcpm_ratio[%.2f]",
                            adv->user_id, ori_price, adv->ad_cpm, adv->ad_cpm_ratio());

                    double t_adcpm_ratio = (static_cast<double>(adv->bes_mvp_tadcpm_ptr->tadcpm())) / adv->ad_cpm;

                    double allocate_ratio = adv->bes_mvp_tadcpm_ptr->allocate_ratio(); // 基于allocate判断price和adcpm承担的扶持部分

                    if (allocate_ratio <= 0) {
                        if (adv->bes_mvp_tadcpm_ptr->max_cpm_ratio() > 0) {
                            t_adcpm_ratio = min(t_adcpm_ratio, adv->bes_mvp_tadcpm_ptr->max_cpm_ratio());
                        }

                        adv->ad_cpm_ratio *= t_adcpm_ratio;
                    } else if (allocate_ratio >= 1) {
                        adv->price = std::ceil(adv->price * t_adcpm_ratio);

                        if (g_switches_on(bes_mvp_tadcpm_modify_sort_score)) {
                            t_adcpm_ratio = 1;
                        }
                    } else {
                        double ln_delta_ratio = std::log(t_adcpm_ratio);
                        double ln_bid_ratio = ln_delta_ratio * allocate_ratio;

                        double r_bid_ratio = std::exp(ln_bid_ratio);
                        double r_adcpm_ratio = t_adcpm_ratio / r_bid_ratio;

                        if (adv->bes_mvp_tadcpm_ptr->max_cpm_ratio() > 0) {
                            r_adcpm_ratio = min(r_adcpm_ratio, adv->bes_mvp_tadcpm_ptr->max_cpm_ratio());
                        }

                        if (g_switches_on(bes_mvp_tadcpm_modify_sort_score)) {
                            t_adcpm_ratio = r_adcpm_ratio;
                        }

                        adv->price = std::ceil(adv->price * r_bid_ratio);
                        adv->ad_cpm_ratio *= r_adcpm_ratio;
                    }

                    if (g_switches_on(bes_mvp_tadcpm_modify_sort_score)) {
                        CDEBUG_LOG("before modify userid[%u] sortq[%u] bid[%u] score[%.2f]",
                                adv->user_id, adv->pricesort_q, adv->bid(), adv->multarget_pricesort_score);
                        if (ori_price != adv->price && adv->ctrq > 0) {
                            // 对齐price和bid
                            UNIFY_PRICE_BID(adv);
                        }
                        adv->pricesort_q *= t_adcpm_ratio;
                        bes_multarget_pricesort_score(adv);
                        CDEBUG_LOG("after modify userid[%u] sortq[%u] bid[%u] score[%.2f]",
                                adv->user_id, adv->pricesort_q, adv->bid(), adv->multarget_pricesort_score);
                    }

                    calc_bes_adcpm(adv);
                    // adv->bes_boost_info.bes_boost_type |= BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_TARGET);

                    CDEBUG_LOG("after buy_sell_mvp_tadcpm: adv[%u] price[%u] adcpm[%llu] adcpm_ratio[%.2f]",
                            adv->user_id, adv->price(), adv->ad_cpm, adv->ad_cpm_ratio());
                }
            }
        }

    }

    // sort advlist by adcpm
    advlist->sort(adcpm_compare);

    return 0;
}

char ECOM_CPC_PRICE_RATIO_DICT[] = "ecom_cpc_price_ratio_dict";
int eshop_cpc_price_ratio_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
               -1, "q_ctx or advlist or params is null");
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level); 
    CDEBUG_LOG("start eshop_cpc_price_ratio_adjust src[%u]", src_id);
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        if (adv->bid_type != CPC_BID_TYPE) {
            CDEBUG_LOG("adv[%lu] not cpc, skip.", adv->unit_id);
            continue;
        }
        float price_adjust_ratio = 1.0;
        if (g_switches_on(ecom_cpc_price_ratio_limit)) {
            if (!adv->ecom_cpc_need_price_adjust || adv->price == 0) {
                continue;
            }
            float default_max_ratio = 1.0;
            float default_min_ratio = 0.0;
            price_adjust_ratio = adv->ecom_cpc_price_ratio;
            float max_price_bid_ratio = adv->ecom_cpc_max_price_bid_ratio;
            float min_price_bid_ratio = adv->ecom_cpc_min_price_bid_ratio;
            
            if (price_adjust_ratio < 1e-6) {
                CWARNING_LOG("nagative price adjust ratio[%f].", price_adjust_ratio);
                continue;
            }
            max_price_bid_ratio = std::min(max_price_bid_ratio, default_max_ratio);
            min_price_bid_ratio = std::max(min_price_bid_ratio, default_min_ratio);
            if (max_price_bid_ratio < min_price_bid_ratio) {
                CWARNING_LOG("max ratio[%f] less then min ratio[%f].", max_price_bid_ratio, min_price_bid_ratio);
                continue;
            }

            uint32_t modified_price = (price_adjust_ratio <= 1e-6) ?
                            adv->price : static_cast<uint32_t>(adv->price * price_adjust_ratio);
            uint32_t price_upper_limit = static_cast<uint32_t>(adv->bid * max_price_bid_ratio);
            uint32_t price_lower_limit = static_cast<uint32_t>(adv->bid * min_price_bid_ratio);

            // 已到达上限，不需要调整
            if (adv->price >= price_upper_limit) {
                CDEBUG_LOG("user[%lu] unit[%lu] price[%u] already greater then upper limit[%u].", 
                    adv->user_id, adv->unit_id, adv->price(), price_upper_limit);
                continue;
            }

            uint32_t ori_price = adv->price;
            // 价格低于上限时，向上调价不能超过上限
            if (modified_price > price_upper_limit) {
                price_adjust_ratio = static_cast<float>(price_upper_limit) / adv->price;
                adv->price = price_upper_limit;
            } else if (modified_price < price_lower_limit) {
                // 最终价格要高于保留价
                price_adjust_ratio = static_cast<float>(price_lower_limit) / adv->price;
                adv->price = price_lower_limit;
            } else {
                adv->price = modified_price;
            }
            CDEBUG_LOG("user[%lu] unit[%lu] modify adv price[%u][%u][%u][%u][%f].", 
                adv->user_id, adv->unit_id,
                modified_price, price_upper_limit, price_lower_limit, ori_price, price_adjust_ratio);
        } else {
            std::tuple<uint32_t, uint64_t, uint64_t> keys[] = 
                {   
                    {UNITID_DIM_NEW, adv->unit_id, src_id}, 
                    {UNITID_DIM_NEW, adv->unit_id, 0},
                    {USERID_DIM_NEW, adv->user_id, src_id},
                    {USERID_DIM_NEW, adv->user_id, 0}
                };
            if (EcomCpcPriceRatioDict::seek_any(keys, 
                [&](const auto* item){
                    price_adjust_ratio = item->price_ratio();
                    return true;
                })) {
                CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] got cpc price ratio[%f] from dict.", 
                    adv->user_id, adv->unit_id, src_id, price_adjust_ratio); 
            } else {
                CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] not in cpc ratio dict.", adv->user_id, adv->unit_id, src_id);
                continue;
            }
            uint32_t ori_price = adv->price;    
            adv->price = (price_adjust_ratio <= 1e-6) ?
                            adv->price : static_cast<uint32_t>(adv->price * price_adjust_ratio);
            CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] ori_price[%u] ratio[%f] new_price[%u].",
                adv->user_id, adv->unit_id, src_id, ori_price, price_adjust_ratio, adv->price());
        }

        adv->price_support_ratio *= price_adjust_ratio;
        if (adv->price > adv->bid) {
            adv->price = static_cast<uint32_t>(adv->bid);
            CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] use advbid[%u] as price.",
                adv->user_id, adv->unit_id, src_id, adv->price());
        } else if (adv->price < adv->minbid) {
            adv->price = adv->minbid;
            CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] use minbid[%u] as price.",
                adv->user_id, adv->unit_id, src_id, adv->price());
        } 
    }
    return 0;
}

int get_cur_need_adv_vc(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist,
        std::map<uint32_t, uint32_t>& user_dedup_map,
        std::set<uint64_t>& plan_dedup_set,
        iterator& iter
        ) {
    //若有cur need adv 返回 0，iter为cur need adv
    uint32_t is_userid_freq_dedup = params->is_userid_freq_dedup();
    uint32_t userid_freq_limit_num = params->userid_freq_limit_num();

    for (; iter!= advlist->end();) {
        advt_data_t* adv = *iter;
        
        //重复plan过滤
        if (g_switches_on(skip_plan_dedup_in_gsp) && params->is_skip_plan_dedup()) {
             CDEBUG_LOG("get_cur_need_adv: adv[%lu] skip plan_dedup", adv->plan_id);
        } else {
            if (plan_dedup_set.find(adv->plan_id) != plan_dedup_set.end()) {
                CDEBUG_LOG("now filter adv[%lu] for plan_id[%lu] dedup",
                        adv->idea_id, adv->plan_id);
                DEBUG_RECORD_DELETED_ADV(adv, "plan_id dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, PLAN_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, PLAN_DEDUP_NUM);
                continue;
            }
        }

        //重复user频次超限过滤
        if (is_userid_freq_dedup &&
                user_dedup_map.count(adv->user_id) != 0 && 
                user_dedup_map[adv->user_id] >= userid_freq_limit_num) {
            CDEBUG_LOG("now filter adv[%lu] for user_id[%u] freq dedup",
                adv->idea_id, adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "user_id dedup");
            RECORD_ADV_MONITOR(q_ctx, adv, USER_DEDUP_NUM, -1);
            iter = advlist->delete_adv(iter, USER_DEDUP_NUM);
            continue;
        }
        return 0;
    }  
    return -1;  
}

bool get_next_need_adv_vc(
        const PluginParams* params,
        adv_list_t* advlist,
        iterator& iter
        ) {
    //下一个和当前adv userid不同的adv?? next_need_adv
    //若有next need adv 返回true，iter为next_need_adv
    //若无 返回false
    uint64_t user_id = (*iter)->user_id;
    iter++;

    // 是否支持客户自定价
    if (g_switches_on(enable_self_ceiling_price) && params->is_support_self_ceiling_price()) {
        CDEBUG_LOG("get_next_need_adv: adv[%lu] support self ceiling price", user_id);
        if (iter!= advlist->end()) {
            return true;
        } else {
            return false;
        }
    } else {
        for (; iter!= advlist->end(); iter++) {
            advt_data_t* adv = *iter;
            if (adv->user_id != user_id) {
                CDEBUG_LOG("get next need adv[%lu] for user_id[%u]",
                            adv->idea_id, adv->user_id);
                return true;
            }
        }
    }
     
    return false;  
}

int calc_gsp_vc(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        return 0;
    }
 
    uint32_t truncate_num = params->truncate_num();
    uint32_t req_num = TD(q_ctx).aspreq_data.req_num[0];

    if (g_switches_on(vc_multarget_score_sort)) {
        advlist->sort(multarget_cpm_compare);
        CDEBUG_LOG("multarget_cpm_compare finish in calc_gsp_vc");
    } else {
        advlist->sort(cpm_compare);
    }
    advlist->print_advlist("advlist print after multarget_cpm_compare in calc_gsp_vc");

    std::set<uint64_t> plan_dedup_set;
    std::map<uint32_t, uint32_t> user_dedup_map;
    iterator iter = advlist->begin();
    uint32_t i = 0;
    for (; iter != advlist->end() && i < truncate_num; iter++, i++) {
        if (get_cur_need_adv_vc(q_ctx, params, advlist, user_dedup_map, plan_dedup_set, iter) != 0) {
            return 0;
        }
        advt_data_t* cur_adv = *iter;
        CHECK_STAT(cur_adv, -1, "cur_adv is null");
        plan_dedup_set.insert(cur_adv->plan_id);
        if (user_dedup_map.count(cur_adv->user_id) != 0) {
            ++user_dedup_map[cur_adv->user_id];
        } else {
            user_dedup_map[cur_adv->user_id] = 1;
        }
       
        iterator next_need_iter = iter;
        bool is_has_next_adv = false;
        is_has_next_adv = get_next_need_adv_vc(params, advlist, next_need_iter);
 
        double gsp_score = 0.0;
        uint32_t gsp_price = 0;

        if (is_has_next_adv) {
            advt_data_t* next_adv = *next_need_iter;
            if (g_switches_on(fix_pointer_problem)) {
                if (next_adv == NULL) {
                    CFATAL_LOG("next adv is null");
                    return 0;
                }
            }
            
            gsp_score = next_adv->multarget_pricesort_score;

            if (cur_adv->bid_type == CPM_BID_TYPE) {
                int32_t gsp_price_tmp = 
                        (int32_t)((gsp_score) / (Q_FACTOR / 10000) + 0.5);
                gsp_price = gsp_price_tmp <= 1e-6 ? 0 : gsp_price_tmp;
                cur_adv->gsp_score = gsp_score;
                cur_adv->charge_method = CPM_ADV_PRICE;
            } else { 
                if (cur_adv->pricesort_q == 0) {
                    CFATAL_LOG("cur_adv->pricesort_q is zero");
                    return -1;
                }
                
                int32_t gsp_price_tmp = 
                        (int32_t)(gsp_score / cur_adv->pricesort_q + 0.5);
                gsp_price = gsp_price_tmp <= 1e-6 ? 0 : gsp_price_tmp;
                CDEBUG_LOG("winfoid=%lu is_ori_price_negative=%d gsp_price_tmp=%d gsp_score=%0.5f",
                    cur_adv->winfo_id, cur_adv->is_ori_price_negative, gsp_price_tmp, gsp_score);
                cur_adv->gsp_score = gsp_score;
                cur_adv->charge_method = VCG_PRICE;
                
            }
            CDEBUG_LOG("gsp_price: winfoid=%lu rank=%d  gsp_price=%u",
                cur_adv->winfo_id, i, gsp_price);
        } else {
            if (cur_adv->bid_type == CPM_BID_TYPE) {
                gsp_price = (uint32_t)(cur_adv->mincpm / (Q_FACTOR / 10000) + 0.5);
                cur_adv->charge_method = CPM_ADV_MINCPM_PRICE;
                CDEBUG_LOG("cpm_adv min_cpm price: winfoid=%lu rank=%d mincpm=%lf gsp_price=%u", 
                    cur_adv->winfo_id, i, cur_adv->mincpm, gsp_price);
            } else {
                gsp_price = cur_adv->minbid;
                cur_adv->charge_method = VCG_ZERO_MINBID_PRICE;
                CDEBUG_LOG("min_bid price: winfoid=%lu rank=%d minbid=%u gsp_price=%u",
                    cur_adv->winfo_id, i, cur_adv->minbid, gsp_price);
            }  
        }
 
        cur_adv->price = gsp_price;
        
        CDEBUG_LOG("final gsp_price: winfoid=%lu rank=%d minbid=%u price=%u",
            cur_adv->winfo_id, i, cur_adv->minbid, cur_adv->price());
       
        float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 :
                PD()->global_params_conf->reshow_bid_ratio();
        if (g_switches_on(ocpc_reshow) && cur_adv->is_reshow_bid_adjust && 
                cur_adv->price > cur_adv->bid / reshow_bid_ratio && 
                params->is_support_reshow_bid_adjust()) {
            if (!(cur_adv->bid_type == CPM_BID_TYPE && cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
                cur_adv->price = (uint32_t)(cur_adv->bid / reshow_bid_ratio);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("reshow adv[%lu] cal price[%u] for GSP_BID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
            }
        }

        // 边界值处理
        if (cur_adv->price > cur_adv->bid) {
            if (!(cur_adv->bid_type == CPM_BID_TYPE && cur_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
                cur_adv->price = static_cast<uint32_t>(cur_adv->bid);
                cur_adv->charge_method = GSP_BID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for GSP_BID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
            }
        }
        if (cur_adv->price < cur_adv->minbid) { 
                cur_adv->price = cur_adv->minbid;
                cur_adv->charge_method = GSP_MINBID_PRICE;
                CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_MINBID_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        } else {
            CDEBUG_LOG("adv[%lu] cal price[%u] for VCG_PRICE",
                    cur_adv->idea_id, cur_adv->price());
        }
    }
 
    return 0;
}

char BES_CPM_RETREAT_INFO_DICT[] = "bes_cpm_retreat_info_dict";
char MT_COMP_ADCPM_RATIO_LIMIT[] = "mt_comp_adcpm_ratio_limit";
int bes_adcpm_ratio_exit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);

    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const char* adclass = aspreq_data.chargelog[0].adclass;

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "cur_adv is null");

        if (g_switches_on(mt_comp_v2_adcpm_ratio_max) && adv->ad_cpm_ratio_trace > 1e-6) {
            float min_ratio = 1;
            float max_ratio = 1;

            std::tuple<const char*, uint32_t, uint32_t> keys[] = {
                {tu, adv->user_id, adv->mt_comp_level},
                {tu, 0, adv->mt_comp_level},
                {app_sid, adv->user_id, adv->mt_comp_level},
                {app_sid, 0, adv->mt_comp_level},
                {adclass, adv->user_id, adv->mt_comp_level},
                {adclass, 0, adv->mt_comp_level},
                {"*", adv->user_id, adv->mt_comp_level},
                {"*", 0, adv->mt_comp_level},
            };

            if (MtCompAdcpmRatioLimit::seek_any(keys, [&min_ratio, &max_ratio] (const auto *item) {
                    min_ratio = item->min_ratio();
                    max_ratio = item->max_ratio();
                    return true;
                })) {
                
                CDEBUG_LOG("set userid[%u] mt_comp[%u] adclass[%s] appsid[%s] tu[%s] ratio[%.2f,%.2f]",
                            adv->user_id, adv->mt_comp_level, adclass, app_sid, tu, min_ratio, max_ratio);
                if (min_ratio >= 0 && max_ratio > 1e-6 && min_ratio < max_ratio) {
                    min_ratio *= adv->ad_cpm_ratio_trace;
                    max_ratio *= adv->ad_cpm_ratio_trace;

                    adv->ad_cpm_ratio = max(min_ratio, min(max_ratio, adv->ad_cpm_ratio));

                    CDEBUG_LOG("base_ratio[%.2f] ratio range[%.2f,%.2f] final ratio[%.2f]",
                            adv->ad_cpm_ratio_trace, min_ratio, max_ratio, adv->ad_cpm_ratio());
                }
            }
        }
        
        if (g_switches_on(bes_get_cpm_retreat_info)) {
            std::tuple<uint64_t, const char*, uint32_t> keys[] = {
                {adv->user_id, tu, adv->mining_type},
                {adv->user_id, app_sid, adv->mining_type},
                {adv->user_id, tu, 0},
                {adv->user_id, app_sid, 0},
                {adv->user_id, "*", 0},
                {0, tu, 0},
                {0, app_sid, 0},
            };
            
            if (BesCpmRetreatInfoDict::seek_any(keys, [&](const auto* item) {
                        return true;
                        })
               ) {
                CDEBUG_LOG("adv[%lu] appsid[%s] tu[%s] miningtype[%u] ad_cpm_ratio[%.4f] "\
                        "hit bes_cpm_retreat_info_dict.",
                        adv->user_id, app_sid, tu, adv->mining_type, adv->ad_cpm_ratio());
                
                if (adv->is_ad_cpm_ratio_traced && (adv->ad_cpm_ratio > adv->ad_cpm_ratio_trace)) {
                    adv->ad_cpm_ratio = adv->ad_cpm_ratio_trace;

                    CDEBUG_LOG("adv[%lu] appsid[%s] tu[%s] miningtype[%u] ad_cpm_ratio[%.4f] "
                            "is trace_back ad_cpm_ratio_trace[%.4f].",
                            adv->user_id, app_sid, tu, adv->mining_type, 
                            adv->ad_cpm_ratio(), adv->ad_cpm_ratio_trace);
                }
            }
        }
        
        if (g_switches_on(bes_adcpm_ratio_exit_old_limit) && adv->is_ad_cpm_ratio_traced 
                && (td.eshow_freq_cnt >= td.adcpm_ratio_eshow_thr)) {
            if (g_switches_on(enable_adcpm_exit_whitelist) &&
                (td.eshow_freq_control_userid_set.find(adv->user_id) != td.eshow_freq_control_userid_set.end())) {
                adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(ADCPM_WHITELIST_BIT);
                CDEBUG_LOG("adv[%llu] ad_cpm_ratio[%.4f] is in eshow_freq_control_userid_set, continue, and is_eshow_freq_control[%u]", 
                            adv->user_id, adv->ad_cpm_ratio(), adv->is_eshow_freq_control);
                continue;
            }
            CDEBUG_LOG("adv[%llu] before modify ad_cpm_ratio[%.4f] ad_cpm_ratio_trace[%.4f]",
                    adv->idea_id, adv->ad_cpm_ratio(), adv->ad_cpm_ratio_trace);
            if (g_switches_on(enable_unify_exit_upper_limit)) {
                if ((adv->ad_cpm_ratio > adv->ad_cpm_ratio_trace) 
                        || (fabs(adv->ad_cpm_ratio_trace - adv->ad_cpm_ratio) < EPS)) {
                    adv->ad_cpm_ratio = adv->ad_cpm_ratio_trace;
                    adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(ADCPM_EXIT_BIT);
                    CDEBUG_LOG("adv[%llu] ad_cpm_ratio[%.4f] is trace_back ad_cpm_ratio_trace[%.4f], correspond "
                            "eshow_freq_control type[%u]", adv->idea_id, adv->ad_cpm_ratio(), adv->ad_cpm_ratio_trace,
                            adv->is_eshow_freq_control);
                } else {
                    adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(ADCPM_LOWER_BIT);
                    CDEBUG_LOG("adv[%llu] ad_cpm_ratio[%.4f] is lower than ad_cpm_ratio_trace[%.4f], skip trace back", 
                            adv->idea_id, adv->ad_cpm_ratio(), adv->ad_cpm_ratio_trace);
                }
            } else {
                adv->ad_cpm_ratio = adv->ad_cpm_ratio_trace;
                adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(ADCPM_EXIT_BIT);
            }
            CDEBUG_LOG("adv[%llu] is adcpm_ratio_ratio[%u], after modify ad_cpm_ratio[%.4f]",
                    adv->idea_id, adv->is_ad_cpm_ratio_traced, adv->ad_cpm_ratio());
        }
        if (!calc_bes_adcpm(adv))  return 0;
    }
    if (g_switches_on(enable_adcpm_compare)) {
        advlist->sort(adcpm_compare);
    } 

    return 0;
}

char BES_WINQ_LIMIT_TU_DICT[] = "bes_winq_limit_tu_dict";
char BES_WINQ_GUAIDIAN_DICT[] = "bes_winq_guaidian_dict";
int bes_winq_extract(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    float left  = PD()->global_params_conf->winq_adcpm_coefficient_left();
    float right  = PD()->global_params_conf->winq_adcpm_coefficient_right();
    float step  = PD()->global_params_conf->winq_adcpm_coefficient_step();

    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* tu = aspreq_data.chargelog[0].tu;
    bool is_limit_tu = false;

    
    if (g_switches_on(bes_winq_limit_tu)) {
        std::tuple<uint32_t, uint32_t, const char*> keys[] =
        {
            {td.bes_adcpm_flow_type, cmatch, tu},
            {td.bes_adcpm_flow_type, cmatch, "*"},
        };

        if (BesWinqLimitTuDict::seek_any(keys, [&](const auto* item) {
            return true;
            })
        ) { 
            is_limit_tu = true;
        }

        if (!is_limit_tu) {
            td.adx_winq_stra = 0;
            td.winq_param1 = 0;
            td.winq_param2 = 0;
        }
        CDEBUG_LOG("cmatch[%u], tu[%s], bes_adcpm_flow_type[%u], adx_winq_stra[%u], winq_param1[%u], winq_param2[%u]", 
                cmatch, tu, td.bes_adcpm_flow_type, td.adx_winq_stra, td.winq_param1, td.winq_param2);
    }

    // 对bidding流量打切换标记
    if (g_switches_on(enable_ori_ee_fc_adcpm) && td.aspreq_data.ori_fc_ratio > 1e-6 && td.bes_adcpm_flow_type == BES_BIDDING_FLOW) {
        td.winq_efc_label = 1;
        CDEBUG_LOG("winq_efc_label is [%u]", td.winq_efc_label);
    }

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "cur_adv is null");
        
        // 如果广告为空，直接return，否则计算price和ad_cpm
        if(!calc_bes_adcpm(adv)) return 0;
        CDEBUG_LOG("adv[%u] origin_winq[%u], ad_cpm[%llu]", adv->user_id, adv->winq, adv->ad_cpm);

        // 满足切换标记的bidding流量计算分成后的ad_cpm
        if (g_switches_on(enable_ori_ee_fc_adcpm) && td.winq_efc_label) {
            adv->ori_ee_fc_adcpm = static_cast<uint64_t>(td.aspreq_data.ori_fc_ratio * adv->ad_cpm);
            CDEBUG_LOG("ori_ee_fc_adcpm is [%llu], ori_fc_ratio is [%f], ad_cpm is [%llu]", adv->ori_ee_fc_adcpm, td.aspreq_data.ori_fc_ratio, adv->ad_cpm);
        }

        if (g_switches_on(enable_bes_winq_for_survival) && adv->winq_survival_model_res.size() > 0){
            for (float coefficient = left; coefficient <= right; coefficient += step) {
                float tmp_ad_cpm = coefficient * adv->ad_cpm;
                int bes_ecpm_bucket = 0;
                uint32_t res = 0;
                if (g_switches_on(enable_ori_ee_fc_adcpm) && td.winq_efc_label) {
                    tmp_ad_cpm = coefficient * adv->ori_ee_fc_adcpm;
                    CDEBUG_LOG("tmp_ad_cpm is [%f], coefficient is [%f], ori_ee_fc_adcpm is [%llu]", tmp_ad_cpm, coefficient, adv->ori_ee_fc_adcpm);
                }else{
                    CDEBUG_LOG("tmp_ad_cpm is [%f], coefficient is [%f], ad_cpm is [%llu]", tmp_ad_cpm, coefficient, adv->ad_cpm);
                }
                if (g_switches_on(enable_bes_winq_survival_model_bucket_multiplex)){
                    if (td.winq_request_model_tag == ADX_WINQ_MODEL_TAG){
                        res = generate_winq_bucket_adx_new(adv, tmp_ad_cpm, 
                                std::to_string(td.winq_request_model_tag) + "_" + std::to_string(cmatch), 0, PD()->global_params_conf->bes_winq_adx_survival_model_res_len(),
                                PD()->global_params_conf->bes_winq_adx_survival_model_soft_right_adcpm());
                        CDEBUG_LOG("tmp_ad_cpm[%f], q is [%u]", tmp_ad_cpm, res); 
                    }else {
                        res = generate_winq_bucket_adx_new(adv, tmp_ad_cpm, 
                                std::to_string(td.winq_request_model_tag) + "_"+ std::to_string(cmatch), 0, PD()->global_params_conf->bes_winq_sdk_survival_model_res_len(),
                                PD()->global_params_conf->bes_winq_sdk_survival_model_soft_right_adcpm());
                        CDEBUG_LOG("tmp_ad_cpm[%f], q is [%u]", tmp_ad_cpm, res);
                    }
                }else if (g_switches_on(enable_bes_winq_survival_model_soft_bucket)){
                    if (td.winq_request_model_tag == ADX_WINQ_MODEL_TAG){
                        res = generate_winq_bucket_adx_new(adv, tmp_ad_cpm, 
                                std::to_string(td.winq_request_model_tag), 0, PD()->global_params_conf->bes_winq_adx_survival_model_res_len(),
                                PD()->global_params_conf->bes_winq_adx_survival_model_soft_right_adcpm());
                        CDEBUG_LOG("tmp_ad_cpm[%f], q is [%u]", tmp_ad_cpm, res);
                    }else if (td.winq_request_model_tag == SDK_WINQ_MODEL_TAG){
                        res = generate_winq_bucket_adx_new(adv, tmp_ad_cpm, 
                                std::to_string(td.winq_request_model_tag), 0, PD()->global_params_conf->bes_winq_sdk_survival_model_res_len(),
                                PD()->global_params_conf->bes_winq_sdk_survival_model_soft_right_adcpm());
                        CDEBUG_LOG("tmp_ad_cpm[%f], q is [%u]", tmp_ad_cpm, res);
                    }
                }else{
                    if (td.winq_request_model_tag == ADX_WINQ_MODEL_TAG){
                        bes_ecpm_bucket = generate_winq_bucket_adx(tmp_ad_cpm, std::to_string(td.winq_request_model_tag), 0, PD()->global_params_conf->bes_winq_adx_survival_model_res_len()-1);
                        CDEBUG_LOG("tmp_ad_cpm[%f], bes_ecpm_bucket is [%d]", tmp_ad_cpm, bes_ecpm_bucket);
                    }else if (td.winq_request_model_tag == SDK_WINQ_MODEL_TAG){
                        bes_ecpm_bucket = generate_winq_bucket_adx(tmp_ad_cpm, std::to_string(td.winq_request_model_tag), 0, PD()->global_params_conf->bes_winq_sdk_survival_model_res_len()-1);
                        CDEBUG_LOG("tmp_ad_cpm[%f], bes_ecpm_bucket is [%d]", tmp_ad_cpm, bes_ecpm_bucket);
                    }

                    if (bes_ecpm_bucket < adv->winq_survival_model_res.size()) {
                        res = adv->winq_survival_model_res[bes_ecpm_bucket];
                        CDEBUG_LOG("res is [%u]", res);
                    }
                }

                adv->winq_list.emplace_back(coefficient, res);
                if (fabs(coefficient - left) < EPS) {
                    adv->coef_winq.appendf("%.2f_%u", coefficient, res);
                } else {
                    adv->coef_winq.appendf("_%.2f_%u", coefficient, res);
                }
                CDEBUG_LOG("winq_list emplace_back: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, coefficient, res);

                if (fabs(coefficient - 1.0f) < EPS) {
                    adv->winq_base = res;
                    CDEBUG_LOG("winq_base set: adv[%u] set winq_base[%u]", adv->user_id, adv->winq_base);
                }
            }
            CDEBUG_LOG("adv[%u] coef_winq[%s]", adv->user_id, adv->coef_winq.c_str());
            for (const auto &item : adv->winq_list) {
                CDEBUG_LOG("winq_list seek: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, item.first, item.second);
            }
        }else if (g_switches_on(enable_bes_winq_param2) && adv->winq > 0 && adv->winq_param2 > 0 && adv->winq < Q_FACTOR && adv->winq_param2 < Q_FACTOR){
            float ori_winq_param1 = adv->winq * 1.0 / Q_FACTOR;
            ori_winq_param1 = log(ori_winq_param1 /( 1 - ori_winq_param1));

            float ori_winq_param2 = adv->winq_param2 * 1.0 / Q_FACTOR;
            ori_winq_param2 = log(ori_winq_param2 /( 1 - ori_winq_param2));
            CDEBUG_LOG("param1 is [%f], param2 is [%f]", ori_winq_param1, ori_winq_param2);

            if (g_switches_on(enable_bes_winq_update_request) && g_switches_on(enable_bes_winq_new_handler) && td.winq_request_model_tag == SDK_WINQ_MODEL_TAG){
                ori_winq_param1 = ori_winq_param1 * 10.0;
                ori_winq_param2 = ori_winq_param2 * 10.0;
                CDEBUG_LOG("after fix param1 is [%f], param2 is [%f]", ori_winq_param1, ori_winq_param2);
            }

            if (g_switches_on(enable_bes_winq_update_request) && g_switches_on(enable_bes_winq_new_handler_adx) && td.winq_request_model_tag == ADX_WINQ_MODEL_TAG){
                ori_winq_param1 = ori_winq_param1 * 10.0;
                ori_winq_param2 = ori_winq_param2 * 10.0;
                CDEBUG_LOG("after fix param1 is [%f], param2 is [%f]", ori_winq_param1, ori_winq_param2);
            }           

            if (g_switches_on(enable_winq_guaidian_stra)) {
                float c = 0;
                float a = ori_winq_param1;
                float b = ori_winq_param2;
                float left_guaidian = 0;
                float right_guaidian = 0;
                float center = 0;
                CDEBUG_LOG("adv[%u] ori_winq_param1[%.4f], ori_winq_param1[%.4f]", adv->user_id, a, b);
                
                std::tuple<uint32_t, const char*> keys[] =
                {
                    {cmatch, tu},
                    {cmatch, "*"},
                };
                if (BesWinqGuaidianDict::seek_any(keys, [&](const auto* item){
                    c = item->c();
                    adv->extra_max_ratio = item->extra_max_ratio();
                    return true;
                })
                ) { 
                    CDEBUG_LOG("seek BesWinqGuaidianDict, and get c[%.4f], extra_max_ratio[%.4f]",
                        c, adv->extra_max_ratio);
                    if ((a > 4 * c) && (c > 0)) {
                        left_guaidian = - (log(sqrt(a*a - 4*a*c) / (2*c) + a/(2*c) -1) + b)/a;
                        right_guaidian = - (log(-sqrt(a*a - 4*a*c) / (2*c) + a/(2*c) -1) + b)/a;
                        center = - b/a;
                        adv->left_cpm = pow(10, left_guaidian) * 1000;
                        adv->right_cpm = pow(10, right_guaidian) * 1000;
                        adv->center_cpm = pow(10, center) * 1000;
                        CDEBUG_LOG("adv[%u] a[%.4f], b[%.4f], c[%.4f], left_guaidian[%.4f], right_guaidian[%.4f], center[%.4f]"\
                            "left_cpm[%lu], right_cpm[%lu], center_cpm[%lu], adv->ad_cpm[%lu], extra_max_ratio[%.4f]", 
                            adv->user_id, a, b, c, left_guaidian, right_guaidian, center, 
                            adv->left_cpm, adv->right_cpm, adv->center_cpm, adv->ad_cpm, adv->extra_max_ratio);
                    }
                }
            }   

            for (float coefficient = left; coefficient <= right; coefficient += step) {
                float tmp_ad_cpm = coefficient * adv->ad_cpm;
                float wide_side_weight = 0.0;
                if (g_switches_on(enable_winq_use_continuous_feature)){
                    wide_side_weight = log10(tmp_ad_cpm / 1000.0 + 0.001);
                    CDEBUG_LOG("wide_side_weight is [%f]", wide_side_weight);
                }else{
                    int bes_ecpm_bucket = 0;
                    if (g_switches_on(enable_bes_winq_adx) && td.winq_adx_brand != "-"){
                        bes_ecpm_bucket = generate_winq_bucket_adx(tmp_ad_cpm, td.winq_adx_brand, td.winq_adx_bucket_left, td.winq_adx_bucket_right);
                    }else{
                        bes_ecpm_bucket  = generate_winq_bucket(tmp_ad_cpm);
                    }
                    if (aspreq_data.bes_winq_feature_item_map.count(bes_ecpm_bucket) > 0) {
                        wide_side_weight = aspreq_data.bes_winq_feature_item_map[bes_ecpm_bucket].weight;
                    }
                    CDEBUG_LOG("wide_side_weight is [%f]", wide_side_weight);
                }
                float winq_aware_digit = ori_winq_param1 * wide_side_weight + ori_winq_param2; 
                float truncate_digit = min(max(winq_aware_digit, float(-10.0)), float(10.0));
                float winq_aware = 1.0 / (1 + exp(-1.0 * truncate_digit));
                uint32_t res = (uint32_t) (winq_aware * Q_FACTOR);

                CDEBUG_LOG("adv[%u] ori_cpm is [%lu], coefficient is [%f], tmp_ad_cpm is [%f], winq_aware_digit is [%f], new_winq is [%f]", 
                                        adv->user_id, adv->ad_cpm, coefficient, tmp_ad_cpm, winq_aware_digit, winq_aware);

                adv->winq_list.emplace_back(coefficient, res);
                if (fabs(coefficient - left) < EPS) {
                    adv->coef_winq.appendf("%.2f_%u", coefficient, res);
                } else {
                    adv->coef_winq.appendf("_%.2f_%u", coefficient, res);
                }
                CDEBUG_LOG("winq_list emplace_back: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, coefficient, res);

                if (fabs(coefficient - 1.0f) < EPS) {
                    adv->winq_base = res;
                    CDEBUG_LOG("winq_base set: adv[%u] set winq_base[%u]", adv->user_id, adv->winq_base);
                }
            }
            CDEBUG_LOG("adv[%u] coef_winq[%s]", adv->user_id, adv->coef_winq.c_str());
            for (const auto &item : adv->winq_list) {
                CDEBUG_LOG("winq_list seek: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, item.first, item.second);
            }
        }else{
            if (adv->winq > 0 && adv->winq < Q_FACTOR) {
                float temp_ori_winq = adv->winq * 1.0 / Q_FACTOR;
                float temp_ori_digit = log(temp_ori_winq /( 1 - temp_ori_winq));

                for (float coefficient = left; coefficient <= right; coefficient += step) {
                    float tmp_ad_cpm = coefficient * adv->ad_cpm;
                    int bes_ecpm_bucket = 0;
                    if (g_switches_on(enable_bes_winq_adx) && td.winq_adx_brand != "-"){
                        bes_ecpm_bucket = generate_winq_bucket_adx(tmp_ad_cpm, td.winq_adx_brand, td.winq_adx_bucket_left, td.winq_adx_bucket_right);
                    }else{
                        bes_ecpm_bucket  = generate_winq_bucket(tmp_ad_cpm);
                    }
                    uint32_t res = adv->winq;
                    CDEBUG_LOG("adv[%u] origin_res[%u]", adv->user_id, res);

                    if (aspreq_data.bes_winq_feature_item_map.count(bes_ecpm_bucket) > 0) {
                        float weight = aspreq_data.bes_winq_feature_item_map[bes_ecpm_bucket].weight;
                        float winq_aware_digit = temp_ori_digit + weight; 
                        float truncate_digit = min(max(winq_aware_digit, float(-10.0)), float(10.0));
                        float winq_aware = 1.0 / (1 + exp(-1.0 * truncate_digit));
                        res = (uint32_t) (winq_aware * Q_FACTOR);
                        CDEBUG_LOG("adv[%u] ori_cpm is [%lu], coefficient is [%f], tmp_ad_cpm is [%f], find bes_ecpm_bucket[%d], "\
                                                "ori_winq is [%f], winq_aware_weight is [%f], new_winq is [%f]", 
                                                adv->user_id, adv->ad_cpm, coefficient, tmp_ad_cpm, bes_ecpm_bucket, temp_ori_winq, weight, winq_aware);
                    } else {
                        res = 0;
                        CDEBUG_LOG("adv[%u] ori_cpm is [%lu], coefficient is [%f], tmp_ad_cpm is [%f], not find bes_ecpm_bucket[%d], use ori_winq is [%f]",
                                                adv->user_id, adv->ad_cpm, coefficient, tmp_ad_cpm, bes_ecpm_bucket, temp_ori_winq);  
                    }
                    adv->winq_list.emplace_back(coefficient, res);

                    if (g_switches_on(enable_coef_winq_asp)) {
                        if (fabs(coefficient - left) < EPS) {
                            adv->coef_winq.appendf("%.2f_%u", coefficient, res);
                        } else {
                            adv->coef_winq.appendf("_%.2f_%u", coefficient, res);
                        }
                    }
                    CDEBUG_LOG("winq_list emplace_back: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, coefficient, res);
                    if (fabs(coefficient - 1.0f) < EPS) {
                        adv->winq_base = res;
                        CDEBUG_LOG("winq_base set: adv[%u] set winq_base[%u]", adv->user_id, adv->winq_base);
                    }
                }
                CDEBUG_LOG("adv[%u] coef_winq[%s]", adv->user_id, adv->coef_winq.c_str());

                for (const auto &item : adv->winq_list) {
                    CDEBUG_LOG("winq_list seek: adv[%u] coefficient[%.2f], winq_aware[%u]", adv->user_id, item.first, item.second);
                }
            }
        }
    }
    return 0;
}


#define SEARCH_MAX_RATIO \
    do { \
        if (max_coeffcient < up_price_ratio) { \
            up_adcpm_ratio = 1.0f; \
            up_price_ratio = max_coeffcient; \
        } else if (max_coeffcient < up_adcpm_ratio * up_price_ratio) { \
            up_adcpm_ratio = max_coeffcient / up_price_ratio; \
            if(g_switches_on(enable_winq_guaidian_stra)) { \
                all_max_coeffcient = up_adcpm_ratio; \
            } \
        } else { \
            up_reach_max_flag = 1; \
        } \
    } while(0)

#define UP_RATIO \
    do { \
        if (up_price_ratio > 1.0f) { \
            adv->price *= up_price_ratio; \
        } \
        if (up_adcpm_ratio > 1.0f) { \
            if (g_switches_on(enable_winq_fc_support) && (td.bes_adcpm_flow_type == BES_BIDDING_FLOW) \
                && (up_adcpm_ratio > 1.001f) && (adv->ee_fc_label == 0) && is_in_whitelist) { \
                if (g_switches_on(bes_pv_and_eshow_adjust)){ \
                    up_adcpm_ratio *= td.winq_shows_up_adjust_ratio; \
                } \
                adv->ee_ratio = up_adcpm_ratio; \
                adv->ee_fc_label = 1; \
                CDEBUG_LOG("ee_ratio[%.2f], ee_fc_label[%u]", adv->ee_ratio, adv->ee_fc_label); \
            } else { \
                if (g_switches_on(bes_pv_and_eshow_adjust)){ \
                    up_adcpm_ratio *= td.winq_shows_up_adjust_ratio; \
                } \
                adv->ad_cpm_ratio *= up_adcpm_ratio; \
            } \
        } \
    } while(0)

#define DOWN_RATIO \
    do { \
        if (min_coeffcient > down_adcpm_ratio) { \
            down_adcpm_ratio = min_coeffcient; \
        } \
        if (down_adcpm_ratio < 1.0f) { \
            if (td.bes_adcpm_flow_type == BES_BIDDING_FLOW) { \
                adv->ee_ratio *= down_adcpm_ratio; \
            } else { \
                adv->ad_cpm_ratio *= down_adcpm_ratio; \
            } \
            adv->ee_fc_label = 2; \
        } \
    } while(0)

char BES_WINQ_SUPPORT_DICT[] = "bes_winq_support_dict";
char BES_WINQ_SUPPORT_PROFIT_DICT[] = "bes_winq_support_profit_dict";
char BES_WINQ_ONLINE_PROFIT_DICT[] = "bes_winq_online_profit_dict";
char BES_WINQ_ONLINE_PROFIT_ADJUST_DICT[] = "bes_winq_online_profit_adjust_dict";
char BES_WINQ_SUPPORT_USERID_WHITELIST[] = "bes_winq_support_userid_whitelist";
char BES_WINQ_ADCPM_BUCKET_ADJUST_DICT[] = "bes_winq_adcpm_bucket_adjust_dict";
char BES_PV_AND_ESHOW_ADJUST_DICT[] = "bes_pv_and_eshow_adjust_dict";
int bes_winq_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    const std::string& cmatch_id = std::to_string(aspreq_data.cmatch[0]);
    const std::string& app_sid_id = aspreq_data.chargelog[0].app_sid;
    const std::string& tu_id = aspreq_data.chargelog[0].tu;
    const uint32_t winq_support_truncate_num = params->winq_support_truncate_num();
    float sprice_ratio = 1.0;
    float up_adjust_ratio = 1.0;
    float down_adjust_ratio = 1.0;
    int adv_pv_cnt_limit = 0;
    uint32_t adv_eshow_limit = 0;
    int single_device_pv = 0;

    if ((g_switches_on(winq_support_skip_buy_sell)) && (td.cvt_crowd > CROWD_TAG_THR)) {
        CDEBUG_LOG("winq support skip buy_sell[%u] logic", td.cvt_crowd());
        return 0;
    }

    if (!g_switches_on(bes_winq_adcpm_bucket_adjust) && g_switches_on(enable_online_profit_adjust)) {
        const feed::feedas::new_dict::z::BesWinqOnlineProfitAdjustDict::V* dict_profit_ptr = NULL;
        if ((dict_profit_ptr = BesWinqOnlineProfitAdjustDict::seek(tu_id.c_str())) != NULL) {
            sprice_ratio = dict_profit_ptr->sprice_ratio();
            up_adjust_ratio = dict_profit_ptr->up_adjust_ratio();
            down_adjust_ratio = dict_profit_ptr->down_adjust_ratio();
        }
        CDEBUG_LOG("tu[%s] seek BesWinqOnlineProfitAdjustDict, set sprice_ratio[%.2f], "
            "up_adjust_ratio[%.2f], down_adjust_ratio[%.2f]", 
            tu_id.c_str(), sprice_ratio, up_adjust_ratio, down_adjust_ratio);
    }
    
    if (g_switches_on(bes_pv_and_eshow_adjust)) {
        //解析刷次
        if (aspreq_data.adx_crowd_tags_info.find(MEDIA_USER_DEVICE_PV) != aspreq_data.adx_crowd_tags_info.end()) {
            single_device_pv = aspreq_data.adx_crowd_tags_info[MEDIA_USER_DEVICE_PV];
            CDEBUG_LOG("tu[%s], set single_device_pv[%d]", tu_id.c_str(), single_device_pv);
        }
        //从词典中找 eshow上限、竞价次数上限、调整系数
        std::tuple<const char*, uint32_t, const char*, const char*> keys[] =
        {
            {cmatch_id.c_str(), td.bes_adcpm_flow_type, app_sid_id.c_str(), tu_id.c_str()},
            {cmatch_id.c_str(), td.bes_adcpm_flow_type, app_sid_id.c_str(), "*"},
            {cmatch_id.c_str(), td.bes_adcpm_flow_type, "*", "*"}
        };
        if (BesPvAndEshowAdjustDict::seek_any(keys, [&](const auto* item) {
            adv_eshow_limit = item->adv_eshow_limit();
            for (int i = 0; i < item->adv_pv_cnt_limit_size(); ++i){
                adv_pv_cnt_limit = item->adv_pv_cnt_limit(i);
                if (single_device_pv < adv_pv_cnt_limit) {
                    td.winq_shows_up_adjust_ratio = item->pv_and_eshow_adjust(i);
                    break;
                }
            }
            return true;
            })
        ) {
            CDEBUG_LOG("cmatch[%s] bes_tu_type[%u] app_sid[%s] tu[%s] seek BesPvAndEshowAdjustDict, "
            "set adv_eshow_limit[%u], adv_pv_cnt_limit[%d], winq_shows_up_adjust_ratio[%.2f]",
            cmatch_id.c_str(), td.bes_adcpm_flow_type, app_sid_id.c_str(), tu_id.c_str(), adv_eshow_limit, adv_pv_cnt_limit, td.winq_shows_up_adjust_ratio);
        }
        //判断eshow是否超上限 超出设置1 扶持退场
        if(adv_eshow_limit <= td.eshow_freq_cnt) {
            td.winq_eshow_status = 1;
            CDEBUG_LOG("eshow_freq_cnt[%u] greater than adv_eshow_limit[%u], set winq_eshow_status[%u]", td.eshow_freq_cnt, adv_eshow_limit, td.winq_eshow_status);
        }
        //判断刷次，没有超出限制并且扶持没退场， 
        if ((single_device_pv >= 0) && (td.winq_shows_up_adjust_ratio - 1.0f > 1e-6) && (!td.winq_eshow_status)) {
            if (td.winq_shows_up_adjust_ratio > PD()->global_params_conf->winq_shows_up_adjust_max_ratio()) {
                td.winq_shows_up_adjust_ratio = PD()->global_params_conf->winq_shows_up_adjust_max_ratio();
            }
            CDEBUG_LOG("single_device_pv[%d] less than adv_pv_cnt_limit[%d], set winq_shows_up_adjust_ratio[%.2f]", single_device_pv, adv_pv_cnt_limit, td.winq_shows_up_adjust_ratio);
        } else {
            td.winq_shows_up_adjust_ratio = 1.0;
            CDEBUG_LOG("adv_pv_cnt_limit[%d], set winq_shows_up_adjust_ratio[%.2f]", adv_pv_cnt_limit, td.winq_shows_up_adjust_ratio);
        }
    }

    if (g_switches_on(bes_winq_support_profit)) {
        iterator iter = advlist->begin();
        uint32_t i = 0;
        for (; iter != advlist->end() && i < winq_support_truncate_num; iter++, i++) {
            advt_data_t* adv = *iter;
            CHECK_STAT(adv, -1, "adv is null");
            if (!calc_bes_adcpm(adv)) continue;
            
            // 落点winq_info：原始adcpm、price
            adv->winq_info.appendf("%lu_%u", adv->ad_cpm, adv->price());
            if (g_switches_on(enable_winq_stra_profit)) {
                adv->winq_stra_profit.appendf("%lu_%u#", adv->ad_cpm, adv->price());
            }
            
            if(g_switches_on(enable_init_ee_ratio)) {
                adv->ee_ratio = 1.0;
                CDEBUG_LOG("[enable_init_ee_ratio] adv[%u] ee_ratio[%.2f]", adv->user_id, adv->ee_ratio);
            }

            if (adv->winq_list.size() < 1 || adv->winq_base < 1)  {
                continue;
            }

            // 落点winq_info：原始ee_ratio
            adv->winq_info.appendf("_%.2f#", adv->ee_ratio);

            float decrease_profit_ratio_min = params->decrease_profit_ratio_min() > EPS ? params->decrease_profit_ratio_min() : 1.0;

            uint64_t user_id = (uint64_t)adv->user_id;
            int64_t mining_type = (int64_t)adv->mining_type;
            uint64_t adcpm_left = 0;
            uint64_t adcpm_right = 0;
            uint32_t tag = 0;
            bool is_in_whitelist = false;
            float all_max_coeffcient = 1.0; //最大竞得率预测值对应的报价扶持
            uint64_t adcpm_before_winq = 0;
            if(g_switches_on(enable_winq_adcpm_exit)) {
                adcpm_before_winq = adv->ad_cpm;
                CDEBUG_LOG("[enable_winq_adcpm_exit] adv[%u] adcpm_before_winq[%lu]", adv->user_id, adcpm_before_winq);
            }

            if (g_switches_on(bes_winq_support_lever)) {
                float down_adcpm_ratio = 1.0;
                uint32_t down_winq_thr = 0; // 下压竞得率撬动比阈值，与winq一致，有10^6
                float up_adcpm_ratio = 1.0;
                float up_price_ratio = 1.0;
                uint32_t up_winq_thr = 0; // 上抬竞得率撬动比阈值，与winq一致，有10^6
                float cur_coef = 1.0;
                uint32_t cur_winq = 0;
                uint32_t winq_lever = 0; // 竞得率实际撬动比，下压和上抬时都应>=0

                float min_coeffcient = 1.0; //满足左边界的最小下压系数
                uint32_t min_winq = std::numeric_limits<uint32_t>::max(); //满足左边界的系数的winq值
                
                float max_coeffcient = 1.0; //最大竞得率预测值对应的扶持系数
                uint32_t max_winq = 0; //最大竞得率预测值
                uint32_t up_reach_max_flag = 0;

                std::tuple<uint32_t, const char*, uint64_t, int64_t> keys[] =
                {
                    {PROFIT_TU_USERID_MINING_DIM, tu_id.c_str(), user_id, mining_type},
                    {PROFIT_TU_USERID_DIM, tu_id.c_str(), user_id, -2},
                    {PROFIT_TU_DIM, tu_id.c_str(), 0, -2},
                    {PROFIT_CMATCH_USERID_MINING_DIM, cmatch_id.c_str(), user_id, mining_type},
                    {PROFIT_CMATCH_USERID_DIM, cmatch_id.c_str(), user_id, -2},
                    {PROFIT_CMATCH_DIM, cmatch_id.c_str(), 0, -2},
                };

                if (BesWinqSupportProfitDict::seek_any(keys, [&](const auto* item) {
                    for (int i = 0; i< item->boost_winq_profit_info_size(); ++i){
                        adcpm_left = item->boost_winq_profit_info(i).adcpm_left();
                        adcpm_right = item->boost_winq_profit_info(i).adcpm_right();
                        if (adv->ad_cpm >= adcpm_left && adv->ad_cpm < adcpm_right) {
                            tag = item->boost_winq_profit_info(i).tag();
                            down_adcpm_ratio = item->boost_winq_profit_info(i).down_adcpm_ratio();
                            down_winq_thr = item->boost_winq_profit_info(i).down_winq_thr();
                            up_adcpm_ratio = item->boost_winq_profit_info(i).up_adcpm_ratio();
                            up_price_ratio = item->boost_winq_profit_info(i).up_price_ratio();
                            up_winq_thr = item->boost_winq_profit_info(i).up_winq_thr();
                            break;
                        }
                    }
                    return true;
                    })
                ){
                    CDEBUG_LOG("adv[%u] seek BesWinqSupportProfitDict, set tag[%u], down_adcpm_ratio[%.2f], "
                            "down_winq_thr[%u], up_adcpm_ratio[%.2f], up_price_ratio[%.2f], up_winq_thr[%u]", 
                            adv->user_id, tag, down_adcpm_ratio, down_winq_thr, up_adcpm_ratio, up_price_ratio, up_winq_thr);
                    
                    for (uint32_t i = 0; i < adv->winq_list.size(); ++i) {
                        cur_coef = adv->winq_list[i].first;
                        cur_winq = adv->winq_list[i].second;
                        if (cur_coef < down_adcpm_ratio) continue;
                        if (cur_coef > up_price_ratio * up_adcpm_ratio) break;

                        if ((tag & 1) > 0 && (cur_coef < 1.0f)) {
                            // 下压策略
                            if (cur_winq > adv->winq_base) {
                                cur_winq = adv->winq_base;
                            }
                            winq_lever = static_cast<uint32_t>((adv->winq_base - cur_winq)/(1.0f - cur_coef));
                            CDEBUG_LOG("adv[%u] tag is [%u], winq_base[%u], coeffficient[%.2f], winq[%u], winq_lever[%u]", 
                                    adv->user_id, tag, adv->winq_base, cur_coef, cur_winq, winq_lever);
                            
                            if ((winq_lever < down_winq_thr) && (cur_coef < min_coeffcient)) {
                                // 当下压竞得率撬动比 < 竞得率撬动比阈值(找到左边界)时，寻找最小coef对应的winq和coef
                                min_winq = cur_winq;
                                min_coeffcient = cur_coef;
                                adv->winq_stra = 1;
                                CDEBUG_LOG("adv[%u] winq_base[%u], coefficient[%.2f], winq[%u], winq_lever[%u], down_winq_thr[%u] so set min_coeffcient[%.2f], min_winq[%u], winq_stra[%u]", 
                                    adv->user_id, adv->winq_base, adv->winq_list[i].first, adv->winq_list[i].second, winq_lever, down_winq_thr, min_coeffcient, min_winq, adv->winq_stra);
                            }
                        }
                        if (((tag & 2) > 0) && (adv->winq_stra != 1) && (cur_coef > 1.0f)) {
                            // 上抬策略
                            if (cur_winq > adv->winq_base) {
                                winq_lever = static_cast<uint32_t>((cur_winq - adv->winq_base)/(cur_coef - 1.0f));
                                CDEBUG_LOG("adv[%u] winq_base[%u], coeffficient[%.2f], winq[%u], winq_lever[%u]", 
                                        adv->user_id, adv->winq_base, cur_coef, cur_winq, winq_lever);
                                
                                if ((winq_lever > up_winq_thr) && (cur_winq > max_winq)) {
                                    // 当上抬竞得率撬动比 > 竞得率撬动比阈值(找到右边界)时，寻找最大winq对应的winq和coef
                                    max_winq = cur_winq;
                                    max_coeffcient = cur_coef;
                                    adv->winq_stra = 2;
                                    CDEBUG_LOG("adv[%u] winq_base[%u], coefficient[%.2f], winq[%u], winq_lever[%u], up_winq_thr[%u] so set max_coeffcient[%.2f], max_winq[%u], winq_stra[%u]", 
                                        adv->user_id, adv->winq_base, adv->winq_list[i].first, adv->winq_list[i].second, winq_lever, up_winq_thr, max_coeffcient, max_winq, adv->winq_stra);
                                }
                            }
                        }
                    }

                    if (adv->winq_stra == 1) {
                        // 下压策略
                        DOWN_RATIO;
                        CDEBUG_LOG("adv[%u] ad_cpm_ratio[%.4f] after multiple with down_adcpm_ratio[%.2f], ee_fc_label[%u], ee_ratio[%.2f], winq_stra[%u]", 
                            adv->user_id, adv->ad_cpm_ratio(), down_adcpm_ratio, adv->ee_fc_label, adv->ee_ratio, adv->winq_stra);
                        
                        // winq落点
                        adv->winq_info.appendf("#%u_%lu_%.2f_%.2f_%.2f_%.2f_%u_%u_%u",
                                adv->winq_stra, adv->ad_cpm, adv->ee_ratio, adv->ad_cpm_ratio(), 
                                down_adcpm_ratio, min_coeffcient, min_winq, adv->winq_base, down_winq_thr);
                        CDEBUG_LOG("adv[%u] winq_info[%s]", adv->user_id, adv->winq_info.c_str());

                        if (g_switches_on(enable_max_winq)){
                            adv->max_winq = min_winq;
                        }
                        
                        if (g_switches_on(enable_winq_stra_profit)) {
                            adv->winq_stra_profit.appendf("#%u_%.2f_%u#%.2f", 
                                adv->winq_stra, min_coeffcient, min_winq, down_adcpm_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        }
                    }
                    
                    if (adv->winq_stra == 2) {
                        // 上抬策略
                        SEARCH_MAX_RATIO;
                        CDEBUG_LOG("adv[%u] max_coeffcient[%.2f], and set up_adcpm_ratio[%.2f] and up_price_ratio[%.2f], price[%u], and ad_cpm_ratio[%.4f] before multiple", 
                                adv->user_id, max_coeffcient, up_adcpm_ratio, up_price_ratio, adv->price(), adv->ad_cpm_ratio());
                        
                        UP_RATIO;
                        CDEBUG_LOG("adv[%u] price[%u], and ad_cpm_ratio[%.4f] after multiple with up_adcpm_ratio[%.2f] and up_price_ratio[%.2f], winq_stra[%u]", 
                                adv->user_id, adv->price(), adv->ad_cpm_ratio(), up_adcpm_ratio, up_price_ratio, adv->winq_stra);
                        
                        if (g_switches_on(enable_monitor_bes_winq)){
                            adv->max_winq = max_winq;
                        }

                        // winq落点
                        adv->winq_info.appendf("#%u_%lu_%u_%.2f_%.2f_%.2f_%.2f_%u_%u_%u", 
                                adv->winq_stra, adv->ad_cpm, adv->price(), adv->ad_cpm_ratio(), 
                                up_price_ratio, up_adcpm_ratio, max_coeffcient, max_winq, adv->winq_base, 
                                up_reach_max_flag);
                        CDEBUG_LOG("adv[%u] winq_info[%s]", adv->user_id, adv->winq_info.c_str());
                        
                        if (g_switches_on(enable_winq_stra_profit)) {
                            adv->winq_stra_profit.appendf("#%u_%.2f_%u#%.2f_%.2f", 
                                adv->winq_stra, max_coeffcient, max_winq, up_adcpm_ratio, up_price_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        }
                    }
                }
            }

            if (g_switches_on(bes_winq_support_online_profit)) {
                float tac_ratio = 1.0;
                float down_adcpm_ratio = 1.0;
                float increase_profit_ratio = 1.0;
                float up_adcpm_ratio = 1.0;
                float up_price_ratio = 1.0;
                float decrease_profit_ratio = 1.0;

                uint64_t profit = 0;
                uint64_t profit_tmp = 0;
                uint64_t profit_base = 0;

                float cur_coef = 1.0;
                uint32_t cur_winq = 0;
                float min_coeffcient = 1.0; //满足左边界的最小下压系数
                uint32_t min_winq = std::numeric_limits<uint32_t>::max(); //满足左边界的系数的winq值
                
                float max_coeffcient = 1.0; //最大竞得率预测值对应的扶持系数
                uint32_t max_winq = 0; //最大竞得率预测值
                uint32_t up_reach_max_flag = 0;
                float used_price_ratio = 1.0;
                float used_adcpm_ratio = 1.0;
                float min_winq_delta = 1.0;
                if(g_switches_on(enable_winq_fc_support)) {
                    if (BesWinqSupportUseridWhitelist::seek(user_id) != NULL) {
                        is_in_whitelist = true;
                        CDEBUG_LOG("adv[%u] seek BesWinqSupportUseridWhitelist, and set is_in_whitelist[%u]",
                            adv->user_id, is_in_whitelist);
                    }
                }

                std::tuple<uint32_t, const char*, uint64_t, int64_t> keys[] =
                {
                    {PROFIT_TU_USERID_MINING_DIM, tu_id.c_str(), user_id, mining_type},
                    {PROFIT_TU_USERID_DIM, tu_id.c_str(), user_id, -2},
                    {PROFIT_TU_DIM, tu_id.c_str(), 0, -2},
                    {PROFIT_CMATCH_USERID_MINING_DIM, cmatch_id.c_str(), user_id, mining_type},
                    {PROFIT_CMATCH_USERID_DIM, cmatch_id.c_str(), user_id, -2},
                    {PROFIT_CMATCH_DIM, cmatch_id.c_str(), 0, -2},
                };

                if (BesWinqOnlineProfitDict::seek_any(keys, [&](const auto* item) {
                    for (int i = 0; i< item->boost_online_profit_info_size(); ++i){
                        adcpm_left = item->boost_online_profit_info(i).adcpm_left();
                        adcpm_right = item->boost_online_profit_info(i).adcpm_right();
                        if (adv->ad_cpm >= adcpm_left && adv->ad_cpm < adcpm_right) {
                            tac_ratio = item->boost_online_profit_info(i).tac_ratio();
                            tag = item->boost_online_profit_info(i).tag();
                            down_adcpm_ratio = item->boost_online_profit_info(i).down_adcpm_ratio();
                            increase_profit_ratio = item->boost_online_profit_info(i).increase_profit_ratio();
                            up_adcpm_ratio = item->boost_online_profit_info(i).up_adcpm_ratio();
                            up_price_ratio = item->boost_online_profit_info(i).up_price_ratio();
                            decrease_profit_ratio = item->boost_online_profit_info(i).decrease_profit_ratio();
                            break;
                        }
                    }
                    return true;
                    })
                ){
                    CDEBUG_LOG("adv[%u] seek BesWinqOnlineProfitDict, set tac_ratio[%.2f], tag[%u], down_adcpm_ratio[%.2f], "
                            "increase_profit_ratio[%.2f], up_adcpm_ratio[%.2f], up_price_ratio[%.2f], decrease_profit_ratio[%.2f]", 
                            adv->user_id, tac_ratio, tag, down_adcpm_ratio, increase_profit_ratio, up_adcpm_ratio, up_price_ratio, decrease_profit_ratio);

                    decrease_profit_ratio = decrease_profit_ratio < decrease_profit_ratio_min ? decrease_profit_ratio_min : decrease_profit_ratio;
                    
                    if (g_switches_on(bes_winq_adcpm_bucket_adjust)){
                        std::tuple<const char*, const char*> keys[] =
                        {
                            {cmatch_id.c_str(), tu_id.c_str()},
                            {cmatch_id.c_str(), "*"},
                        };

                        if (BesWinqAdcpmBucketAdjustDict::seek_any(keys, [&](const auto* item) {
                            for (int i = 0; i< item->boost_adcpm_profit_info_size(); ++i){
                                adcpm_left = item->boost_adcpm_profit_info(i).adcpm_left();
                                adcpm_right = item->boost_adcpm_profit_info(i).adcpm_right();
                                if (adv->ad_cpm >= adcpm_left && adv->ad_cpm < adcpm_right) {
                                    sprice_ratio = item->boost_adcpm_profit_info(i).sprice_ratio();
                                    min_winq_delta = item->boost_adcpm_profit_info(i).min_winq_delta();
                                    break;
                                }
                            }
                            return true;
                            })
                        ) {
                            CDEBUG_LOG("adv[%u] seek BesWinqAdcpmBucketAdjustDict, set sprice_ratio[%.2f], min_winq_delta[%.2f]",
                                adv->user_id, sprice_ratio, min_winq_delta);
                        }
                    }

                    // 1.0系数对应的基准利润
                    if (g_switches_on(enable_online_profit_adjust)) {
                        profit_base = calc_online_profit_adjust(adv, adv->winq_base, tac_ratio, 1.0f, 1.0f, sprice_ratio, 1.0f);
                    } else {
                        profit_base = calc_online_profit(adv, adv->winq_base, tac_ratio, 1.0f, 1.0f);
                    }

                    for (uint32_t i = 0; i < adv->winq_list.size(); ++i) {
                        cur_coef = adv->winq_list[i].first;
                        cur_winq = adv->winq_list[i].second;
                        if (cur_coef < down_adcpm_ratio) continue;
                        if (cur_coef > up_price_ratio * up_adcpm_ratio) break;
                        if (g_switches_on(enable_winq_delta_limit) && (cur_coef > 1.0f)) {
                            if (((cur_winq * 1.0) / adv->winq_base) < min_winq_delta) continue;
                        }
                        if (g_switches_on(bes_pv_and_eshow_adjust) && (cur_coef > 1.0f) && td.winq_eshow_status == 1) continue;
                        if ((tag & 1) >0 && (cur_coef < 1.0f)) {
                            // 下压策略
                            // 下压策略只有adcpm_ratio作用，使用实际作用的adcpm_ratio        
                            if (g_switches_on(enable_online_profit_adjust)) {
                                profit = calc_online_profit_adjust(adv, cur_winq, tac_ratio, 1.0f, cur_coef, sprice_ratio, down_adjust_ratio);
                            } else {
                                profit = calc_online_profit(adv, cur_winq, tac_ratio, 1.0f, cur_coef);
                            }
                            if ((profit > profit_base * increase_profit_ratio) && (profit > profit_tmp)) {
                                // 寻找利润最大的winq和coef
                                min_winq = cur_winq;
                                min_coeffcient = cur_coef;
                                profit_tmp = profit;
                                adv->winq_stra = 1;
                                CDEBUG_LOG("adv[%u] profit[%u], increase_profit_ratio[%.2f], so set min_coeffcient[%.2f], winq_stra[%u]", 
                                    adv->user_id, profit, increase_profit_ratio, min_coeffcient, adv->winq_stra);
                            }
                        }
                        if (((tag & 2) >0) && (adv->winq_stra != 1) && (cur_coef > 1.0f)) {
                            // 上抬策略
                            // 上抬策略有adcpm_ratio和price_ratio作用，使用实际作用的adcpm_ratio而不是cur_coef
                            if (cur_coef < up_price_ratio) {
                                used_price_ratio = cur_coef;
                                used_adcpm_ratio = 1.0f;
                            } else if (cur_coef < up_adcpm_ratio * up_price_ratio) {
                                used_price_ratio = up_price_ratio;
                                used_adcpm_ratio = cur_coef / up_price_ratio;
                            } else if (fabs(cur_coef - up_adcpm_ratio * up_price_ratio) < EPS) {
                                used_price_ratio = up_price_ratio;
                                used_adcpm_ratio = up_adcpm_ratio;
                            }
                            
                            if (g_switches_on(enable_online_profit_adjust)) {
                                profit = calc_online_profit_adjust(adv, cur_winq, tac_ratio, used_price_ratio, used_adcpm_ratio, sprice_ratio, up_adjust_ratio);
                            } else {
                                profit = calc_online_profit(adv, cur_winq, tac_ratio, used_price_ratio, used_adcpm_ratio);
                            }
                            if ((profit > profit_base * decrease_profit_ratio) && (cur_winq > max_winq)) {
                                // 寻找满足利润限制的最大winq对应的winq和coef
                                max_winq = cur_winq;
                                max_coeffcient = cur_coef;
                                adv->winq_stra = 2;
                                CDEBUG_LOG("adv[%u] profit[%u], decrease_profit_ratio[%.2f], so set max_coeffcient[%.2f], max_winq[%u], winq_stra[%u]", 
                                    adv->user_id, profit, decrease_profit_ratio, max_coeffcient, max_winq, adv->winq_stra);
                            }
                        }
                    }
                    
                    
                    if (adv->winq_stra == 1) {
                        // 下压策略
                        DOWN_RATIO;
                        CDEBUG_LOG("adv[%u] ad_cpm_ratio[%.4f] after multiple with down_adcpm_ratio[%.2f], ee_fc_label[%u], ee_ratio[%.2f], winq_stra[%u]", 
                            adv->user_id, adv->ad_cpm_ratio(), down_adcpm_ratio, adv->ee_fc_label, adv->ee_ratio, adv->winq_stra);
                        
                        // winq落点
                        if (g_switches_on(enable_online_profit_adjust)) {
                            adv->winq_info.appendf("#%u_%.2f_%u_%.2f_%.2f#%.2f", 
                                adv->winq_stra, min_coeffcient, min_winq, tac_ratio, sprice_ratio, down_adcpm_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        } else {
                            adv->winq_info.appendf("#%u_%lu_%.2f_%.2f_%.2f_%.2f",
                                    adv->winq_stra, adv->ad_cpm, adv->ee_ratio, 
                                    adv->ad_cpm_ratio(), down_adcpm_ratio, min_coeffcient);
                            CDEBUG_LOG("adv[%u] winq_info[%s]", adv->user_id, adv->winq_info.c_str());

                        }

                        if (g_switches_on(enable_max_winq)){
                            adv->max_winq = min_winq;
                        }
                        
                        if (g_switches_on(enable_winq_stra_profit)) {
                            if (g_switches_on(enable_online_profit_adjust)) {
                                adv->winq_stra_profit.appendf("#%u_%.2f_%u_%.2f_%.2f#%.2f", 
                                    adv->winq_stra, min_coeffcient, min_winq, tac_ratio, sprice_ratio, down_adcpm_ratio);
                                CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                            } else {
                                adv->winq_stra_profit.appendf("#%u_%.2f_%u#%.2f", 
                                    adv->winq_stra, min_coeffcient, min_winq, down_adcpm_ratio);
                                CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                            }
                        }

                        if (g_switches_on(bes_pv_and_eshow_adjust)){
                            adv->winq_stra_profit.appendf("#%u_%u_%d_%.2f",
                            td.eshow_freq_cnt, td.winq_eshow_status, single_device_pv, td.winq_shows_up_adjust_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        }
                    }

                    if (adv->winq_stra == 2) {
                        // 上抬策略
                        SEARCH_MAX_RATIO;
                        CDEBUG_LOG("adv[%u] max_coeffcient[%.2f], and set up_adcpm_ratio[%.2f] and up_price_ratio[%.2f], price[%u], and ad_cpm_ratio[%.4f] before multiple", 
                                adv->user_id, max_coeffcient, up_adcpm_ratio, up_price_ratio, adv->price(), adv->ad_cpm_ratio());
                        
                        UP_RATIO;
                        CDEBUG_LOG("adv[%u] price[%u], and ad_cpm_ratio[%.4f] after multiple with up_adcpm_ratio[%.2f] and up_price_ratio[%.2f], winq_stra[%u]", 
                                adv->user_id, adv->price(), adv->ad_cpm_ratio(), up_adcpm_ratio, up_price_ratio, adv->winq_stra);
                        
                        // winq落点
                        if (g_switches_on(enable_online_profit_adjust)) {
                            adv->winq_info.appendf("#%u_%.2f_%u_%.2f_%.2f#%.2f_%.2f", 
                                adv->winq_stra, max_coeffcient, max_winq, tac_ratio, sprice_ratio, up_adcpm_ratio, up_price_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        } else {
                            adv->winq_info.appendf("#%u_%lu_%u_%.2f_%.2f_%.2f_%.2f_%u_%u", 
                                    adv->winq_stra, adv->ad_cpm, adv->price(), 
                                    adv->ad_cpm_ratio(), up_price_ratio, up_adcpm_ratio, max_coeffcient, 
                                    max_winq, up_reach_max_flag);
                            CDEBUG_LOG("adv[%u] winq_info[%s]", adv->user_id, adv->winq_info.c_str());
                        }

                        if (g_switches_on(enable_max_winq)){
                            adv->max_winq = max_winq;
                        }

                        if (g_switches_on(enable_winq_stra_profit)) {
                            if (g_switches_on(enable_online_profit_adjust)) {
                                adv->winq_stra_profit.appendf("#%u_%.2f_%u_%.2f_%.2f#%.2f_%.2f", 
                                    adv->winq_stra, max_coeffcient, max_winq, tac_ratio, sprice_ratio, up_adcpm_ratio, up_price_ratio);
                                CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                            } else {
                                adv->winq_stra_profit.appendf("#%u_%.2f_%u#%.2f_%.2f", 
                                    adv->winq_stra, max_coeffcient, max_winq, up_adcpm_ratio, up_price_ratio);
                                CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                            }
                        }

                        if (g_switches_on(bes_pv_and_eshow_adjust)){
                            adv->winq_stra_profit.appendf("#%u_%u_%d_%.2f",
                            td.eshow_freq_cnt, td.winq_eshow_status, single_device_pv, td.winq_shows_up_adjust_ratio);
                            CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
                        }
                    }
                }
            }
            if(!calc_bes_adcpm(adv))  continue;
            if (g_switches_on(enable_winq_guaidian_stra) && (adv->left_cpm > 0) && (adv->ad_cpm <= adv->left_cpm) && (adv->ad_cpm > 0)) {
                float extra_adcpm_ratio = 1.0;
                CDEBUG_LOG("adv[%u] extra_adcpm_ratio[%.4f] all_max_coeffcient[%.4f], extra_max_ratio[%.4f] before calc extra_adcpm_ratio",
                        adv->user_id, extra_adcpm_ratio, all_max_coeffcient, adv->extra_max_ratio);
                
                if ((adv->extra_max_ratio > all_max_coeffcient) && (all_max_coeffcient > EPS)) {
                    extra_adcpm_ratio = adv->extra_max_ratio / all_max_coeffcient;
                }
                uint64_t extra_adcpm = adv->ad_cpm * extra_adcpm_ratio;
                CDEBUG_LOG("adv[%u] extra_adcpm_ratio[%.4f] extra_adcpm[%lu], left_cpm[%lu], center_cpm[%lu]"\
                        "adv->ad_cpm[%lu] before calc extra adcpm_ratio",
                        adv->user_id, extra_adcpm_ratio, extra_adcpm, adv->left_cpm, adv->center_cpm, adv->ad_cpm);
                
                if (extra_adcpm <= adv->left_cpm) {
                    if (g_switches_on(enable_winq_adcpm_exit)) {
                        adv->ad_cpm_ratio *= (adcpm_before_winq * 1.0) / adv->ad_cpm;
                    }
                } else if ((extra_adcpm > adv->left_cpm) && (extra_adcpm <= adv->center_cpm)) {
                    adv->ad_cpm_ratio *= extra_adcpm_ratio;
                } else if (extra_adcpm > adv->center_cpm) {
                    adv->ad_cpm_ratio *= (adv->center_cpm * 1.0) / adv->ad_cpm;
                }
                CDEBUG_LOG("adv[%u] extra_adcpm_ratio[%.4f] extra_adcpm[%lu], left_cpm[%lu], center_cpm[%lu]"\
                    "adv->ad_cpm[%lu] after calc extra adcpm_ratio",
                    adv->user_id, extra_adcpm_ratio, extra_adcpm, adv->left_cpm, adv->center_cpm, adv->ad_cpm);

                adv->winq_info.appendf("#%lu_%lu_%lu_%.2f_%.2f_%lu_%.4f", 
                                    adv->left_cpm, adv->right_cpm, adv->center_cpm, adv->extra_max_ratio, 
                                    extra_adcpm_ratio, extra_adcpm, adv->ad_cpm_ratio());
                adv->winq_stra_profit.appendf("#%lu_%lu_%lu_%.2f_%.2f_%lu_%.4f", 
                                    adv->left_cpm, adv->right_cpm, adv->center_cpm, adv->extra_max_ratio, 
                                    extra_adcpm_ratio, extra_adcpm, adv->ad_cpm_ratio());
                CDEBUG_LOG("adv[%u] winq_stra_profit[%s]", adv->user_id, adv->winq_stra_profit.c_str());
            }
            if(!calc_bes_adcpm(adv))  continue;
        }
    } else {
        /*** 1.find top1 adv***/
        advt_data_t* adv_top1 = NULL;
        adv_top1 = find_top_adv(advlist);
        if (adv_top1 == NULL) {
            CDEBUG_LOG("top1 adv is NULL!");
            return 0;
        }
        
        // 如果广告为空，直接return，否则计算price和ad_cpm
        if(!calc_bes_adcpm(adv_top1)) return 0;

        adv_top1->winq_info.appendf("%lu_%u", adv_top1->ad_cpm, adv_top1->price());

        const auto &winq_list = adv_top1->winq_list;
        uint32_t winq_list_size = adv_top1->winq_list.size();
        
        uint64_t adcpm_left = 0;
        uint64_t adcpm_right = 0;
        float adcpm_ratio = 1.0;
        float price_ratio = 1.0;
        uint32_t winq_thr = 0; // 竞得率撬动比阈值，与winq一致，有10^6
        uint32_t winq_lever = 0; // 竞得率实际撬动比，与winq一致，有10^6
        float max_coeffcient = 1.0; //最大竞得率预测值对应的扶持系数
        uint32_t max_winq = 0; //最大竞得率预测值
        float cur_coef = 1.0;
        uint32_t cur_winq = 0;
        uint32_t winq_support_dict_flag = 0;
        uint32_t winq_max_coef_flag = 0;
        uint32_t winq_not_reach_flag = 0;

        CDEBUG_LOG("[before_filter] adv_top1[%u] winq_list_size[%u], winq_base[%u], ad_cpm[%llu], cmatch[%s], appsid[%s], tu[%s]", 
                adv_top1->user_id, winq_list_size, adv_top1->winq_base, adv_top1->ad_cpm, cmatch_id.c_str(), app_sid_id.c_str(), tu_id.c_str());
        
        
        if (winq_list_size < 1 || adv_top1->winq_base < 1) {
            return 0;
        }

        CDEBUG_LOG("adv_top1[%u] winq_list_size[%u], winq_base[%u], ad_cpm[%llu], cmatch[%s], appsid[%s], tu[%s]", 
                adv_top1->user_id, winq_list_size, adv_top1->winq_base, adv_top1->ad_cpm, cmatch_id.c_str(), app_sid_id.c_str(), tu_id.c_str());

        /*** 2.seek in dict and find adcpm_ratio, price_ratio, winq_thr***/
        const std::string& user_id = std::to_string(adv_top1->user_id);

        std::tuple<uint32_t, const char*, const char*> keys[] =
            {
                {WINQ_TU_USERID_DIM, user_id.c_str(), tu_id.c_str()},
                {WINQ_APPSID_USERID_DIM, user_id.c_str(), app_sid_id.c_str()},
                {WINQ_CMATCH_USERID_DIM, user_id.c_str(), cmatch_id.c_str()},
                {WINQ_TU_DIM, "*", tu_id.c_str()},
                {WINQ_APPSID_DIM, "*", app_sid_id.c_str()},
                {WINQ_CMATCH_DIM, "*", cmatch_id.c_str()},
            };

        if (BesWinqSupportDict::seek_any(keys, [&](const auto* item) {
            for (int i = 0; i< item->boost_winq_info_size(); ++i){
                adcpm_left = item->boost_winq_info(i).adcpm_left();
                adcpm_right = item->boost_winq_info(i).adcpm_right();
                if (adv_top1->ad_cpm >= adcpm_left && adv_top1->ad_cpm < adcpm_right) {
                    adcpm_ratio = item->boost_winq_info(i).adcpm_ratio();
                    price_ratio = item->boost_winq_info(i).price_ratio();
                    winq_thr = item->boost_winq_info(i).winq_thr();
                    break;
                }
            }
            return true;
            })
        ){
            winq_support_dict_flag = 1;
            CDEBUG_LOG("adv[%u] seek BesWinqSupportDict, set adcpm_ratio[%.2f], price_ratio[%.2f], winq_thr[%d], winq_support_dict_flag[%u]", 
                adv_top1->user_id, adcpm_ratio, price_ratio, winq_thr, winq_support_dict_flag);
            
            /*** 3.seek in winq_list and find max_coeffcient***/
            for (uint32_t i = 0; i < winq_list_size; ++i) {
                cur_coef = winq_list[i].first;
                cur_winq = winq_list[i].second;
                
                if ((cur_coef > 1.0f) && (cur_winq > adv_top1->winq_base)) {
                    winq_lever = static_cast<uint32_t>((cur_winq - adv_top1->winq_base)/(cur_coef - 1.0f));
                    CDEBUG_LOG("adv[%u] winq_base[%u], coeffficient[%.2f], winq[%u], winq_lever[%u]", 
                            adv_top1->user_id, adv_top1->winq_base, cur_coef, cur_winq, winq_lever);
                    
                    if ((winq_lever > winq_thr) && (cur_winq > max_winq)) {
                        // 当实际竞得率撬动比 > 竞得率撬动比阈值(找到max_coeffcient右界)时，寻找最大winq对应的max_coeffcient
                        max_winq = cur_winq;
                        max_coeffcient = cur_coef;
                        winq_max_coef_flag = 1;
                        CDEBUG_LOG("adv[%u] winq_base[%u], coefficient[%.2f], winq[%u], winq_lever[%u], winq_thr[%u] so set max_coeffcient[%.2f], max_winq[%u], winq_max_coef_flag[%u]", 
                            adv_top1->user_id, adv_top1->winq_base, winq_list[i].first, winq_list[i].second, winq_lever, winq_thr, max_coeffcient, max_winq, winq_max_coef_flag);
                    }
                }
            }

            /*** 4.set final adcpm_ratio, price_ratio base on max_coeffcient ***/
            if (price_ratio > max_coeffcient) {
                adcpm_ratio = 1.0f;
                price_ratio = max_coeffcient;
            } else if (adcpm_ratio * price_ratio > max_coeffcient) {
                adcpm_ratio = max_coeffcient / price_ratio;
            } else {
                winq_not_reach_flag = 1;
            }
            CDEBUG_LOG("adv[%u] max_coeffcient[%.2f], and set adcpm_ratio[%.2f] and price_ratio[%.2f]", 
                    adv_top1->user_id, max_coeffcient, adcpm_ratio, price_ratio);
            
            /*** 5.multiple adcpm_ratio, price_ratio ***/
            CDEBUG_LOG("adv[%u] price[%u], and ad_cpm_ratio[%.4f] before multiple", 
                    adv_top1->user_id, adv_top1->price(), adv_top1->ad_cpm_ratio());
            if (price_ratio > 1.0f) {
                adv_top1->price *= price_ratio;
            }
            if (adcpm_ratio > 1.0f) {
                adv_top1->ad_cpm_ratio *= adcpm_ratio;
            }
            CDEBUG_LOG("adv[%u] price[%u], and ad_cpm_ratio[%.4f] after multiple with adcpm_ratio[%.2f] and price_ratio[%.2f]", 
                    adv_top1->user_id, adv_top1->price(), adv_top1->ad_cpm_ratio(), adcpm_ratio, price_ratio);

            // 如果广告为空，直接return，否则计算price和ad_cpm
            if(!calc_bes_adcpm(adv_top1))  return 0;

            if (g_switches_on(enable_monitor_bes_winq)){
                adv_top1->max_winq = max_winq;
            }

            // 落点winq_info
            adv_top1->winq_info.appendf("_%lu_%lu_%lu_%u_%.2f_%.2f_%.2f_%.2f_%u_%u_%u_%u_%u_%u", 
                    adcpm_left, adcpm_right, adv_top1->ad_cpm, adv_top1->price(), adv_top1->ad_cpm_ratio(), 
                    price_ratio, adcpm_ratio, max_coeffcient, max_winq, adv_top1->winq_base, winq_thr, 
                    winq_support_dict_flag, winq_max_coef_flag, winq_not_reach_flag);
            CDEBUG_LOG("adv[%u] winq_info[%s]", adv_top1->user_id, adv_top1->winq_info.c_str());
            
        } 
    }

    return 0;
}

REGISTER_PLUGIN_FUNCTION(calc_mincpm_price)
REGISTER_PLUGIN_FUNCTION(ocpc_price_adjust)
REGISTER_PLUGIN_FUNCTION(calc_vcg_price)
REGISTER_PLUGIN_FUNCTION(calc_tax)
REGISTER_PLUGIN_FUNCTION(cut_price)
REGISTER_PLUGIN_FUNCTION(calc_first_price)
REGISTER_PLUGIN_FUNCTION(bank_accont)
REGISTER_PLUGIN_FUNCTION(set_ocpc_to_ocpm_af_price)
REGISTER_PLUGIN_FUNCTION(revise_ocpm_price_by_ctrq)
REGISTER_PLUGIN_FUNCTION(revise_ocpm_price_by_ctrq_with_dict)
REGISTER_PLUGIN_FUNCTION(andersen_selfimg_edit)
REGISTER_PLUGIN_FUNCTION(revise_ocpm_price_by_scvr_with_dict)
REGISTER_PLUGIN_FUNCTION(revise_ocpm_price_common)
REGISTER_PLUGIN_FUNCTION(bes_adjust_price)
REGISTER_PLUGIN_FUNCTION(min_price_adjust)
REGISTER_PLUGIN_FUNCTION(bes_price_upper_lower_limits)
REGISTER_PLUGIN_FUNCTION(promote_quantity_price_ratio_adjust)
REGISTER_PLUGIN_FUNCTION(calc_gsp_bes)
REGISTER_PLUGIN_FUNCTION(ocpc_feedback_price_ratio_adjust)
REGISTER_PLUGIN_FUNCTION(game_no_need_to_support)
REGISTER_PLUGIN_FUNCTION(bes_coldboot_support_new)
REGISTER_PLUGIN_FUNCTION(bes_unit_support)
REGISTER_PLUGIN_FUNCTION(bes_coldboot_cpmdelta_support)
REGISTER_PLUGIN_FUNCTION(calc_boost_thr)
REGISTER_PLUGIN_FUNCTION(remarket_audience_support_new)
REGISTER_PLUGIN_FUNCTION(bes_all_support)
REGISTER_PLUGIN_FUNCTION(bes_jinrong_boost_support)
REGISTER_PLUGIN_FUNCTION(bes_cache_diversity)
REGISTER_PLUGIN_FUNCTION(bes_mvp_cost_money)
REGISTER_PLUGIN_FUNCTION(bes_mvp_save_money)
REGISTER_PLUGIN_FUNCTION(bes_adcpm_strategy)
REGISTER_PLUGIN_FUNCTION(bes_adcpm_strategy_all)
REGISTER_PLUGIN_FUNCTION(bes_tu_user_adcpmdividbarrel)
REGISTER_PLUGIN_FUNCTION(bes_compet_vivo_boost)
REGISTER_PLUGIN_FUNCTION(bes_huawei_sug_boost)
REGISTER_PLUGIN_FUNCTION(eshop_cpc_price_ratio_adjust)
REGISTER_PLUGIN_FUNCTION(calc_gsp_vc)
REGISTER_PLUGIN_FUNCTION(calc_gfp_bes)
REGISTER_PLUGIN_FUNCTION(one_click_lift_should_take_effect)
REGISTER_PLUGIN_FUNCTION(one_click_inherit_should_take_effect)
REGISTER_PLUGIN_FUNCTION(bes_check_encourage_pics)
REGISTER_PLUGIN_FUNCTION(bes_extra_support)
REGISTER_PLUGIN_FUNCTION(bes_price_limits)
REGISTER_PLUGIN_FUNCTION(bes_fc_support)
REGISTER_PLUGIN_FUNCTION(appsid_crowd_adcpm_support)
REGISTER_PLUGIN_FUNCTION(async_redis_installed_filter)
REGISTER_PLUGIN_FUNCTION(bes_jinrong_adcpm_limit)
REGISTER_PLUGIN_FUNCTION(bes_profit_promotion)
REGISTER_PLUGIN_FUNCTION(bes_adcpm_ratio_exit)
REGISTER_PLUGIN_FUNCTION(bes_media_accelerate_coldboost_plugin)
REGISTER_PLUGIN_FUNCTION(bes_winq_extract)
REGISTER_PLUGIN_FUNCTION(bes_winq_support)
} // namespace feedas
} // namespace
