#ifndef BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_ADVLIST_TIMEOUT_TRUNCATE_H
#define BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_ADVLIST_TIMEOUT_TRUNCATE_H

#include "feedas_thread_data.h"
#include "feedas_adv_data.h"

namespace feed {
namespace feedas {
int64_t get_remain_time(ThreadData* td);

void truncate_advlist_random(ThreadData* td, adv_list_t& advlist, uint32_t remain_size);

void truncate_advlist_sort_cpm(ThreadData* td, adv_list_t& advlist, uint32_t remain_size);

}  // namespace feedas
}  // namespace feed

#endif
