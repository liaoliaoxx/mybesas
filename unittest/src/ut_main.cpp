#include "auto_ut_common.h"
#include "com_log.h"
#include <libgen.h>
#include <memory>

#include "req_process_module.h"

using namespace feed::feedas;

GlobalEnvironment *g_ut_global_env = NULL;
const char* g_default_gflag_path = "--flagfile=conf/gflags.conf";
extern int ut_remix_init(im::remix::Environment *env);
extern int ut_remix_unit();

int add_gflag(char* binary_arg)
{
    if (binary_arg == NULL) {
        WRITE_LOG(UL_LOG_FATAL, "null-ptr");
        return -1;
    }
    // gflags路径参数最大长度
    // 申请内存用于构造gflags路径参数
    int argc_new = 2;
    char* argv2[2] = {binary_arg, const_cast<char*>(g_default_gflag_path)};
    char** argv_new = argv2;
    // 调用gflags命令解析函数
    google::ParseCommandLineFlags(&argc_new, &argv_new, true);
    return 0;
}

void GlobalEnvironment::SetUp() {
    std::cout << "Environment set up*************************" << std::endl;
    im::remix::Environment *env = im::remix::Environment::get_instance();
    TRACE_FUN_RAISE_KILL(ut_remix_init(env))
    // 初始化其它数据

    im::remix::QueryContext* q_ctx = ut_get_query_context_ptr();
    advt_data_t* adv1 = TD(q_ctx).adv_pool.allocate();
    advt_data_t* adv2 = TD(q_ctx).adv_pool.allocate();
    _adv_list = new feed::feedas::adv_list_t("ut_list");
    if (adv1 != nullptr) {
        _adv_list->insert_adv(adv1);
    }
    if (adv2 != nullptr) {
        _adv_list->insert_adv(adv2);
    }
}

void GlobalEnvironment::TearDown() {
    std::cout << "Environment tearDown************************" << std::endl;
    ut_remix_unit();
    if (_adv_list != nullptr) {
        delete _adv_list;
        _adv_list = nullptr;
    }
}

int main(int argc, char *argv[])
{
    if (add_gflag(argv[0]) < 0) {
        printf("gflags init error.\n");
        return -1;
    }
    g_ut_global_env = new GlobalEnvironment;
    testing::AddGlobalTestEnvironment(g_ut_global_env);
    testing::InitGoogleTest(&argc, argv);
    int ret = RUN_ALL_TESTS();
    return 0;
}
