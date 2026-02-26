#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include "bthread.h"
#include "feedas_carrier.h"
#include "feedas_utils.h"

namespace feed {
namespace feedas {
    
class FeedAsCPUTimeCarrier : public im::Carrier {
public:
    static im::Carrier* capture(void) {
        if (nullptr == thread_data_ptr) {
            CDEBUG_LOG("no td found, skip capture");
            return nullptr;
        }

        if (thread_data_ptr->main_search_thread_cputime < 0) {
            CDEBUG_LOG("cputime trace not enabled");
            return nullptr;
        }
        auto c = new (std::nothrow) FeedAsCPUTimeCarrier;
        if (!c) {
            CFATAL_LOG("fail to create FeedAsCPUTimeCarrier");
            return nullptr;
        }
        c->_query_cputime = &thread_data_ptr->query_cputime;

        return c;
    }

    void on_starting(void) override {
        if (_started) {
            CFATAL_LOG("double start, reuse bthread_attr_ex_t?");
        }
        _started = true;
    }

    void on_swapping_in(void) override {
        if (!_started) {
            CFATAL_LOG("not started!");
            return;
        }
        if (_last_tid != 0) {
            CFATAL_LOG("last tid %ld not zero, miss swap out?", _last_tid);
        }
        _last_tid = tid();
        _start_us = thread_cputime_us();
    }

    void on_swapping_out(void) override {
        if (!_started) {
            CFATAL_LOG("not started!");
            return;
        }
        if (_last_tid != tid()) {
            CFATAL_LOG("last tid %ld does not match", _last_tid);
            _last_tid = 0;
            return;
        }
        _last_tid = 0;
        long diff_us = thread_cputime_us() - _start_us;
        _start_us = 0;
        if (diff_us < 0) {
            CFATAL_LOG("cputime diff less than zero: %ld", diff_us);
        } else {
            _accu_us += diff_us;
        }
    }

    void on_ending(void) override {
        if (!_started) {
            CFATAL_LOG("not started!");
            return;
        }
        if (!_query_cputime) {
            CFATAL_LOG("query cputime is null");
            return;
        }
        _query_cputime->fetch_add(_accu_us, std::memory_order_relaxed);
        CDEBUG_LOG("tid[%ld] add query_cputime[%ld]", tid(), _accu_us);
    }

private:
    long _last_tid {0};
    long _start_us {0};
    long _accu_us {0};
    bool _started {false};
    std::atomic<int64_t>* _query_cputime {nullptr};

    long tid(void) {
        return syscall(SYS_gettid);
    }
};

int init_feedas_carrier(void) {
    im::QueryCarrierManager::instance()->add(FeedAsCPUTimeCarrier::capture);
    return 0;
}

int64_t thread_cputime_us(void) {
    struct timespec ts = {0};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) != 0) {
        CFATAL_LOG("clock_gettime with CLOCK_THREAD_CPUTIME_ID failed");
        return 0;
    }
    return ts.tv_sec * 1000 * 1000 + ts.tv_nsec / 1000;
}

int internal_start_bthread_background(bthread_t* tid, void * (*fn)(void*), void*  arg) {
    if (FLAGS_enable_cputime_trace) {
        bthread_attr_ex_t attr;
        bthread_attr_ex_init(&attr, sizeof(attr));

        if (im::QueryCarrierManager::instance()->capture_into(&attr) != 0) {
            CFATAL_LOG("internal_start_bthread_background fail to capture");
        }

        if (bthread_start_background_ex(tid, &attr, sizeof(attr), fn, arg) != 0) {
            return -1;
        }
    } else {
        if (bthread_start_background(tid, NULL, fn, arg) != 0) {
            return -1;
        }
    }
    return 0;
}

} // feedas
} // feed
