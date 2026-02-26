#include "timeout_truncate.h"
#include <algorithm>
#include "src_info_conf.yacl.h"

namespace feed {
namespace feedas {

int64_t get_remain_time(ThreadData* td) {
    int64_t now = std::chrono::system_clock::now().time_since_epoch().count() / 1000;
    int64_t used_time_us = std::max(now - td->elastic_manager.feedas_start_time(), (int64_t)0);
    uint32_t as_deadline = td->elastic_manager.feedas_timeout();
    int64_t remain_time = as_deadline * 1000 - used_time_us;

    CDEBUG_LOG("remain time for strategy is %lu", remain_time);
    return remain_time;
}

void truncate_advlist_random(ThreadData* td, adv_list_t& advlist, uint32_t remain_size) {
    if (advlist.empty()) {
        CWARNING_LOG("advlist is empty");
        return;
    }

    if (!FLAGS_bda_test) {
        advlist.shuffle();
    }
    uint32_t idea_num = 0;
    if (g_switches_on(enable_advlist_compact)) {
        for (auto iter = advlist.begin(); iter != advlist.end(); iter++) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                advlist.remove_adv_new(iter);
                CWARNING_LOG("check one empty adv in list");
                continue;
            }
            idea_num++;
            if (idea_num > remain_size) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_random", adv->idea_id);
                advlist.remove_adv_new(iter);
            }
        }
        advlist.compact_list();
    } else {
        for (auto iter = advlist.begin(); iter != advlist.end();) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                iter = advlist.remove_adv(iter);
                CWARNING_LOG("check one empty adv in list");
                continue;
            }
            idea_num++;
            if (idea_num > remain_size) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_random", adv->idea_id);
                iter = advlist.remove_adv(iter);
                continue;
            }
            iter++;
        }
    }
}

// 此处的cpm仍然是bs粗排的cpm
extern bool cpm_compare(advt_data_t* const & left, advt_data_t* const & right);
void truncate_advlist_sort_cpm(ThreadData* td, adv_list_t& advlist, uint32_t remain_size) {
    adv_list_t* rta_cpm_advlist = new(std::nothrow) adv_list_t("rta_cpm_advlist");
    adv_list_t* cpm_advlist = new(std::nothrow) adv_list_t("cpm_advlist");
    if (rta_cpm_advlist == NULL || cpm_advlist == NULL || advlist.empty()) {
        CWARNING_LOG("advlist is empty or create cpm advlist faill");
        return;
    }

    for (auto iter = advlist.begin(); iter != advlist.end(); iter++) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("check one empty adv in list");
            continue;
        }

        if (adv->is_rta) {
            rta_cpm_advlist->insert_adv(adv);
        } else {
            cpm_advlist->insert_adv(adv);
        }
    }
    // 在besrtabs下移以前，此开关必须是关的
    if (!g_switches_on(use_rta_cpm_sort)) {
        if (!FLAGS_bda_test) {
            rta_cpm_advlist->shuffle();
        }
    } else {
        rta_cpm_advlist->sort(cpm_compare);
    }
    cpm_advlist->sort(cpm_compare);

    uint32_t remain = remain_size * (cpm_advlist->size() / advlist.size());
    uint32_t rta_remain = remain_size - remain;
    uint32_t idea_num = 0;

    if (g_switches_on(enable_advlist_compact)) {
        for (auto iter = rta_cpm_advlist->begin(); iter != rta_cpm_advlist->end(); iter++) {
            advt_data_t* adv = *iter;
            idea_num++;
            if (idea_num > rta_remain) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_sort_cpm", adv->idea_id);
                rta_cpm_advlist->remove_adv_new(iter);
            }
        }
        rta_cpm_advlist->compact_list();
    } else {
        for (auto iter = rta_cpm_advlist->begin(); iter != rta_cpm_advlist->end();) {
            advt_data_t* adv = *iter;
            idea_num++;
            if (idea_num > rta_remain) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_sort_cpm", adv->idea_id);
                iter = rta_cpm_advlist->remove_adv(iter);
                continue;
            }
            iter++;
        }
    }

    idea_num = 0;
    if (g_switches_on(enable_advlist_compact)) {
        for (auto iter = cpm_advlist->begin(); iter != cpm_advlist->end(); iter++) {
            advt_data_t* adv = *iter;
            idea_num++;
            if (idea_num > remain) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_sort_cpm", adv->idea_id);
                cpm_advlist->remove_adv_new(iter);
            }
        }
        cpm_advlist->compact_list();
    } else {
        for (auto iter = cpm_advlist->begin(); iter != cpm_advlist->end();) {
            advt_data_t* adv = *iter;
            idea_num++;
            if (idea_num > remain) {
                td->timeout_truncate_adv_num++;
                CDEBUG_LOG("idea[%llu] is filtered by truncate_advlist_sort_cpm", adv->idea_id);
                iter = cpm_advlist->remove_adv(iter);
                continue;
            }
            iter++;
        }
    }

    advlist.clear();
    advlist.insert_advlist(advlist.begin(), rta_cpm_advlist);
    advlist.insert_advlist(advlist.begin(), cpm_advlist);
    rta_cpm_advlist->clear();
    delete rta_cpm_advlist;
    rta_cpm_advlist = NULL;
    cpm_advlist->clear();
    delete cpm_advlist;
    cpm_advlist = NULL;
}

} // namespace feedas 
} // namespace feed
