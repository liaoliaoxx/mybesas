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

// 通用函数：调整时间并格式化为 MySQL 的 datetime 字符串
std::string adjust_time_and_format(const std::string& time_str, int hours_offset) {
    std::string iso_time_str = time_str;
    iso_time_str.insert(8, "T");  // 将时间转为 ISO 格式，如 20230226T1427
    boost::posix_time::ptime adjusted_time = boost::posix_time::from_iso_string(iso_time_str);
    
    // 调整时间，正数为向后扩展，负数为向前扩展
    adjusted_time += boost::posix_time::hours(hours_offset);

    std::string formatted_time = boost::posix_time::to_iso_string(adjusted_time);
    formatted_time.erase(13);  // 去掉秒
    formatted_time.erase(8, 1);  // 去掉分隔符 "T"

    return formatted_time;
}

Status AllWinNoticeBaojiaDataQuery::generate_real_sql(
    std::vector<std::string>& real_sql_vec, const std::string& output_path_str) {

    std::string result = _conf.sql_string;

    // 正则匹配替换掉 sql中的 import_day_hour
    boost::regex where_day_hour_left_regex("event_day_hour_minute >= '\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}'");
    boost::regex where_day_hour_right_regex("event_day_hour_minute < '\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}'");
    try {
        // 如果搜索不到where条件中的event_day_hour >= 和event_day_hour <= 则报错
        if (!boost::regex_search(result, where_day_hour_left_regex) || 
            !boost::regex_search(result, where_day_hour_right_regex)) {
            WORKER_FATAL_LOG("SQL where regex do not match, SQL = [%s]", result.c_str());
            return XSERVER_ERR_REGEX_ERROR;
        }

        // 调整左边界时间，向前扩展4小时
        std::string query_progress_time_left = adjust_time_and_format(output_path_str, -4);
        std::string target_day_left = "event_day_hour_minute >= '";
        std::string mysql_time_left;

        // 将时间转换为 MySQL datetime 格式
        if (to_mysql_datetime(query_progress_time_left, mysql_time_left) == 0) {
            target_day_left += mysql_time_left + "'";
        } else {
            WORKER_FATAL_LOG("to_mysql_datetime time_str_left error");
            return XSERVER_ERR_MYSQL_SQL_ERROR;
        }

        // 调整右边界时间，向后扩展4小时
        std::string query_progress_time_right = adjust_time_and_format(output_path_str, 4);
        std::string target_day_right = "event_day_hour_minute <= '";
        std::string mysql_time_right;

        // 将时间转换为 MySQL datetime 格式
        if (to_mysql_datetime(query_progress_time_right, mysql_time_right) == 0) {
            target_day_right += mysql_time_right + "'";
        } else {
            WORKER_FATAL_LOG("to_mysql_datetime time_str_right error");
            return XSERVER_ERR_MYSQL_SQL_ERROR;
        }

        // 将新的时间条件替换到SQL中
        result = boost::regex_replace(result, where_day_hour_left_regex, target_day_left);
        result = boost::regex_replace(result, where_day_hour_right_regex, target_day_right);

    } catch (boost::regex_error& e) {
        WORKER_FATAL_LOG("SQL regex exception: [%s], SQL: [%s], output_path_str: [%s]", 
                         e.what(), _conf.sql_string.c_str(), output_path_str.c_str());
        return XSERVER_ERR_REGEX_ERROR;
    } catch (...) {
        WORKER_FATAL_LOG("Unknown SQL regex exception, SQL: [%s], output_path_str: [%s]", 
                         _conf.sql_string.c_str(), output_path_str.c_str());
        return XSERVER_ERR_REGEX_ERROR;
    }

    real_sql_vec.emplace_back(result);
    if (_conf.query_thread_num < real_sql_vec.size()) {
        WORKER_FATAL_LOG("[%s] query_thread_num [%lu] < real_sql_vec [%lu], got error.", 
                         _conf.executor_name, _conf.query_thread_num, uint32_t(real_sql_vec.size()));
        return XSERVER_ERR_MYSQL_SQL_ERROR;
    }

    return XSERVER_SUCCESS;
}

} // namespace xserver
} // namespace implxdata
