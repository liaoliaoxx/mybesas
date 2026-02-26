#pragma once

#include <string.h>
#include <vector>
#include "pa_constants.h"

namespace feed {
namespace feedas {

class CompMtRenderInfo {
public:
    CompMtRenderInfo(uint64_t mt_id) :
            _mt_id(mt_id),
            _render_key(base::StringPrintf("%s_%llu", MT_COMP_RENDER_KEY_PREFIX, mt_id)),
            _render_key_sign(create_sign64(_render_key)) {
        CDEBUG_LOG("append comp mt render info[%llu,%s,%llu]",
                _mt_id,
                _render_key.c_str(),
                _render_key_sign);
    }
    inline const uint64_t &mt_id() {
        return _mt_id;
    }
    inline const std::string &render_key() {
        return _render_key;
    }
    inline const uint64_t &render_key_sign() {
        return _render_key_sign;
    }

private:
    uint64_t _mt_id;
    std::string _render_key;
    uint64_t _render_key_sign;
};

class CompMtRenderInfoList : public std::vector<CompMtRenderInfo> {
public:
    CompMtRenderInfoList() : std::vector<CompMtRenderInfo>() {
        for (uint64_t mt_id : COMP_MT_MASK_LIST) {
            emplace_back(mt_id);
        }
    }

    inline bool is_mt_comp_key(const char *key) {
        return strstr(key, MT_COMP_RENDER_KEY_PREFIX) == key;
    }

public:
    static CompMtRenderInfoList &instance() {
        static CompMtRenderInfoList inst;
        return inst;
    }
};

} // namespace feedas
} // namespace feed

