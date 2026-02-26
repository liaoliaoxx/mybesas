#include <stdlib.h>
#include <ul_net.h>
#include <ul_conf.h>
#include <ul_log.h>
#include <ul_sign.h>
#include <ul_def.h>
#include <pthread.h>
#include "nshead.h"
#include "stub_json_getter.h"

#include <el_common.h>
#include <ul_thr.h>
#include <ul_pendingpool.h>
#include <netinet/tcp.h>
#include <im_common.h>

#include "im_protocol.h"

#include "arapi/AdrestAPI.h"
#include "arapi/idl/adrest_newstyle.idl.h"
//project define

using namespace std;

// interface include
#include "bs/bs_if.idl.h"
#include "cs/cs_if.idl.h"

#undef LINE_SIZE
#define LINE_SIZE 1024*1024
//conf
#define CONF_NUM		200

#define MAX_RES_NUM		2000
#define MAX_QUERY_BUFSIZE	1000
#define MAX_AD_LINE			LINE_SIZE * 32

#define MAX_KEY_LEN		128
#define MAX_BUFFER_SIZE		65536 * 1024

//日志配置项默认值
#define DEFAULT_LOGPATH		"./log/"
#define DEFAULT_LOGLEVEL	16
#define DEFAULT_LOGSIZE		18000000

#define EMPTY_STRING		""

#define MAX_QUERY_LEN	128

//default conf
#define DFT_LISTEN_PORT			2017
#define DFT_READ_TMOUT			100
#define DFT_WRITE_TMOUT			100
#define DFT_QUEUE_NUM			100
#define DFT_SOCKET_NUM			50
#define DFT_POOL_TMOUT			1200
#define DFT_POOL_SELECT_TMOUT	20

#define DFT_THREAD_NUM			35

#define MAX_STR_LINE			4096
#define MAX_DEBUG_LEN			40960

#define UBAY_PARSE_SUCCESS      1011
#define UFLOW_PARSE_SUCCESS     1012

char* CONF_FILE = "./conf/ss_stub.conf";
char* DFT_SESFILE_PATH = "./conf/";
char* DFT_SESFILE_NAME = "ses_db_file.txt";
char* DEFAULT_LOGNAME = "sessionstub.";
char* PROJECT_NAME = "session_stub";
char* DATA_CONF_DIR = "SESFILE_PATH";
char* DATA_CONF_FILE = "SESFILE_NAME";

#define RESULT_SPLITLINE		"+++++"
#define HEADER_SPLITLINE		"-----"
#define EMPTY_STRING			""

/* app */
const char* app_name = PROJECT_NAME;

#ifdef __VERSION_ID__
const char* version_id = __VERSION_ID__;
#else
const char* version_id = "unknown";
#endif
#if defined(__DATE__) && defined(__TIME__)
static const char built_time[] = __DATE__ " " __TIME__;
#else
static const char built_time[] = "unknown";
#endif

//util
// function definition
void print_info(void)
{
    printf(" App name: \t%s\n", app_name);
    printf(" Version:\t%s\n", version_id);
    printf(" Built date:\t%s\n", built_time);
}

void print_help(void)
{
    printf("%s", " Usage:\n");
    printf("%s\t-c  config file name, default:  [%s]\n", app_name, CONF_FILE);
    printf("%s", "\t-d  set to db mode. \n");
    printf("%s", "\t-v  print the version info\n");
    printf("%s", "\t-h  print this message\n\n");
}

template <typename idl_inf>
void print_debug_info(const char* prefix, idl_inf* req)
{
    if (req == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "param req is NULL.");
        return;
    }
    if (_el_log_level < UL_LOG_DEBUG) {
        return;
    }

    try {
        //json格式打印
        char buf[MAX_DEBUG_LEN];
        compack::Buffer debug_buf(buf, sizeof(buf));
        compack::JsonFormatter<compack::Buffer> formatter(true);
        std::stringstream stream;

        req->save(&debug_buf);
        formatter.format(debug_buf, &stream);
        WRITE_LOG(UL_LOG_DEBUG, "[%lu]", strlen(stream.str().c_str()));
        WRITE_LOG(UL_LOG_DEBUG, "[%s]:%s", prefix, stream.str().c_str());
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "[%s]:exception occur when dump to json.", prefix);
    }
}

//an auto lock
class Mlock {
public:
    Mlock() {
        pthread_mutex_init(&_lock, NULL);
    }
    ~Mlock() {
        pthread_mutex_destroy(&_lock);
    }
    inline void lock() {
        pthread_mutex_lock(&_lock);
    }
    inline void unlock() {
        pthread_mutex_unlock(&_lock);
    }
    inline void trylock() {
        pthread_mutex_trylock(&_lock);
    }

private:
    pthread_mutex_t _lock;
};

class AutoMlock {
public:
    AutoMlock(Mlock& _l) : _lock(_l) {
        _lock.lock();
    }
    ~AutoMlock() {
        _lock.unlock();
    }
private:
    Mlock& _lock;
};
//auto lock end

//data loader...
//结果结构体
struct result_t {
    void* p_res;
    TSignature sign;

    template <typename idl_res_t>
    int init(bsl::xnofreepool* p_mempool) {
        try {
            sign.sign1 = 0;
            sign.sign2 = 0;

            idl_res_t* tmp = idl_res_t::create(p_mempool);

            p_res = (void*)tmp;
            if (p_res == NULL) {
                WRITE_LOG(UL_LOG_WARNING, "create idl res failed.");
                return -1;
            }
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "creat idl res failed.");
            return -1;
        }
        return 0;
    }

    template <typename idl_res_t>
    void clear() {
        sign.sign1 = sign.sign2 = 0;
        // ((idl_res_t *)p_res)->clear();
    }
};

template <typename idl_res_t>
class data_loader {
public:
    virtual int parse(char* line, result_t* result) = 0;
    virtual ~data_loader() {};
};

template <typename idl_res_t>
class load_mgr {
public:
    typedef void* (*ct_func)();
    typedef void (*des_func)(void*);

    typedef
    struct _node_t {
        ct_func ct;
        des_func des;
    } node_t;

    static load_mgr* get_instance() {
        if (_instance == NULL) {
            _instance = new(std::nothrow) load_mgr;
            if (_instance == NULL) {
                WRITE_LOG(UL_LOG_WARNING, "create load mgr instance failed.");
                return NULL;
            }
        }
        return _instance;
    }

    int add(const char* name, ct_func ct, des_func des) {
        AutoMlock _l(_lock);
        if (!(name && ct)) {
            WRITE_LOG(UL_LOG_WARNING, "bad param passed to add() name[%p], func[%p].",
                    name, ct);
            return -1;
        }
        TSignature sign;
        char _name[128];
        snprintf(_name, 128, "%s", name);
        creat_sign_fs64(_name, strlen(_name), &sign.sign1, &sign.sign2);
        if (!(_func_set->Lookup(sign))) {
            node_t node;
            node.ct = ct;
            node.des = des;
            _func_set->insert(sign, node, false);
            WRITE_LOG(UL_LOG_DEBUG, "insert func[%s] to func set", name);
        } else {
            WRITE_LOG(UL_LOG_WARNING, "func [%s] has exist in func set.", name);
            return -1;
        }
        return 0;
    }

    data_loader<idl_res_t>* create(const char* name) {
        AutoMlock _l(_lock);
        if (!name) {
            WRITE_LOG(UL_LOG_WARNING, "name is NULL.");
            return NULL;
        }
        TSignature sign;
        char _name[128];
        snprintf(_name, 128, "%s", name);
        creat_sign_fs64(_name, strlen(_name), &sign.sign1, &sign.sign2);
        typename HashTemplate< TSignature, node_t >::iterator itr;
        itr = _func_set->find(sign);
        if (itr == NULL) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find name[%s] in func set.", name);
            return NULL;
        }

        data_loader<idl_res_t>* dl;
        try {
            dl = (data_loader<idl_res_t>*)itr->second.ct();
            return dl;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "Can't create [%s] exception occur.", name);
        }
        return NULL;
    }

    void destroy(data_loader<idl_res_t>* ptr, const char* name) {
        AutoMlock _l(_lock);
        if (!(ptr && name)) {
            WRITE_LOG(UL_LOG_WARNING, "destroy a Null pointer.");
            return;
        }
        TSignature sign;
        char _name[128];
        snprintf(_name, 128, "%s", name);
        creat_sign_fs64(_name, strlen(_name), &sign.sign1, &sign.sign2);
        typename HashTemplate< TSignature, node_t >::iterator itr;
        itr = _func_set->find(sign);
        if (itr == NULL) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find [%s] in func set.", name);
            return;
        }
        try {
            itr->second.des(ptr);
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "destroy [%s] exception occur.", name);
        }
        return;
    }

    ~load_mgr() {
        if (_func_set) {
            delete _func_set;
            _func_set = NULL;
        }
    }

private:
    load_mgr() {
        _func_set = new(std::nothrow) HashTemplate< TSignature, node_t >(MAX_FUNC);
        if (! _func_set) {
            WRITE_LOG(UL_LOG_WARNING, "Can't creat func set at size[%d].", MAX_FUNC);
        }
    }

    Mlock _lock;
    HashTemplate< TSignature, node_t >* _func_set;
    static const int MAX_FUNC = 10;
    static load_mgr* _instance;
};

template<typename idl_res_t>
load_mgr<idl_res_t>* load_mgr<idl_res_t>::_instance = NULL;

#define CREATE_DATA_LOADER(idl_res_t, ClassName) \
	void * ClassName##_idl_res_t##_create_func() {\
		return (new ClassName<idl_res_t>); \
	} \
	void ClassName##_idl_res_t##_destroy_func(void *instance){ \
		delete static_cast< ClassName<idl_res_t> * > (instance); \
	}

#define REGISTER_DATA_LOADER(mgr, idl_res_t, ClassName) {	\
	mgr->add(#ClassName, ClassName##_idl_res_t##_create_func, ClassName##_idl_res_t##_destroy_func); \
}

//end util

//proc data

//进程数据
template <typename idl_res_t>
class g_conf {
public:
    g_conf() {
        bzero(this, sizeof(g_conf<idl_res_t>));
    }
    int init(const char* _conf_name, int _is_db_open);
    void uninit();
    int do_listen();

public:
    // conf
    Ul_confdata* pconf;
    char conf_name[PATH_SIZE];

    // log
    ul_logstat_t log_stat;		// global log configures
    char log_path[PATH_SIZE];
    char log_name[PATH_SIZE];
    int log_size;

    // listen conf
    int listen_port;
    int read_timeout;
    int write_timeout;
    int queue_num;
    int socket_num;
    int pool_timeout;
    int pool_select_timeout;
    PendingPool pendingpool;

    // bidinfo confs
    char bidfile_path[PATH_SIZE];
    char info_bidfile_name[PATH_SIZE];
    char db_bidfile_name[PATH_SIZE];

    // bidinfo database
    int is_db_open;
    HashTemplate< TSignature, result_t >* db_dict;

    char mem_buff[20 * 1024 * 1024];
    //proc mem pool
    bsl::xnofreepool* p_mempool;

    // thread_num
    int thread_num;

    // max_res_num
    int max_res_num;

    static const int MAX_LOADER_NAME = 128;

public:
    bool use_global_db() {
        return _use_global_db;
    }
    void set_global_db() {
        _use_global_db = true;
    }
    void use_local_db() {
        _use_global_db = false;
    }
    static g_conf<idl_res_t>* get_instance() {
        if (_instance == NULL) {
            _instance = new(std::nothrow) g_conf<idl_res_t>;
            if (_instance == NULL) {
                WRITE_LOG(UL_LOG_FATAL, "creat global conf failed.");
            }
        }
        return _instance;
    }

    const char* use_loader() {
        return _loader_use;
    }

    int set_loader(const char* name) {
        if (!name) {
            WRITE_LOG(UL_LOG_WARNING, "loader name is null.");
            return -1;
        }
        int ret = snprintf(_loader_use, MAX_LOADER_NAME, "%s", name);
        if (ret <= 0 || ret >= MAX_LOADER_NAME) {
            WRITE_LOG(UL_LOG_WARNING, "unexpect loader name[%s] len[%lu]",
                    name, strlen(name));
            return -1;
        }
        return 0;
    }
private:
    bool _use_global_db;
    char _loader_use[MAX_LOADER_NAME];

    static g_conf<idl_res_t>* _instance;
};

template <typename idl_res_t>
g_conf<idl_res_t>* g_conf<idl_res_t>::_instance = NULL;

volatile bool sig_exit = false;
volatile int thread_count = 0;
//proc data end


//thrd data
//线程数据
template <typename idl_req_t, typename idl_res_t>
class search_t {
public:
    nshead_t nsheader;
    idl_req_t* idl_req;
    idl_res_t* idl_res;
    int svr_type;

    TSignature key;
    HashTemplate< TSignature, result_t >* db_dict;

private:
    static const uint32_t COMPACK_BUF_SIZE = 10 * 1024 * 1024; //10M
    char req_buffer[COMPACK_BUF_SIZE];
    char res_buffer[COMPACK_BUF_SIZE];

    static const size_t MEM_BUF_LEN = 20 * 1024 * 1024; //20M
    char mem_buf[MEM_BUF_LEN];
    bsl::xnofreepool* p_mempool;

    timeval start, end;
    data_loader<idl_res_t>* line_parser;
public:
    virtual ~search_t() {
        if (db_dict) {
            delete db_dict;
        }
        if (p_mempool) {
            delete p_mempool;
        }
    }

    int init() {
        try {
            g_conf<idl_res_t>* p_conf = g_conf<idl_res_t>::get_instance();
            if (!p_conf) {
                WRITE_LOG(UL_LOG_WARNING, "Can't get the global conf instance.");
                goto FAIL_FREE;
            }

            // 线程内存池
            bzero(&key, sizeof(key));
            p_mempool = new(std::nothrow) bsl::xnofreepool();
            if (NULL == p_mempool) {
                WRITE_LOG(UL_LOG_WARNING, "new mempool failed");
                goto FAIL_FREE;
            }
            p_mempool->create(mem_buf, sizeof(mem_buf));

            //db dict
            db_dict = new(std::nothrow) HashTemplate< TSignature, result_t >
            (g_conf<idl_res_t>::get_instance()->max_res_num);

            idl_req = idl_req_t::create(p_mempool);
            idl_res = idl_res_t::create(p_mempool);

            if (NULL == idl_req || NULL == idl_res) {
                WRITE_LOG(UL_LOG_WARNING, "creat idl req or idl res failed.");
                goto FAIL_FREE;
            }

            //data loader
            load_mgr<idl_res_t>* lmgr = load_mgr<idl_res_t>::get_instance();
            if (!lmgr) {
                WRITE_LOG(UL_LOG_WARNING, "can't get the load mgr instance.");
                goto FAIL_FREE;
            }

            line_parser = lmgr->create(p_conf->use_loader());
            if (!line_parser) {
                WRITE_LOG(UL_LOG_WARNING, "can't create data loader.");
                goto FAIL_FREE;
            }

        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "exception in arg data initation.");
            goto FAIL_FREE;
        }
        return 0;
FAIL_FREE:
        if (p_mempool) {
            delete p_mempool;
            p_mempool = NULL;
        }
        if (line_parser) {
            load_mgr<idl_res_t>::get_instance()->destroy(line_parser,
                    g_conf<idl_res_t>::get_instance()->use_loader());
        }
        return -1;

    }

    void clear() {
        try {
            if (NULL != db_dict) {
                db_dict->clear();
            }
            if (NULL != p_mempool) {
                p_mempool->clear();
            }
            idl_req = idl_req_t::create(p_mempool);
            idl_res = idl_res_t::create(p_mempool);
            bzero(&key, sizeof(key));
            req_buffer[0] = '\0';
            res_buffer[0] = '\0';
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "exception happened in clearing thr_arg data");
        }
    }
    HashTemplate< TSignature, result_t >* use_db();
    int load_db(const char* path, const char* name);
    int load_info(const char* path, const char* name, result_t* result);
    virtual int choose_result();
    virtual int get_request(int fd);
    virtual int build_response();
    virtual int send_response(int fd);
    void* stub_core();

    virtual const char* get_key();
};
//thrd data declear end

enum {
    COMPACK_BUF_SIZE = 10 * 1024 * 1024,
};

template <typename idl_res_t>
class json2data	: public data_loader<idl_res_t> {
public:
    json2data() {
        _buf = new(std::nothrow) char[COMPACK_BUF_SIZE];
        _parser = new(std::nothrow) compack::JsonParser<compack::Buffer>(true);
    }

    ~json2data() {
        if (_parser) {
            delete _parser;
            _parser = NULL;
        }
        if (_buf) {
            delete _buf;
            _buf = NULL;
        }
    }

    int parse(char* line, result_t* result) {
        if (!(_buf && _parser)) {
            WRITE_LOG(UL_LOG_WARNING, "buf or parser is invalid.");
            return -1;
        }
        try {
            compack::Buffer _json_buf(_buf, COMPACK_BUF_SIZE);
            _parser->parse(line, &_json_buf);
            ((idl_res_t*)(result->p_res))->load(_json_buf);
            // ((idl_res_t *)(result->p_res))->detach();
            print_debug_info("json2data", (idl_res_t*)(result->p_res));
        } catch (const bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.all());
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.stack());
            return -1;
        } catch (const std::exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "%s", "sth except happened when stub load json");
            return -1;
        }

        return 0;
    }
private:
    char* _buf;
    compack::JsonParser<compack::Buffer>* _parser;
};

template <typename idl_res_t>
class json2data_withkey	: public data_loader<idl_res_t> {
public:
    json2data_withkey() {
        _buf = new(std::nothrow) char[COMPACK_BUF_SIZE];
        _parser = new(std::nothrow) compack::JsonParser<compack::Buffer>(true);
    }

    ~json2data_withkey() {
        if (_parser) {
            delete _parser;
            _parser = NULL;
        }
        if (_buf) {
            delete _buf;
            _buf = NULL;
        }
    }

    int parse(char* line, result_t* result) {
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
        char* key_str = line;
        creat_sign_fs64(key_str, strlen(key_str), &(result->sign.sign1), &(result->sign.sign2));

        char* json_str = tab + 1;
        try {
            compack::Buffer _json_buf(_buf, COMPACK_BUF_SIZE);
            _parser->parse(json_str, &_json_buf);
            ((idl_res_t*)(result->p_res))->load(_json_buf);
            print_debug_info("json2data_withkey", (idl_res_t*)(result->p_res));
            ((idl_res_t*)(result->p_res))->detach();
            print_debug_info("json2data_withkey", (idl_res_t*)(result->p_res));
        } catch (const bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.all());
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.stack());
            return -1;
        } catch (const std::exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "exception occur when save json");
            return -1;
        }
        return 0;
    }
private:
    char* _buf;
    compack::JsonParser<compack::Buffer>* _parser;
};

//json2data_withkey在imdi桩时的特化
template <>
class json2data_withkey<adrest_inner::inner_res_t> : public data_loader<adrest_inner::inner_res_t> {
public:
    json2data_withkey() {
        _buf = new(std::nothrow) char[COMPACK_BUF_SIZE];
        _parser = new(std::nothrow) compack::JsonParser<compack::Buffer>(true);
        _p_pool = new(std::nothrow) bsl::xcompool();
        _p_pool->create(1 << 20);
    }

    ~json2data_withkey() {
        if (_parser) {
            delete _parser;
            _parser = NULL;
        }
        if (_buf) {
            delete _buf;
            _buf = NULL;
        }
        if (_p_pool) {
            delete _p_pool;
            _p_pool = NULL;
        }
    }

    int parse(char* line, result_t* result) {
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
        char* key_str = line;
        creat_sign_fs64(key_str, strlen(key_str), &(result->sign.sign1), &(result->sign.sign2));

        char* json_str = tab + 1;
        try {
            compack::Buffer _json_buf(_buf, COMPACK_BUF_SIZE);
            _parser->parse(json_str, &_json_buf);
            adrest_inner::inner_res_t* nst_response = ((adrest_inner::inner_res_t*)(result->p_res));
            nst_response->load(_json_buf);
            if (!strcmp(key_str, "nst") || !strcmp(key_str, "fcnst")) {
                //添加新样式物料信息
                int ret = -1;
                jgt::JsonGet jg;
                bsl::var::IVar& ivar = jg.setjson(json_str, ret);
                if (ret < 0) {
                    WRITE_LOG(UL_LOG_WARNING, "nst json to ivar error.");
                    return -1;
                }
                bsl::var::IVar& ivar_nst = ivar["nst_info"];
                bsl::var::IVar& ivar_nst_num = ivar["nst_num"];
                if (!ivar_nst.is_array() || !ivar_nst_num.is_array()) {
                    WRITE_LOG(UL_LOG_WARNING, "ivar format error.");
                    return -1;
                }
                _p_pool->clear();
                adrest_newstyle::NewStyleRes* nst_res = adrest_newstyle::NewStyleRes::create(_p_pool);
                if (NULL == nst_res) {
                    WRITE_LOG(UL_LOG_WARNING, "create nst res error.");
                    return -1;
                }
                int arr_size = static_cast<int>(ivar_nst.size());
                for (int i = 0; i < arr_size; ++ i) {
                    adrest_newstyle::NewStyleResItem* res_item = nst_res->m_advs(i);
                    if (NULL == res_item) {
                        WRITE_LOG(UL_LOG_WARNING, "create res item error.");
                        return -1;
                    }
                    uint32_t mt = ivar_nst[i]["mt"].to_uint32(); 
                    uint32_t bid = ivar_nst[i]["bid"].to_uint32(); 
                    uint32_t bid_ratio = ivar_nst[i]["bid_ratio"].to_uint32(); 
                    uint32_t rule_type = ivar_nst[i]["rule_type"].to_uint32();
                    uint64_t mcid = ivar_nst[i]["mcid"].to_uint64();
                    uint32_t prod_id = ivar_nst[i]["prod_id"].to_uint32();
                    const char* json = NULL;
                    if (ivar_nst[i]["json"].is_string()) {
                        json = ivar_nst[i]["json"].c_str();
                    }
                    if (NULL == json) {
                        WRITE_LOG(UL_LOG_WARNING, "json is null.");
                        return -1;
                    }
                    res_item->set_mt_id(mt);
                    res_item->set_bid(bid);
                    res_item->set_bid_ratio(bid_ratio);
                    res_item->set_rule_type(rule_type);
                    res_item->set_product_id(prod_id);
                    res_item->set_json_id(mcid);
                    res_item->set_json(json);
                    WRITE_LOG(UL_LOG_WARNING, "set bid:%u.", res_item->bid());
                }
                arr_size = static_cast<int>(ivar_nst_num.size());
                for (int j = 0; j < arr_size; ++ j) {
                    nst_res->set_adv_cnt(j, ivar_nst_num[j]["num"].to_uint32());
                }
                uint32_t len = nst_res->save(_buff, sizeof(_buff));
                nst_response->set_newstyle_res(_buff, len);
                if (!strcmp(key_str, "fcnst")) {
                    bsl::var::IVar& ivar_fcnst = ivar["fcnst_info"];
                    bsl::var::IVar& ivar_fcnst_num = ivar["fcnst_num"];
                    if (!ivar_fcnst.is_array() || !ivar_fcnst_num.is_array()) {
                        WRITE_LOG(UL_LOG_WARNING, "ivar format error.");
                        return -1;
                    }
                    _p_pool->clear();
                    adrest_newstyle::NewStyleRes* fcnst_res = adrest_newstyle::NewStyleRes::create(_p_pool);
                    if (NULL == fcnst_res) {
                        WRITE_LOG(UL_LOG_WARNING, "create nst res error.");
                        return -1;
                    }
                    int arr_size = static_cast<int>(ivar_fcnst.size());
                    for (int i = 0; i < arr_size; ++ i) {
                        adrest_newstyle::NewStyleResItem* res_item = fcnst_res->m_advs(i);
                        if (NULL == res_item) {
                            WRITE_LOG(UL_LOG_WARNING, "create res item error.");
                            return -1;
                        }
                        uint32_t mt = ivar_fcnst[i]["mt"].to_uint32(); 
                        uint32_t bid = ivar_nst[i]["bid"].to_uint32(); 
                        uint32_t bid_ratio = ivar_nst[i]["bid_ratio"].to_uint32(); 
                        uint32_t rule_type = ivar_nst[i]["rule_type"].to_uint32();
                        uint64_t mcid = ivar_fcnst[i]["mcid"].to_uint64();
                        uint32_t prod_id = ivar_fcnst[i]["prod_id"].to_uint32();
                        const char* json = NULL;
                        if (ivar_fcnst[i]["json"].is_string()) {
                            json = ivar_fcnst[i]["json"].c_str();
                        }
                        if (NULL == json) {
                            WRITE_LOG(UL_LOG_WARNING, "json is null.");
                            return -1;
                        }
                        res_item->set_mt_id(mt);
                        res_item->set_bid(bid);
                        res_item->set_bid_ratio(bid_ratio);
                        res_item->set_rule_type(rule_type);
                        res_item->set_product_id(prod_id);
                        res_item->set_json_id(mcid);
                        res_item->set_json(json);
                        WRITE_LOG(UL_LOG_WARNING, "set bid:%u.", res_item->bid());
                    }
                    arr_size = static_cast<int>(ivar_fcnst_num.size());
                    for (int j = 0; j < arr_size; ++ j) {
                        fcnst_res->set_adv_cnt(j, ivar_fcnst_num[j]["num"].to_uint32());
                    }
                    uint32_t len = fcnst_res->save(_buff, sizeof(_buff));
                    nst_response->set_fc_newstyle_res(_buff, len);
                }
            }
            print_debug_info("json2data_withkey", nst_response);
            nst_response->detach();
            print_debug_info("json2data_withkey", nst_response);
        } catch (const bsl::Exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.all());
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.stack());
            return -1;
        } catch (const std::exception& e) {
            WRITE_LOG(UL_LOG_WARNING, "stub load json except:%s", e.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "exception occur when save json");
            return -1;
        }
        return 0;
    }
private:
    char* _buf;
    compack::JsonParser<compack::Buffer>* _parser;
    bsl::xcompool* _p_pool;
    char _buff[LINE_SIZE];
};

template <typename idl_req_t, typename idl_res_t>
HashTemplate< TSignature, result_t >* search_t<idl_req_t, idl_res_t>::use_db()
{
    return db_dict;
}

template <typename idl_res_t>
int load_db_dict(const char* path, const char* name, bsl::xnofreepool* p_mempool,
        HashTemplate< TSignature, result_t >* dict, data_loader<idl_res_t>* line_parser)
{
    if (strcmp(path, "") == 0 || strcmp(name, "") == 0 || NULL == line_parser) {
        WRITE_LOG(UL_LOG_WARNING, "bad param path[%p],name[%p].", path, name);
        return -1;
    }

    if (dict == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "db dict is NULL.");
        return -1;
    }

    char fullname[PATH_SIZE];
    strcat_pathstr(fullname, PATH_SIZE, path, name);

    FILE* fp = fopen(fullname, "r");
    if (fp == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open db_file[%s]. ", fullname);
        return -1;
    }

    int query_actual_cnt = 0;
    int query_final_cnt = 0;
    char line[LINE_SIZE];

    while (fgets(line, LINE_SIZE, fp) != NULL) {
        im_chomp(line);

        if (line[0] == '\0') {
            continue;
        }
        if (line[0] == '#') {
            continue;
        }
        if (strncmp(line, HEADER_SPLITLINE, strlen(HEADER_SPLITLINE)) == 0) {
            continue;
        }

        WRITE_LOG(UL_LOG_DEBUG, "LINE:%s", line);

        result_t result;
        result.init<idl_res_t>(p_mempool);
        result.clear<idl_res_t>();
        if (line_parser->parse(line, &result) < 0)
        { continue; }

        if (!(dict->Lookup(result.sign))) {
            dict->insert(result.sign, result, false);
            WRITE_LOG(UL_LOG_DEBUG, "sign1:[%d],sign2:[%d],res[%p]",
                    result.sign.sign1, result.sign.sign2, result.p_res);
            print_debug_info("load res", (idl_res_t*)(result.p_res));
            query_final_cnt++;
        }

        query_actual_cnt++;
    }

    // TRACE
    WRITE_LOG(UL_LOG_NOTICE, "%d actual_querys loaded, %d final_querys loaded. ", query_actual_cnt,
            query_final_cnt);

    fclose(fp);
    return 0;
}

template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::load_db(const char* path, const char* name)
{
    if (strcmp(path, "") == 0 || strcmp(name, "") == 0) {
        WRITE_LOG(UL_LOG_WARNING, "bad param path[%p],name[%p].", path, name);
        return -1;
    }

    HashTemplate< TSignature, result_t >* dict;
    if ((dict = use_db()) == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "db dict is NULL.");
        return -1;
    }

    return load_db_dict<idl_res_t>(path, name, p_mempool, dict, line_parser);
}

template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::load_info(const char* path, const char* name, result_t* result)
{
    if (strcmp(path, "") == 0 || strcmp(name, "") == 0) {
        return -1;
    }

    WRITE_LOG(UL_LOG_DEBUG, "[stub] path:%s name:%s .", path, name);
    char fullname[PATH_SIZE];
    strcat_pathstr(fullname, PATH_SIZE, path, name);

    FILE* fp = fopen(fullname, "r");
    if (fp == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open info file[%s]. ", fullname);
        return -1;
    }
    WRITE_LOG(UL_LOG_DEBUG, "Open info file[%s] succ.", fullname);

    char line[LINE_SIZE];

    bool load_once = true;
    while (fgets(line, LINE_SIZE, fp) != NULL) {
        im_chomp(line);

        WRITE_LOG(UL_LOG_DEBUG, "LINE:%s", line);

        if (line[0] == '\0') {
            continue;
        }

        if (line[0] == '#') {
            continue;
        }

        if (strncmp(line, HEADER_SPLITLINE, strlen(HEADER_SPLITLINE)) == 0) {
            continue;
        }

        WRITE_LOG(UL_LOG_DEBUG, "LINE:%s", line);

        int ret = line_parser->parse(line, result);
        WRITE_LOG(UL_LOG_DEBUG, "parse ret:%d", ret);
        if (ret == UBAY_PARSE_SUCCESS || ret == UFLOW_PARSE_SUCCESS) {
            if (load_once) {
                load_once = false;
                // upin special logic
                continue;
            }
        }

        if (ret < 0)
        { continue; }

        print_debug_info("load info res", (idl_res_t*)(result->p_res));

        fclose(fp);
        return 0;
    }

    fclose(fp);
    WRITE_LOG(UL_LOG_WARNING, "load info data failed.");
    return -1;
}

template <class T>
struct result_traits {
    static const bool debug = false;
};

template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::choose_result()
{
    g_conf<idl_res_t>* p_conf = g_conf<idl_res_t>::get_instance();
    assert(p_conf != NULL);

    //返回固定结果
    if (p_conf->is_db_open == 0) {
        result_t result;
        result.init<idl_res_t>(p_mempool);
        if (load_info(p_conf->bidfile_path, p_conf->info_bidfile_name, &result) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "load info data failed.");
            return -1;
        }
        WRITE_LOG(UL_LOG_DEBUG, "load info data succ.");
        *(idl_res) = *((idl_res_t*)(result.p_res));

        /*		if (result_traits<idl_res_t>::debug) {
        			idl_res->m_sa_list(0)->m_ad_show()->set_ppim_term_list(0,"term1");
        			idl_res->m_sa_list(0)->m_ad_show()->set_ppim_term_list(1,"term1");
        			WRITE_LOG(UL_LOG_WARNING, "ad show ppim term list size [%lu]", idl_res->sa_list(0).ad_show().ppim_term_list_size());
        		}*/
    }
    //根据请求返回结果
    else {
        HashTemplate< TSignature, result_t >* dict = use_db();
        //若是global dict直接返回，线程级别的dict则重载
        if (load_db(p_conf->bidfile_path, p_conf->db_bidfile_name) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "load db data failed.");
            return -1;
        }
        if (dict == NULL) {
            WRITE_LOG(UL_LOG_WARNING, "db dict is NULL");
            return -1;
        }
        char s[MAX_KEY_LEN];
        snprintf(s, MAX_KEY_LEN, "%s", get_key());
        creat_sign_fs64(s, strlen(s), &key.sign1, &key.sign2);
        HashTemplate< TSignature, result_t >::iterator itr;
        itr = dict->find(key);
        if (itr == NULL) {
            WRITE_LOG(UL_LOG_DEBUG, "Can't find key[%s]. ", s);
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "Find result for query[%s]. ", s);
            *(idl_res) = *((idl_res_t*)(itr->second.p_res));
        }
    }

    return 0;
}

template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::get_request(int fd)
{
    if (fd < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Receive request failed!");
        return -1;
    }

    //清除线程数据
    clear();

    // start time
    gettimeofday(&(start), NULL);

    // read
    nshead_t* header = &(nsheader);

    g_conf<idl_res_t>* p_conf = g_conf<idl_res_t>::get_instance();
    assert(p_conf != NULL);

    int ret = nshead_read_ex(fd, header, req_buffer, sizeof(req_buffer), p_conf->read_timeout);
    if (ret != 0) {
        WRITE_LOG(UL_LOG_WARNING, "read request timeout, magic num[%d], ret=%d.", header->magic_num, ret);
        return -1;
    } else {
        WRITE_LOG(UL_LOG_DEBUG, "Succ to recv request body len[%u].", header->body_len);
    }

    //usr pack
    {
        itp::req_reader_t<idl_req_t>* itp_req_reader =
            itp::req_reader_t<idl_req_t>::create(p_mempool);

        if (NULL == itp_req_reader) {
            WRITE_LOG(UL_LOG_WARNING, "create itp req reader error. ");
            return -1;
        }
        WRITE_LOG(UL_LOG_DEBUG, "create itp req reader succ");

        int body_len = itp_req_reader->load(header, req_buffer,  sizeof(req_buffer));
        if (body_len < 0) {
            WRITE_LOG(UL_LOG_WARNING, "load user data error");
            return -1;
        }
        WRITE_LOG(UL_LOG_DEBUG, "load user data succ");

        ret = itp_req_reader->unpack_user_data(idl_req);
        if (0 != ret) {
            WRITE_LOG(UL_LOG_WARNING, "unpack user data error ret[%d].", ret);
            return -1;
        }

        WRITE_LOG(UL_LOG_DEBUG, "unpack user data succ");
    }

    // trace
    print_debug_info("get req", idl_req);
    return 0;
}

//dict模式需要指定key,用于获取请求中的key
template <typename idl_req_t, typename idl_res_t>
const char* search_t<idl_req_t, idl_res_t>::get_key()
{
    try {
//		return idl_req->org_query();
        return "impossible";
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "get req key failed.");
        return "impossible";
    }
    return "impossible";
}

template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::build_response()
{
    if (choose_result() < 0) {
        WRITE_LOG(UL_LOG_WARNING, "choose result failed.");
        return -1;
    }
    print_debug_info("choose res", idl_res);
    return 0;
}

template <class T>
struct StatusTraits {
    enum {
        status = itp::OK,
    };
};

//默认行为只打包idl_res_t并发送，特殊行为自行定义
template <typename idl_req_t, typename idl_res_t>
int search_t<idl_req_t, idl_res_t>::send_response(int fd)
{
    // end time point
    gettimeofday(&(end), NULL);

    g_conf<idl_res_t>* p_conf = g_conf<idl_res_t>::get_instance();
    assert(p_conf != NULL);

    char* res_buf = res_buffer;

    //pack data & send
    {
        itp::res_writer_t<idl_res_t>* itp_res_writer =
            itp::res_writer_t<idl_res_t>::create(p_mempool);

        if (NULL == itp_res_writer) {
            WRITE_LOG(UL_LOG_WARNING, "create itp res_writer error");
            return -1;
        }

        idl_res_t* res = idl_res;

        itp_res_writer->set_status(StatusTraits<idl_res_t>::status);

        if (itp_res_writer->set_user_data(res) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "res set user data error");
            return -1;
        }
        int body_len = itp_res_writer->pack_data(res_buf, COMPACK_BUF_SIZE);
        if (body_len < 0) {
            WRITE_LOG(UL_LOG_WARNING, "res pack control data error.");
            return -1;
        }

        int buff_len =  body_len + sizeof(nshead_t);

        int ret = 0;
        if ((ret = ul_swriteo_ms_ex(fd, res_buf, buff_len, p_conf->write_timeout)) != buff_len) {
            WRITE_LOG(UL_LOG_WARNING, "write req error. ret=%d, error=%s", ret, strerror(errno));
            return -1;
        }
    }

    WRITE_LOG(UL_LOG_DEBUG, "[write_response]write result successfully. ");
    return 0;
}

template <typename idl_req_t, typename idl_res_t>
void* search_t<idl_req_t, idl_res_t>::stub_core()
{
    g_conf<idl_res_t>* p_conf = g_conf<idl_res_t>::get_instance();
    assert(p_conf != NULL);

    ul_openlog_r("working_thread", &(p_conf->log_stat));

    int ret = 0;
    int fd = -1;
    int handle = -1;

    while (!sig_exit) {
        if (!p_conf->pendingpool.work_fetch_item(handle, fd)) {
            WRITE_LOG(UL_LOG_WARNING, "fetch sock from pool error!");
            continue;
        }
        WRITE_LOG(UL_LOG_DEBUG, "fetch sock from pendingpool. fd=%d, pos=%d", fd, handle);

        if ((ret = get_request(fd)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "fail to read request from imas! ret=-1, fd=%d, pos=%d", fd, handle);
            p_conf->pendingpool.work_reset_item(handle, false);
            continue;
        }

        if ((ret = build_response()) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "fail to build response! fd=%d, pos=%d", fd, handle);
            p_conf->pendingpool.work_reset_item(handle, false);
            continue;
        }

        if ((ret = send_response(fd)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "fail to write response to imas! fd=%d, pos=%d", fd, handle);
            p_conf->pendingpool.work_reset_item(handle, false);
            continue;
        }

        WRITE_LOG(UL_LOG_DEBUG, "[write_response]write result to imas succ. fd=%d, pos=%d", fd, handle);
        p_conf->pendingpool.work_reset_item(handle, true);
    }

    WRITE_LOG(UL_LOG_NOTICE, "Catch exit signal, break loop. ");

    ul_closelog_r(0);
    thread_count--;
    return NULL;
}

template <typename idl_res_t>
int g_conf<idl_res_t>::init(const char* _conf_name, int _is_db_open)
{
    if (_conf_name == NULL || _conf_name[0] == '\0') {
        WRITE_LOG(UL_LOG_WARNING, "bad param passed to init");
    }
    snprintf(conf_name, PATH_SIZE, "%s", _conf_name);
    is_db_open = _is_db_open;

    WRITE_LOG(UL_LOG_DEBUG, "read conf[%s].", conf_name);
    pconf = ul_initconf(1000);
    if (pconf == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "Can't init ul_conf object. ");
        return -1;
    }

    int err = 0;
    if ((err = (ul_readconf_no_dir(conf_name, pconf))) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open conffile: [%s]", conf_name);
        return -1;
    }

    // log
    get_conf_str(pconf, "LOG_PATH", log_path, DEFAULT_LOGPATH);
    get_conf_str(pconf, "LOG_NAME", log_name, DEFAULT_LOGNAME);
    get_conf_int(pconf, "LOG_LEVEL", &(log_stat.events), DEFAULT_LOGLEVEL);
    get_conf_int(pconf, "LOG_SIZE", &(log_size), DEFAULT_LOGSIZE);
    log_stat.spec = 0;
    log_stat.to_syslog = 0;
    err = OPEN_LOG(log_path, log_name, &(log_stat), log_size);
    if (err < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open log. %s/%s", log_path, log_name);
        return -1;
    }

    // 内存池初始化
    p_mempool = new(std::nothrow) bsl::xnofreepool();
    if (NULL == p_mempool) {
        WRITE_LOG(UL_LOG_WARNING, "new mempool failed");
        return -1;
    }
    p_mempool->create(mem_buff, sizeof(mem_buff));

    // bidinfo
    get_conf_str(pconf, DATA_CONF_DIR, bidfile_path, DFT_SESFILE_PATH);

    if (is_db_open == 0) {
        get_conf_str(pconf, DATA_CONF_FILE, info_bidfile_name, DFT_SESFILE_NAME);
        WRITE_LOG(UL_LOG_NOTICE,
                "info_bidfile[%s/%s] is opened, use normal_mode. ", bidfile_path, info_bidfile_name);
    } else {
        get_conf_int(pconf, "MAX_RES_NUM", (int*)(&max_res_num), MAX_RES_NUM);
        get_conf_str(pconf, "BIDFILE_DB", db_bidfile_name, "");
        WRITE_LOG(UL_LOG_NOTICE,
                "bidfile_db[%s/%s] is opened, use db_mode. ", bidfile_path, db_bidfile_name);
        if (use_global_db()) {
            db_dict = new(std::nothrow) HashTemplate< TSignature, result_t >
            (g_conf<idl_res_t>::get_instance()->max_res_num);
            if (db_dict == NULL) {
                WRITE_LOG(UL_LOG_FATAL, "creat db dict failed.");
                return -1;
            }

            data_loader<idl_res_t>* line_parser = load_mgr<idl_res_t>::get_instance()->create(
                                                  g_conf<idl_res_t>::get_instance()->use_loader());
            if (! line_parser) {
                WRITE_LOG(UL_LOG_FATAL, "creat line parser failed.");
                return -1;
            }
            if (load_db_dict<idl_res_t>(bidfile_path, db_bidfile_name, p_mempool, db_dict, line_parser) < 0) {
                WRITE_LOG(UL_LOG_FATAL, "load global dict failed.");
                return -1;
            }
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "use private db dict by thread self.");
        }
    }

    // listen thread
    get_conf_int(pconf, "LISTEN_PORT", &listen_port, DFT_LISTEN_PORT);
    get_conf_int(pconf, "READ_TIMEOUT", &read_timeout, DFT_READ_TMOUT);
    get_conf_int(pconf, "WRITE_TIMEOUT", &write_timeout, DFT_WRITE_TMOUT);
    get_conf_int(pconf, "QUEUE_NUM", &queue_num, DFT_QUEUE_NUM);
    get_conf_int(pconf, "SOCKET_NUM", &socket_num, DFT_SOCKET_NUM);
    get_conf_int(pconf, "POOL_TIMEOUT", &pool_timeout, DFT_POOL_TMOUT);
    get_conf_int(pconf, "POOL_SELECT_TIMEOUT", &pool_select_timeout, DFT_POOL_SELECT_TMOUT);
    pendingpool.set_queuelen(queue_num);
    pendingpool.set_socknum(socket_num);
    pendingpool.set_timeout(pool_timeout);

    // thread_num
    get_conf_int(pconf, "THREAD_NUM", &thread_num, DFT_THREAD_NUM);

    return 0;
}

template <typename idl_res_t>
int g_conf<idl_res_t>::do_listen()
{
    const timeval TIME_OUT = {pool_select_timeout * 1000 / 1000000, pool_select_timeout * 1000 % 1000000};

    int listen_sd;
    if ((listen_sd = ul_tcplisten(listen_port, queue_num)) < 0) {
        WRITE_LOG(UL_LOG_FATAL, "fail to listen [port=%d]! %m", listen_port);
        return -1;
    }
    printf("CREATE listen socket ok! fd=%d,listen port=%d\n", listen_sd, listen_port);

    int max_sd = -1;
    int connfd = -1;
    int on = 1;
    timeval time_out;
    fd_set sd_set;
    struct sockaddr clientaddr;
    socklen_t clientlen = sizeof(clientaddr);

    while (!sig_exit) {
        FD_ZERO(&sd_set);
        FD_SET(listen_sd, &sd_set);
        if ((max_sd = pendingpool.mask(&sd_set)) <= listen_sd) {
            max_sd = listen_sd + 1;
        }

        time_out = TIME_OUT;
        if (select(max_sd, &sd_set, NULL, NULL, &time_out) > 0) {
            if (FD_ISSET(listen_sd, &sd_set)) {
                if ((connfd = ul_accept(listen_sd, &clientaddr, &clientlen)) > 0) {
                    int flags = fcntl(connfd, F_GETFL, 0);
                    fcntl(connfd, F_SETFL, flags | O_NONBLOCK);
                    setsockopt(connfd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));

                    if (pendingpool.insert_item(connfd) == -1) {
                        close(connfd);
                        WRITE_LOG(UL_LOG_WARNING, "UI connect overflow!");
                    }
                    WRITE_LOG(UL_LOG_NOTICE, "connfd:%d inserted into pendingpool. ", connfd);
                } else {
                    WRITE_LOG(UL_LOG_WARNING, "accept request from UI error!");
                    continue;
                }
            }
            pendingpool.check_item(&sd_set);
        }
    }
    return 0;
}

void stub_exit(int arg)
{
    sig_exit = true;
}

template <typename idl_res_t>
void g_conf<idl_res_t>::uninit()
{
    if (NULL != pconf) {
        ul_freeconf(pconf);
        pconf = NULL;
    }

    if (NULL != db_dict) {
        delete db_dict;
    }

    ul_closelog(0);

    return;
}

template <typename idl_req_t, typename idl_res_t>
void* work_thr(void* args)
{
    assert(args != NULL);
    search_t<idl_req_t, idl_res_t>* p_thread = static_cast<search_t<idl_req_t, idl_res_t>*>(args);
    return p_thread->stub_core();
}

#define GET_V(type, name, dft, cur, fmt, args...) do{                  \
        type name;                                                     \
        sprintf(path, fmt, ##args);                                    \
        if ((ret = jg->get_value<type>(path, name, ivar)) < 0)         \
        {                                                              \
            name = dft;                                                \
        }                                                              \
	cur->set_##name(name);                                         \
    }while(0)


#define GET_V_I(type, name, dft, cur, idx, fmt, args...) do{           \
        type name;                                                     \
        sprintf(path, fmt, ##args);                                    \
        if ((ret = jg->get_value<type>(path, name, ivar)) < 0)         \
        {                                                              \
            name = dft;                                                \
        }                                                              \
	cur->set_##name(idx, name);                                    \
    }while(0)

#define GET_V_RAW(type, name, dft, cur, fmt, args...)                   \
         do{                                                            \
             sprintf(path, fmt, ##args);                                \
             if ((ret = jg->get_value<type>(path, name, ivar)) < 0)     \
                 {                                                      \
                     name = dft;                                        \
                 }                                                      \
        }while(0)


/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
