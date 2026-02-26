#include "req_process_module_test.h"

namespace feed {
namespace feedas {
namespace ut {

TEST_F(TestReqProcessModule, test_example) {
    ASSERT_EQ(0, _ctx.init_context());
}

} // namespace ut
} // namespace feedas
} // namespace feed
