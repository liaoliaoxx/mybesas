#pragma once
#include "im_carrier.h"
#include "feedas_thread_data.h"

namespace feed {
namespace feedas {
    
int init_feedas_carrier(void);

// 用于cputime打点记录clock时间
int64_t thread_cputime_us(void);
// bthread background with cpu info
int internal_start_bthread_background(bthread_t* tid, void * (*fn)(void*), void*  arg);

}
}
