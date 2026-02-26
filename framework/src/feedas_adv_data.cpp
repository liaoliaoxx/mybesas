/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file src/feedas_adv_data.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/30 16:18:38
 * @brief 
 *  
 **/

#include <base/object_pool.h>
#include "feedas_gflags.h"
#include "feedas_adv_data.h"

namespace feed {
namespace feedas {

static const size_t MAX_ALLOCATED_ADV_NUM = 1500;

// ***********************************************
// AdvDataPool, 负责维护申请和释放AdvData
// ************************************************

AdvDataPool::~AdvDataPool()
{

    for (size_t idx = 0; idx < _available_pool.size(); ++idx) {
        delete  _available_pool[idx];
        _available_pool[idx] = NULL;
    }

    for (size_t idx = 0; idx < _used_pool.size(); ++idx) {
        delete _used_pool[idx];
        _used_pool[idx] = NULL;
    }
    _max_last_allocate_num = 0;
}


int AdvDataPool::initialize(size_t capacity) {
    CDEBUG_LOG("init adv-pool to [%lu]", capacity);

    if (!FLAGS_advpool_to_objectpool) {
        _used_pool.reserve(capacity);
        _available_pool.resize(capacity);

        size_t idx = 0;
        bool oom = false;
        for (; idx < capacity; ++idx) {
            advt_data_t* adv = new (std::nothrow) advt_data_t;
            if (adv == NULL) {
                CFATAL_LOG("failed to new advt_data_t");
                oom = true;
                break;
            }
            _available_pool[idx] = adv;
        }
        if (oom) {
            for (size_t x = 0; x < idx; ++x) {
                delete _available_pool[x];
                _available_pool[x] = NULL;
            }
        }
        _max_last_allocate_num = capacity;
        return oom ? -1 : 0;
    } else {
        return 0;
    }
}

advt_data_t* AdvDataPool::allocate()
{
    advt_data_t* adv = NULL;
    if (!FLAGS_advpool_to_objectpool) {
        if (_available_pool.empty() == false) {
            adv = _available_pool.back();
            _available_pool.pop_back();
        } else {
            // 后面可以优化成一次申请一批
            adv = new (std::nothrow) advt_data_t;
            if (adv == NULL) {
                CFATAL_LOG("failed to new advt_data_t");
                return NULL;
            }
        }

        //经验表明当adv中数据多了之后，clear非常耗时，因此allocate的时候不clear
        //在recycle的时候clear，这就要求构造函数一定要正确！！
        //adv->clear();
        _used_pool.emplace_back(adv);  
    } else {
        adv = base::get_object<advt_data_t>(); 
        if (adv == NULL) {
            CFATAL_LOG("failed to get_object advt_data_t");
            return NULL;
        }
        _object_pool.emplace_back(adv);  
    }
    return adv;
}

// 后面可以换成下标switch
void AdvDataPool::recycle()
{
    if (!FLAGS_advpool_to_objectpool) {
        CDEBUG_LOG("before recyle: used[%lu], aval[%lu]",
                _used_pool.size(), _available_pool.size());

        vector<advt_data_t*>::iterator it = _used_pool.begin();
        for (; it != _used_pool.end(); ++it) {
            (*it)->clear();
            _available_pool.push_back(*it);
        }

        /*
        _available_pool.insert(_available_pool.begin(), 
                _used_pool.begin(), _used_pool.end());
                */

        _used_pool.clear();
        CDEBUG_LOG("after recyle: used[%lu], aval[%lu]",
                _used_pool.size(), _available_pool.size());
        if (_available_pool.size() >= MAX_ALLOCATED_ADV_NUM 
            && _available_pool.size() > _max_last_allocate_num) { 
            //保证只报fatal一次
            _max_last_allocate_num = _available_pool.size();
            CFATAL_LOG("allocated too much adv_data[%lu]", 
                _available_pool.size());
            return;
        }
    } else {
        for (auto adv : _object_pool) {
            if (FLAGS_deep_clean_adv_interval && adv && ++adv->used_count % FLAGS_deep_clean_adv_interval == 0) {
                adv->~advt_data_t();
                new(adv) advt_data_t();
            } else if (adv) {
                adv->clear();
            }
            base::return_object(adv);
        }

        if (_object_pool.size() >= MAX_ALLOCATED_ADV_NUM) {
            CFATAL_LOG("allocated too much adv_data[%lu]", _object_pool.size()); 
            _object_pool.clear();
            return;
        }

        _object_pool.clear();
    }
    return;
}

// 从池中分配一个adv空间，并进行深拷贝(adv结构体中禁止指针类型)
advt_data_t* AdvDataPool::get_deep_copy(advt_data_t* origin_adv) {
    CHECK_STAT(origin_adv != NULL, NULL, "invalid origin adv to copy");

    advt_data_t* copy_adv = allocate();
    CHECK_STAT(copy_adv != NULL, NULL, "fail to allocate adv");
    CHECK_STAT(copy_adv != origin_adv, NULL, "invalid copy adv");

    *copy_adv = *origin_adv;
    return copy_adv;
}


} // namespace feedas
} // namespace feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
