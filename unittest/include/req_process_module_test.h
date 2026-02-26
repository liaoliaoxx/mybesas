#ifndef APP_ECOM_FEED_FEEDAS_UT_REQ_PROCESS_MODULE_TEST_H
#define APP_ECOM_FEED_FEEDAS_UT_REQ_PROCESS_MODULE_TEST_H

#include "gtest/gtest.h"
#include "req_process_module.h"

namespace feed {
namespace feedas {
namespace ut {

class TestReqProcessModule : public ::testing::Test {
public:
    TestReqProcessModule() : _module("ReqProcessModule") {};
    ~TestReqProcessModule() {}

public:
    void SetUp() {};
    void TearDown() {};

private:
    ReqProcessQueryCtx _ctx;
    ReqProcessModule _module;
};

} // namespace ut
} // namespace feedas
} // namespace feed
#endif
