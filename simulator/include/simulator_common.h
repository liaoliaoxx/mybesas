/***************************************************************************
 *
 * Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/


/**
 * @file include/simulator_common.h
 * @author hewu(com@baidu.com)
 * @date 2017/09/01 20:35:00
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_SIMULATOR_COMMON_H
#define  APP_ECOM_FEED_FEEDAS_SIMULATOR_COMMON_H

//处理bistreaming输入数据格式
class BistreamingInput {
    public:
        BistreamingInput() : _key_len(0), _val_len(0), _key_buf(NULL), _val_buf(NULL),
                             _is_initialized(false) {}
        ~BistreamingInput() {
            if (_key_buf != NULL) {
                delete [] _key_buf;
            }
            if (_val_buf != NULL) {
                delete [] _val_buf;
            }
        }
        int initialize();
        const void* key(int32_t& size);
        const void* value(int32_t& size);
    private:
        int32_t _key_len;
        int32_t _val_len;
        uint8_t* _key_buf;
        uint8_t* _val_buf;
        bool _is_initialized;
};

const void* BistreamingInput::key(int32_t& size) {
    if (!_is_initialized) {
        fprintf(stderr, "map input read before initialization\n", _el_log_level);
        return NULL;
    }
    size = _key_len;
    return (void*)_key_buf;
}

const void* BistreamingInput::value(int32_t& size) {
    if (!_is_initialized) {
        fprintf(stderr, "map input read before initialization\n", _el_log_level);
        return NULL;
    }
    size = _val_len;
    return (void*)_val_buf;
}

int BistreamingInput::initialize() {
    _is_initialized = false;

    //读取前4个字节，_key_len
    if (fread(&_key_len, 4, 1, stdin) != 1) {
        fprintf(stderr, "read key length from stdin fail\n", _el_log_level);
        return -1;
    }

    //读取_key_len个字节，key的内容
    if (_key_len > 0) {
        _key_buf = new (std::nothrow) uint8_t[_key_len];
        if (NULL == _key_buf) {
            fprintf(stderr, "allocate _key_buf fail\n", _el_log_level);
            return -1;
        }

        if (fread(_key_buf, 1, _key_len, stdin) != _key_len) {
            fprintf(stderr, "read _key_buf fail\n", _el_log_level);
            return -1;
        }
    }
    fprintf(stderr, "hewu_key_len,len[%d], content[%s]", _key_len, _key_buf);

    //读取4个字节,_val_len
    if (fread(&_val_len, 4, 1, stdin) != 1) {
        fprintf(stderr, "read val length from stdin fail\n", _el_log_level);
        return -1;
    }

    //读取val的内容
    if (_val_len > 0) {
        _val_buf = new (std::nothrow) uint8_t[_val_len];
        if (NULL == _val_buf) {
            fprintf(stderr, "allocate _val_buf fail\n", _el_log_level);
            return -1;
        }

        if (fread(_val_buf, 1, _val_len, stdin) != _val_len) {
            fprintf(stderr, "read _val_buf fail\n", _el_log_level);
            return -1;
        }
    }
    fprintf(stderr, "hewu_value_len,len[%d], content[%s]", _val_len, _val_buf);

    _is_initialized = true;

    return 0;
}

int emit(const void* key, int32_t key_len,
        const void* value, int32_t value_len) {

    if (key_len < 0 || value_len < 0) {
        fprintf(stderr, "invalid key_len[%d] or value_len[%d]\n",
                key_len, value_len, _el_log_level);
        return -1;
    }

    //key length
    if (fwrite(&key_len, 4, 1, stdout) != 1) {
        fprintf(stderr, "write key_len[%d] fail\n", key_len, _el_log_level);
        return -1;
    }
    fprintf(stderr, "key_len[%d]\n", key_len);

    //key buffer
    if (key_len > 0 && fwrite(key, 1, key_len, stdout) != key_len) {
        fprintf(stderr, "write key buffer fail\n", _el_log_level);
        return -1;
    }
    fprintf(stderr, "key[%s]\n", key);

    //value length
    if (fwrite(&value_len, 4, 1, stdout) != 1) {
        fprintf(stderr, "write value_len[%d] fail\n", value_len, _el_log_level);
        return -1;
    }
    fprintf(stderr, "value_len[%d]\n", value_len);

    //value buffer
    if (value_len > 0 && fwrite(value, 1, value_len, stdout) != value_len) {
        fprintf(stderr, "write value buffer fail\n", _el_log_level);
        return -1;
    }
    fprintf(stderr, "value[%s]\n", value);

    return 0;
}

#endif  //APP_ECOM_FEED_FEEDAS_SIMULATOR_COMMON_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
