#ifndef APP_ECOM_FEED_FEEDAS_REQUEST_DISPATCHER_H
#define APP_ECOM_FEED_FEEDAS_REQUEST_DISPATCHER_H

#include "base/macros.h"
#include <vector>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <atomic>
#include "bvar/bvar.h"

namespace feed {
namespace feedas {

class RequestDispatcher {
public:
    RequestDispatcher() = default;

    int start(size_t thread_num, std::function<void(size_t)> startfn = nullptr, const char* name = nullptr);
    int push(std::function<void()> req, uint32_t max_pending_num = 0);
    void shutdown(void);

    static bool running_in_worker(void);

private:
    enum class WorkerState {
        INITIALIZING = 0, // the worker is preparing for its data
        WAITING,          // the worker is waiting for the next notification
        ASSIGNED,         // the request has been assigned
        PROCESSING,       // the request is taken by the worker, and it's processing
        DESTROIED,        // the worker is destroied.
    };

    struct Worker {
        std::condition_variable cond;
        std::function<void()> req;
        WorkerState state {WorkerState::INITIALIZING};
        std::thread thread;
        bvar::Adder<long> bvar_req_count;

        Worker(RequestDispatcher* dispatcher, std::function<void(size_t)> startfn);
        bool assign_with_lock(std::function<void()>* req_movable);
        void entry(RequestDispatcher* dispatcher, std::function<void(size_t)> startfn);
    };

    // this mutex protects all non-thread-local member variables in class RequestDispatcher and Worker.
    std::mutex _mutex;

    std::condition_variable _init_cond;
    std::vector<std::function<void()>> _pending_reqs;
    std::vector<std::unique_ptr<Worker>> _workers;
    bool _shutdown {false};
    static bool thread_local _running_in_worker;
    std::string _name;
    std::string _prefix;

    bvar::Adder<int> _bvar_worker_count;
    bvar::Adder<int> _bvar_running_worker_count;
    bvar::Adder<int> _bvar_pending_reqs_count;
    bvar::Adder<int> _bvar_waiting_reqs_count;

    void dispatch_with_lock(void);

    DISALLOW_COPY_AND_ASSIGN(RequestDispatcher);
}; // class RequestDispatcher

} // namespace feedas
} // namespace feed

#endif  //APP_ECOM_FEED_FEEDAS_REQUEST_DISPATCHER_H
