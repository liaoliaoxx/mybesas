// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: feedas_service.h
// Create time: 2022-03-22
// Description: 
#pragma once

#include "baidu/rpc/simple_data_pool.h"
#include "bvar/bvar.h"
#include <baidu/rpc/server.h>
#include <baidu/rpc/nshead_service.h>
#include "feedas-proto/asp_if.idl.h"
#include "im_protocol.h"
#include "remix_com_mempool.h"

namespace im::remix {
class QueryContext;
}

namespace feed::feedas {

class ThreadData;

class FeedasNsheadService : public baidu::rpc::NsheadService {
public:
    void ProcessNsheadRequest(const baidu::rpc::Server& server,
                              baidu::rpc::Controller* cntl,
                              const baidu::rpc::NsheadMessage& request,
                              baidu::rpc::NsheadMessage* response,
                              baidu::rpc::NsheadClosure* done);

    void ProcessNsheadRequestImpl(const baidu::rpc::Server& server,
                              baidu::rpc::Controller* cntl,
                              const baidu::rpc::NsheadMessage& request,
                              baidu::rpc::NsheadMessage* response,
                              baidu::rpc::NsheadClosure* done);

    void WriteAsyncResponse(baidu::rpc::ClosureGuard* done_guard,
                            baidu::rpc::NsheadMessage* response, im::remix::QueryContext* qc);

    void WriteEmptySyncResponse(baidu::rpc::ClosureGuard* done_guard,
                                baidu::rpc::NsheadMessage* response, im::remix::QueryContext* qc);
    
    using FQueryContext = im::remix::QueryContext;
    using UQueryContext = ThreadData;

private:
    bool _bthread_timeout();
};

template<class S>
class SessionPool {
public:
    class SessionFactory : public baidu::rpc::DataFactory {
    public:
        void* CreateData() const {
            std::unique_ptr<S> p_s(new S);
            if (!p_s) {
                CFATAL_LOG("Fail to create data");
                return nullptr;
            }
            return p_s.release();
        }

        void DestroyData(void* d) const {
            delete static_cast<S*>(d);
        }
    };

    SessionPool() : _factory(), _pool(&_factory) {}
    ~SessionPool() {}

    bool reserve(uint32_t size) {
        _pool.Reserve(size);
        uint32_t rsize =  _pool.stat().ncreated;
        if (rsize < size) {
            CFATAL_LOG("Fail to Reserv session");
            return false;
        }
        return true;
    }

    void return_session(S* o) {
        if (!o) {
            CFATAL_LOG("obj is null");
        } else {
            _pool.Return(o);
        }
    }

    S* get_session() {
        auto s = _pool.Borrow();
        return static_cast<S*>(s);
    }

    baidu::rpc::SimpleDataPool::Stat stat() const {
        return _pool.stat();
    }

    static SessionPool* instance() {
        static SessionPool _s;
        return &_s;
    }
    static bool static_reserve(uint32_t size) {
        return instance()->reserve(size);
    }

private:
    SessionFactory _factory;
    baidu::rpc::SimpleDataPool _pool;
};

}
