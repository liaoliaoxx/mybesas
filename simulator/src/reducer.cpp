#include "bsl/string.h"
#include "com_log.h"
#include "yacl.h"
#include "simulation_pblog.pb.h"
#include "feedas_thread_data.h"
#include "feedas_gflags.h"
#include "simulator_common.h"
#include "simulation_evaluator_red.h"

#include "budget_control.cpp"
#include "data_prepare.cpp"
#include "dedup.cpp"
#include "filter.cpp"
#include "gbdt_model.cpp"
#include "prepare.cpp"
#include "price.cpp"
#include "smart_bid.cpp"
#include "truncate.cpp"

using namespace feed::feedas;

static const size_t MAX_SEARCHID_LEN = 128;

namespace feed {
namespace feedas {
    extern __thread const char* _g_feedas_search_id;
    ThreadData td_simulation;
}
}
yacl::YaclManager yacl_manager;
ProcessData* pd;
StrategyPluginManager* plugin_manager;

enum simulator_output_type {
    ALL = 1,
    ONLINE = 2,
    SIMULATOR = 3,
    ONLY_QUOTA = 4
};

class ParserReducer{
    public:
        int64_t setup() {
            return 0;
        }

        int64_t reduce(EvaluatorReducer& evaluator_reducer) {

            //处理bistreaming输入数据格式
            BistreamingInput input;
            if (input.initialize() < 0) {
                fprintf(stderr, "input.initialize failed\n");
                return -1;
            }

            int32_t key_size = 0;
            int32_t value_size = 0;
            const void* key_data = input.key(key_size);
            const void* value_data = input.value(value_size);
            if (ONLY_QUOTA == FLAGS_simulator_output_type) {
                std::string key((const char*)key_data, key_size);
                float value = atof((const char*)value_data);
                if (!evaluator_reducer.add_quota_to_map(key, value)){
                    fprintf(stderr, "evaluator_reducer error");
                    return -1;
                }
            } else {
                fprintf(stderr, "key_size[%d], key_data[%s]", key_size, (char*)key_data);
                emit(key_data, key_size, "", 0);
            }
            return 0;
        }

        int64_t cleanup() {
            return 0;
        }
};

int main(int argc, char* argv[]) {
    google::SetCommandLineOption("flagfile", "gflags.conf");
    int ret = google::ParseCommandLineFlags(&argc, &argv, true);
    fprintf(stderr, "LOG: gflags init ret:%d\n", ret);

    ParserReducer reducer;
    if (reducer.setup() < 0) {
        fprintf(stderr, "LOG: reducer.setup failed");
        return -1;
    }
    EvaluatorReducer evaluator_reducer;
    evaluator_reducer.reset();
    while (true) {
        int reducer_ret = reducer.reduce(evaluator_reducer);
        if (reducer_ret < 0) {
            break;
        }
    }
    if (ONLY_QUOTA == FLAGS_simulator_output_type) {
        evaluator_reducer.print_to_string();
    }
    return 0;
}
