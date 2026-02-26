"""
IntentSessionFramework test
"""
from lib.feedasmodule.feedas_import import *
import json

class TestBehaviorFeatures(FeedAsCase):
    """test"""
    OWNER = "zhangzhanbo"
    RESTART = False
    quick = ['ALL']
    daily = []
    slow = []
    ignorelist = []

    def setUp(self):
        """test behaviro features"""
        self.t.feedas.setGflag("enable_intent_session_framework")
        confdict = {
                "DYNC_enable_intent_session_framework": 1,
                "DYNC_enable_lite_intentservice_auto_trans_fea": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "adx_req_trans": '''{"dmp_info_str": "haha", "id": "xxx", \
                    "intent_all_response":{"user_profile_response":{ \
                        "common_profile": {"nature_cate_1st_follow_7days": "nature_cate_1st_follow_7days_value", \
                            "nature_cate_1st_replay_7days": "nature_cate_1st_replay_7days_value"}}, \
                        "dmp_response":{"user_query":[{"basic":{"id": 12967183076336401909}}, \
                            {"basic":{"id": 17669676073945818533}}],"user_business_tag":[ \
                            {"type": "LOOKALIKE", "tags": [{"basic":{"id": 123133836, "timestamp": 1581946923}}]}], \
                        "user_location":[{"lbs_type": "CURRENT","basic":{"id": 0,"text":"nihao"}}], \
                        "mini_app_feature":{"basic":{"id": 12967183076336401909}, \
                        "page_feature":{"page_id":"123", "app_id":"456", "title":"zhihu", "tags_size":"3", \
                        "tags":["zhihu_t1","zhihu_t2","zhihu_t3"], "url":"www.baidu.com", "category":"zhihu_c", \
                        "sub_category":"zhihu_sc", "category_id":"1", "sub_category_id":"101", \
                        "web_url":"www.google.com", "wd_title":"zhihu_w","description":"zhihu_d", \
                        "keywords_size":"3","keywords":["zhihu_k1","zhihu_k2","zhihu_k3"]}}}}}''',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                "DYNC_enable_intentservice":"1",
                "DYNC_intentservice_entity":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_intent_session_framework(self):
        """test intent session framework auto parse"""
        self.t.tester.setQuery("flower")
        intentservice_res_json = {
            "user_profile_response": {
                "common_profile": {
                    "fc_click_feed_name_long": "fc_click_feed_name_long_test",
                    "fc_conv_feed_name_long": "fc_conv_feed_name_long_test",
                    "dxd_new_product_id_click_long": "dxd_new_product_id_click_long_test",
                    "dxd_product_name_profile_long": "dxd_product_name_profile_long_test"
                }
            },
        }
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_stubdata.setData(intentservice_res_json)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'intent_common_profile_map: fc_conv_feed_name_long:fc_conv_feed_name_long_test'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'register_extractor schema_key[fc_conv_feed_name_long_auto] auto_query_schema_extractor'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'register_extractor schema_key[bes_appstore_search_long] auto_query_schema_extractor'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'default_auto_query_schema: fc_conv_feed_name_long_auto->fc_conv_feed_name_long_test'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'default_auto_query_schema: bes_appstore_search_long->-'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'not config proto to insert asp log for field[nature_cate_1st_replay_7days_auto]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'auto-set field[bes_appstore_search_long], value[-] asplog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
