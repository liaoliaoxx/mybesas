#include "xbox_parallel_request_manager.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "feedas_thread_data.h"

namespace feed {
namespace feedas {

int XboxParallelRequestManager::register_request(const char* table_name,
        XboxParallelRequest* request) {
    if (g_switches_on(fix_warn)) {
        if (request == NULL) {
            CWARNING_LOG("request is NULL");
            return -1;
        }
        if (table_name == NULL || table_name[0] == '\0') {
            CDEBUG_LOG("table_name is NULL");
            return -1;
        }
    } else {
        if (table_name == NULL || request == NULL || table_name[0] == '\0') {
            CWARNING_LOG("table_name or request is NULL");
            return -1;
        }
    }

    xbox::XboxHandle* handler = 
        xbox::xbox_client::instance().fetch_table_handler(table_name);
    if (handler == NULL) {
        CWARNING_LOG("fetch table[%s] handler failed", table_name);
        return -1;
    }

    req_data_t req_data;
    req_data.table_name = table_name;
    req_data.request = request;
    req_data.handler = handler;
    req_data.status = true;
    
    request->status = req_data.status;

    _all_reqs.push_back(req_data);
    CDEBUG_LOG("all reqs push back req_data[%s]", table_name);
    return 0;
}

void XboxParallelRequestManager::wait_all_done() {
    send_request();
    recv_response();
    clear();
}

void XboxParallelRequestManager::clear() {
    std::vector<req_data_t>::iterator it;
    for (it = _all_reqs.begin(); it != _all_reqs.end(); ++it) {
        if (it->handler) {
            xbox::xbox_client::instance().free_handler(it->handler);
            it->handler = NULL;
        }
    }

    _all_reqs.clear();
}

void XboxParallelRequestManager::send_request() {
    std::vector<req_data_t>::iterator it;
    for (it = _all_reqs.begin(); it != _all_reqs.end(); ++it) {
        it->seek = false;
        it->status = true;

        int ret = it->request->fill_request(it->handler);
        if (ret < 0) {
            CDEBUG_LOG("table[%s] fill_request failed", it->table_name.c_str());
            it->status = false;
            continue;
        } else if (ret == 0) {
            CDEBUG_LOG("talbe[%s] fill request empty", it->table_name.c_str());
            continue;
        }

        if (xbox::xbox_client::instance().seek_send(it->handler) != 0) {
            CWARNING_LOG("send table[%s] request failed", it->table_name.c_str());
            it->status = false;
            continue;
        }

        it->seek = true;
        CDEBUG_LOG("send table[%s] request success", it->table_name.c_str());
    }
    
    for (it = _all_reqs.begin(); it != _all_reqs.end(); ++it) {
        it->request->seek = it->seek;
        it->request->status = it->status;
    }
}

void XboxParallelRequestManager::recv_response() {
    std::vector<req_data_t>::iterator it;
    for (it = _all_reqs.begin(); it != _all_reqs.end(); it++) {
        if (!it->seek || !it->status) {
            continue;
        }

        int ret = 0;
        {
            im::gst::QueryEnvCaptureGuard g;
            ret = xbox::xbox_client::instance().seek_recv(it->handler);
        }
        if (ret != 0) {
            CWARNING_LOG("recv table[%s] response failed", it->table_name.c_str());
            it->status = false;
            continue;
        }

        if (FLAGS_bda_test && it->handler != NULL && !it->handler->is_all_part_success()) {
            CWARNING_LOG("xbox talk failed, table name: %s", it->table_name.c_str());
            if (thread_init_succ && thread_data_ptr != NULL) {
                thread_data_ptr->_qa_is_xbox_talk_fail = true;
            }
        }

        if (it->request->parse_response(it->handler) < 0) {
            CWARNING_LOG("parse table[%s] response failed", it->table_name.c_str());
            it->status = false;
            continue;
        }

        CDEBUG_LOG("recv table[%s] response success", it->table_name.c_str());
    }
    
    for (it = _all_reqs.begin(); it != _all_reqs.end(); ++it) {
        it->request->status = it->status;
    }
}

} // namespace feedas
} // namespace feed
