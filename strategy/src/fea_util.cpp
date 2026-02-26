#include "fea_util.h"

namespace feed {
namespace feedas {

uint64_t _bes_ctr_get_sign(uint32_t slot_id, uint64_t data) {
    uint32_t sign1;
    uint32_t sign2;
    bes_ctr_create_sign64(sign1, sign2, slot_id, data);
    return static_cast<uint64_t>(sign1) << 32 | sign2;
}

uint64_t _bes_ctr_get_sign(const char* str) {
    af_sign_t temp_sign;
    bes_ctr_create_sign64_beg(temp_sign.s32[0], temp_sign.s32[1], str);
    return temp_sign.s64;
}

// S_direct string
uint64_t bes_ctr_get_sign(uint32_t slot_id, std::string& t) {
    return _bes_ctr_get_sign(slot_id, _bes_ctr_get_sign(t.c_str()));
}

// S_anycombine
uint64_t bes_ctr_get_sign(uint32_t slot_id, uint32_t cnum, uint64_t target_array[]) {
    uint32_t sign1;
    uint32_t sign2;
    bes_ctr_create_sign64(sign1, sign2, slot_id, target_array, cnum);
    return static_cast<uint64_t>(sign1) << 32 | sign2;
}

} // namespace feed
} // namespace feedas

