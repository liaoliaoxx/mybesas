/**
 * @file src/xbm_pb_stub.cpp
 * @author zhangqiang01(zhangqiang01@baidu.com)
 * @date 2013/06/13 15:09:59
 * @version $Revision$ 
 * @brief 
 *  
 **/

#include "stub_json_getter.h"
#include "ul_pendingpool.h"
#include "ul_conf.h"
#include "ul_log.h"
#include "ul_net.h"
#include "xbox_pb_if.pb.h"
#include "PbItpProtocol.h"
#include "nshead.h"

#ifdef MAX_KEY_LEN
#undef MAX_KEY_LEN
#endif

#include <iostream>
#include <string>
#include <google/protobuf/text_format.h>
#include <google/protobuf/dynamic_message.h>
#include <google/protobuf/io/zero_copy_stream_impl.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/compiler/importer.h>
#include <google/protobuf/dynamic_message.h>
using google::protobuf::io::IstreamInputStream;
using google::protobuf::FieldDescriptor;
using google::protobuf::Message;
using google::protobuf::Reflection;
using google::protobuf::Descriptor;
using google::protobuf::compiler::Importer;
using google::protobuf::compiler::DiskSourceTree;
using google::protobuf::DynamicMessageFactory;
using google::protobuf::int32;
using google::protobuf::int64;
using google::protobuf::uint64;
using google::protobuf::uint32;

using namespace xbox;

#ifndef UL_GETCONFINT_RET_ON_FAIL
#define UL_GETCONFINT_RET_ON_FAIL(p_conf, confname, intval, retval) \
    if(ul_getconfint(p_conf, confname, &(intval)) != 1) {   \
        ul_writelog(UL_LOG_FATAL, "failed read configure[%s]", confname);   \
        ul_freeconf(p_conf);    \
        return retval;  \
    }   \
    ul_writelog(UL_LOG_WARNING, "read config[%s] = value[%d]", confname, intval);
#endif

#define FATAL_LOG(_fmt_, args...)do{\
	WRITE_LOG(UL_LOG_FATAL, _fmt_, ##args);\
}while(0)

#define WARNING_LOG(_fmt_, args...)do{\
    WRITE_LOG(UL_LOG_WARNING, _fmt_, ##args);\
}while(0)

#define NOTICE_LOG(_fmt_, args...)do{\
	ul_writelog(UL_LOG_NOTICE, _fmt_, ##args);\
}while(0)

#define DEBUG_LOG(_fmt_, args...)do{\
	WRITE_LOG(UL_LOG_DEBUG, _fmt_, ##args);\
}while(0)

//---------------class forward declaration------------------------------
//
class Buffer
{
    char * _memory;		  ///< 存储数据的内存 
    unsigned int _capacity;		  ///<  数据内存最大长度
    unsigned int _size;		  ///<当前使用长度  
public:

    Buffer() 
        : _memory(0), _capacity(0), _size(0) {
    }

    ~Buffer() {
        delete [] _memory;
    }

    bool resize(unsigned int newsize) {
        _size = newsize;
        if (newsize > _capacity)
        {
            char * newmemory = new (std::nothrow) char[newsize + _capacity];
            if (newmemory == NULL) {
                return false;
            }
            memcpy(newmemory, _memory, _capacity);
            delete [] _memory;
            _memory = newmemory;
            _capacity += newsize;
        }
        return true;
    }

    unsigned int size() const {
        return _size;
    }

    char* start() {
        return _memory;
    }
};

class ProtoManager :
    public google::protobuf::compiler::MultiFileErrorCollector {

public:
    virtual ~ProtoManager();
    virtual void AddError(const std::string &filename, int line_num, int column_num,
                          const std::string &message);
    int Load(const comcfg::ConfigUnit &conf);

    google::protobuf::Message *NewMessageByName(const char *name);
    google::protobuf::Message *NewMessageByDictName(const char *dict_name);

    typedef std::unordered_map<std::string, std::string> map_type;
    typedef map_type::iterator map_iterator;
    typedef map_type::value_type map_value;
    
    map_type _map;
    google::protobuf::compiler::DiskSourceTree *_dst;
    google::protobuf::compiler::Importer *_importer;
    google::protobuf::DynamicMessageFactory _factory;
};

ProtoManager::~ProtoManager() { }
void ProtoManager::AddError(const std::string &filename,
                            int line_num, int column_num,
                            const std::string &message) {
    WARNING_LOG("[%s:%d] at column %d: %s",
                filename.c_str(), line_num, column_num, message.c_str());
}

int ProtoManager::Load(const comcfg::ConfigUnit &conf) {
    try {
        _dst = new DiskSourceTree;
        if (!_dst) {
            FATAL_LOG("create disk source tree failed");
            return -1;
        }
        _dst->MapPath("", conf["SchemaDir"].to_cstr());
        
        _importer = new Importer(_dst, NULL);
        if (!_importer) {
            FATAL_LOG("create importer failed with dir [%s]",
                      conf["SchemaDir"].to_cstr());
            return -1;
        }

        for (size_t i = 0; i < conf["ProtoFile"].size(); i++) {
            if (!_importer->Import(conf["ProtoFile"][i].to_cstr())) {
                WARNING_LOG("failed to import proto file [%s]",
                            conf["ProtoFile"][i].to_cstr());
                continue;
            }
        }

        for (size_t i = 0; i < conf["Schema"].size(); i++) {
            const char* dict_name = conf["Schema"][i]["DictName"].to_cstr();
            WARNING_LOG("dict_name[%s]", dict_name);
            const char* message_name = conf["Schema"][i]["Message"].to_cstr();
            WARNING_LOG("message_name[%s]", message_name);
            _map.insert(map_value(dict_name, message_name));
        }
        
    } catch (bsl::Exception &e) {
        WARNING_LOG("exception: %s", e.what());
        return -1;
    }

    DEBUG_LOG("proto manager load success");
    return 0;
}

Message *ProtoManager::NewMessageByDictName(const char *name) {
    map_iterator it = _map.find(name);
    if (it == _map.end()) {
        WARNING_LOG("no such dict [%s]", name);
        return NULL;
    }

    return NewMessageByName(it->second.c_str());
}

Message *ProtoManager::NewMessageByName(const char *name) {
    const Descriptor* descriptor =
            _importer->pool()->FindMessageTypeByName(name);
    if (!descriptor){
        WARNING_LOG("get descriptor for message[%s] failed", name);
        return NULL;
    }
    DEBUG_LOG("get descriptor for message[%s] success", name);
        
    const Message* prototype = _factory.GetPrototype(descriptor);
    if (!prototype){
        WARNING_LOG("failed to get prototype for message[%s]", name);
        return NULL;
    }
    DEBUG_LOG("get prototype for message[%s] success", name);
        
    return prototype->New();
}
ProtoManager g_PbManager;

//EpendingPool
class XbmStubServer {
    public:
        XbmStubServer();
        ~XbmStubServer() {
            if(_pendingpool != NULL) {
                delete _pendingpool;
            }
        }

        int init(const char* config_dir, const char* config_file);
        void run();

        PendingPool* get_pendingpool() {
            return _pendingpool;
        }

    private:
        int read_server_config(const char* config_dir, const char* config_file);
        int init_pendingpool();

    private:
        int _listen_port;
        int _ready_socket_queue_size;
        int _socket_array_size;
        int _socket_keepalive_time;
        int _pool_select_timeout;
        PendingPool* _pendingpool;
        bool _init_success;
};

//Stub Global Conf
class XbmPbStub{
    public:
        XbmPbStub() {}
        ~XbmPbStub() {}

        int initialize(const char* dir, const char* file);
        int run();
        static void* thread_entry(void* param);
    private:
        int read_stub_config(ul_confdata_t* p_conf);
    public:
        XbmStubServer _server;
        int _work_thread;
        ul_logstat_t _logstat;
        pthread_t* _threads_pid;
        int _read_timeout;
        int _write_timeout;
        uint64_t _stub_revision;
        char bidfile_path[PATH_SIZE];
        char bidfile_name[PATH_SIZE];
};

//Stub WorkThread
class XbmPbStubWorker{
    public:
        XbmPbStubWorker(XbmPbStub* stub_svr) 
            : _stub_svr(stub_svr), _sock_fd(-1), _sock_handle(-1) {
        }

        ~XbmPbStubWorker() {}

        int initialize();
        void clear();
        int read_request();
        int build_response();
        int write_response();
    public:
        XbmPbStub* _stub_svr;
        int _sock_fd;
        int _sock_handle;
        xbox_pb_if::MapRequest _pb_request;
        xbox_pb_if::MapResponse _pb_response;
        nshead_t _reqhead;
        char* _reqbuf;
        nshead_t _reshead;
        char* _resbuf;
        uint64_t _req_revision;
        int _err;
        PendingPool* _server_pool;
        static const uint32_t PB_TALK_BUFSIZE = 4 * 1024 * 1024;
        bsl::xcompool* _mempool;
        static const uint32_t THRD_MEMPOOL_SIZE = 10 * 1024 * 1024;
};

//Mapper Response LoadHelper Class

class UserResult {
public:
    static const uint16_t FixedMapperResult = 1;
    static const uint16_t VariantMapperResult = 2;

    static uint32_t CreateTag(uint16_t type, uint16_t size) {
        uint32_t result = type;
        return result << 16 | size;
    }

    static bool FixedValue(uint32_t tag) {
        return FixedMapperResult == tag >> 16;
    }

    static uint16_t FixedSize(uint32_t tag) {
        uint16_t result = tag & 0xFFFF;
        return result;
    }
};


struct NoSuchType {};

template <typename T>
struct NotSupported {
    static const bool r = false;
};

template <>
struct NotSupported<NoSuchType> {
    static const bool r = true;
};

#define MapIdToType(id, type)                              \
    template <> struct Int2Type<id> { typedef type R; };

template <int ID>
struct Int2Type {
    typedef NoSuchType R;
};

#define MapIdSize(id, type)                     \
    case id:                                    \
    return sizeof(type)

uint16_t GetSize(int id)
{
    switch (id) {
            MapIdSize(FieldDescriptor::TYPE_DOUBLE, double);
            MapIdSize(FieldDescriptor::TYPE_FLOAT, float);
            MapIdSize(FieldDescriptor::TYPE_INT64, int64);
            MapIdSize(FieldDescriptor::TYPE_UINT64, uint64);
            MapIdSize(FieldDescriptor::TYPE_INT32, int32);
            MapIdSize(FieldDescriptor::TYPE_UINT32, uint32);
            MapIdSize(FieldDescriptor::TYPE_BOOL, bool);
    }
    return 0;
}

#define MapGetter(id, func, index)                                      \
    case id:                                                            \
    {                                                                   \
        Int2Type<id>::R r = reflection.func(message, &field, index);    \
        std::cout << r << std::endl;                                    \
        WRITE_LOG(UL_LOG_DEBUG, "set result [%d] ", index);             \
        memcpy(_buffer + _offset, (char *)&r, sizeof(r));               \
        _offset += sizeof(r);                                           \
        break;                                                          \
    }                                                                   \
 

MapIdToType(FieldDescriptor::TYPE_DOUBLE, double);
MapIdToType(FieldDescriptor::TYPE_FLOAT, float);
MapIdToType(FieldDescriptor::TYPE_INT64, int64);
MapIdToType(FieldDescriptor::TYPE_UINT64, uint64);
MapIdToType(FieldDescriptor::TYPE_INT32, int32);
MapIdToType(FieldDescriptor::TYPE_UINT32, uint32);
MapIdToType(FieldDescriptor::TYPE_BOOL, bool);

class XbmOutputStream {
public:
    XbmOutputStream(char* buffer):
        _buffer(buffer),
        _offset(0) {
    }

    int PutObject(const Message& message, const FieldDescriptor& field,
            const Reflection& reflection, int index) {
        WRITE_LOG(UL_LOG_DEBUG, "put object type [%d]", field.type());
        switch (field.type()) {
                MapGetter(FieldDescriptor::TYPE_DOUBLE, GetRepeatedDouble, index);
                MapGetter(FieldDescriptor::TYPE_FLOAT, GetRepeatedFloat, index);
                MapGetter(FieldDescriptor::TYPE_INT64, GetRepeatedInt64, index);
                MapGetter(FieldDescriptor::TYPE_UINT64, GetRepeatedUInt64, index);
                MapGetter(FieldDescriptor::TYPE_INT32, GetRepeatedInt32, index);
                MapGetter(FieldDescriptor::TYPE_UINT32, GetRepeatedUInt32, index);
                MapGetter(FieldDescriptor::TYPE_BOOL, GetRepeatedBool, index);
            default:
                WRITE_LOG(UL_LOG_WARNING, "failed to put object, unsupported type");
                return -1;
        }

        return 0;
    }

    int PutObject(const char* data, size_t size) {
        memcpy(_buffer + _offset, data, size);
        _offset += size;
        return 0;
    }

    template <typename T>
    T *MemoryMap(size_t size) {
        int offset = _offset;
        _offset += sizeof(T) * size;
        return (T *)(_buffer + offset);
    }

    template <typename T>
    int PutObject(const T& value) {
        memcpy(_buffer + _offset, (const char*)&value, sizeof(T));
        _offset += sizeof(T);
        return 0;
    }

    void* data() {
        return (void*)_buffer;
    }

    int size() {
        return _offset;
    }

private:
    char* _buffer;
    int _offset;
};

int DumpMessageForMap(const Message& message, XbmOutputStream* output)
{
    const Descriptor* descriptor = message.GetDescriptor();
    if (!descriptor) {
        WRITE_LOG(UL_LOG_WARNING,
                "failed to get descriptor for message");
        return -1;
    }

    if (descriptor->field_count() != 1 || !descriptor->field(0)->is_repeated()) {
        WRITE_LOG(UL_LOG_WARNING, "invalid message pattern");
        return -1;
    }

    const FieldDescriptor* field = descriptor->field(0);
    const Reflection* reflection = message.GetReflection();
    int size = reflection->FieldSize(message, field);
    uint32_t tag =
        UserResult::CreateTag(UserResult::FixedMapperResult,
                GetSize(field->type()));
    output->PutObject(tag);
    WRITE_LOG(UL_LOG_WARNING, "put tag : %u", tag);
    for (int i = 0; i < size; i++) {
        if (output->PutObject(message, *field, *reflection, i) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "failed to put object at [%s]",
                    field->full_name().c_str());
            return -1;
        }
    }
    return 0;
}

#define MAPPING_VALUE(id, setter, adder, getter)                \
    case id:                                                    \
    if (add)                                                    \
        reflection->adder(message, field, result.getter());     \
    else                                                        \
        reflection->setter(message, field, result.getter());    \
    break

int mapping_value(const Reflection *reflection,
                  Message *message,
                  const FieldDescriptor *field,
                  bsl::var::IVar &result,
                  bool add = false)
{
    switch (field->cpp_type()) {
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_INT32, SetInt32, AddInt32, to_int32);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_INT64, SetInt64, AddInt64, to_int64);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_UINT32, SetUInt32, AddUInt32, to_uint32);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_UINT64, SetUInt64, AddUInt64, to_uint64);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_FLOAT, SetFloat, AddFloat, to_float);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_DOUBLE, SetDouble, AddDouble, to_double);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_BOOL, SetBool, AddBool, to_bool);
        MAPPING_VALUE(FieldDescriptor::CPPTYPE_STRING, SetString, AddString, c_str);
    default:
        return -1;
    }
    return 0;
}

int json2protobuf(bsl::var::IVar &result, Message *message);

int set_repeated_field(bsl::var::IVar &result, Message *message, const FieldDescriptor *field)
{
    const Reflection *reflection = message->GetReflection();
    if (!reflection) {
        return -1;
    }

    if (result.is_null()) {
        return 0;
    }

    for (int i = 0; i < int(result.size()); ++i) {
        if (field->type() == FieldDescriptor::TYPE_MESSAGE) {
            Message *contained_message = reflection->AddMessage(message, field);
            if (!contained_message) {
                return -1;
            }

            if (json2protobuf(result[i], contained_message) < 0) {
                return -1;
            }
        } else {
            if (mapping_value(reflection, message, field, result[i], true) < 0) {
                return -1;
            }
        }
    }
    return 0;
}

int set_field(bsl::var::IVar &result, Message *message, const FieldDescriptor *field)
{
    const Reflection *reflection = message->GetReflection();
    if (!reflection) {
        return -1;
    }
    
    if (result.is_null()) {
        return 0;
    }

    if (field->type() == FieldDescriptor::TYPE_MESSAGE) {
        //Message *contained_message = reflection->AddMessage(message, field);
        Message *contained_message = reflection->MutableMessage(message, field);
        if (!contained_message) {
            return -1;
        }

        if (json2protobuf(result, contained_message) < 0) {
            return -1;
        }
    } else {
        if (mapping_value(reflection, message, field, result) < 0) {
            return -1;
        }
    }
    return 0;
}

int json2protobuf(bsl::var::IVar &result, Message *message)
{
    const Descriptor *descriptor = message->GetDescriptor();
    if (descriptor == NULL) {
        return -1;
    }
    for (int i = 0; i < descriptor->field_count(); i++) {
        const FieldDescriptor *field = descriptor->field(i);
        if (field == NULL) {
            return -1;
        }
        if (field->is_repeated()) {
            WRITE_LOG(UL_LOG_DEBUG, "try to set repeated: %s", field->name().c_str());
            if (set_repeated_field(result[field->name().c_str()], message, field) < 0) {
                WRITE_LOG(UL_LOG_DEBUG, "error repeated: %s", field->name().c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_DEBUG, "repeated: %s", field->name().c_str());
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "try to set: %s", field->name().c_str());
            if (set_field(result[field->name().c_str()], message, field) < 0) {
                WRITE_LOG(UL_LOG_DEBUG, "error failed: %s", field->name().c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_DEBUG, "field: %s", field->name().c_str());
        }
    }
    return 0;
}

int json2protobuf(const char *dictname, bsl::var::IVar &result, XbmOutputStream *output)
{
    char buff[10240] = { 0 };
    uint32_t size = sizeof(buff);

    Message* message = g_PbManager.NewMessageByDictName(dictname);
    if (!message) {
        WRITE_LOG(UL_LOG_WARNING, "failed to get message for [%s]", dictname);
        return -1;
    }

    if (json2protobuf(result, message) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "json2protobuf failed, dict_name:%s", dictname);
        return -1;
    }
    
    WRITE_LOG(UL_LOG_WARNING, "json2protobuf dict_name: %s message: %s type: %s", 
            dictname, message->ShortDebugString().c_str(), message->GetTypeName().c_str());

    if (!message->SerializeToArray(buff, sizeof(buff))) {
        return -1;
    }
    size = message->ByteSize();

    output->PutObject(size);
    output->PutObject(buff, size);
    return size + sizeof(uint32);
}

int serialize(const char* name, std::string& input, XbmOutputStream* output)
{
    Message* message = g_PbManager.NewMessageByDictName(name);
    if (!message) {
        WRITE_LOG(UL_LOG_WARNING, "failed to get message for [%s]", name);
        return -1;
    }

    if (!google::protobuf::TextFormat::ParseFromString(input, message)) {
        WRITE_LOG(UL_LOG_WARNING, "failed to parse from string for [%s]", name);
        return -1;
    }

    if (DumpMessageForMap(*message, output) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "failed to dump message for map");
        return -1;
    }

    return 0;
}

class json2data_map {
public:
    json2data_map() {
        static const uint32_t COMPACK_BUF_SIZE = 10 * 1024 * 1024;
        _buf = new(std::nothrow) char[COMPACK_BUF_SIZE];
        _parser = new(std::nothrow) jgt::JsonGet;
    }

    ~json2data_map() {
        if (_parser) {
            delete _parser;
            _parser = NULL;
        }
        if (_buf) {
            delete _buf;
            _buf = NULL;
        }
    }

    int parse(char *line, xbox_pb_if::MapResponse& response) {
        if (!(_buf && _parser)) {
            WRITE_LOG(UL_LOG_WARNING, "buf or parser is invalid.");
            return -1;
        }
        char* tab = strchr(line, '\t');
        if (NULL == tab) {
            WRITE_LOG(UL_LOG_WARNING, "get tab failed. line[%s]", line);
            return -1;
        }

        *tab = '\0';
        const char *table_name = line;
        const char* json_str = tab + 1;

        Message* message = g_PbManager.NewMessageByDictName(table_name);
        if (!message) {
            WRITE_LOG(UL_LOG_WARNING, "failed to get message for [%s]", table_name);
            return -1;
        }

        try {
            int ret = 0;
            bsl::var::IVar& ivar = _parser->setjson(json_str, ret);
            if (ret < 0) {
                WRITE_LOG(UL_LOG_WARNING, "setjson failed");
                return -1;
            }

            response.set_status(ivar["status"].to_int32());
            xbox_pb_if::MapValue* map_value = response.mutable_mapper_result();
            int size = (int)ivar["mapper_result"].size();

            bool is_dict = false;
            for (int i = 0; i < size; i++) {
                bsl::var::IVar& v = ivar["mapper_result"][i];
                int32_t status = v["status"].to_int32();
                map_value->add_status(status);
                if (v["result"].is_dict()) {
                    is_dict = true;
                }
            }
            WRITE_LOG(UL_LOG_DEBUG, "is dict: %d", is_dict);

            char binary[32 * 1024];
            XbmOutputStream output(binary);
            output.PutObject(size);

            int index = 0;
            int *offset = output.MemoryMap<int>(size);

            if (!is_dict) {
                std::string data = "value: [";
                for (int i = 0; i < size; i++) {
                    offset[i] = -1;
                    bsl::var::IVar& v = ivar["mapper_result"][i];
                    if (v["result_status"].to_int32() == 0) {
                        data.append(v["result"].c_str());
                        data.append(", ");
                        offset[i] = index++;
                    }
                }
                if (data.length() > strlen("value: [")) {
                    data.erase(data.end() - 2, data.end());
                }
                data.append("]");
                WRITE_LOG(UL_LOG_DEBUG, "get mapper value [%s]", data.c_str());
                if (serialize(table_name, data, &output) < 0) {
                    WRITE_LOG(UL_LOG_WARNING, "failed serialize output");
                    return -1;
                }
                WRITE_LOG(UL_LOG_DEBUG, "mapper output size [%d]", output.size());
            } else {
                output.PutObject(UserResult::CreateTag(UserResult::VariantMapperResult, 0));
                for (int i = 0; i < size; i++) {
                    offset[i] = -1;
                    bsl::var::IVar& v = ivar["mapper_result"][i];
                    if (v["result_status"].to_int32() == 0) {
                        int length = json2protobuf(table_name, v["result"], &output);
                        if (length < 0) {
                            WRITE_LOG(UL_LOG_WARNING, "invalid result");
                            return -1;
                        }
                        offset[i] = index;
                        index += length;
                    }
                }
            }
            map_value->set_result(output.data(), output.size());
            WRITE_LOG(UL_LOG_WARNING, "fangyanwu output.data: %s", (char*)(output.data()));
            WRITE_LOG(UL_LOG_WARNING, "fangyanwu output.size: %d", output.size());
        } catch (bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "exception occur when load json [%s]", e.what());
            return -1;
        }
        return 0;
    }

    int parse_old(char* line, xbox_pb_if::MapResponse& response) {
        if (!(_buf && _parser)) {
            WRITE_LOG(UL_LOG_WARNING, "buf or parser is invalid.");
            return -1;
        }
        char* tab = strchr(line, '\t');
        if (NULL == tab) {
            WRITE_LOG(UL_LOG_WARNING, "get tab failed. line[%s]", line);
            return -1;
        }

        *tab = '\0';
        //char* key_str = line;
        //creat_sign_fs64(key_str, strlen(key_str), &(result->sign.sign1), &(result->sign.sign2));

        char* json_str = tab + 1;
        try {
            int ret = 0;
            bsl::var::IVar& ivar = _parser->setjson(json_str, ret);
            if (ret < 0) {
                WRITE_LOG(UL_LOG_WARNING, "setjson failed");
                return -1;
            }

            response.set_status(ivar["status"].to_int32());
            xbox_pb_if::MapValue* map_value = response.mutable_mapper_result();
            int size = (int)ivar["mapper_result"].size();

            int offset[size];
            int index = 0;
            std::string data = "value: [";
            for (int i = 0; i < size; i++) {
                bsl::var::IVar& v = ivar["mapper_result"][i];
                int32_t status = v["status"].to_int32();
                map_value->add_status(status);
                offset[i] = -1;
                if (v["result_status"].to_int32() == 0) {
                    offset[i] = index++;
                    data.append(v["result"].c_str());
                    data.append(", ");
                }
            }
            if (data.length() > strlen("value: [")) {
                data.erase(data.end() - 2, data.end());
            }
            data.append("]");
            WRITE_LOG(UL_LOG_DEBUG, "get mapper value [%s]", data.c_str());

            char binary[32 * 1024];
            XbmOutputStream output(binary);
            output.PutObject(size);
            output.PutObject((const char*)offset, sizeof(offset));
            if (serialize(line, data, &output) < 0) {
                WRITE_LOG(UL_LOG_WARNING, "failed serialize output");
                return -1;
            }
            WRITE_LOG(UL_LOG_DEBUG, "mapper output size [%d]", output.size());

            map_value->set_result(output.data(), output.size());

        } catch (bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "exception occur when load json [%s]", e.what());
            return -1;
        }
        return 0;
    }
private:
    char* _buf;
    jgt::JsonGet* _parser;
};

//--------------------------class implementation-----------------------------
//--------------------------XbmStubServer------------------------------------
XbmStubServer::XbmStubServer()
    : _listen_port(0),
    _ready_socket_queue_size(0),
    _socket_array_size(0),
    _socket_keepalive_time(0),
    _pool_select_timeout(0),
    _pendingpool(NULL),
    _init_success(false) {
}

int XbmStubServer::init(const char* config_dir, const char* config_file) {
    if(config_file == NULL || config_dir == NULL) {
        ul_writelog(UL_LOG_WARNING, "config_file is null");
        return -1;
    }

    if(read_server_config(config_dir, config_file) < 0) {
        ul_writelog(UL_LOG_WARNING, "read config_file failed");
        return -1;
    }

    if(init_pendingpool() < 0) {
        ul_writelog(UL_LOG_WARNING, "init pendingpool failed");
        return -1;
    }

    _init_success = true;
    ul_writelog(UL_LOG_WARNING, "init server success");

    return 0;
}

int XbmStubServer::read_server_config(const char* config_dir, const char* config_file) {
    ul_confdata_t* p_conf = NULL;
    const int SERVER_CONF_NUM = 1024;
    p_conf = ul_initconf(SERVER_CONF_NUM);
    if(p_conf == NULL) {
        ul_writelog(UL_LOG_WARNING, "failed to init conf, config dir[%s], file[%s]",
                config_dir, config_file);
        return -1;
    }

    if(ul_readconf(config_dir, config_file, p_conf) != 1) {
        ul_writelog(UL_LOG_WARNING, "failed to readconf, config dir[%s], file[%s]",
                config_dir, config_file);
        return -1;
    }

    int fail_ret = -1;
    UL_GETCONFINT_RET_ON_FAIL(p_conf, "LISTEN_PORT", _listen_port, fail_ret);
    UL_GETCONFINT_RET_ON_FAIL(p_conf, "QUEUE_NUM", 
            _ready_socket_queue_size, fail_ret);
    UL_GETCONFINT_RET_ON_FAIL(p_conf, "SOCKET_NUM", _socket_array_size, fail_ret);
    UL_GETCONFINT_RET_ON_FAIL(p_conf, "POOL_TIMEOUT",
            _socket_keepalive_time, fail_ret);
    UL_GETCONFINT_RET_ON_FAIL(p_conf, "POOL_SELECT_TIMEOUT",
            _pool_select_timeout, fail_ret);

    return 0;
}

int XbmStubServer::init_pendingpool() {
    if(_pendingpool == NULL) {
        _pendingpool = new PendingPool;
    }

    _pendingpool->set_socknum(_socket_array_size);
    _pendingpool->set_queuelen(_ready_socket_queue_size);
    _pendingpool->set_timeout(_socket_keepalive_time);

    return 0;
}

void XbmStubServer::run() {
    int listen_fd = ul_tcplisten(_listen_port, _ready_socket_queue_size);
    if(listen_fd < 0) {
        ul_writelog(UL_LOG_FATAL, "failed to listen on port[%d], backlog[%d]",
                _listen_port, _ready_socket_queue_size);
        return;
    }

    int max_fd = 0;
    int accept_fd = 0;
    fd_set fds;
    struct timeval select_timeout;

    while(true) {
        FD_ZERO(&fds);
        FD_SET(listen_fd, &fds);
        max_fd = _pendingpool->mask(&fds);
        if(max_fd <= listen_fd) {
            max_fd = listen_fd + 1;
        }

        select_timeout.tv_sec = _pool_select_timeout / 1000;
        select_timeout.tv_usec = (_pool_select_timeout % 1000) * 1000;
        if(ul_select(max_fd, &fds, NULL, NULL, &select_timeout) > 0) {
            if(FD_ISSET(listen_fd, &fds)) {
                accept_fd = ul_accept(listen_fd, NULL, NULL);
                if(accept_fd > 0) {
                    if(_pendingpool->insert_item(accept_fd) == -1) {
                        ul_writelog(UL_LOG_WARNING, "insert socket into socket_array failed.");
                        close(accept_fd);
                    }
                } else {
                    ul_writelog(UL_LOG_WARNING, "accept request failed.");
                    continue;
                }
            }
        }

        _pendingpool->check_item(&fds);
    }

    return;
}

//----------------------XbmPbStub----------------------------------------
int XbmPbStub::initialize(const char* dir, const char* file) {
    ul_confdata_t* p_conf = NULL;
    p_conf = ul_initconf(1024);
    if(ul_readconf(dir, file, p_conf) != 1) {
        WRITE_LOG(UL_LOG_FATAL,"failed to readconf, dir[%s], file[%s]", dir, file);
        return -1;
    }

    if(read_stub_config(p_conf) < 0) {
        WRITE_LOG(UL_LOG_FATAL,"failed to read log config");
        return -1;
    }

    if(_server.init(dir, file) < 0) {
        WRITE_LOG(UL_LOG_FATAL,"faield to init pendingserver");
        return -1;
    }

    ul_getconfint(p_conf, "THREAD_NUM", &_work_thread);
    ul_getconfint(p_conf, "READ_TIMEOUT", &_read_timeout);
    ul_getconfint(p_conf, "WRITE_TIMEOUT", &_write_timeout);
    unsigned long long tmp_revision = 0;
    ul_getconfuint64(p_conf, "XBMAP_DATA_REVISION", &tmp_revision);
    _stub_revision = tmp_revision;
    ul_freeconf(p_conf);

    return 0;
}

int XbmPbStub::read_stub_config(ul_confdata_t* p_conf) {
    char logdir[PATH_SIZE];
    char logname[PATH_SIZE];
    ul_getconfnstr(p_conf, "LOG_PATH", logdir, sizeof(logdir));
    ul_getconfnstr(p_conf, "LOG_NAME", logname, sizeof(logname));

    int log_size = 0;
    ul_getconfint(p_conf, "LOG_SIZE", &log_size);
    ul_getconfint(p_conf, "LOG_LEVEL", &(_logstat.events));
    _logstat.to_syslog = 0;
    _logstat.spec = 0;

    OPEN_LOG(logdir, logname, &_logstat, log_size);

    ul_getconfnstr(p_conf, "XBMFILE_PATH", bidfile_path, sizeof(bidfile_path));
    ul_getconfnstr(p_conf, "XBMFILE_NAME", bidfile_name, sizeof(bidfile_name));

    return 0;
}

int XbmPbStub::run() {
    if(_work_thread <= 0) {
        return  0;
    }

    _threads_pid = new (std::nothrow) pthread_t[_work_thread];
    for(int i = 0; i < _work_thread; i++) {
        pthread_create(&_threads_pid[i], NULL, thread_entry, this);
    }

    _server.run();

    return 0;
}

void* XbmPbStub::thread_entry(void* param) {
    if(param == NULL) {
        return NULL;
    }

    XbmPbStub* stub = (XbmPbStub*)param;
    ul_openlog_r("XbmPbStub_R", &(stub->_logstat), NULL);

    XbmPbStubWorker* thrd_worker = new XbmPbStubWorker(stub);
    thrd_worker->initialize();
    while(true) {
        thrd_worker->clear();

        if(thrd_worker->read_request() < 0) {
            WRITE_LOG(UL_LOG_WARNING, "failed to read request");
            thrd_worker->_err = -1;
            continue;
        }

        if(thrd_worker->build_response() < 0) {
            WRITE_LOG(UL_LOG_WARNING, "failed to build response");
            thrd_worker->_err = -1;
            continue;
        }

        if(thrd_worker->write_response() < 0) {
            WRITE_LOG(UL_LOG_WARNING, "failed to write response");
            thrd_worker->_err = -1;
            continue;
        }

        ul_writelog(UL_LOG_NOTICE, "reqtable=%s key_size=%d", 
                thrd_worker->_pb_request.table().c_str(), 
                thrd_worker->_pb_request.key_size());
    }

    delete thrd_worker;
    return NULL;
}


//-----------------------XbmPbStubWorker-------------------------

int XbmPbStubWorker::initialize() {
    _mempool = new (std::nothrow) bsl::xcompool;
    if(!_mempool || _mempool->create(THRD_MEMPOOL_SIZE) < 0) {
        WRITE_LOG(UL_LOG_FATAL, "failed to create thread mempool[%p]", _mempool);
        return -1;
    }

    _reqbuf = new char[PB_TALK_BUFSIZE];
    _resbuf = new char[PB_TALK_BUFSIZE];
    if(!_reqbuf || !_resbuf) {
        WRITE_LOG(UL_LOG_FATAL, "failed to create req[%p] or res[%p] buf", 
                _reqbuf, _resbuf);
        return -1;
    }

    _server_pool = _stub_svr->_server.get_pendingpool();
    return 0;
}

void XbmPbStubWorker::clear() {
    if(_sock_handle != -1) {
        bool keep_alive = _err ? false : true;
        _server_pool->work_reset_item(_sock_handle, keep_alive);
    }
    _sock_fd = -1;
    _sock_handle = -1;
    _err = 0;
    bzero(&_reqhead, sizeof(nshead_t));
    bzero(&_reshead, sizeof(nshead_t));
    _pb_request.Clear();
    _pb_response.Clear();
    _req_revision = 0;
    _mempool->clear();
}

int XbmPbStubWorker::read_request() {
    if(_server_pool->work_fetch_item(_sock_handle, _sock_fd) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "failed to fetch sock");
        return -1;
    }

    int ret = nshead_read_ex(_sock_fd, &_reqhead, _reqbuf, PB_TALK_BUFSIZE,
            _stub_svr->_read_timeout);
    if(ret != NSHEAD_RET_SUCCESS) {
        WRITE_LOG(UL_LOG_WARNING, "nshead read failed, ret[%d]", ret);
        return -1;
    }

    PbItpRequest request;
    if(request.ParseFromArray(_reqbuf, _reqhead.body_len) == false) {
        WRITE_LOG(UL_LOG_WARNING,"request parseFromArray failed");
        return -1;
    }
    WRITE_LOG(UL_LOG_WARNING, "request is[%s]", request.DebugString().c_str());

    _req_revision = request.req_header().revision();
    const PbItpRequestBody requestBody = request.req_body();
    std::string request_body_string = requestBody.serialize_request();
    WRITE_LOG(UL_LOG_WARNING, "request_body_string[%s]", request_body_string.c_str());
    if(_pb_request.ParseFromString(request_body_string) == false) {
        WRITE_LOG(UL_LOG_WARNING,"user_request parseFromString failed");
        return -1;
    }
    WRITE_LOG(UL_LOG_WARNING, "request_body[%s]", _pb_request.DebugString().c_str());

    return 0;
}

int XbmPbStubWorker::build_response() {
    //build response from bidinfo
    WRITE_LOG(UL_LOG_WARNING, "ready to build response");
    char tmpname[1024];
    snprintf(tmpname, sizeof(tmpname), "%s/%s", _stub_svr->bidfile_path, _stub_svr->bidfile_name);
    FILE* fp = fopen(tmpname, "r");
    if(!fp) {
        WRITE_LOG(UL_LOG_WARNING, "failed to open bidfile[%s]", tmpname);
        return -1;
    }

    char line[1024 * 1024];
    const char* dict_name = _pb_request.table().c_str();
    bool has_dict_name = false;
    WRITE_LOG(UL_LOG_WARNING, "request_dict_name[%s]", dict_name);
    while(fgets(line,sizeof(line), fp)) {
        if(line[strlen(line) - 1] == '\n') {
            line[strlen(line) - 1] = 0;
        }
        
        //not the request dict_name, goto next line
        if(strncmp(line, dict_name, strlen(dict_name)) != 0) {
            continue;
        }
        WRITE_LOG(UL_LOG_DEBUG, "find table[%s], line[%s]", dict_name, line);
        has_dict_name = true;
        break;
    }

    fclose(fp);
    json2data_map map_parser;
    if (!has_dict_name) {
        WRITE_LOG(UL_LOG_FATAL, "dict_name[%s] is not exist", dict_name);
        return -1;
    }
    if(map_parser.parse(line, _pb_response) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "failed to parse mapper response");
        return -1;
    }
    return 0;
}

int XbmPbStubWorker::write_response() {
    PbItpResponse response;

    //response header
    PbItpResponseHeader* response_header = response.mutable_res_header();
    if (response_header == NULL) {
        return -1;
    }
    response_header->set_revision(_stub_svr->_stub_revision);
    if(_req_revision != _stub_svr->_stub_revision) {
        response_header->set_status(1);
        response_header->set_msg("REVISION_MISMATCH");
    } else {
        response_header->set_status(0);
    }

    Buffer xbm_response_buffer;
    xbm_response_buffer.resize(_pb_response.ByteSize());
    if(_pb_response.SerializeToArray(xbm_response_buffer.start(),
                xbm_response_buffer.size()) == false) {
        WRITE_LOG(UL_LOG_WARNING, "failed to serialize user response body");
        return -1;
    }

    PbItpResponseBody* response_body = response.mutable_res_body();
    response_body->set_serialize_response(xbm_response_buffer.start(),
            xbm_response_buffer.size());

    //response
    int pack_size = response.ByteSize();
    if(response.SerializeToArray(_resbuf, pack_size) == false) {
        WRITE_LOG(UL_LOG_WARNING, "failed to serialize response to array");
        return -1;
    }

    _reshead.body_len = pack_size;
    int ret = nshead_write(_sock_fd, &_reshead, _resbuf, _stub_svr->_write_timeout);
    if(ret != NSHEAD_RET_SUCCESS) {
        WRITE_LOG(UL_LOG_WARNING,"failed to nshead write, ret[%d], len[%d]", 
                ret, _reshead.body_len);
        return -1;
    }

    WRITE_LOG(UL_LOG_WARNING, "succ to send response[%s]", response.DebugString().c_str());
    return 0;
}

int main(int argc, char* argv[]) {
    static const char* conf_dir = "./conf";
    static const char* conf_name = "xbm_pb_stub.conf";
    signal(SIGPIPE, SIG_IGN);

    comcfg::Configure conf;
    if(conf.load(conf_dir, conf_name) != 0) {
        WRITE_LOG(UL_LOG_FATAL, "failed to load conf[%s/%s]", conf_dir, conf_name);
        return -1;
    }

    if (g_PbManager.Load(conf["SchemaConf"]) != 0) {
        WRITE_LOG(UL_LOG_FATAL, "load conf [%s] failed", conf_name);
        return -1;
    }

    XbmPbStub stub;
    if(stub.initialize("./conf", "xbm_pb_stub.conf") < 0) {
        WRITE_LOG(UL_LOG_FATAL, "failed to initialize xbm_pb_stub");
        return -1;
    }

    WRITE_LOG(UL_LOG_WARNING, "start xbm_pb_stub");
    stub.run();

    return 0;
}
/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
