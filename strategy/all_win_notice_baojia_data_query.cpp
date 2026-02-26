/*
 * @Autor: fanxiaoyu01(fanxiaoyu01@baidu.com)
 * @Date: 2024-01-31 20:16:15
 * @Description: 
 */

#include "common_define.h"
#include "all_win_notice_baojia_data_query.h"

namespace implxdata {
namespace xserver {

AllWinNoticeBaojiaDataQuery::AllWinNoticeBaojiaDataQuery() {

}
AllWinNoticeBaojiaDataQuery::~AllWinNoticeBaojiaDataQuery() {

}

Status AllWinNoticeBaojiaDataQuery::init(const ExecutorConf& conf) {
    _conf = conf;
    return XSERVER_SUCCESS;
}

std::string AllWinNoticeBaojiaDataQuery::get_base_output_time() {

    return query_lwm(_conf, ROLLUP_EVENT_TIME);
}

Status AllWinNoticeBaojiaDataQuery::generate_real_sql(
    std::vector<std::string>& real_sql_vec, const std::string& output_path_str) {

    std::string result = _conf.sql_string;

    // 正则匹配替换掉 sql中的 import_day_hour
    boost::regex where_day_hour_left_regex("event_day_hour_minute >= '\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}'");
    boost::regex where_day_hour_right_regex("event_day_hour_minute < '\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}'");
    try {
        // 如果搜索不到where条件中的event_day_hour >=  和event_day_hour <= 则报错
        if (!boost::regex_search(result, where_day_hour_left_regex) || 
                !boost::regex_search(result, where_day_hour_right_regex)) {
            WORKER_FATAL_LOG("sql where regex do not match, sql = [%s]", result.c_str());
            return XSERVER_ERR_REGEX_ERROR;
        }

        // 左边界扩展4小时
        std::string query_progress_time_left = output_path_str;
        // std::string iso_time_str_left = query_progress_time_left;
        // iso_time_str_left.insert(8, "T");  // iso时间格式 日期+"T"+时间  20230226T1427
        // boost::posix_time::ptime left_time = boost::posix_time::from_iso_string(iso_time_str_left);
        
        // left_time -= boost::posix_time::hours(4);  // 由于导入doris是并发的，不太好控制边界情况，我们每次向前扫描4小时的数据 

        // query_progress_time_left = boost::posix_time::to_iso_string(left_time);
        // query_progress_time_left.erase(13); // 去掉秒
        // query_progress_time_left.erase(8, 1); // 去掉分隔符 "T" 

        std::string target_day_left = "event_day_hour_minute >= '";
        std::string mysql_time_left;
        // 需要传入完整的 年月日小时分钟 202307051035 
        if (to_mysql_datetime(query_progress_time_left, mysql_time_left) == 0) {
            target_day_left += mysql_time_left + "'";
        } else {
            WORKER_FATAL_LOG("to_mysql_datatime time_str_left error");
            return XSERVER_ERR_MYSQL_SQL_ERROR;
        }


        // 右边界扩展4小时
        std::string query_progress_time_right = output_path_str;
        std::string iso_time_str_right = query_progress_time_right;
        iso_time_str_right.insert(8, "T");  // iso时间格式 日期+"T"+时间  20230226T1427
        boost::posix_time::ptime right_time = boost::posix_time::from_iso_string(iso_time_str_right);

        right_time += boost::posix_time::hours(4);  // 向后扩展4小时

        query_progress_time_right = boost::posix_time::to_iso_string(right_time);
        query_progress_time_right.erase(13);  // 去掉秒
        query_progress_time_right.erase(8, 1);  // 去掉分隔符 "T"

        std::string target_day_right = "event_day_hour_minute <= '";
        std::string mysql_time_right;

        // 生成 MySQL 格式的时间
        if (to_mysql_datetime(query_progress_time_right, mysql_time_right) == 0) {
            target_day_right += mysql_time_right + "'";
        } else {
            WORKER_FATAL_LOG("to_mysql_datetime time_str_right error");
            return XSERVER_ERR_MYSQL_SQL_ERROR;
        }
    
        result = boost::regex_replace(result, where_day_hour_left_regex, target_day_left);
        result = boost::regex_replace(result, where_day_hour_right_regex, target_day_right);

    } catch (boost::regex_error& e) {
        WORKER_FATAL_LOG("sql regex throw execption = [%s], sql_string = [%s]", e.what(), _conf.sql_string.c_str());
        return XSERVER_ERR_REGEX_ERROR;
    } catch (...) {
        WORKER_FATAL_LOG("sql regex throw unknown execption, sql_string = [%s]", _conf.sql_string.c_str());
        return XSERVER_ERR_REGEX_ERROR;
    }

    real_sql_vec.emplace_back(result);
    if (_conf.query_thread_num < real_sql_vec.size()) {
        WORKER_FATAL_LOG("[%s] query_thread_num [%lu] < real_sql_vec [%lu], got error.", _conf.executor_name,
                            _conf.query_thread_num, uint32_t(real_sql_vec.size()));
        return XSERVER_ERR_MYSQL_SQL_ERROR;
    }

    return XSERVER_SUCCESS;
}

} // namespace xserver
} // namespace implxdata