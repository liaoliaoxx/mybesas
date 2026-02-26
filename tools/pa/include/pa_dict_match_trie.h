#pragma once

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include "ul_dictmatch.h"
#include "pa_constants.h"

namespace feed {
namespace feedas {

class DictMatchTrie {
    const static size_t TRIE_BUFFER_SIZE = 2;
    const static uint32_t TRIE_SIZE = 20000;
    const static uint32_t MAX_WNUM = 5;

public:
    DictMatchTrie();
    ~DictMatchTrie();

    int init(const char* fdir, const char* fname);
    int reload();

    bool is_match(const char* str);

private:
    std::string _file_path;

    dm_dict_t* _trie_buffer[TRIE_BUFFER_SIZE];
    uint32_t _curr_idx;
    time_t _last_modify_time;

    int get_last_modify_time(time_t& time);
};

}
}

