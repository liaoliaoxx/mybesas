#include "gtest/gtest.h"
#include "feedas_utils.h"

namespace feed {
namespace feedas {
namespace ut {

TEST(TestFeedUtils, is_chinese_char) {
    const char* t1 = "测试";
    const char* t2 = "test";
    ASSERT_TRUE(is_chinese_char(t1[0]));
    ASSERT_FALSE(is_chinese_char(t2[0]));
};

TEST(TestFeedUtils, concat_two_chars) {
    const char* t1 = "测试";
    ASSERT_EQ(45794, concat_two_chars(t1[0], t1[1]));
};

TEST(TestFeedUtils, build_set_for_str_hash) {
    const char* t0 = "";
    const char* t1 = "测试test";
    const char* t2 = "test";
    const char* t3 = "测试";
    std::set<int> str_set = build_set_for_str_hash(t0);
    ASSERT_EQ(0, (int)str_set.size());
    str_set = build_set_for_str_hash(t1);
    ASSERT_EQ(5, (int)str_set.size());
    str_set = build_set_for_str_hash(t2);
    ASSERT_EQ(3, (int)str_set.size());
    str_set = build_set_for_str_hash(t3);
    ASSERT_EQ(2, (int)str_set.size());
};

TEST(TestFeedUtils, string_similarity) {
    const char* t1 = "测试test";
    const char* t2 = "test测试";
    ASSERT_DOUBLE_EQ(1.0f, string_similarity(t1, t2));
    const char* t3 = "测试";
    const char* t4 = "test";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity(t3, t4));
    const char* t5 = "";
    const char* t6 = "";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity(t5, t6));
    const char* t7 = "";
    const char* t8 = "test测试";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity(t7, t8));
    const char* t9 = "test";
    const char* t10 = "test测试";
    ASSERT_DOUBLE_EQ(0.75f, string_similarity(t9, t10));
};

TEST(TestFeedUtils, del_interpunction) {
    std::string t1 = "测 试真的很重要";
    std::string t2 = "测试真的很重要!";
    std::string t3 = "测试真的很重要！";
    std::string t4 = "测试?真的很重要？";
    del_interpunction(t1);
    del_interpunction(t2);
    del_interpunction(t3);
    del_interpunction(t4);

    ASSERT_STREQ("测试真的很重要", t1.c_str());
    ASSERT_STREQ("测试真的很重要", t2.c_str());
    ASSERT_STREQ("测试真的很重要", t3.c_str());
    ASSERT_STREQ("测试真的很重要", t4.c_str());
};

TEST(TestFeedUtils, string_similarity_v2) {
    char* t1 = "测 试真的很重要";
    char* t2 = "真的很重要？测试?";
    ASSERT_DOUBLE_EQ(1.0f, string_similarity_v2(t1, t2));
    char* t3 = "测试";
    char* t4 = "test";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v2(t3, t4));
    char* t5 = "";
    char* t6 = "";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v2(t5, t6));
    char* t7 = "";
    char* t8 = "test测试";
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v2(t7, t8));
    char* t9 = "很激动？";
    char* t10 = "心里很激动！";
    ASSERT_DOUBLE_EQ(0.75f, string_similarity_v2(t9, t10));
};

TEST(TestFeedUtils, string_similarity_v3) {
    char* t1 = "测 试真的很重要";
    char* t2 = "真的很重要？测试?";
    std::set<int> title_set1 = get_text_hashset(t1);
    std::set<int> title_set2 = get_text_hashset(t2);
    ASSERT_DOUBLE_EQ(1.0f, string_similarity_v3(title_set1, title_set2));
    char* t3 = "测试";
    char* t4 = "test";
    std::set<int> title_set3 = get_text_hashset(t3);
    std::set<int> title_set4 = get_text_hashset(t4);
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v3(title_set3, title_set4));
    char* t5 = "";
    char* t6 = "";
    std::set<int> title_set5 = get_text_hashset(t5);
    std::set<int> title_set6 = get_text_hashset(t6);
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v3(title_set5, title_set6));
    char* t7 = "";
    char* t8 = "test测试";
    std::set<int> title_set7 = get_text_hashset(t7);
    std::set<int> title_set8 = get_text_hashset(t8);
    ASSERT_DOUBLE_EQ(0.0f, string_similarity_v3(title_set7, title_set8));
    char* t9 = "很激动？";
    char* t10 = "心里很激动！";
    std::set<int> title_set9 = get_text_hashset(t9);
    std::set<int> title_set10 = get_text_hashset(t10);
    ASSERT_DOUBLE_EQ(0.75f, string_similarity_v3(title_set9, title_set10));
};

} // namespace ut
} // namespace feedas
} // namespace feed
