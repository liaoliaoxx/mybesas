/*********************************************************************************
*Copyright(C),2017-09
*FileName:  simulation_evaluator_red.h
*Author:  fuhuanrong
*********************************************************************************/

#ifndef  APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_RED_H
#define  APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_RED_H

#include <bsl/string.h>
#include "com_log.h"
#include "yacl.h"
#include "simulation_pblog.pb.h"
#include "feedas_thread_data.h"
#include "data_prepare.h"
#include "feedas_gflags.h"
#include "simulator_common.h"
#include <map>
#include <stdlib.h>
#include <base/string_splitter.h>
#include "control_header.idl.h" 
#include "feedas_utils.h"
#include  <iostream>   

class EvaluatorReducer {
    typedef std::map<std::string, float> QuotaMap;
    typedef std::map<std::string, float>::const_iterator ConstQuotaMapIterator;
    typedef std::map<std::string, float>::iterator QuotaMapIterator;
public:
    void reset() {
        _total_quota_map.clear();
    }

    bool add_to_map(const std::string& line) {
        std::vector<bsl::string> fields;
        //char tmp_line[1028] = { 0 };
        //snprintf(tmp_line, MAX_BC_DIRECTIONAL_INFO_LEN, "%s", line.c_str());
        boost::split(fields, line, boost::is_any_of("\t"));
        if (fields.size() != 2) {
            return false;
        }
        float value = atof(fields[1].c_str());
        add_quota_to_map(fields[0], value);
        return true;
    }

    bool add_quota_to_map(const std::string& key, float quota_value) {
        QuotaMapIterator it = _total_quota_map.find(key);
        if (it != _total_quota_map.end()) {
            it->second += quota_value;
        } else {
            _total_quota_map[key] = quota_value;
        }

        return true;
    }

    bool print_to_string() {
        for (ConstQuotaMapIterator it = _total_quota_map.begin();
                it != _total_quota_map.end(); ++it) {
            bsl::string result;
            result.appendf("%s\t%f", it->first.c_str(), it->second);
            emit(result.c_str(), result.length(), "", 0);
            fprintf(stderr, "quota_map_output,len[%d], content[%s]",
                    result.length(), result.c_str());
        }
        return true;
    }
private:
    void add_quota_to_map(const bsl::string&key, float quota_value) {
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

#endif //APP_ECOM_FEED_FEEDAS_SIMULATION_EVALUATOR_RED_H
