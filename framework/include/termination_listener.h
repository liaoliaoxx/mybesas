#ifndef BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_TERMINATION_LISTENER_H
#define BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_TERMINATION_LISTENER_H

#include <pthread.h>
#include <baidu/rpc/server.h>
#include <baidu/rpc/nshead_service.h>

#include "mempool.h"
#include "query_context.h"
#include "feedas-proto/asp_if.idl.h"
#include "im_protocol.h"
#include "feedas_defines.h"

namespace feed {
namespace feedas {

static const uint32_t TERMINAL_MEMPOOL_BLOCK_SIZE = 10240000;
static const uint32_t TERMINAL_MEMPOOL_ALIGN_SIZE = 8;
static const uint32_t TERMINAL_MEMPOOL_INIT_BLOCK = 1;

class TerminationTask {
public:
    TerminationTask() {
        terminal_time_us = 0;
        query_context = NULL;
        sid = 0;
        time_sign = 0;
        id_list_buf[0] = '\0';
        terminal_closure_guard = NULL;
        terminal_nshead_message = NULL;
        next = NULL;
    }
    ~TerminationTask() {}

    int64_t terminal_time_us;
    ::im::remix::QueryContext* query_context;
    uint64_t sid;
    uint32_t time_sign;
    char id_list_buf[OVLEXP_ID_BUF_SIZE];
    baidu::rpc::ClosureGuard* terminal_closure_guard;
    baidu::rpc::NsheadMessage* terminal_nshead_message;
    TerminationTask* next;

    bool operator<(const TerminationTask& rhs) const {
        return terminal_time_us > rhs.terminal_time_us;
    }
};

class TerminationListener {
public:
    ~TerminationListener() {}
    void start();
    void stop();
    bool add_task(int64_t, ::im::remix::QueryContext*, uint64_t,
            baidu::rpc::ClosureGuard*, baidu::rpc::NsheadMessage*);
    static TerminationListener* instance() {
        static TerminationListener _instance;
        return &_instance;
    }

protected:
    TerminationListener() {
        _mempool = new (std::nothrow) im::remix::RemixComMempool(
                TERMINAL_MEMPOOL_BLOCK_SIZE, TERMINAL_MEMPOOL_ALIGN_SIZE);
        _mempool->create(TERMINAL_MEMPOOL_INIT_BLOCK);
        _asp_res_writer = itp::res_writer_t<feedas_feed::asp_res_t>::create(_mempool);
        _asp_res_idl = feedas_feed::asp_res_t::create(_mempool);
    }
    TerminationListener(const TerminationListener&);
    TerminationListener& operator=(const TerminationListener&);

    void write_response(TerminationTask* task);

private:
    static void *run_self(void *self);
    void run();

    bool _alive;
    pthread_t _tid;
    im::fugue::lockfree::PushOnlyStack<TerminationTask> _task_queue;
    im::remix::RemixComMempool* _mempool;
    itp::res_writer_t<feedas_feed::asp_res_t>* _asp_res_writer;
    feedas_feed::asp_res_t* _asp_res_idl;
};

} // feedas
} // feed

#endif // BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_TERMINATION_LISTENER_H
