/*
 * @Autor: fanxiaoyu01(fanxiaoyu01@baidu.com)
 * @Date: 2024-01-31 20:16:15
 * @Description: 
 */

#pragma once

#include "query_interface.h"
#include "writer_operator.h"

namespace implxdata {
namespace xserver {

class AllWinNoticeBaojiaDataQuery : public QueryInterface {
public:
    AllWinNoticeBaojiaDataQuery();
    ~AllWinNoticeBaojiaDataQuery();

    Status init(const ExecutorConf& conf) override;
    std::string get_base_output_time() override;
    Status generate_real_sql(std::vector<std::string>& real_sql_vec, 
                            const std::string& output_path_str) override;
private:
    ExecutorConf _conf;

    DISALLOW_COPY_AND_ASSIGN(AllWinNoticeBaojiaDataQuery);
};

} // namespace xserver
} // namespace implxdata