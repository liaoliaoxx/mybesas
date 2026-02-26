/***************************************************************************
 * 
 * Copyright (c) 2015 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
/**
 * @file: base/imas_lib.cpp
 * @author: jiaoxuewu(jiaoxuewu@baidu.com)
 * @date: 2015/04/08 17:47:39
 * @brief: 
 **/

#include "imas_lib.h"
static int s_suicide_timeout = 1000;

void set_suicide_timeout(int timeout) {
    s_suicide_timeout = timeout;
}

void suicide() {
    WRITE_LOG(UL_LOG_WARNING, "suicide for some reason");
    usleep(s_suicide_timeout * 1000);
    sync();
    raise(SIGKILL);
}

void split_string_using_substr(const std::string str,
                               const std::string sub,
                               std::vector<std::string>* v) {
    v->clear();
    if (sub.empty()) {
        v->push_back(str);
        return;
    }

    size_t begin = 0;
    while (true) {
        const size_t end = str.find(sub, begin);
        string term = str.substr(begin);
        if (end == string::npos) {
            v->push_back(term);
            return;
        }
        term = str.substr(begin, end - begin);
        v->push_back(term);
        begin = end + sub.size();
    }
}

int split_to_vector_string(const bsl::string& src, 
                           const bsl::string& det, 
                           unsigned int count, 
                           std::vector<bsl::string> &ret)
{
    if (src.length() <= 0 || det.length() <= 0 || count <= 0) {
        WRITE_LOG(UL_LOG_WARNING, "split_to_vector_string. src:%s det:%s count:%u",
                  src.c_str(), det.c_str(), count);
        return -1;
    }
    
    bsl::string::size_type pos = 0;
    bsl::string::size_type use;
    bsl::string::size_type add = det.length();
    use = src.find(det);
    while (use != bsl::string::npos) {
        if ((count != 0) && (ret.size() == (count - 1))) {
            break;
        }
        ret.push_back(src.substr(pos, use - pos));
        pos = use + add;
        use = src.find(det, pos);
    }
    
    //push back last sub, or there no det in src, put all src in.
    ret.push_back(src.substr(pos));
    
    return 0;
}

