#include <cstdlib>
#include "feedas_defines.h"
#include "pa_dict_match_trie.h"

namespace feed {
namespace feedas {

static const int MAX_ASCII_VALUE = 128;
static const int MAX_PROP_NUM = 32;
static const int PROP_DELIM = 45; //'-'

int prop_str2int_p(char * prop) {
    if (!prop) {
        return 0;
    }
    int off = 0;
    int value = 0;
    unsigned char p = 0;
    int propmap[MAX_ASCII_VALUE];
    memset(propmap, 0, sizeof(int)*MAX_ASCII_VALUE);
    char propstrmap[MAX_PROP_NUM];
    memset(propstrmap, 0, sizeof(char)*MAX_PROP_NUM);
    int propnum = 0;
        
    while ((p = *(prop++)) != 0) {
        if ((int)p != PROP_DELIM && (unsigned char)p < MAX_ASCII_VALUE) {
            if ((off = propmap[p]) <= 0) {
                if (propnum++ >= MAX_PROP_NUM) {
                    CFATAL_LOG("the property num is larger than %d!\n", MAX_PROP_NUM);
                    break;
                }                                                 
                off = propnum;
                propmap[p] = off;
                if (propstrmap[off-1] == 0) {
                    propstrmap[off-1] = p;
                }
            }                                          
            int n = 1;
            value |= n << (off-1);
        }
    }
    return value;
}

DictMatchTrie::DictMatchTrie() {
    for (size_t idx = 0; idx < TRIE_BUFFER_SIZE; ++idx) {
        _trie_buffer[idx] = NULL;
    }
}

DictMatchTrie::~DictMatchTrie() {
    for (size_t idx = 0; idx < TRIE_BUFFER_SIZE; ++idx) {
        if (_trie_buffer[idx] != NULL) {
            dm_dict_del(_trie_buffer[idx], DM_CHARSET_GB18030);
            _trie_buffer[idx] = NULL;
        }
    }
}

int DictMatchTrie::init(const char* fdir, const char* fname) {
    if (fdir == NULL || fname == NULL) {
        return -1;
    }

    _file_path = std::string(fdir) + '/' + std::string(fname);
    _curr_idx = 0;
    _last_modify_time = 0;
    
    dm_prop_str2int_p = &prop_str2int_p;

    if (reload() != 0) {
        CFATAL_LOG("dict match trie load failed, file path[%s]", _file_path.c_str());
        return -1;
    }

    CDEBUG_LOG("dict match trie init succ, curr_idx[%llu], last_modify_time[%llu]",
            _curr_idx, _last_modify_time);
    return 0;
}

int DictMatchTrie::reload() {
    uint32_t next_idx = 1 - _curr_idx;

    time_t now_t = 0;
    if (get_last_modify_time(now_t) != 0) {
        CWARNING_LOG("failed to get last modify time, file path[%s]",
                _file_path.c_str());
        return -1;
    }

    // 清理无用的buffer trie
    if (_trie_buffer[next_idx] != NULL) {
        dm_dict_del(_trie_buffer[next_idx], DM_CHARSET_GB18030);
        _trie_buffer[next_idx] = NULL;
    }

    if (now_t > _last_modify_time) {
        _trie_buffer[next_idx] = dm_dict_load(
                _file_path.c_str(), TRIE_SIZE, DM_CHARSET_GB18030);
        if (_trie_buffer[next_idx] == NULL) {
            CFATAL_LOG("failed to load trie, file path[%s]", _file_path.c_str());
            return -1;
        }

        _last_modify_time = now_t;
        _curr_idx = next_idx;
    }

    return 0;
}

bool DictMatchTrie::is_match(const char* str) {
    CDEBUG_LOG("is match, curr_id[%llu]", _curr_idx);

    dm_dict_t* trie = _trie_buffer[_curr_idx];
    if (trie == NULL) {
        CWARNING_LOG("curr trie is NULL, curr idx[%d]", _curr_idx);
        return false;
    }

    size_t len = strlen(str);
    if (len == 0) {
        return false;
    }

    // dictmatch需要有属性，但pa使用时用不上，故这里属性写死为1
    // 在配置title_blackwords_trie.txt的时候也请注意需要写死属性为1
    bool res = dm_has_word(trie, 1, str, len, DM_OUT_FMM);
    CDEBUG_LOG("[DictMatchTrie] matching %s, result is %d", str, res);

    return res;
}

int DictMatchTrie::get_last_modify_time(time_t& time) {
    struct stat file_stat;
    
    if (stat(_file_path.c_str(), &file_stat) < 0) {
        return -1;
    }
    time = file_stat.st_mtime;

    return 0;
}

}
}
