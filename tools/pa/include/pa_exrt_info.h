#pragma once

#include <set>
#include <base/string_printf.h>

namespace feed {
namespace feedas {

struct JdIdeaInfo {
    uint64_t idea_id;
    float score;
    uint64_t tag_sign;
    JdIdeaInfo(uint64_t id, float w = 0, uint64_t s = 0): idea_id(id), score(w), tag_sign(s) {}
    inline void print(std::string& input) {
        input += base::string_printf("%lu,%6.2f,%lu;", idea_id, score, tag_sign);       
    }
    inline bool operator<(const JdIdeaInfo& rhs) const {
        // 根据id去重
        if (idea_id == rhs.idea_id) {
            return false;
        } else {
            // 按score降序
            if (score != rhs.score) {
                return score > rhs.score;
            }
            // score相同则优先选择有触发特征的
            if (tag_sign != 0 && rhs.tag_sign == 0) {
                return true;
            } else if (tag_sign == 0 && rhs.tag_sign != 0) {
                return false;
            } else {
                return idea_id > rhs.idea_id;
            }
        }
    }
};

struct Ali1688Tag {
    uint64_t tag;
    float score;
    uint64_t word;
    Ali1688Tag(uint64_t t, float s = 0, uint64_t w = 0): tag(t), score(s), word(w) {}
    inline void print(std::string& input) {
        input += base::string_printf("%lu,%6.2f,%lu;", tag, score, word);       
    }
    inline bool operator<(const Ali1688Tag& rhs) const {
        // 根据id去重
        if (tag == rhs.tag) {
            return false;
        } else {
            // 按score降序
            if (score != rhs.score) {
                return score > rhs.score;
            }
            // score相同则优先选择有触发特征的
            if (word != 0 && rhs.word == 0) {
                return true;
            } else if (word == 0 && rhs.word != 0) {
                return false;
            } else {
                return tag > rhs.tag;
            }
        }
    }
};

struct JDMOuterid {
    uint64_t outerid;
    float score;
    uint64_t word;
    JDMOuterid(uint64_t i, float s, uint64_t w = 0) : outerid(i), score(s), word(w) {}
    inline void print(std::string& input) {
        input += base::string_printf("%lu,%6.2f,%lu;", outerid, score, word);
    }
    inline bool operator<(const JDMOuterid& rhs) const {
        // 根据id去重
        if (outerid == rhs.outerid) {
            return false;
        } else {
            // 按score降序
            if (score != rhs.score) {
                return score > rhs.score;
            }
            // score相同则优先选择有触发特征的
            if (word != 0 && rhs.word == 0) {
                return true;
            } else if (word == 0 && rhs.word != 0) {
                return false;
            } else {
                return outerid > rhs.outerid;
            }
        }
    }
};

struct RTAOuterid {
    uint64_t outerid;
    float score;
    uint64_t priotity;
    RTAOuterid(uint64_t outerid, float score = 0, uint64_t priotity = pa::dsp::interface::RTAResp::ProductList::Level_2) :
        outerid(outerid), score(score), priotity(priotity) {}
    inline void print(std::string& input) {
        input += base::string_printf("%lu,%6.2f,%lu;", outerid, score, priotity);       
    }
    inline bool operator<(const RTAOuterid& rhs) const {
        // outerid去重
        if (outerid == rhs.outerid) {
            return false;
        } else {
            // priority 相等则按score排序
            if (priotity == rhs.priotity) {
                // 若score也相等,则按outerid降序
                if (fabs(score - rhs.score) < 0.00000001) {
                    return outerid > rhs.outerid;
                }
                // 按score降序排序
                return score > rhs.score;
            } else {
                // 否则按优先级高的排序, 数字越小越高
                return priotity < rhs.priotity;
            }
        }
    }
};

} // namespace feedas
} // namespace feed
