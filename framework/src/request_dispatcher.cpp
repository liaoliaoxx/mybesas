#include "request_dispatcher.h"
#include "feedas_defines.h"

namespace bthread {
// Defined in bthread/task_control.cpp
void run_worker_startfn();
}

namespace feed {
namespace feedas {

bool RequestDispatcher::running_in_worker(void) {
    return _running_in_worker;
}

__thread bool RequestDispatcher::_running_in_worker = false;

RequestDispatcher::Worker::Worker(RequestDispatcher* dispatcher, std::function<void(size_t)> startfn) {
    std::thread th(&Worker::entry, this, dispatcher, std::move(startfn));
    thread.swap(th);
}

void RequestDispatcher::Worker::entry(RequestDispatcher* dispatcher, std::function<void(size_t)> startfn) {
    std::unique_lock<std::mutex> mu(dispatcher->_mutex);
    size_t worker_idx = std::find_if(
            dispatcher->_workers.begin(),
            dispatcher->_workers.end(),
            [this](const std::unique_ptr<Worker>& w) {
                return w.get() == this;
            }) - dispatcher->_workers.begin();
    mu.unlock();

    bvar_req_count.expose(base::string_printf("%s_worker_%lu_req_count", dispatcher->_prefix.c_str(), worker_idx));

    CWARNING_LOG("RequestDispatcher worker %lu starts, thread id %lu", worker_idx, std::this_thread::get_id());
    dispatcher->_bvar_worker_count << 1;

    RequestDispatcher::_running_in_worker = true;
    bthread::run_worker_startfn();
    if (startfn) {
        startfn(worker_idx);
        startfn = nullptr;
    }
    CWARNING_LOG("RequestDispatcher worker %lu is ready for accepting request", worker_idx);

    mu.lock();
    state = WorkerState::WAITING;
    dispatcher->_init_cond.notify_one();
    while (true) {
        cond.wait(mu, [this, dispatcher](void) {
            return state == WorkerState::ASSIGNED
                    || (state == WorkerState::WAITING && dispatcher->_shutdown);
        });
        if (state == WorkerState::WAITING && dispatcher->_shutdown) {
            state = WorkerState::DESTROIED;
            RequestDispatcher::_running_in_worker = false;
            CWARNING_LOG("RequestDispatcher worker exited, thread id %lu", std::this_thread::get_id());
            dispatcher->_bvar_worker_count << -1;
            return;
        }
        state = WorkerState::PROCESSING;
        std::function<void()> cur_req;
        cur_req.swap(req);
        mu.unlock();

        dispatcher->_bvar_waiting_reqs_count << -1;
        dispatcher->_bvar_running_worker_count << 1;
        bvar_req_count << 1;

        if (cur_req) {
            cur_req();
        } else {
            CFATAL_LOG("request is not callable!");
        }
        cur_req = std::function<void()>();

        dispatcher->_bvar_running_worker_count << -1;

        mu.lock();
        state = WorkerState::WAITING;
        dispatcher->dispatch_with_lock();
    }
}

bool RequestDispatcher::Worker::assign_with_lock(std::function<void()>* req_movable) {
    if (state != WorkerState::WAITING) {
        return false;
    }
    req = std::move(*req_movable);
    state = WorkerState::ASSIGNED;
    if (std::this_thread::get_id() != thread.get_id()) {
        cond.notify_one();
    }
    return true;
}

int RequestDispatcher::start(size_t thread_num, std::function<void(size_t)> startfn, const char* name) {
    std::unique_lock<std::mutex> mu(_mutex);
    if (_shutdown) {
        CFATAL_LOG("can't re-initialize a shutting down RequestDispatcher");
        return -1;
    }
    if (thread_num == 0) {
        CFATAL_LOG("can't init RequestDispatcher with no thread");
        return -1;
    }
    if (!_workers.empty()) {
        CFATAL_LOG("RequestDispatcher has been initialized");
        return -1;
    }
    _prefix = "request_dispatcher";
    if (name) {
        _name = name;
        _prefix += "_";
        _prefix += name;
    }
    for (size_t i = 0; i < thread_num; i++) {
        _workers.emplace_back(new Worker(this, startfn));
        // Note: worker thread will be launched right now. The new thread waits for the mutex 
        // to access _workers at the beginning. Hold the lock until _workers is fully filled and
        // never changes after unlock.
    }
    _init_cond.wait(mu, [this](void) {
        for (auto& worker : _workers) {
            if (worker->state == WorkerState::INITIALIZING) {
                return false;
            }
        }
        return true;
    });

    _bvar_worker_count.expose_as(_prefix, "worker_count");
    _bvar_running_worker_count.expose_as(_prefix, "running_worker_count");
    _bvar_pending_reqs_count.expose_as(_prefix, "pending_reqs_count");
    _bvar_waiting_reqs_count.expose_as(_prefix, "waiting_reqs_count");

    CWARNING_LOG("RequestDispatcher has been initialized, thread_num=%lu, address=%lu", thread_num, this);
    return 0;
}

int RequestDispatcher::push(std::function<void()> req, uint32_t max_pending_num) {
    std::unique_lock<std::mutex> mu(_mutex);
    if (_shutdown) {
        CFATAL_LOG("RequestDispatcher is shutting down, no more request can be pushed");
        return -1;
    }
    if (max_pending_num > 0 && _pending_reqs.size() >= max_pending_num) {
        CWARNING_LOG("the number of the pending requests is beyond limit: %lu reqs are pending, and max_pending_num is %lu",
                 _pending_reqs.size(), max_pending_num);
        return -1;
    }
    _pending_reqs.emplace_back(std::move(req));
    _bvar_pending_reqs_count << 1;
    dispatch_with_lock();
    return 0;
}

void RequestDispatcher::shutdown(void) {
    CWARNING_LOG("RequestDispatcher is shutting down");
    {
        std::unique_lock<std::mutex> mu(_mutex);
        _shutdown = true;
        for (auto& worker : _workers) {
            if (worker->state == WorkerState::WAITING) {
                worker->cond.notify_one();
            }
        }
    }
    for (auto& worker : _workers) {
        worker->thread.join();
        _bvar_worker_count << -1;
    }
    _workers.clear();
    if (!_pending_reqs.empty()) {
        CFATAL_LOG("pending req is not empty! %lu leaks", _pending_reqs.size());
        _pending_reqs.clear();
    }
    CWARNING_LOG("RequestDispatcher has been shutdown");
}

void RequestDispatcher::dispatch_with_lock(void) {
    while (!_pending_reqs.empty()) {
        bool assigned = false;
        for (size_t i = 0; i < _workers.size(); ++i) {
            if (_workers[i]->assign_with_lock(&_pending_reqs.back())) {
                assigned = true;
                _pending_reqs.pop_back();
                _bvar_pending_reqs_count << -1;
                _bvar_waiting_reqs_count << 1;
                break;
            }
        }
        if (!assigned) {
            CWARNING_LOG("RequestDispatcher has %lu requests in queue", _pending_reqs.size());
            break;
        }
    }
}

} // namespace feedas
} // namespace feed