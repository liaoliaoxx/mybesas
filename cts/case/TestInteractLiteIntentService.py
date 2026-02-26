#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-03-17
"""
from lib.feedasmodule.feedas_import import *

class TestInteractLiteIntentService(FeedAsCase):
    """
    Interact lite intentservice
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "lite_intentservice_srcids", "1301,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "lite_intentservice_dynamic_read_timeout", "30")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "aaaa", "timestamp": 1591113600} },
                    { "basic": {"id": 0, "text": "bbbb", "timestamp": 1588389780} },
                    { "basic": {"id": 0, "text": "cccc", "timestamp": 1588639431} },
                    ]
                }
            }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

    def test_lite_intentservice(self):
        """ test lite intentservice"""
        switches = {
                "DYNC_enable_lite_intentservice": "1",
                "DYNC_enable_intentservice": "1",
                "DYNC_fix_fetch_location_bug": "1"
                }
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_lite_intentservice_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add lite_intentservice router"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "lite_intentservice set read_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "parse_lite_intentservice_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "src_id[1301] in lite_intentservice_srcids[1301,1251], skip dmp_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "skip dmp_request after make_location_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_skip_lite_intentservice_since_adx(self):
        """ test skip lite intentservice since adx has intent response"""
        switches = {
                "DYNC_enable_lite_intentservice": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_intent_req_alignment": "1"}
        self.t.feedas.setConfsValue("switches", **switches)

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "adx_req_trans": "{\"id\":\"123\",\"intent_all_response\": {\"thirdparty_response\": {\"getui\":"
            "{\"attribute\": {\"items\": [{\"id\": 0, \"name\": \"consume_level\"}, {\"id\": 1, \"name\": \"life\"}]},"
            "\"device_info\": {\"items\": [{\"id\": 7, \"name\": \"mobile_brand\"}, {\"id\": 5, \"name\": \"mobile_language\"}]},"
            "\"interest\": {\"items\": [{\"weight\": 2, \"name\": \"intent1\", \"category\": \"cate1\"}, {\"weight\": 1, \"name\": \"intent2\", \"category\": \"cate2\"}]},"
            "\"applist\": {\"appid\": [11579007277652786164, 7457780299815119501, 5011545345930147186]} }}}}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "lite_intentservice ignore for has intent_all_response from adx"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_skip_lite_intentservice_since_is_intent_feature(self):
        """ test skip lite intentservice since adx has is_intent_feature"""
        switches = {
                "DYNC_enable_lite_intentservice": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_intent_req_alignment_by_flag": "1"}
        self.t.feedas.setConfsValue("switches", **switches)

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "adx_req_trans": "{\"id\":\"123\",\"is_intent_feature\":true,\"is_intent_prefetch\":false}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "lite_intentservice ignore for has intent_feature from adx"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
