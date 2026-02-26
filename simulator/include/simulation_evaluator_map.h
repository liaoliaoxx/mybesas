/*********************************************************************************
*Copyright(C),2017-09
*FileName:  simulation_evaluator_map.h
*Author:  fuhuanrong
*********************************************************************************/

#ifndef  APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_MAP_H
#define  APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_MAP_H

#include <bsl/string.h>
#include "com_log.h"
#include "yacl.h"
#include "simulation_pblog.pb.h"
#include "feedas_thread_data.h"
#include "data_prepare.h"
#include "feedas_gflags.h"
#include "simulator_common.h"
#include <map>

typedef std::map<std::string, float> QuotaMap;
typedef std::map<std::string, float>::const_iterator ConstQuotaMapIterator;
typedef std::map<std::string, float>::iterator QuotaMapIterator;

class EvaluatorMap {
public:
    void reset() {
        _total_quota_map.clear();
    }

    bool add_to_map(const feed::feedas::ThreadData& thread_data) {
        add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "pv", 1);
        uint32_t res_num = 0;
        const feed::feedas::adv_list_t* advlist = &thread_data.original_advlist;
        for (feed::feedas::adv_list_t::const_iterator iter = advlist->begin();
                iter != advlist->end(); ++iter) {

            if (0 == (*iter)->filter_id) {
                res_num++;
                uint32_t rank = res_num;
                // total
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "show", 1);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "orictr",
                                (*iter)->orig_ctrq);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "ctr",
                                (*iter)->ctrq);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "psq",
                                (float)(*iter)->pricesort_q);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "ocharge",
                                (float)(*iter)->orig_ctrq / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "charge",
                                (float)(*iter)->ctrq / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "pcharge",
                                (float)(*iter)->pricesort_q / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "ocpm",
                                (float)(*iter)->orig_ctrq / 1000000 * (*iter)->bid);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "cpm",
                                (float)(*iter)->ctrq / 1000000 * (*iter)->bid);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "pcpm",
                                (float)(*iter)->pricesort_q / 1000000 * (*iter)->bid);

                // rank
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "show", 1);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "orictr",
                                (*iter)->orig_ctrq);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "ctr",
                                (*iter)->ctrq);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "psq",
                    (float)(*iter)->pricesort_q);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "ocharge",
                    (float)(*iter)->orig_ctrq / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "charge",
                    (float)(*iter)->ctrq / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "pcharge",
                    (float)(*iter)->pricesort_q / 1000000 * (*iter)->price);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "ocpm",
                    (float)(*iter)->orig_ctrq / 1000000 * (*iter)->bid);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "cpm",
                    (float)(*iter)->ctrq / 1000000 * (*iter)->bid);
                add_quota_to_map(thread_data.aspreq_data.cmatch[0], rank, "pcpm",
                    (float)(*iter)->pricesort_q / 1000000 * (*iter)->bid);
            }
        }
        if (res_num != 0) {
            add_quota_to_map(thread_data.aspreq_data.cmatch[0], 999, "epv", 1);
        }
        return true;
    }

    bool print_to_string() {
        for (ConstQuotaMapIterator it = _total_quota_map.begin(); 
                it != _total_quota_map.end(); ++it) {
            bsl::string key;
            key.appendf("%s", it->first.c_str());
            bsl::string value;
            value.appendf("%f", it->second);
            emit(key.c_str(), key.length(), value.c_str(), value.length());
            fprintf(stderr, "quota_map_output, key.length[%d], key.c_str[%s], "
                    "value.length[%d], value.c_str[%s]",
                    key.length(), key.c_str(), value.length(), value.c_str());
        }
        return true;
    }
private:
    void add_quota_to_map(uint32_t cmatch, uint32_t rank, 
                          const std::string&quota, float quota_value) {
        bsl::string key;
        key.appendf("%d-%d-%s", cmatch, rank, quota.c_str());
        QuotaMapIterator it = _total_quota_map.find(key.c_str());
        if (it != _total_quota_map.end()) {
            it->second += quota_value;
        } else {
            _total_quota_map.insert(std::pair<std::string, float>(key.c_str(), quota_value));
        }
    }
    // key:cmatch-rank-quota
    QuotaMap _total_quota_map;
};

#endif //APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_MAP_H
