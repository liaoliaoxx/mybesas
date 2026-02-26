#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: caodeqiang 
@copyright: Baidu Inc
@date: 2021.03.16
"""

from lib.feedasmodule.feedas_import import *
import time

class TestIntentServiceModuleCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "wangyingting"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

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

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

    def testIntentServiceWithRealtimeAdAddLike1(self):
        """test IntentService with RealtimeAdAddLike"""
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, 
                            "is_eplay": False, "play_time": 0, "video_time": 0,
                            "is_like": False, "is_share": False}
                    ], "pvs": []},

                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False}
                    ], "pvs": []},

                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True, 
                            "is_eplay": False, "play_time": 0, "video_time": 30,
                            "is_like": False, "is_share": False},
                        {"ideaid": 9555, "unitid": 555, "is_click": False, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False}
                    ], "pvs": []}
                    ]}}
                    
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1092] in intentservice_realtime_ad_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_behavior_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9111 is_click: true " \
            "unitid: 111 is_eplay: true play_time: 10 video_time: 30 is_like: false is_share: false]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9222 is_click: false " \
            "unitid: 222 is_eplay: false play_time: 0 video_time: 0 is_like: false is_share: false]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[546] not found in _realtime_ad_cmatch_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[546] ad_info[ideaid: 9333 is_click: true " \
            "unitid: 333 is_eplay: true play_time: 10 video_time: 30 is_like: false is_share: false]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[669] ad_info[ideaid: 9444 is_click: true " \
            "unitid: 444 is_eplay: false play_time: 0 video_time: 30 is_like: false is_share: false]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[669] ad_info[ideaid: 9555 is_click: false " \
            "unitid: 555 is_eplay: true play_time: 10 video_time: 30 is_like: false is_share: false]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "send realtime_ad_list to goldengate, size=[3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[545] unitid[111] ideaid[9111] is_click[1] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[669] unitid[444] ideaid[9444] is_click[1] " \
        #     "is_eplay[0] play_time[0] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[669] unitid[555] ideaid[9555] is_click[0] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, is_like[0] is_share[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, make is_like as is_click"
        # AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "send realtime_ad_list to feedproxy, size=[3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to feedproxy_request, cmatch[545] unitid[111] ideaid[9111] is_click[1] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to feedproxy_request, cmatch[669] unitid[444] ideaid[9444] is_click[1] " \
        #     "is_eplay[0] play_time[0] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to feedproxy_request, cmatch[669] unitid[555] ideaid[9555] is_click[0] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, is_like[0] is_share[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, make is_like as is_click"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithRealtimeAdAddLike2(self):
        """test IntentService with RealtimeAdAddLike"""
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_enable_realtime_ad_like_as_click": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, 
                            "is_eplay": False, "play_time": 0, "video_time": 0,
                            "is_like": False, "is_share": False},
                        {"ideaid": 666, "unitid": 666, "is_click": False, 
                            "is_eplay": False, "play_time": 0, "video_time": 0,
                            "is_like": True, "is_share": False},
                    ], "pvs": []},

                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False}
                    ], "pvs": []},

                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True, 
                            "is_eplay": False, "play_time": 0, "video_time": 30,
                            "is_like": False, "is_share": False},
                        {"ideaid": 9555, "unitid": 555, "is_click": False, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "is_like": False, "is_share": False}
                    ], "pvs": []}
                    ]}}
                    
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1092] in intentservice_realtime_ad_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_behavior_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

      
        # exp_str = "add realtime_ad to goldengate_request, is_like[0] is_share[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, make is_like as is_click"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, is_like[0] is_share[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, make is_like as is_click"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceWithFreqlocsAddConf(self):
        """test testIntentServiceWithFreqlocsAddConf"""
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_freq_location":"1",
                    "DYNC_add_freq_location_adx":"1",
                    "DYNC_enable_offsite_crowd_signal":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":719, "tu":"[\ttu1\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
        "location_response": {"status": "STATUS_OK",
            "realtime_loc": {"pid": 37, "cid": 23, "did": 12},
            "homes":[{"loc":{"pid": 37, "cid": 23, "did": 12}, "confidence": 123, "frenquency": 99, \
                    "last_timestamp": 1, "duration": 8},
                     {"loc":{"pid": 3, "cid": 2, "did": 1}, "confidence": 155, "frequency": 9, "last_timestamp": 10},
                     {"loc":{"pid": 3, "cid": 2, "did": 1}, "confidence": 0, "frequency": 9, "last_timestamp": 10},
                     {"loc":{"pid": 3, "cid": 2, "did": 1}, "confidence": 162, "frequency": 9, "last_timestamp": 9}],
            "companies":[{"loc":{"pid": 7, "cid": 3, "did": 2}, "confidence": 125, "frenquency": 4, "duration": 3},
                         {"loc":{"pid": 7, "cid": 3, "did": 2}, "confidence": 138, "frenquency": 4, "duration": 4},
                         {"loc":{"pid": 8, "cid": 3, "did": 2}, "confidence": 25, "frenquency": 4, "duration": 3},
                         {"loc":{"pid": 9, "cid": 3, "did": 2}, "confidence": 15, "frenquency": 4, "duration": 3}]}
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = []
        exp_str.append("parse_user_freq_locations homes, pid[3], cid[2], did[1], frenquency[0], "
                       "last_timestamp[9], confidence[162], duration[0]")
        for exp in exp_str:
           AssertTrue(self.t.checker.checkWfLogfromStr(exp))

