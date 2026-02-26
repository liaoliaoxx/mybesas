/***************************************************************************
 * 
 * Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/

/**
 * @file gbdt_model.h
 * @author wanlunjun(com@baidu.com)
 * @date 2017/07/26 16:30:22
 * @brief 
 *  
 **/

#include "budget_control.h"
#include <algorithm>
#include "feedas_adv_data.h"
#include "feedas_defines.h"
#include "feedas_dict.h"
#include "feedas_thread_data.h"
#include "feedas_process_data.h"
#include "data_manager_module.h"
#include "strategy_process_module.h"
#include "time.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "req_process_module.h"
#include "time.h"
#include "feedas_gflags.h"
#include "predictor_api.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include "data_prepare.h"
#include "feedas_utils.h"
#include "bes_near_line_pblog.pb.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

int show_prob_filter_fun(double show_ratio) {
    if (show_ratio <= 0) {
        return 1;
    } else if (show_ratio < 1.0) {
        struct timeval ts;
        gettimeofday(&ts, NULL);
        std::srand(ts.tv_usec);
        float rand_prob = (double)rand() / RAND_MAX;
        CDEBUG_LOG("show_prob_filter_fun: rand_prob:%0.2f, show_ratio:%0.2f",
                rand_prob, show_ratio);
        if (rand_prob > show_ratio) {
            return 1;
        }
    }

    return 0;
}

int speed_model_fea_extract(
        float * fea_buf,
        float * pv_buf,
        uint32_t fea_num,
        uint32_t pv_num,
        advt_data_t * adv) {
    /* 特征抽取 */
    if (adv == NULL
            || fea_buf == NULL
            || pv_buf == NULL
            || fea_num == 0
            || pv_num == 0) {
        CFATAL_LOG("speed model feature extract parameter error");
        return -1;
    }

    // MagicNumber注释：初期快速迭代，将特征数固定，后续升级支持特征可配置
    if (fea_num < 2 || pv_num <2) {
        CFATAL_LOG("fea_num or pv_num conf error");
        return -1;
    }

    // feature1, adv's bid
    // 单位为分
    fea_buf[0] = static_cast<float>(adv->bid);
    pv_buf[0] = 0.0;
    // feature2, adv's plan_charge
    // 单位为分
    fea_buf[1] = static_cast<float>(adv->plan_total_consume);
    pv_buf[1] = 0.0;

    CDEBUG_LOG("speed model fea_extract: %f %f",
            fea_buf[0],
            fea_buf[1]);
    return 0;
}

int get_charge_speed_by_model(advt_data_t * adv) {
    if (adv == NULL) {
        return -1;
    }
    GbdtModel* speed_model = PD()->speed_model;
    if (speed_model == NULL) {
        CFATAL_LOG("speed model is NULL");
    }

    uint32_t fea_num = PD()->speed_model_fea_num;
    uint32_t pv_num = PD()->speed_model_pv_num;
    float fea_buf[MAX_GBDT_FEA_NUM] = {0.0};
    float pv_buf[MAX_GBDT_PV_NUM] = {0.0};

    if (fea_buf == NULL || pv_buf == NULL) {
        CFATAL_LOG("fail to allocate memory for fea_buf and pv_buf");
        return -1;
    }

    // step1. feature extract
    if (speed_model_fea_extract(
                fea_buf,
                pv_buf,
                fea_num,
                fea_num,
                adv) != 0) {
        CFATAL_LOG("speed_model, fea extract failed");
        return -1;
    }

    // step2. instance predict
    double ori_chrg_speed = 0;
    if (speed_model->predict(
                fea_buf,
                pv_buf,
                fea_num,
                pv_num,
                &ori_chrg_speed) != 0) {
        ori_chrg_speed = 0;
        CWARNING_LOG("failed to predict adv's speed");
    }
    adv->oc_ori_chrg_speed = ori_chrg_speed;

    // step3. speed value regularization
    adv->oc_chrg_speed = speed_regularize(adv->oc_ori_chrg_speed);

    return 0;
}

double speed_regularize(double ori_speed) {
    double max_chrg_speed = PD()->max_charge_speed;
    double min_chrg_speed = PD()->min_charge_speed;
    return (double)max(min(ori_speed, max_chrg_speed), min_chrg_speed);
}

bool game_mid_page_charge_control(
        advt_data_t * adv,
        im::remix::QueryContext *q_ctx,
        const PluginParams* params) {
    if (adv == NULL || params == NULL) {
        return false;
    }
    double total_consume = (double)(adv->plan_total_consume);
    double charge_ratio = (double)(params->game_midpage_video_charge_ratio());
    uint32_t game_midpage_video_budget_id = (uint32_t)(params->game_midpage_video_budget_id());

    std::map<uint32_t, adv_consume_t>::iterator it = adv->multi_id_consume_map.begin();
    for (; it != adv->multi_id_consume_map.end(); ++it) {
        CDEBUG_LOG("budget_id:%u, winfoid:%lu, plan_id:%lu, plan_consume:%u, total_consume:%0.2f",
                it->first, adv->winfo_id, adv->plan_id, it->second.plan_consume, total_consume);
        if (it->first == game_midpage_video_budget_id) {
            if (it->second.plan_consume < total_consume * charge_ratio) {
                return false;
            }
            else {
                return true;
            }
        }
    }
    return false;
}
char CONST_SPEED_EXP_PLAN[] = "const_speed_exp_plan";
char CONST_SPEED_ROIQ_DIS_DICT[] = "const_speed_roiq_dis_dict";
char BUDGET_PACING_EXP_PLAN_DICT[] = "budget_pacing_exp_plan_dict";
char BUDGET_PACING_HOUR_RATIO_DICT[] = "budget_pacing_hour_ratio_dict";
char BUDGET_PACING_ROIQ_DIS_DICT[] = "budget_pacing_roiq_dis_dict";
void execute_budget_pacing_v1(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        const PluginParams* params,
        uint32_t src_id) {
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t * adv = *iter;
        if (adv == NULL) {
            return;
        }

        // 只针对ocpx二阶段生效
        if (adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("bpacing plan[%llu] is not ocpx 2sec, continue", adv->plan_id);
            ++iter;
            continue;
        }

        // 只有在字典里的plan才生效策略
        if (BudgetPacingExpPlanDict::seek(adv->plan_id) == NULL) {
            CDEBUG_LOG("bpacing plan[%llu] is not in exp_dict", adv->plan_id);
            ++iter;
            continue;
        }

        if (adv->plan_feed_budget == 0 || adv->plan_feed_budget == DFT_BUDGET_VALUE) {
            CDEBUG_LOG("bpacing plan[%llu] budget is ineffective", adv->plan_id);
            ++iter;
            continue;
        }

        // 获取广告投放计划
        time_t t;
        struct tm _tm;
        struct tm * timeinfo = NULL;
        time(&t);
        timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
        if (timeinfo == NULL) {
            return;
        }
        uint32_t wday = timeinfo->tm_wday; /*0代表周日*/
        uint32_t hour = timeinfo->tm_hour;
        uint32_t today_cyc_time = adv->cyc_time[(wday + 6) % 7]; /*index为0代表周一*/
        double all_day_ratio_sum = 0.0;
        double passed_hour_ratio_sum = 0.0;
        for (uint32_t i = 0; i < DAY_HOUR_NUM; i++) {
            if (today_cyc_time & (0x01 << (23 - i))) {
                /*从0点开始查看是否可以投放*/
                const feed::feedas::new_dict::z::BudgetPacingHourRatio::V* hour_ratio_ptr = NULL;
                if ((hour_ratio_ptr = BudgetPacingHourRatio::seek(i)) != NULL) {
                    /*全天所有可投放时间段的预计消费总和*/
                    all_day_ratio_sum += hour_ratio_ptr->ratio();
                    CDEBUG_LOG("bpacing plan[%llu] hour[%u] ratio[%0.2f]",
                            adv->plan_id, i, hour_ratio_ptr->ratio());
                    /*已经过去的可投放时间区间预计消费比例和当前投放时间段的预计消费比例*/
                    if (i <= hour) {
                        passed_hour_ratio_sum += hour_ratio_ptr->ratio();
                    }
                }
            }
        }
        CDEBUG_LOG("bpacing all_day_ratio_sum[%0.2f] passed_hour_ratio_sum[%0.2f]",
                all_day_ratio_sum, passed_hour_ratio_sum);
        if (FLAGS_bda_test) {
            passed_hour_ratio_sum = 1.0;
        }

        // pacing algorithm: 当剩余预算小于预估的剩余消费空间时，按照动态roiq门槛进行截断
        if (all_day_ratio_sum <= 0) {
            ++iter;
            continue;
        }
        float buffer = PD()->global_params_conf->budget_pacing_v1_buffer();
        float left_budget_ratio = (adv->plan_feed_budget - adv->plan_total_consume) * 1.0 /
                adv->plan_feed_budget;
        float left_consume_space_ratio = (all_day_ratio_sum - passed_hour_ratio_sum * buffer) /
                all_day_ratio_sum;
        if (left_consume_space_ratio <= 0 || left_budget_ratio <=0) {
            ++iter;
            continue;
        };

        // 取值范围[1,2,3,4,5,6,7,8,9]
        uint32_t control_ratio = ceil(left_budget_ratio / left_consume_space_ratio * 10);
        if (control_ratio <= 0 || control_ratio >= 10) {
            ++iter;
            continue;
        }
        CDEBUG_LOG("bpacing check plan[%llu] budget[%llu] consume[%u] a_r[%0.2f] p_r[%0.2f] "
                "buffer[%0.2f] l_b_r[%0.2f] l_c_r[%0.2f] c_r[%u]",
                adv->plan_id, adv->plan_feed_budget, adv->plan_total_consume, all_day_ratio_sum,
                passed_hour_ratio_sum, buffer, left_budget_ratio, left_consume_space_ratio,
                control_ratio);

        // 获取roiq动态门槛
        const feed::feedas::new_dict::z::BudgetPacingRoiqDisDict::V* roiq_dis_res_ptr = NULL;
        if ((roiq_dis_res_ptr = BudgetPacingRoiqDisDict::seek(src_id, control_ratio)) != NULL) {
            CDEBUG_LOG("bpacing srcid[%u]", src_id);
        } else if ((roiq_dis_res_ptr = BudgetPacingRoiqDisDict::seek(DEFAULT_PACING_SRCID, control_ratio)) != NULL) {
            CDEBUG_LOG("bpcing srcid2[%u]", DEFAULT_PACING_SRCID);
        } else {
            CDEBUG_LOG("bpacing srcid[%u] is not right", src_id);
            ++iter;
            continue;
        }

        if (g_switches_on(reshow_ads_pass_flt_strategy) && adv->need_reshow) {
            CDEBUG_LOG("reshow ad[%lu] pass BUDGET_PACING_FLT", adv->idea_id);
            ++iter;
            continue;
        }
        
        // 按照动态门槛过滤
        uint32_t roiq_threshold = roiq_dis_res_ptr->roiq_threshold();
        if (roiq_threshold > 0 && adv->orig_roiq < roiq_threshold) {
            CDEBUG_LOG("bpacing filter adv[%llu] srcid[%u] level[%u] thr[%u] roiq[%u]",
                    adv->plan_id, src_id, control_ratio, roiq_threshold, adv->orig_roiq);
            RECORD_ADV_MONITOR(q_ctx, adv, BUDGET_PACING_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "budget pacing flt");
            iter = advlist->delete_adv(iter, BUDGET_PACING_FLT_NUM);
            continue;
        }

        CDEBUG_LOG("bpacing adv[%llu] is good", adv->plan_id);
        ++iter;
    }

    return;
};

bool get_consume_info(advt_data_t * adv,
        double & pass_consume_ratio,
        double & all_day_consume_ratio,
        double & hour_before_consume_ratio,
        double & now_hour_consume_ratio) {
    if (adv == NULL) {
        CDEBUG_LOG("adv is null");
        return false;
    }
    time_t t;
    struct tm _tm;
    struct tm * timeinfo = NULL;
    time(&t);
    timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
    if (timeinfo == NULL) {
        return false;
    }
    uint32_t wday = timeinfo->tm_wday; /*0代表周日*/
    uint32_t hour = timeinfo->tm_hour;
    uint32_t minutes = timeinfo->tm_min;
    uint32_t today_cyc_time = adv->cyc_time[(wday + 6) % 7]; /*index为0代表周一*/
    uint32_t minutes_of_one_hour = 60;
    if (today_cyc_time == 0) {
        CDEBUG_LOG("today_cyc_time is zero");
        return false;
    }
    if (FLAGS_bda_test) {
        hour = 12;
        minutes = 10;
        CDEBUG_LOG("fix bda hour[%u] minutes[%u]", hour, minutes);
    }
    for (uint32_t i = 0; i < DAY_HOUR_NUM; i++) {
        if (today_cyc_time & (0x01 << (23 - i))) {
            /*从0点开始查看是否可以投放*/
            const feed::feedas::new_dict::z::BudgetPacingHourRatio::V* consume_hour_ratio_ptr = NULL;
            if ((consume_hour_ratio_ptr = BudgetPacingHourRatio::seek(i)) != NULL) {
                /*全天所有可投放时间段的预计消费总和*/
                all_day_consume_ratio += consume_hour_ratio_ptr->ratio();
                CDEBUG_LOG("const_p plan_id[%llu] consume_hour_ratio is:%0.2f in hour:%u",
                        adv->plan_id, consume_hour_ratio_ptr->ratio(), i);
                /*已经过去的可投放时间区间预计消费比例和当前投放时间段的预计消费比例*/
                if (i <= hour) {
                    pass_consume_ratio += consume_hour_ratio_ptr->ratio();
                }

                // divide one hour into m buckets futher, to smooth the consumption curve
                if (i < hour) {
                    hour_before_consume_ratio += consume_hour_ratio_ptr->ratio();
                } else if (i == hour) {
                    uint32_t m_buckets = PD()->global_params_conf->const_speed_buckets_num();
                    if (m_buckets <= 0 || m_buckets > minutes_of_one_hour) {
                        CFATAL_LOG("unvalid const_speed_buckets_num in global_params_conf");
                        now_hour_consume_ratio = consume_hour_ratio_ptr->ratio();
                        continue;
                    }
                    uint32_t now_bucket = minutes / (minutes_of_one_hour / m_buckets) + 1;
                    double bucket_ratio =
                        ((now_bucket * 1.0) / m_buckets) * consume_hour_ratio_ptr->ratio();
                    now_hour_consume_ratio = bucket_ratio;
                }
            } else {
                CWARNING_LOG("const_p there is no consume ratio in dict when hour = %u", i);
                return false;
            }
        }
    }
    CDEBUG_LOG("const_p adv[%llu], all_day_consume_ratio:%0.2f, pass_consume_ratio:%0.2f,"
            " hour_before_consume_ratio:%0.2f, now_hour_consume_ratio:%0.2f hour:%u m:%u",
            adv->plan_id, all_day_consume_ratio, pass_consume_ratio,
            hour_before_consume_ratio, now_hour_consume_ratio, hour, minutes);
    return true;
}

bool get_consume_info_v3(advt_data_t * adv,
        double & pass_consume_ratio,
        double & all_day_consume_ratio,
        double & hour_before_consume_ratio,
        double & now_hour_consume_ratio,
        bool & should_slowed_in_first_n_minutes) {
    if (adv == NULL) {
        CDEBUG_LOG("adv is null");
        return false;
    }
    time_t t;
    struct tm _tm;
    struct tm * timeinfo = NULL;
    time(&t);
    timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
    if (timeinfo == NULL) {
        return false;
    }
    uint32_t wday = timeinfo->tm_wday; /*0代表周日*/
    uint32_t hour = timeinfo->tm_hour;
    uint32_t minutes = timeinfo->tm_min;
    uint32_t today_cyc_time = adv->cyc_time[(wday + 6) % 7]; /*index为0代表周一*/
    uint32_t minutes_of_one_hour = 60;
    if (today_cyc_time == 0) {
        CDEBUG_LOG("today_cyc_time is zero");
        return false;
    }
    if (FLAGS_bda_test) {
        hour = 12;
        minutes = 10;
        CDEBUG_LOG("fix bda hour[%u] minutes[%u]", hour, minutes);
    }
    /*plan投放期间的前n分钟时间内限制投放概率*/
    uint32_t n_minutes_threshold = PD()->global_params_conf->const_speed_n_minutes_threshold();
    bool is_first_hour = false;
    for (uint32_t i = 0; i < DAY_HOUR_NUM; i++) {
        if (today_cyc_time & (0x01 << (23 - i))) {
            /*从0点开始查看是否可以投放*/
            if (is_first_hour == false) {
                is_first_hour = true;
                if (n_minutes_threshold > 0 && i == hour && minutes < n_minutes_threshold) {
                    should_slowed_in_first_n_minutes = true;
                    CDEBUG_LOG("adv should be slowed for current_time is in the first n minutes");
                }
            }
            const feed::feedas::new_dict::z::BudgetPacingHourRatio::V* consume_hour_ratio_ptr = NULL;
            if ((consume_hour_ratio_ptr = BudgetPacingHourRatio::seek(i)) != NULL) {
                /*全天所有可投放时间段的预计消费总和*/
                all_day_consume_ratio += consume_hour_ratio_ptr->ratio();
                CDEBUG_LOG("const_p plan_id[%llu] consume_hour_ratio is:%0.2f in hour:%u",
                        adv->plan_id, consume_hour_ratio_ptr->ratio(), i);
                /*已经过去的可投放时间区间预计消费比例和当前投放时间段的预计消费比例*/
                if (i <= hour) {
                    pass_consume_ratio += consume_hour_ratio_ptr->ratio();
                }

                // divide one hour into m buckets futher, to smooth the consumption curve
                if (i < hour) {
                    hour_before_consume_ratio += consume_hour_ratio_ptr->ratio();
                } else if (i == hour) {
                    uint32_t m_buckets = PD()->global_params_conf->const_speed_buckets_num();
                    if (m_buckets <= 0 || m_buckets > minutes_of_one_hour) {
                        CFATAL_LOG("unvalid const_speed_buckets_num in global_params_conf");
                        now_hour_consume_ratio = consume_hour_ratio_ptr->ratio();
                        continue;
                    }
                    uint32_t now_bucket = minutes / (minutes_of_one_hour / m_buckets) + 1;
                    double bucket_ratio =
                        ((now_bucket * 1.0) / m_buckets) * consume_hour_ratio_ptr->ratio();
                    now_hour_consume_ratio = bucket_ratio;
                }
            } else {
                CWARNING_LOG("const_p there is no consume ratio in dict when hour = %u", i);
                return false;
            }
        }
    }
    CDEBUG_LOG("const_p adv[%llu], all_day_consume_ratio:%0.2f, pass_consume_ratio:%0.2f,"
            " hour_before_consume_ratio:%0.2f, now_hour_consume_ratio:%0.2f hour:%u m:%u",
            adv->plan_id, all_day_consume_ratio, pass_consume_ratio,
            hour_before_consume_ratio, now_hour_consume_ratio, hour, minutes);
    return true;
}

bool constant_speed_delivery_with_pacing(
        advt_data_t * adv,
        uint32_t src_id) {

    if (adv == NULL) {
        return false;
    }

    const double EPSILON = 1e-9;
    double coefficient_a = PD()->global_params_conf->const_speed_pacing_coefficient_a();
    double pacing_buffer = PD()->global_params_conf->const_speed_pacing_buffer();
    if (coefficient_a < EPSILON || pacing_buffer < EPSILON) {
        CWARNING_LOG("global params const_speed_pacing_coefficient_a or "
                "const_speed_pacing_buffer is not right");
        return false;
    }

    uint64_t plan_budget = (adv->plan_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->plan_feed_budget;
    uint64_t user_budget = (adv->user_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->user_feed_budget;

    uint64_t control_budget = plan_budget;
    if (user_budget > 0) {
        if (plan_budget == 0 || user_budget < plan_budget) {
            control_budget = user_budget;
            CDEBUG_LOG("speed pacing adv[%llu] use user budget with pbudget[%llu] ubudget[%llu]",
                    adv->plan_id, adv->plan_feed_budget, adv->user_feed_budget);
        }
    }

    if (control_budget == 0) {
        CDEBUG_LOG("speed pacing adv[%llu] budget[%llu] is unavailable",
                adv->plan_id, control_budget);
        return false;
    }

    uint32_t plan_consume = adv->plan_total_consume;
    double pass_exp_consume_ratio = adv->pass_consume_ratio;
    double all_day_exp_consume_ratio = adv->all_day_consume_ratio;
    double hour_before_exp_consume_ratio = adv->hour_before_consume_ratio;
    double now_hour_exp_consume_ratio = adv->now_hour_consume_ratio;

    if (fabs(all_day_exp_consume_ratio) <= EPSILON) {
        CDEBUG_LOG("speed adv[%llu] all_day_ratio[%0.2f] not available",
                adv->plan_id, all_day_exp_consume_ratio);
        return false;
    }

    /*计划投放期间的前n分钟时间内限制投放概率*/
    if (g_switches_on(enable_slowed_in_first_n_minutes) || 
            (g_switches_on(enable_const_speed_aatest_v2) && adv->hit_const_speed_exp_plan)){
        if (adv->slowed_in_first_n_minutes) {
            uint64_t budget_upper_limit = PD()->global_params_conf->budget_limit_first_n_minutes();
            double show_prob = PD()->global_params_conf->show_prob_first_n_minutes();
            if (show_prob > EPSILON &&
                    budget_upper_limit > 0 && control_budget <= budget_upper_limit) {
                uint32_t is_hit = show_prob_filter_fun(show_prob);
                CDEBUG_LOG("adv[%llu] shoule be slowed, show_prob[%.2f], budget[%llu]",
                        adv->plan_id, show_prob, control_budget);
                if (FLAGS_bda_test) {
                    is_hit = 0;
                }
                if (is_hit == 1) {
                    CDEBUG_LOG("probability filterd adv[%llu]", adv->plan_id);
                    return true;
                }
            }
        }
    }

    /* 如果超出小时级别的消费阈值，则停止展现 */
    double diff_value = plan_consume * 1.0 / control_budget -
        pass_exp_consume_ratio / all_day_exp_consume_ratio * coefficient_a;
    if (diff_value > EPSILON) {
        CDEBUG_LOG("spacing certain filter adv[%llu] consume[%u] budget[%llu] pr[%0.2f]"
                " ar[%0.2f], coe[%0.2f]", adv->plan_id, plan_consume, control_budget,
                pass_exp_consume_ratio, all_day_exp_consume_ratio, coefficient_a);
        return true;
    }

    /* 基于pacing策略进行过滤*/
    double left_budget_ratio = (control_budget - plan_consume) * 1.0 / control_budget;
    double passed_consume_space_ratio = (hour_before_exp_consume_ratio +
            now_hour_exp_consume_ratio) * pacing_buffer;
    double left_consume_space_ratio = (all_day_exp_consume_ratio - passed_consume_space_ratio)
            / all_day_exp_consume_ratio;
    if (left_budget_ratio < EPSILON || left_consume_space_ratio < EPSILON || 
            left_budget_ratio > left_consume_space_ratio) {
        CDEBUG_LOG("speed pacing unavailable negative value, return");
        return false;
    }

    uint32_t control_ratio = 0;
    if (g_switches_on(enable_dynamic_threshold_pacing)) {
        CDEBUG_LOG("enable_dynamic_threshold_pacing is on");
        uint32_t threshold_num = PD()->global_params_conf->budget_pacing_threshold_num();
        float adjust_ratio = PD()->global_params_conf->speed_pacing_adjust_ratio();
        control_ratio = ceil(
                left_budget_ratio / left_consume_space_ratio * adjust_ratio * threshold_num);
        if (g_switches_on(constant_speed_delivery_align_with_ocpx2) ||
                (g_switches_on(enable_const_speed_aatest) && adv->hit_const_speed_exp_plan)) {
            double pacing_buffer_v2 = PD()->global_params_conf->const_speed_pacing_buffer_v2();
            double pacing_factor = PD()->global_params_conf->const_speed_pacing_factor();
            double pacing_factor_t = PD()->global_params_conf->const_speed_pacing_factor_t();
            if (pacing_buffer_v2 < EPSILON || pacing_factor < EPSILON || pacing_factor_t < EPSILON) {
                CDEBUG_LOG("pacing_buffer_v2 or pacing_factor or pacing_factor_t is not right");
                return false;
            }
            passed_consume_space_ratio = (hour_before_exp_consume_ratio +
                    now_hour_exp_consume_ratio) * pacing_buffer_v2;
            left_consume_space_ratio = (all_day_exp_consume_ratio - passed_consume_space_ratio)
                    / all_day_exp_consume_ratio;
            if (left_budget_ratio < EPSILON || left_consume_space_ratio < EPSILON ||
                    left_budget_ratio > left_consume_space_ratio) {
                CDEBUG_LOG("speed pacing unavailable negative value, return");
                return false;
            }
            control_ratio = ceil(
                    pacing_factor * pow(left_budget_ratio / left_consume_space_ratio, pacing_factor_t) * threshold_num);
            if (g_switches_on(add_time_factor) ||
                    (g_switches_on(enable_const_speed_aatest_v2) && adv->hit_const_speed_exp_plan)) {
                /*获取每小时内随分钟变化的时间因子，作用到展现概率上*/
                double time_fator_t = PD()->global_params_conf->const_speed_time_factor_t();
                uint32_t minutes_base = PD()->global_params_conf->const_speed_minutes_base();
                time_t t;
                struct tm _tm;
                struct tm * timeinfo = NULL;
                time(&t);
                timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
                if (time_fator_t > EPSILON && minutes_base > 0 && timeinfo != NULL) {
                    uint32_t minutes = timeinfo->tm_min;
                    if (FLAGS_bda_test) {
                        minutes = 10;
                    }
                    double prob_time_ratio = pow((minutes + 1) * 1.0 / minutes_base, time_fator_t);
                    control_ratio = ceil(
                            prob_time_ratio * pacing_factor *
                                    pow(left_budget_ratio / left_consume_space_ratio, pacing_factor_t) * threshold_num);
                }
            }
            CDEBUG_LOG("adv[%llu] pacing_buffer_v2:%.2f, pacing_factor:%.2f, pacing_factor_t:%.2f,"
                    " left_consume_space_ratio:%.2f, control_ratio:%u", adv->plan_id, pacing_buffer_v2,
                    pacing_factor, pacing_factor_t, left_consume_space_ratio, control_ratio);
        }
        CDEBUG_LOG("speed pacing adv[%llu], t_num[%u], a_r[%0.2f]",
                adv->plan_id, threshold_num, adjust_ratio);
        if (control_ratio <=0 || control_ratio >= threshold_num) {
            CDEBUG_LOG("ctrl_ratio2[%u] runs out", control_ratio);
            return false;
        }
    } else {
        // 取值范围[1,2,3,4,5,6,7,8,9]
        control_ratio = ceil(left_budget_ratio / left_consume_space_ratio * 10);
        if (control_ratio <= 0 || control_ratio >= 10) {
            CDEBUG_LOG("ctrl_ratio[%u] runs out", control_ratio);
            return false;
        }
    }
    CDEBUG_LOG("speed pacing adv[%llu] budget[%llu] consume[%u] lbr[%0.2f] hb[%0.2f] nh[%0.2f]"
            "pb[%0.2f] pcsr[%0.2f] aday[%0.2f] lcsr[%0.2f] ctraio[%u]", adv->plan_id,
            control_budget, plan_consume, left_budget_ratio, hour_before_exp_consume_ratio,
            now_hour_exp_consume_ratio, pacing_buffer, passed_consume_space_ratio,
            all_day_exp_consume_ratio, left_consume_space_ratio, control_ratio);

    // 获取roiq动态门槛
    const feed::feedas::new_dict::z::ConstSpeedRoiqDisDict::V* roiq_dis_res_ptr = NULL;
    if ((roiq_dis_res_ptr = ConstSpeedRoiqDisDict::seek(src_id, control_ratio)) != NULL) {
        CDEBUG_LOG("speed pacing srcid[%u]", src_id);
    } else if ((roiq_dis_res_ptr = ConstSpeedRoiqDisDict::seek(DEFAULT_PACING_SRCID, control_ratio)) != NULL) {
        CDEBUG_LOG("speed pcing srcid2[%u]", DEFAULT_PACING_SRCID);
    } else {
        CDEBUG_LOG("speed pacing srcid[%u] is not right", src_id);
        return false;
    }

    // 按照动态门槛过滤
    uint32_t roiq_threshold = roiq_dis_res_ptr->roiq_threshold();
    if (roiq_threshold > 0 && adv->orig_roiq < roiq_threshold) {
        CDEBUG_LOG("speed pacing filter adv[%llu] srcid[%u] level[%u] thr[%u] roiq[%u]",
                adv->plan_id, src_id, control_ratio, roiq_threshold, adv->orig_roiq);
        if (FLAGS_bda_test) {
            return false;
        }
        return true;
    }

    CDEBUG_LOG("speed pacing adv[%llu] is good", adv->plan_id);
    return false;
}

bool constant_speed_delivery_base(advt_data_t * adv) {
    if (adv == NULL) {
        return false;
    }

    const double EPSILON = 1e-9;
    double coefficient_a = PD()->global_params_conf->coefficient_a();
    double ctrl_ratio = PD()->global_params_conf->const_speed_bucket_ctrl_ratio();
    double ctrl_ratio_limit = PD()->global_params_conf->const_speed_bucket_ctrl_limit();
    if (coefficient_a < EPSILON || ctrl_ratio < EPSILON || ctrl_ratio_limit < EPSILON) {
        CDEBUG_LOG("global params coefficient_a or const_speed_bucket_ctrl_ratio or "
                "const_speed_bucket_ctrl_limit is not right");
        return false;
    }

    uint64_t plan_budget = (adv->plan_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->plan_feed_budget;
    uint64_t user_budget = (adv->user_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->user_feed_budget;

    uint64_t control_budget = plan_budget;
    if (user_budget > 0) {
        if (plan_budget == 0 || user_budget < plan_budget) {
            control_budget = user_budget;
            CDEBUG_LOG("adv[%llu] use user budget with pbudget[%llu] ubudget[%llu]",
                    adv->plan_id, adv->plan_feed_budget, adv->user_feed_budget);
        }
    }

    if (control_budget == 0) {
        CDEBUG_LOG("adv[%llu] budget[%llu] is not available", adv->plan_id, control_budget);
        return false;
    }

    uint32_t plan_consume = adv->plan_total_consume;
    double pass_exp_consume_ratio = adv->pass_consume_ratio;
    double all_day_exp_consume_ratio = adv->all_day_consume_ratio;
    double hour_before_exp_consume_ratio = adv->hour_before_consume_ratio;
    double now_hour_exp_consume_ratio = adv->now_hour_consume_ratio;

    if (fabs(all_day_exp_consume_ratio) <= EPSILON) {
        CDEBUG_LOG("adv[%llu] all_day_ratio[%0.2f] not available",
                adv->plan_id, all_day_exp_consume_ratio);
        return false;
    }

    /*计划投放期间的前n分钟时间内限制投放概率*/
    if (g_switches_on(enable_slowed_in_first_n_minutes) ||
            (g_switches_on(enable_const_speed_aatest_v2) && adv->hit_const_speed_exp_plan)){
        if (adv->slowed_in_first_n_minutes) {
            uint64_t budget_upper_limit = PD()->global_params_conf->budget_limit_first_n_minutes();
            double show_prob = PD()->global_params_conf->show_prob_first_n_minutes();
            if (show_prob > EPSILON &&
                    budget_upper_limit > 0 && control_budget <= budget_upper_limit) {
                uint32_t is_hit = show_prob_filter_fun(show_prob);
                CDEBUG_LOG("adv[%llu] shoule be slowed, show_prob[%.2f], budget[%llu]",
                        adv->plan_id, show_prob, control_budget);
                if (FLAGS_bda_test) {
                    is_hit = 0;
                }
                if (is_hit == 1) {
                    CDEBUG_LOG("probability filterd adv[%llu]", adv->plan_id);
                    return true;
                }
            }
        }
    }

    /* 如果超出小时级别的消费阈值，则停止展现 */
    double diff_value = plan_consume * 1.0 / control_budget -
        pass_exp_consume_ratio / all_day_exp_consume_ratio * coefficient_a;
    if (diff_value > EPSILON) {
        CDEBUG_LOG("certain filter adv[%llu] consume[%u] budget[%llu] pr[%0.2f]"
                " ar[%0.2f], coe[%0.2f]", adv->plan_id, plan_consume, control_budget,
                pass_exp_consume_ratio, all_day_exp_consume_ratio, coefficient_a);
        return true;
    }

    /* 非ocpx二阶段广告的匀速控制-使用分钟粒度控制 对齐ocpx二阶段广告*/
    if (g_switches_on(constant_speed_delivery_align_with_ocpx2) || 
            (g_switches_on(enable_const_speed_aatest) && adv->hit_const_speed_exp_plan)) {
        double base_buffer = PD()->global_params_conf->const_speed_base_buffer(); 
        double base_factor = PD()->global_params_conf->const_speed_base_factor();
        double base_factor_t = PD()->global_params_conf->const_speed_base_factor_t();
        double base_prob_limit = PD()->global_params_conf->const_speed_base_prob_limit();
 
        if (base_buffer < EPSILON || base_factor < EPSILON || 
                base_factor_t < EPSILON || base_prob_limit < EPSILON) {
            CDEBUG_LOG("base_buffer or base_factor or base_factor_t is not right");
            return false;
        }
        double left_budget_ratio = (control_budget - plan_consume) * 1.0 / control_budget;
        double passed_consume_space_ratio = (hour_before_exp_consume_ratio +
                now_hour_exp_consume_ratio) * base_buffer;
        double left_consume_space_ratio = (all_day_exp_consume_ratio - passed_consume_space_ratio)
                / all_day_exp_consume_ratio;
        CDEBUG_LOG("adv[%llu] left_budget_ratio:%.2f, passed_consume_space_ratio:%.2f,"
                " left_consume_space_ratio:%.2f",
                adv->plan_id, left_budget_ratio, passed_consume_space_ratio, left_consume_space_ratio);

        if (left_budget_ratio < EPSILON || left_consume_space_ratio < EPSILON) {
            CDEBUG_LOG("left_budget_ratio or left_consume_space_ratio is not right, return");
            return false;
        }
        if (left_budget_ratio < left_consume_space_ratio) {
            double show_prob = base_factor * pow(left_budget_ratio / left_consume_space_ratio, base_factor_t);
            if (g_switches_on(add_time_factor) ||
                    (g_switches_on(enable_const_speed_aatest_v2) && adv->hit_const_speed_exp_plan)) {
                /*获取每小时内随分钟变化的时间因子，作用到展现概率上*/
                double time_fator_t = PD()->global_params_conf->const_speed_time_factor_t();
                uint32_t minutes_base = PD()->global_params_conf->const_speed_minutes_base();
                time_t t;
                struct tm _tm;
                struct tm * timeinfo = NULL;
                time(&t);
                timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
                if (time_fator_t > EPSILON && minutes_base > 0 && timeinfo != NULL) {
                    uint32_t minutes = timeinfo->tm_min;
                    if (FLAGS_bda_test) {
                        minutes = 10;
                    }
                    double prob_time_ratio = pow((minutes + 1) * 1.0 / minutes_base, time_fator_t);
                    show_prob = prob_time_ratio * base_factor *
                            pow(left_budget_ratio / left_consume_space_ratio, base_factor_t);
                }
            }
            CDEBUG_LOG("adv[%llu] show_prob[%0.2f]", adv->plan_id, show_prob);
            if (show_prob < base_prob_limit) {
                show_prob = base_prob_limit;
                CDEBUG_LOG("adv[%llu] show_prob changed[%0.2f]", adv->plan_id, show_prob);
            }
            uint32_t is_hit = show_prob_filter_fun(show_prob);
            if (FLAGS_bda_test) {
                is_hit = 0;
            }
            if (is_hit == 1) {
                CDEBUG_LOG("probability filterd adv[%llu]", adv->plan_id);
                return true;
            }
        }
    } else {
        /* 匀速三期: 进行更细时间力度分桶，按概率过滤*/
        double now_hour_real = plan_consume * 1.0 / control_budget -
            hour_before_exp_consume_ratio / all_day_exp_consume_ratio * coefficient_a;
        double now_hour_allocate = now_hour_exp_consume_ratio / all_day_exp_consume_ratio;
        CDEBUG_LOG("terms consume[%u], budget[%llu], h_b_ratio[%0.2f], all_d_ratio[%0.2f],"
                " coe[%0.2f], n_h_ratio[%0.2f] n_h_real[%0.2f], n_h_a[%0.2f], adv[%llu]",
                plan_consume, control_budget, hour_before_exp_consume_ratio,
                all_day_exp_consume_ratio, coefficient_a, now_hour_exp_consume_ratio,
                now_hour_real, now_hour_allocate, adv->plan_id);

        if (now_hour_real > 0 && now_hour_real > now_hour_allocate) {
            double show_prob = now_hour_allocate / now_hour_real * ctrl_ratio;
            CDEBUG_LOG("term3 adv[%llu] show_prob[%0.2f]", adv->plan_id, show_prob);
            if (show_prob < ctrl_ratio_limit) {
                show_prob = ctrl_ratio_limit;
                CDEBUG_LOG("adv[%llu] show_prob changed[%0.2f]", adv->plan_id, show_prob);
            }
            uint32_t is_hit = show_prob_filter_fun(show_prob);
            if (FLAGS_bda_test) {
                is_hit = 0;
            }
            if (is_hit == 1) {
                CDEBUG_LOG("probability filterd adv[%llu] cratio[%0.2f] climit[%0.2f] prob[%0.2f]",
                        adv->plan_id, ctrl_ratio, ctrl_ratio_limit, show_prob);
                return true;
            }
        }
    }

    return false;
}

void constant_speed_delivery(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        const PluginParams* params,
        uint32_t src_id) {
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t * adv = *iter;
        if (adv == NULL) {
            return;
        }

        bool is_hit_exp_plan = false;
        if (ConstSpeedExpPlan::seek(adv->plan_id) != NULL) {
            CDEBUG_LOG("const speed adv[%llu] is hit exp plan", adv->plan_id);
            is_hit_exp_plan = true;
            //圈plan做aa实验
            if (g_switches_on(enable_const_speed_aatest)) {
                adv->hit_const_speed_exp_plan = 1;
                CDEBUG_LOG("adv[%llu] set hit flag", adv->plan_id);
            }
        }

        if (!g_switches_on(open_constant_speed_strategy) && !is_hit_exp_plan) {
            CDEBUG_LOG("adv[%llu] switch is closed and not hit exp, continue", adv->plan_id);
            ++iter;
            continue;
        }

        if (adv->delivery_status != CONSTANT_SPEED_DELIVERY) {
            CDEBUG_LOG ("plan[%llu] is not applied on constant_speed_delivery", adv->plan_id);
            ++iter;
            continue;
        }

        CDEBUG_LOG("plan[%llu] start constant speed strategy", adv->plan_id);

        /*计算匀速投放消费比例*/
        double pass_exp_consume_ratio = 0.0;
        double all_day_exp_consume_ratio = 0.0;
        double hour_before_exp_consume_ratio = 0.0;
        double now_hour_exp_consume_ratio = 0.0;
        if (g_switches_on(enable_slowed_in_first_n_minutes) ||
                (g_switches_on(enable_const_speed_aatest_v2) && adv->hit_const_speed_exp_plan)) {
            bool should_slowed_in_first_n_minutes = false;
            if (get_consume_info_v3(adv, pass_exp_consume_ratio, all_day_exp_consume_ratio,
                    hour_before_exp_consume_ratio, now_hour_exp_consume_ratio, should_slowed_in_first_n_minutes)) {
                        adv->pass_consume_ratio = pass_exp_consume_ratio;
                        adv->all_day_consume_ratio = all_day_exp_consume_ratio;
                        adv->hour_before_consume_ratio = hour_before_exp_consume_ratio;
                        adv->now_hour_consume_ratio = now_hour_exp_consume_ratio;
                        adv->slowed_in_first_n_minutes = should_slowed_in_first_n_minutes;
            } 
        } else {
            if (get_consume_info(adv, pass_exp_consume_ratio, all_day_exp_consume_ratio,
                        hour_before_exp_consume_ratio, now_hour_exp_consume_ratio)) {
                adv->pass_consume_ratio = pass_exp_consume_ratio;
                adv->all_day_consume_ratio = all_day_exp_consume_ratio;
                adv->hour_before_consume_ratio = hour_before_exp_consume_ratio;
                adv->now_hour_consume_ratio = now_hour_exp_consume_ratio;
            }
        }

        bool is_filtered = false;
        if (g_switches_on(enable_ocpx2_pacing) &&
            adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            is_filtered = constant_speed_delivery_with_pacing(adv, src_id);
        } else {
            is_filtered = constant_speed_delivery_base(adv);
        }

        if (is_filtered) {
            CDEBUG_LOG("adv[%llu] is filtered by const speed", adv->plan_id);
            RECORD_ADV_MONITOR(q_ctx, adv, CONSTANT_SPEED_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "constant speed flt");
            iter = advlist->delete_adv(iter, CONSTANT_SPEED_FLT_NUM);
            continue;
        }

        CDEBUG_LOG("adv[%llu] is not filtered by const speed", adv->plan_id);
        ++iter;
    }

    return;
};

char OVER_CHARGE_ADCPM_THR_DICT[] = "over_charge_adcpm_thr_dict";
char OVER_CHARGE_YOUXUAN_ANTOU_WHITELIST[] = "over_charge_youxuan_antou_whitelist";
char OVER_CHARGE_DANXUAN_BLACKLIST[] = "over_charge_daxuan_blacklist";
void over_charge_control_strategy(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        const PluginParams* params,
        uint32_t src_id) {
    
    CHECK_NULL_VOID(q_ctx);
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return;
    }

    const uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    uint64_t adcpm_thr = params->default_adcpm_thr();
    // 须覆盖联盟所有cmatch, 获取报价上界; 若未覆盖则使用default配置   
    const feed::feedas::new_dict::z::OverChargeAdcpmThrDict::V* res_ptr = NULL;     
    if ((res_ptr = OverChargeAdcpmThrDict::seek(cmatch, app_sid, tu)) != NULL) {
        adcpm_thr = res_ptr->adcpm_thr();
        CDEBUG_LOG("hit over_charge_adcpm_thr_dict, cmatch[%lu] app_sid[%s] tu[%s] adcpm_thr[%llu]", 
                cmatch, app_sid, tu, adcpm_thr);
    } else if ((res_ptr = OverChargeAdcpmThrDict::seek(cmatch, "*", "*")) != NULL) {
        adcpm_thr = res_ptr->adcpm_thr();
        CDEBUG_LOG("hit over_charge_adcpm_thr_dict, cmatch[%lu] adcpm_thr[%llu]", cmatch, adcpm_thr);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t *adv = *iter;
        if (adv == NULL) {
            return;
        }
        // 单选ftype: cmatch 672 set 4+32+64; other cmatch set 4+32
        uint32_t danxuan_ftypes = params->danxuan_ftypes();
        
        // 优选暗投广告白名单
        if ((adv->ad_lib_src & danxuan_ftypes) == 0) {
            if (OverChargeYouxuanAntouWhitelist::seek(adv->user_id) != NULL) {
                CDEBUG_LOG("adv[%llu] hit over_charge_youxuan_antou_whitelist, skip lower adcpm", adv->user_id);
            } else {
                if (((adv->multarget_pricesort_score * adv->ad_cpm_ratio * 10) > adcpm_thr)
                        && (adv->multarget_pricesort_score > EPS)) {
                    CDEBUG_LOG("whitelist: before lower down, adv[%llu] adcpm_ratio[%.2f] "
                            "multarget_pricesort_score[%.2f] boost_type[%u] boost_type_new[%u]", 
                            adv->idea_id, adv->ad_cpm_ratio(), adv->multarget_pricesort_score,
                            adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                    adv->ad_cpm_ratio = 
                        static_cast<float>(adcpm_thr) / static_cast<float>(adv->multarget_pricesort_score * 10);
                    adv->bes_support_type_new = 
                        adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_OVER_CHARGE_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_OVER_CHARGE_BIT);
                    CDEBUG_LOG("whitelist: after lower down, adv[%llu] adcpm_ratio[%.2f] boost_type[%u] "
                            "boost_type_new[%u]", adv->idea_id, adv->ad_cpm_ratio(), 
                            adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                }
            }
        } else {
            // 单选广告黑名单
            if (OverChargeDanxuanBlacklist::seek(adv->user_id) != NULL) {
                CDEBUG_LOG("adv[%llu] hit over_charge_danxuan_blacklist, need lower adcpm", adv->user_id);
                if (((adv->multarget_pricesort_score * adv->ad_cpm_ratio * 10) > adcpm_thr)
                        && (adv->multarget_pricesort_score > EPS)) {
                    CDEBUG_LOG("blacklist: before lower down, adv[%llu] adcpm_ratio[%.2f] "
                            "multarget_pricesort_score[%.2f] boost_type[%u] boost_type_new[%u]", 
                            adv->idea_id, adv->ad_cpm_ratio(), adv->multarget_pricesort_score,
                            adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                    adv->ad_cpm_ratio = 
                            static_cast<float>(adcpm_thr) / static_cast<float>(adv->multarget_pricesort_score * 10);
                    adv->bes_support_type_new = 
                        adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_OVER_CHARGE_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_OVER_CHARGE_BIT);
                    CDEBUG_LOG("blacklist: after lower down, adv[%llu] adcpm_ratio[%.2f] boost_type[%u] "
                            "boost_type_new[%u]", adv->idea_id, adv->ad_cpm_ratio(), 
                            adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                }
            }
        }
    }

    return;
}

//This is only alive in bes_near_line_cal exps.
int bes_near_line_cal(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* bes_near_line_ptr = td.bes_near_line_pblog;

    uint32_t near_line_truncate_num = params->near_line_truncate_num();
    int adv_rank = 0;
    CDEBUG_LOG("near_line_adv start.");
    if (near_line_truncate_num > 0) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (!adv) {
                continue;
            }
            baidu::feedas::bes_near_line_pblog::NearLineAdv* add_adv = bes_near_line_ptr->add_near_line_adv();
            add_adv->set_user_id(adv->user_id);
            add_adv->set_plan_id(adv->plan_id);
            add_adv->set_unit_id(adv->unit_id);
            add_adv->set_idea_id(adv->idea_id);
            add_adv->set_ctrq(adv->ctrq);
            add_adv->set_roiq(adv->roiq);
            add_adv->set_bid(adv->bid());
            add_adv->set_ad_cpm(adv->ad_cpm);
            add_adv->set_rank(adv_rank);
            adv_rank++;
            if (adv_rank == near_line_truncate_num) {
                break;
            }
        }
        CDEBUG_LOG("ori_adv_num=%u, near_line_adv_count=%u, near_line_truncate_num=%u", 
                advlist->size(), adv_rank, near_line_truncate_num);
    }
    return 0;
}

int over_charge_control(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    if (g_switches_on(enable_budget_pacing_v1)) {
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        execute_budget_pacing_v1(q_ctx, advlist, params, src_id);
    }

    if (g_switches_on(take_constant_speed_strategy)) {
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        constant_speed_delivery(q_ctx, advlist, params, src_id);
    }

    if (g_switches_on(enable_over_charge_control_strategy)) {
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        over_charge_control_strategy(q_ctx, advlist, params, src_id);
    }

    return 0;
}


REGISTER_PLUGIN_FUNCTION(over_charge_control)
REGISTER_PLUGIN_FUNCTION(bes_near_line_cal)
} // namespace feedas
} // namespace feed
