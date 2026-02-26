#include "termination_listener.h"

#include <queue>
#include <chrono>

#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas-proto/asp_cmd_def.h"
#include "feedas_thread_data.h"
#include "remix_def.h"
#include "remix_utils.h"
#include "data_manager_module.h"
#include "query_context.h"
#include "tianlu_show.pb.h"

namespace feed {
namespace feedas {

const uint32_t DEFAULT_WRITE_TIMEOUT = 100;

void* TerminationListener::run_self(void *self) {
    ((TerminationListener *) self)->run();
    return NULL;
}

void TerminationListener::start() {
    pthread_create(&_tid, NULL, run_self, this);
}

void TerminationListener::stop() {
    _alive = false;
    pthread_join(_tid, NULL);
}

bool TerminationListener::add_task(int64_t terminal_time_us,
        ::im::remix::QueryContext* query_context, uint64_t sid,
        baidu::rpc::ClosureGuard* terminal_closure_guard,
        baidu::rpc::NsheadMessage* terminal_nshead_message) {

    if (!query_context || !terminal_closure_guard || !terminal_nshead_message) {
        CFATAL_LOG("terminal env is error");
        return false;
    }

    TerminationTask* new_task = new TerminationTask();
    if (new_task == NULL) {
        CFATAL_LOG("malloc TerminationTask[%lu] failed", sid);
        return false;
    }

    new_task->terminal_time_us = terminal_time_us;
    new_task->query_context = query_context;
    new_task->sid = sid;

    ThreadData& td = TD(query_context);
    new_task->time_sign = td.time_stamp % 100 + 30;
    if (td.ovlexp_info != NULL) {
        if (cat_all_expids(td.ovlexp_info, new_task->id_list_buf,
                    sizeof(new_task->id_list_buf), '#') < 0) {
            CWARNING_LOG("get expid list failed!");
        }
    }
    new_task->terminal_closure_guard = terminal_closure_guard;
    new_task->terminal_nshead_message = terminal_nshead_message;

    _task_queue.push(new_task);
    return true;
}

void TerminationListener::run() {
    _alive = true;
    std::priority_queue<TerminationTask> que;

    while (_alive) {

        TerminationTask* head = _task_queue.release();
        while (head) {
            que.push(*head);
            CDEBUG_LOG("add task with seed %lu terminal_us[%ld]", head->sid, head->terminal_time_us);

            TerminationTask* next = head->next;
            delete head;
            head = next;
        }

        while (!que.empty()) {

            TerminationTask task = que.top();
            int64_t cur_time_us = std::chrono::system_clock::now().time_since_epoch().count() / 1000;
            CDEBUG_LOG("seed %lu terminal_us[%ld] current_us[%ld]",
                    task.sid, task.terminal_time_us, cur_time_us);
            if (cur_time_us < task.terminal_time_us) {
                break;
            }

            CDEBUG_LOG("seed %lu is timeout, send response", task.sid);

            {
                std::lock_guard<std::mutex> lck(task.query_context->terminal_mutex());

                if (task.query_context->terminal_signal(task.sid)) {
                    CDEBUG_LOG("seed %lu is terminal", task.sid);
                } else {
                    write_response(&task);
                    CDEBUG_LOG("seed %lu write response by terminal listener", task.sid);
                }
            }

            // pop listen task
            que.pop();
        }

        // sleep xxx ums
        CDEBUG_LOG("terminal listener sleep");
        usleep(FLAGS_terminal_listener_sleep * 1000);
    }
}

void TerminationListener::write_response(TerminationTask* task) {

    CHECK_NULL_VOID(task);

    baidu::rpc::ClosureGuard* closure_guard = task->terminal_closure_guard;
    baidu::rpc::NsheadMessage* response = task->terminal_nshead_message;

    write_rpc_empty_response(closure_guard, response, _asp_res_idl, _asp_res_writer,
                            task->time_sign, task->id_list_buf, task->sid);

    baidu::rpc::NsheadClosure* done = (baidu::rpc::NsheadClosure*)closure_guard->release();
    CHECK_NULL_VOID(done);
    if (FLAGS_open_online_warning_log) {
        CWARNING_LOG("seed[%lx] qc[%p] done[%p] tmo[%lu] sig[%lx] seed[%lx] write response by terminal listener", 
                task->sid, task->query_context, done, task->time_sign,
                task->query_context->_terminal_signal.load(), task->query_context->_terminal_seed);
    }
    done->Run();
}

} // feedas
} // feed
